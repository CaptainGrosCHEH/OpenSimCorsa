/***************************************************************************
    OsgMemory.cpp -- memory of the process, and images already in the graphics card
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifdef _WIN32
#define PSAPI_VERSION 2     // from kernel32
#include <windows.h>
#include <psapi.h>
#else
#include <cstdio>
#include <unistd.h>
#endif

#include <cstring>
#include <set>
#include <string>

#include <osg/GraphicsContext>
#include <osg/NodeVisitor>
#include <osg/Notify>
#include <osgText/Font>
#include <osgText/Text>

#include <tgf.h>

#include "OsgMemory.h"

namespace osggraph {

std::vector<osg::observer_ptr<osg::Texture2D> > SDMemory::textures;
int SDMemory::frames = 0;

static bool full = false;   // the card, or the process, refused something
static int told = 0, resent = 0;
static double lastLog = 0.0;

// Pictures a second since the last line of the journal, and in the slowest second
static double since = 0.0, second = 0.0;
static int drawn = 0, drawnNow = 0, slowest = 0;

namespace {

const double Mega = 1024.0 * 1024.0;

// used: memory taken; space: addresses still free, < 0 if they do not matter
void measure(double &used, double &peak, double &space)
{
    used = peak = 0.0;
    space = -1.0;
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS c;
    MEMORYSTATUSEX m;

    memset(&c, 0, sizeof(c));
    c.cb = sizeof(c);
    if (GetProcessMemoryInfo(GetCurrentProcess(), &c, sizeof(c)))
    {
        used = c.PagefileUsage / Mega;
        peak = c.PeakPagefileUsage / Mega;
    }
    m.dwLength = sizeof(m);
    if (sizeof(void *) == 4 && GlobalMemoryStatusEx(&m))
        space = m.ullAvailVirtual / Mega;
#else
    if (FILE *f = fopen("/proc/self/status", "r"))
    {
        char line[256];
        double kb;

        while (fgets(line, sizeof(line), f))
            if (sscanf(line, "VmRSS: %lf", &kb) == 1)
                used = kb / 1024.0;
            else if (sscanf(line, "VmHWM: %lf", &kb) == 1)
                peak = kb / 1024.0;
        fclose(f);
    }
#endif
}

// What OSG says goes to the journal, but not the same thing at each picture
class Messages : public osg::NotifyHandler
{
public:
    virtual void notify(osg::NotifySeverity severity, const char *message)
    {
        if (severity > osg::WARN || !message || !*message || message[0] == '\n')
            return;
        if (strstr(message, "out of memory"))
            full = true;
        if (told < 60 && known.insert(message).second && ++told)
            GfLogWarning("OSG: %s%s", message, message[strlen(message) - 1] == '\n' ? "" : "\n");
    }

private:
    std::set<std::string> known;
};

class Images : public osg::NodeVisitor
{
public:
    Images() : osg::NodeVisitor(TRAVERSE_ALL_CHILDREN) { setNodeMaskOverride(~0u); }

    virtual void apply(osg::Node &node)
    {
        look(node.getStateSet());
        traverse(node);
    }

    virtual void apply(osg::Geode &geode)
    {
        look(geode.getStateSet());
        for (unsigned int i = 0; i < geode.getNumDrawables(); i++)
        {
            look(geode.getDrawable(i)->getStateSet());
            if (osgText::TextBase *text = dynamic_cast<osgText::TextBase *>(geode.getDrawable(i)))
                if (text->getFont())
                    fonts.insert(const_cast<osgText::Font *>(text->getFont()));
        }
    }

    std::set<osg::Texture2D *> found;
    std::set<osgText::Font *> fonts;

private:
    void look(osg::StateSet *set)
    {
        for (unsigned int i = 0; set && i < set->getNumTextureAttributeLists(); i++)
            if (osg::Texture2D *t = dynamic_cast<osg::Texture2D *>(set->getTextureAttribute(i, osg::StateAttribute::TEXTURE)))
                found.insert(t);
    }
};

} // namespace

void SDMemory::begin()
{
    static osg::ref_ptr<Messages> messages;

    if (!messages)
    {
        messages = new Messages;
        osg::setNotifyHandler(messages.get());
    }
    textures.clear();
    frames = 0;
    told = resent = 0;
    full = false;
    log("before loading the track");
}

void SDMemory::log(const char *when)
{
    double used, peak, space;

    measure(used, peak, space);
    lastLog = GfTimeClock();
    if (space >= 0.0)
        GfLogInfo("Memory %s: %.0f MB, at most %.0f MB so far, room for %.0f MB more\n", when, used, peak, space);
    else
        GfLogInfo("Memory %s: %.0f MB, at most %.0f MB so far\n", when, used, peak);
    if (space >= 0.0 && space < 400.0)
        GfLogWarning("Memory is almost full: images or letters may be missing, and the game may stop\n");
}

void SDMemory::scene(osg::Node *root)
{
    Images images;

    root->accept(images);
    textures.clear();
    for (osg::Texture2D *t : images.found)
        // Those that change keep their image
        if (t->getImage() && t->getDataVariance() != osg::Object::DYNAMIC && t->getImage()->getDataVariance() != osg::Object::DYNAMIC)
            textures.push_back(t);
}

void SDMemory::release()
{
    const unsigned int contexts = osg::GraphicsContext::getMaxContextID() + 1;
    double size = 0.0;
    size_t left = 0;

    for (const osg::observer_ptr<osg::Texture2D> &o : textures)
    {
        osg::ref_ptr<osg::Texture2D> t;

        if (!o.lock(t) || !t->getImage())
            continue;

        bool sent = false;

        for (unsigned int c = 0; c < contexts; c++)
            sent = sent || (t->getTextureObject(c) && !t->isDirty(c));
        if (!sent)
        {
            textures[left++] = o;   // not seen yet
            continue;
        }
        if (t->getImage()->referenceCount() == 1)
            size += t->getImage()->getTotalSizeInBytes() / Mega;
        t->setImage(NULL);
    }
    textures.resize(left);
    if (size >= 20.0)
    {
        GfLogInfo("Memory: %.0f MB of images given up, now in the graphics card. %d not drawn yet\n", size, (int)left);
        log("then");
    }
}

void SDMemory::sendAgain(osg::Node *root)
{
    Images images;
    int nb = 0;

    root->accept(images);
    for (osg::Texture2D *t : images.found)
        if (t->getImage())
        {
            t->dirtyTextureObject();
            nb++;
        }
    for (osgText::Font *font : images.fonts)
        for (const osg::ref_ptr<osgText::GlyphTexture> &t : font->getGlyphTextureList())
        {
            t->dirtyTextureObject();
            nb++;
        }
    GfLogWarning("The graphics card refused something: %d images sent again\n", nb);
}

static void tellSpeed()
{
    const double now = GfTimeClock();

    if (drawn > 0 && slowest > 0 && now > since)
        GfLogInfo("Pictures a second: %.0f on average, %d in the slowest second\n", drawn / (now - since), slowest);
    since = second = now;
    drawn = drawnNow = slowest = 0;
}

void SDMemory::frame(osg::Node *root)
{
    frames++;
    if (frames == 20)
        since = second = GfTimeClock(), drawn = drawnNow = slowest = 0;
    drawn++;
    drawnNow++;
    if (GfTimeClock() - second >= 1.0)
    {
        if (!slowest || drawnNow < slowest)
            slowest = drawnNow;
        second = GfTimeClock();
        drawnNow = 0;
    }
    if (frames == 1)
        log("at the first picture");
    if (frames == 20)
        log("once the images are in the graphics card");
    if (full)
    {
        full = false;
        log("when it was refused");
        // What is still here can be sent again. The images wait, in case it is refused once more
        if (resent++ < 3)
            sendAgain(root);
        return;
    }
    // OSG does most of it by itself, since its optimizer asks for it: this is for the others
    if ((frames == 3 && !resent) || frames % 100 == 0)
        release();
    if (GfTimeClock() - lastLog > 60.0)
    {
        log("in the race");
        tellSpeed();
    }
}

void SDMemory::glError(unsigned int error, const char *where)
{
    if (error == GL_OUT_OF_MEMORY)
        full = true;
    if (told++ < 60)
        GfLogWarning("OpenGL error 0x%x %s%s\n", error, where, error == GL_OUT_OF_MEMORY ? ": out of memory" : "");
}

void SDMemory::end()
{
    log("at the end of the race");
    tellSpeed();
    textures.clear();
}

} // namespace osggraph
