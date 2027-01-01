/***************************************************************************

    file                 : OsgTrackLight.cpp
    created              : Sun Oct 05 20:13:56 CEST 2014
    copyright            : (C) 2014 Xavier Bertaux
    email                : bertauxx@yahoo.fr

 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include <cmath>
#include <iterator>
#include <set>
#include <string>
#include <vector>

#include <osg/Billboard>
#include <osg/BlendFunc>
#include <osg/Depth>
#include <osg/Geometry>
#include <osg/Texture2D>
#include <osgDB/ReadFile>

#include "OsgScenery.h"
#include "OsgMain.h"
#include "OsgRender.h"
#include "OsgEffects.h"

#include <car.h> // RM_FLAG_*

namespace osggraph {

class SDTrackLights::Internal
{
public:
    struct Light
    {
        const tGraphicLightInfo *info;
        int rank;       // of a red light of the start: 0 for the first one to be lit
        int place;      // those drawn at the same place have the same one
        int shown;      // 0 off, 1 or 2 on: the two lamps of a post flash in turn
        osg::ref_ptr<osg::Geode> node;
        osg::ref_ptr<osg::StateSet> states[3];
    };

    std::vector<Light> lights;
    int nbReds;
    std::string folder;     // of the track

    Internal(): nbReds(0) { }

    osg::ref_ptr<osg::StateSet> initStateSet(char const *textureFilename);
    void addLight(const osg::ref_ptr<osg::Group> &group, tGraphicLightInfo *info);
    void rankReds();
    void update(const tSituation *s, const tTrackLocalInfo &local);
    void addLamps(osg::Group *group, const tTrack *track);

    osg::ref_ptr<osg::Group> halos;    // of the fixed lamps
};

osg::ref_ptr<osg::StateSet>
SDTrackLights::Internal::initStateSet(char const *textureFilename)
{
    // Beside the track, or among the textures that all the tracks share
    osg::ref_ptr<osg::Image> image = osgDB::readImageFile(folder + textureFilename);

    if (!image)
        image = osgDB::readImageFile(std::string("data/textures/") + textureFilename);

    if (!image)
        GfLogError("Failed to load track lights texture: %s\n", textureFilename);

    osg::ref_ptr<osg::Texture2D> texture = new osg::Texture2D;
    texture->setDataVariance(osg::Object::STATIC);
    texture->setWrap(osg::Texture2D::WRAP_S, osg::Texture2D::CLAMP_TO_EDGE);
    texture->setWrap(osg::Texture2D::WRAP_T, osg::Texture2D::CLAMP_TO_EDGE);
    texture->setMaxAnisotropy(16);
    texture->setImage(image);

    osg::ref_ptr<osg::StateSet> stateSet = new osg::StateSet;
    stateSet->setMode(GL_LIGHTING, osg::StateAttribute::OFF | osg::StateAttribute::PROTECTED);
    stateSet->setMode(GL_CULL_FACE, osg::StateAttribute::OFF);
    stateSet->setMode(GL_BLEND, osg::StateAttribute::ON);
    stateSet->setMode(GL_ALPHA_TEST, osg::StateAttribute::OFF);
    stateSet->setTextureAttributeAndModes(0, texture, osg::StateAttribute::ON);

    return stateSet;
}

void
SDTrackLights::Internal::addLight(const osg::ref_ptr<osg::Group> &group, tGraphicLightInfo *info)
{
    if (!info->role)
        return;

    lights.push_back(Light());

    Light *new_light = &lights.back();

    int states = 2;

    osg::Vec3Array *vertexArray = new osg::Vec3Array;
    osg::Vec3Array *normalArray = new osg::Vec3Array;
    osg::Vec4Array *colourArray = new osg::Vec4Array;
    osg::Vec2Array *texArray    = new osg::Vec2Array;

    osg::Vec3 vertex;
    osg::Vec3 normal;
    osg::Vec4 colour;

    colour[ 0 ] = info->red;
    colour[ 1 ] = info->green;
    colour[ 2 ] = info->blue;
    colour[ 3 ] = 1.0f;
    colourArray->push_back( colour );

    vertex[ 0 ] = info->topleft.x;
    vertex[ 1 ] = info->topleft.y;
    vertex[ 2 ] = info->topleft.z;
    vertexArray->push_back( vertex );
    vertex[ 2 ] = info->bottomright.z;
    vertexArray->push_back( vertex );
    vertex[ 0 ] = info->bottomright.x;
    vertex[ 1 ] = info->bottomright.y;
    vertex[ 2 ] = info->topleft.z; //?
    vertexArray->push_back( vertex );
    vertex[ 2 ] = info->topleft.z;
    vertex[ 2 ] = info->bottomright.z; //?
    vertexArray->push_back( vertex );

    normal[ 0 ] = info->bottomright.y - info->topleft.y;
    normal[ 1 ] = info->topleft.x - info->bottomright.x;
    normal[ 2 ] = 0.0;
    normal.normalize();
    normalArray->push_back( normal );

    // The top of the image at the top
    texArray->push_back( osg::Vec2(0.0f, 1.0f) );
    texArray->push_back( osg::Vec2(0.0f, 0.0f) );
    texArray->push_back( osg::Vec2(1.0f, 1.0f) );
    texArray->push_back( osg::Vec2(1.0f, 0.0f) );

    if( info->role == GR_TRACKLIGHT_START_YELLOW || info->role == GR_TRACKLIGHT_POST_YELLOW ||
        info->role == GR_TRACKLIGHT_POST_GREEN || info->role == GR_TRACKLIGHT_POST_RED ||
        info->role == GR_TRACKLIGHT_POST_BLUE || info->role == GR_TRACKLIGHT_POST_WHITE ||
        info->role == GR_TRACKLIGHT_PIT_BLUE )
    {
        states = 3;
    }

    osg::Geometry *geometry = new osg::Geometry;
    geometry->setVertexArray(vertexArray);
    geometry->setTexCoordArray(0, texArray, osg::Array::BIND_PER_VERTEX);
    geometry->setNormalArray(normalArray, osg::Array::BIND_OVERALL);
    geometry->setColorArray(colourArray, osg::Array::BIND_OVERALL);
    geometry->addPrimitiveSet( new osg::DrawArrays(osg::PrimitiveSet::TRIANGLE_STRIP, 0, vertexArray->size()) );


    osg::ref_ptr<osg::StateSet> onState = initStateSet(info->onTexture);
    osg::ref_ptr<osg::StateSet> offState= initStateSet(info->offTexture);

    new_light->info = info;
    new_light->place = (int)lights.size() - 1;
    for (size_t i = 0; i + 1 < lights.size(); i++)
    {
        const tGraphicLightInfo &o = *lights[i].info;
        const osg::Vec3 a(o.topleft.x - info->topleft.x, o.topleft.y - info->topleft.y, o.topleft.z - info->topleft.z);
        const osg::Vec3 b(o.bottomright.x - info->bottomright.x, o.bottomright.y - info->bottomright.y, o.bottomright.z - info->bottomright.z);

        if (a.length() < 0.05f && b.length() < 0.05f)
        {
            new_light->place = lights[i].place;
            break;
        }
    }
    new_light->rank = new_light->shown = 0;
    if (states == 3 && info->index % 2)
    {
        new_light->states[0] = offState;
        new_light->states[1] = offState;
        new_light->states[2] = onState;
    }
    else
    {
        new_light->states[0] = offState;
        new_light->states[1] = onState;
        new_light->states[2] = offState;
    }

    new_light->node = new osg::Geode;
    new_light->node->addDrawable(geometry);

    new_light->node->setStateSet( new_light->states[0] );

    group->addChild( new_light->node );
}

// The greatest index is lit first. Those with the same one are lit together.
void
SDTrackLights::Internal::rankReds()
{
    std::set<int> known;

    for (const Light &l : lights)
        if (l.info->role == GR_TRACKLIGHT_START_RED)
            known.insert(-l.info->index);
    nbReds = (int)known.size();
    for (Light &l : lights)
        if (l.info->role == GR_TRACKLIGHT_START_RED)
            l.rank = (int)std::distance(known.begin(), known.find(-l.info->index));
}

void
SDTrackLights::Internal::update(const tSituation *s, const tTrackLocalInfo &local)
{
    const double now = s->currentTime;
    const bool race = s->_raceType == RM_TYPE_RACE, before = now < 0 || s->_formation;
    const bool open = now >= 0 && (s->_totTime < 0 || now < s->_totTime);
    const int phase = fmod(now + 120.0, 0.6) < 0.3 ? 1 : 2;

    for (Light &l : lights)
    {
        const int sector = l.info->sector;
        const int flags = sector >= 0 && sector < local.nbFlagSectors ? local.sectorFlags[sector] : 0;
        const bool yellow = flags & (RM_FLAG_YELLOW | RM_FLAG_DOUBLE_YELLOW);
        bool on = false, flashes = true;

        switch (l.info->role)
        {
        case GR_TRACKLIGHT_START_RED:
            flashes = false;
            if (!race)
                on = !open;
            else if (s->_startType == RM_START_LIGHTS)
                on = l.rank * 5 < s->_startLights * nbReds;
            else if (s->_startType == RM_START_ROLLING)
                on = before;    // red, then green
            else
                on = now < 0 && l.rank < -now * nbReds / 2;
            break;
        case GR_TRACKLIGHT_START_GREEN:
            flashes = false;
            on = race ? s->_startType == RM_START_ROLLING && !before && now < s->_greenTime + 30 : open;
            break;
        case GR_TRACKLIGHT_START_GREENSTART:
            flashes = false;
            on = open && !before && (!race || now < s->_greenTime + 30);
            break;
        case GR_TRACKLIGHT_START_YELLOW:
            on = race && now >= 0 && s->_formation;
            break;
        case GR_TRACKLIGHT_POST_YELLOW:
            on = yellow;
            break;
        case GR_TRACKLIGHT_POST_GREEN:
            on = flags & RM_FLAG_GREEN && !yellow;
            break;
        case GR_TRACKLIGHT_POST_RED:
            on = flags & RM_FLAG_RED;
            break;
        case GR_TRACKLIGHT_POST_BLUE:
            on = flags & RM_FLAG_BLUE && !yellow;
            break;
        case GR_TRACKLIGHT_POST_WHITE:
            on = flags & RM_FLAG_WHITE && !yellow;
            break;
        case GR_TRACKLIGHT_PIT_RED:
            flashes = false;
            on = local.pitExit == 0;
            break;
        case GR_TRACKLIGHT_PIT_GREEN:
            flashes = false;
            on = local.pitExit != 0;
            break;
        case GR_TRACKLIGHT_PIT_BLUE:
            on = local.pitExit == 2;
            break;
        default:
            break;
        }

        const int shown = !on ? 0 : flashes ? phase : 1;

        if (shown != l.shown)
        {
            l.shown = shown;
            l.node->setStateSet(l.states[shown]);
        }
    }

    // Several lamps in the same panel: one that is off does not hide the one that is on, and only one
    // of them draws the dark panel
    std::vector<int> drawn(lights.size(), -1);

    for (size_t i = 0; i < lights.size(); i++)
    {
        int &d = drawn[lights[i].place];

        if (d < 0 || (lights[i].shown && !lights[d].shown))
            d = (int)i;
    }
    for (size_t i = 0; i < lights.size(); i++)
        lights[i].node->setNodeMask(drawn[lights[i].place] == (int)i ? ~0u : 0u);
}

// Lamps on masts: section "Track Lamps" of the track, see travaux/accords-circuit.md. They do not move: their
// light on the ground is computed once, as a picture seen from above. Nothing casts a shadow in it.
void
SDTrackLights::Internal::addLamps(osg::Group *group, const tTrack *track)
{
    struct Lamp { osg::Vec3 head, aim, colour; float height, candelas, half, range; bool aimed; };
    static const char Sect[] = "Track Lamps";
    void *h = track->params;
    std::vector<Lamp> lamps;
    const int nb = h ? GfParmGetEltNb(h, Sect) : 0;
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;

    SDEffects::setLamps(NULL, osg::Vec4());
    for (int i = 1; i <= nb; i++)
    {
        const std::string path = std::string(Sect) + "/" + std::to_string(i);
        const auto num = [&](const char *name, const char *unit, float value) { return (float)GfParmGetNum(h, path.c_str(), name, unit, value); };
        Lamp l;

        l.head.set(num("x", NULL, 0), num("y", NULL, 0), num("z", NULL, 0));
        l.height = std::max(2.0f, num("height", NULL, 18));
        l.candelas = std::max(0.0f, num("intensity", NULL, 20000));
        l.half = osg::DegreesToRadians(std::max(5.0f, std::min(80.0f, num("angle", "deg", 35))));
        l.range = std::max(10.0f, std::min(300.0f, num("range", NULL, 90)));
        l.colour.set(num("red", NULL, 1.0f), num("green", NULL, 0.97f), num("blue", NULL, 0.90f));
        l.aimed = GfParmExistsParam(h, path.c_str(), "aim x") && GfParmExistsParam(h, path.c_str(), "aim y");
        l.aim.set(num("aim x", NULL, l.head.x()) - l.head.x(), num("aim y", NULL, l.head.y()) - l.head.y(), -l.height);
        l.aim.normalize();
        lamps.push_back(l);
        x0 = std::min(x0, l.head.x() - l.range); x1 = std::max(x1, l.head.x() + l.range);
        y0 = std::min(y0, l.head.y() - l.range); y1 = std::max(y1, l.head.y() + l.range);
    }
    if (lamps.empty())
        return;

    const float cell = std::max(1.0f, std::max(x1 - x0, y1 - y0) / 1024.0f);
    const int w = (int)((x1 - x0) / cell) + 1, t = (int)((y1 - y0) / cell) + 1;
    std::vector<osg::Vec3> lux(w * t);

    for (const Lamp &l : lamps)
        for (int j = std::max(0, (int)((l.head.y() - l.range - y0) / cell)); j < t && y0 + j * cell < l.head.y() + l.range; j++)
            for (int i = std::max(0, (int)((l.head.x() - l.range - x0) / cell)); i < w && x0 + i * cell < l.head.x() + l.range; i++)
            {
                const osg::Vec3 d(x0 + (i + 0.5f) * cell - l.head.x(), y0 + (j + 0.5f) * cell - l.head.y(), -l.height);
                const float r = d.length(), flat = hypotf(d.x(), d.y());
                float in = l.candelas;

                if (l.aimed)
                {
                    const float off = acosf(std::max(-1.0f, std::min(1.0f, (d * l.aim) / r))) / l.half;
                    in *= exp2f(-off * off);    // half as strong at this angle
                }
                else
                    // All around: shaded above 65 degrees, not to dazzle
                    in *= std::max(0.0f, std::min(1.0f, (osg::DegreesToRadians(80.0f) - atan2f(flat, l.height)) / osg::DegreesToRadians(15.0f)));

                const float edge = std::max(0.0f, std::min(1.0f, (l.range - flat) / (0.25f * l.range)));

                lux[j * w + i] += l.colour * (in * l.height / (r * r * r) * edge);
            }

    osg::ref_ptr<osg::Image> image = new osg::Image;

    image->allocateImage(w, t, 1, GL_RGB, GL_UNSIGNED_BYTE, 1);
    for (int j = 0; j < t; j++)
        for (int i = 0; i < w; i++)
            for (int c = 0; c < 3; c++)
                image->data(i, j)[c] = (unsigned char)(255.0f * sqrtf(std::min(1.0f, lux[j * w + i][c] / SDEffects::LampLux)) + 0.5f);
    SDEffects::setLamps(image.get(), osg::Vec4(x0, y0, 1.0f / (w * cell), 1.0f / (t * cell)));
    GfLogInfo("Track lamps: %d, light over %d x %d m\n", (int)lamps.size(), (int)(w * cell), (int)(t * cell));

    // What is seen of the lamps themselves
    enum { Size = 64 };
    osg::ref_ptr<osg::Image> round = new osg::Image;

    round->allocateImage(Size, Size, 1, GL_RGBA, GL_UNSIGNED_BYTE);
    for (int j = 0; j < Size; j++)
        for (int i = 0; i < Size; i++)
        {
            const float r = hypotf(i + 0.5f - Size / 2, j + 0.5f - Size / 2) / (Size / 2);
            const float a = r < 0.16f ? 1.0f : 0.35f * powf(std::max(0.0f, 1.0f - r), 3.0f);
            unsigned char *p = round->data(i, j);

            p[0] = p[1] = p[2] = 255;
            p[3] = (unsigned char)(255.0f * a);
        }

    osg::ref_ptr<osg::Billboard> board = new osg::Billboard;
    osg::StateSet *state = board->getOrCreateStateSet();

    board->setMode(osg::Billboard::POINT_ROT_EYE);
    for (const Lamp &l : lamps)
    {
        // A street lamp looks smaller than the projectors of a mast
        const float a = 3.0f * sqrtf(std::max(0.05f, std::min(2.0f, l.candelas / 20000.0f)));
        osg::ref_ptr<osg::Geometry> quad = osg::createTexturedQuadGeometry(osg::Vec3(-a, 0, -a), osg::Vec3(2 * a, 0, 0), osg::Vec3(0, 0, 2 * a));
        osg::ref_ptr<osg::Vec4Array> colour = new osg::Vec4Array(1);

        (*colour)[0] = osg::Vec4(l.colour, 1.0f);
        quad->setColorArray(colour.get(), osg::Array::BIND_OVERALL);
        board->addDrawable(quad.get(), l.head);
    }
    state->setTextureAttributeAndModes(0, new osg::Texture2D(round.get()));
    state->setAttributeAndModes(new osg::BlendFunc(GL_SRC_ALPHA, GL_ONE));
    state->setAttributeAndModes(new osg::Depth(osg::Depth::LEQUAL, 0.0, 1.0, false));
    state->setMode(GL_LIGHTING, osg::StateAttribute::OFF | osg::StateAttribute::PROTECTED);
    state->setMode(GL_CULL_FACE, osg::StateAttribute::OFF);
    state->setRenderBinDetails(12, "DepthSortedBin");
    SDEffects::glow(state, 2.0f, true);
    halos = new osg::Group;
    halos->setDataVariance(osg::Object::DYNAMIC);
    halos->addChild(board.get());
    halos->setNodeMask(0);
    group->addChild(halos.get());
}

SDTrackLights::SDTrackLights(void):
    internal(), track(NULL)
{
}

SDTrackLights::~SDTrackLights(void)
{
    if (internal) delete internal;
}

void SDTrackLights::build(const tTrack *track)
{
    if (internal) delete internal;

    internal = new Internal;
    if (track->filename)
    {
        const std::string file = track->filename;

        internal->folder = file.substr(0, file.find_last_of("/\\") + 1);
    }
    _osgtracklight = new osg::Group;

    for(int i = 0; i < track->graphic.nb_lights; ++i)
        internal->addLight( _osgtracklight, &track->graphic.lights[i] );
    internal->rankReds();
    internal->addLamps(_osgtracklight.get(), track);
    this->track = track;
}

void SDTrackLights::update(const tSituation *s)
{
    if (!internal)
        return;
    internal->update(s, track->local);

    // On with the headlights
    const float night = getRender() ? getRender()->getNight() : 0.0f;

    SDEffects::updateNight(night);
    if (internal->halos)
        internal->halos->setNodeMask(night > 0.02f ? ~0u : 0u);
}

} // namespace osggraph
