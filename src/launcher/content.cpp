/***************************************************************************
    file      : content.cpp
    copyright : (C) 2026 OpenSimRacing
    license   : GNU General Public License, version 2 or later
 ***************************************************************************/

/** @file
    Installation of cars and tracks.

    A car is any folder <id> holding <id>.xml with a "Car" section and a category ;
    a track is any folder <id> holding <id>.xml with a "Main Track" section.
    They may be anywhere in the archive, so that packs made for Speed Dreams work as is.
    Everything goes to the user folder : the game itself is never modified. */

#include <cstdio>
#include <cstring>
#include <fstream>

#include <minizip/unzip.h>

#include <portability.h>
#include <tgf.h>
#include <tgfdata.h>

#include "launcher.h"

std::vector<std::string> listDir(const std::string &path, bool folders)
{
    std::vector<std::string> out;
    tFList *list = GfDirGetList(path.c_str());

    if (list)
    {
        tFList *f = list;
        do
        {
            if (f->name[0] != '.' && (f->type == FList::dir) == folders)
                out.push_back(f->name);
        }
        while ((f = f->next) != list);
        GfDirFreeList(list, NULL, true, true);
    }
    return out;
}

static bool copyDir(const std::string &from, const std::string &to)
{
    if (GfDirCreate(to.c_str()) != GF_DIR_CREATED)
        return false;

    const std::vector<std::string> files = listDir(from, false), dirs = listDir(from, true);
    for (size_t i = 0; i < files.size(); i++)
    {
        std::ifstream in((from + "/" + files[i]).c_str(), std::ios::binary);
        std::ofstream out((to + "/" + files[i]).c_str(), std::ios::binary);
        if (in.peek() != std::ifstream::traits_type::eof())
            out << in.rdbuf();
        if (!in || !out)
            return false;
    }
    for (size_t i = 0; i < dirs.size(); i++)
        if (!copyDir(from + "/" + dirs[i], to + "/" + dirs[i]))
            return false;
    return true;
}

// Names from an archive are not to be trusted : nothing may be written out of the folder.
static bool safeName(const std::string &name)
{
    if (name.empty() || name[0] == '/' || name.find('\\') != std::string::npos
        || name.find(':') != std::string::npos)
        return false;

    size_t start = 0;
    while (start <= name.size())
    {
        size_t end = name.find('/', start);
        if (end == std::string::npos)
            end = name.size();
        if (name.substr(start, end - start) == "..")
            return false;
        start = end + 1;
    }
    return true;
}

static std::string extract(const std::string &zip, const std::string &dir)
{
    static const double MaxSize = 4e9;
    unzFile z = unzOpen(zip.c_str());
    if (!z)
        return "Ce fichier n'est pas un .zip lisible.";

    std::string error;
    double total = 0;
    std::vector<char> buf(1 << 16);

    for (int r = unzGoToFirstFile(z); r == UNZ_OK && error.empty(); r = unzGoToNextFile(z))
    {
        char cname[1024];
        unz_file_info info;
        if (unzGetCurrentFileInfo(z, &info, cname, sizeof(cname), NULL, 0, NULL, 0) != UNZ_OK
            || info.size_filename >= sizeof(cname))
        {
            error = "Archive abîmée.";
            break;
        }

        const std::string name(cname);
        if (!safeName(name))
        {
            GfLogWarning("Launcher : entry %s ignored\n", cname);
            continue;
        }

        const std::string path = dir + "/" + name;
        const size_t slash = path.rfind('/');
        if (GfDirCreate(path.substr(0, slash).c_str()) != GF_DIR_CREATED)
        {
            error = "Impossible d'écrire dans le dossier du joueur.";
            break;
        }
        if (name[name.size() - 1] == '/')
            continue;

        if (unzOpenCurrentFile(z) != UNZ_OK)
        {
            error = "Archive abîmée ou protégée par un mot de passe.";
            break;
        }
        std::ofstream out(path.c_str(), std::ios::binary);
        int n;
        while ((n = unzReadCurrentFile(z, &buf[0], buf.size())) > 0)
        {
            out.write(&buf[0], n);
            if ((total += n) > MaxSize)
                break;
        }
        out.flush();
        if (n < 0 || !out)
            error = n < 0 ? "Archive abîmée." : "Écriture impossible : disque plein ?";
        else if (total > MaxSize)
            error = "Archive trop grosse (plus de 4 Go une fois ouverte).";
        if (unzCloseCurrentFile(z) != UNZ_OK && error.empty())
            error = "Archive abîmée.";
    }
    unzClose(z);
    return error;
}

struct Found { std::vector<std::string> done, errors; };

static void install(const std::string &dir, const std::string &id, int depth, Found &found)
{
    const std::string xml = dir + "/" + id + PARAMEXT;

    if (GfFileExists(xml.c_str()))
    {
        void *h = GfParmReadFile(xml, GFPARM_RMODE_REREAD);
        if (h)
        {
            const std::string name = GfParmGetName(h) ? GfParmGetName(h) : id;
            const bool track = GfParmExistsSection(h, "Main Track");
            const std::string cat = track ? GfParmGetStr(h, "Header", "category", "circuit")
                                          : GfParmGetStr(h, "Car", "category", "");
            const bool car = !track && !cat.empty() && GfParmExistsSection(h, "Engine");
            GfParmReleaseHandle(h);

            if ((car || track) && (!safeName(id) || !safeName(cat) || cat.find('/') != std::string::npos))
            {
                found.errors.push_back(id + " : nom interdit");
                return;
            }
            if (car || track)
            {
                const std::string local = GfLocalDir();
                const std::string to = track ? local + "tracks/" + cat + "/" + id : local + "cars/models/" + id;

                if (car && !GfFileExists((std::string("cars/categories/") + cat + PARAMEXT).c_str())
                    && !GfFileExists((local + "cars/categories/" + cat + PARAMEXT).c_str()))
                {
                    // Packs of cars come with their categories, two levels up.
                    const std::string file = dir + "/../../categories/" + cat + PARAMEXT;
                    if (!GfFileExists(file.c_str()))
                    {
                        found.errors.push_back(name + " : catégorie " + cat + " inconnue");
                        return;
                    }
                    GfDirCreate((local + "cars/categories").c_str());
                    GfFileCopy(file.c_str(), (local + "cars/categories/" + cat + PARAMEXT).c_str());
                }

                if (GfDirExists(to.c_str()))
                    portability::rmdir_r(to.c_str());
                if (copyDir(dir, to))
                    found.done.push_back((track ? "circuit " : "voiture ") + name);
                else
                    found.errors.push_back(name + " : copie impossible");
                return;
            }
        }
    }

    if (depth > 0)
    {
        const std::vector<std::string> dirs = listDir(dir, true);
        for (size_t i = 0; i < dirs.size(); i++)
            install(dir + "/" + dirs[i], dirs[i], depth - 1, found);
    }
}

std::string contentInstall(const std::string &given, bool &ok)
{
    std::string path = given;
    ok = false;

    while (!path.empty() && (path[path.size() - 1] == '/' || path[path.size() - 1] == '\\'))
        path.erase(path.size() - 1);

    std::string dir = path;
    const std::string tmp = std::string(GfLocalDir()) + "import.tmp";
    const bool archive = !GfDirExists(path.c_str());

    if (archive)
    {
        if (!GfFileExists(path.c_str()))
            return "Fichier introuvable : " + given;
        portability::rmdir_r(tmp.c_str());
        const std::string error = extract(path, tmp);
        if (!error.empty())
        {
            portability::rmdir_r(tmp.c_str());
            return error;
        }
        dir = tmp;
    }

    const size_t slash = dir.find_last_of("/\\");
    Found found;
    install(dir, slash == std::string::npos ? dir : dir.substr(slash + 1), 6, found);
    if (archive)
        portability::rmdir_r(tmp.c_str());

    if (found.done.empty() && found.errors.empty())
        return "Aucune voiture ni circuit reconnu dedans.";

    std::string msg;
    for (size_t i = 0; i < found.done.size() && i < 8; i++)
        msg += (i ? ", " : "Installé : ") + found.done[i];
    if (found.done.size() > 8)
        msg += " et " + std::to_string(found.done.size() - 8) + " autres";
    for (size_t i = 0; i < found.errors.size() && i < 4; i++)
        msg += (msg.empty() ? "" : ". ") + found.errors[i];

    ok = !found.done.empty();
    if (ok)
        dataReload();
    return msg;
}
