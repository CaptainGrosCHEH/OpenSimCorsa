/***************************************************************************
    file      : config.cpp
    copyright : (C) 2026 OpenSimRacing
    license   : GNU General Public License, version 2 or later
 ***************************************************************************/

#include <sstream>

#include <tgf.h>

#include "launcher.h"

Race race;

namespace Cfg
{
struct File { void *handle; bool changed; };
static std::map<std::string, File> files;

void *open(const std::string &name)
{
    std::map<std::string, File>::iterator it = files.find(name);

    if (it != files.end())
        return it->second.handle;

    File f;
    f.changed = false;
    f.handle = GfParmReadFileLocal(name, GFPARM_RMODE_REREAD, false);

    if (!f.handle)
        f.handle = GfParmReadFileLocal(name, GFPARM_RMODE_CREAT);

    files[name] = f;
    return f.handle;
}

std::string str(const std::string &file, const std::string &sect, const char *att, const char *def)
{
    void *h = open(file);
    return h ? GfParmGetStr(h, sect.c_str(), att, def) : def;
}

float num(const std::string &file, const std::string &sect, const char *att, const char *unit, float def)
{
    void *h = open(file);
    return h ? GfParmGetNum(h, sect.c_str(), att, unit, def) : def;
}

void setStr(const std::string &file, const std::string &sect, const char *att, const std::string &val)
{
    void *h = open(file);
    if (h)
    {
        GfParmSetStr(h, sect.c_str(), att, val.c_str());
        files[file].changed = true;
    }
}

void setNum(const std::string &file, const std::string &sect, const char *att, const char *unit, float val)
{
    void *h = open(file);
    if (h)
    {
        GfParmSetNum(h, sect.c_str(), att, unit, val);
        files[file].changed = true;
    }
}

void save()
{
    for (std::map<std::string, File>::iterator it = files.begin(); it != files.end(); ++it)
        if (it->second.changed)
        {
            it->second.changed = false;
            if (GfParmWriteFileLocal(it->first, it->second.handle, NULL))
                GfLogError("Launcher : could not write %s\n", it->first.c_str());
        }
}

void reload()
{
    save();
    for (std::map<std::string, File>::iterator it = files.begin(); it != files.end(); ++it)
        if (it->second.handle)
            GfParmReleaseHandle(it->second.handle);
    files.clear();
}
}

Race::Race()
    : mode(Quick), timed(false), laps(5), minutes(20)
    , time(3), clouds(5), rain(0), state(0), season(1), scenario(0), changeAt(30), realWeather(false)
    , opponents(5), level(90), spread(4), aggression(50), grid(0)
    , damage(100), fuel(100), tyres(100), cutPenalty(true), cutInvalid(true), wallInvalid(true), startType(0), flags(true)
    , stageStart(5), stageLength(80), interval(30)
    , host(true), address("127.0.0.1"), playerName(""), port(28500)
{
    practice.on = true;
    practice.minutes = 10;
    qualif.on = true;
    qualif.minutes = 10;

    static const char *const known[] = { "shadow", "axiom", "simplix", "dandroid" };
    robots.assign(known, known + sizeof(known) / sizeof(known[0]));
}

// One description for both reading and writing.
namespace
{
struct Io
{
    void *h;
    bool write;

    void num(const char *sect, const char *att, int &v)
    {
        if (write)
            GfParmSetNum(h, sect, att, NULL, (tdble)v);
        else
            v = (int)GfParmGetNum(h, sect, att, NULL, (tdble)v);
    }
    void flag(const char *sect, const char *att, bool &v)
    {
        int i = v ? 1 : 0;
        num(sect, att, i);
        v = i != 0;
    }
    void str(const char *sect, const char *att, std::string &v)
    {
        if (write)
            GfParmSetStr(h, sect, att, v.c_str());
        else
            v = std::string(GfParmGetStr(h, sect, att, v.c_str()));
    }
};

void exchange(Io io, Race &r)
{
    io.num("Race", "mode", r.mode);
    io.str("Race", "track", r.track);
    io.str("Race", "car", r.car);
    io.str("Race", "skin", r.skin);
    io.flag("Length", "practice", r.practice.on);
    io.num("Length", "practice minutes", r.practice.minutes);
    io.flag("Length", "qualif", r.qualif.on);
    io.num("Length", "qualif minutes", r.qualif.minutes);
    io.flag("Length", "timed", r.timed);
    io.num("Length", "laps", r.laps);
    io.num("Length", "minutes", r.minutes);
    io.num("Conditions", "time", r.time);
    io.num("Conditions", "clouds", r.clouds);
    io.num("Conditions", "rain", r.rain);
    io.num("Conditions", "state", r.state);
    io.num("Conditions", "season", r.season);
    io.num("Conditions", "scenario", r.scenario);
    io.num("Conditions", "change at", r.changeAt);
    io.flag("Conditions", "real weather", r.realWeather);
    io.num("Opponents", "number", r.opponents);
    io.num("Opponents", "level", r.level);
    io.num("Opponents", "spread", r.spread);
    io.num("Opponents", "aggression", r.aggression);
    io.num("Opponents", "grid", r.grid);
    io.num("Rules", "damage", r.damage);
    io.num("Rules", "fuel", r.fuel);
    io.num("Rules", "tyres", r.tyres);
    io.flag("Rules", "cut penalty", r.cutPenalty);
    io.flag("Rules", "cut invalid", r.cutInvalid);
    io.flag("Rules", "wall invalid", r.wallInvalid);
    io.num("Rules", "start type", r.startType);
    io.flag("Rules", "flags", r.flags);
    io.num("Rally", "start", r.stageStart);
    io.num("Rally", "length", r.stageLength);
    io.num("Rally", "interval", r.interval);
    io.flag("Network", "host", r.host);
    io.str("Network", "address", r.address);
    io.str("Network", "player", r.playerName);
    io.num("Network", "port", r.port);

    std::string list;
    if (io.write)
        for (size_t i = 0; i < r.robots.size(); i++)
            list += (i ? ";" : "") + r.robots[i];
    io.str("Opponents", "robots", list);
    if (!io.write)
    {
        std::istringstream in(list);
        std::string s;
        r.robots.clear();
        while (std::getline(in, s, ';'))
            if (!s.empty())
                r.robots.push_back(s);
    }

    list.clear();
    if (io.write)
        for (std::map<std::string, int>::iterator it = r.classes.begin(); it != r.classes.end(); ++it)
            list += it->first + "=" + std::to_string(it->second) + ";";
    io.str("Opponents", "classes", list);
    if (!io.write)
    {
        std::istringstream in(list);
        std::string s;
        r.classes.clear();
        while (std::getline(in, s, ';'))
        {
            const size_t eq = s.find('=');
            if (eq != std::string::npos)
                r.classes[s.substr(0, eq)] = atoi(s.c_str() + eq + 1);
        }
    }
}

inline int clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
}

void Race::load(const std::string &file)
{
    void *h = GfParmReadFileLocal(file, GFPARM_RMODE_REREAD, false);

    if (h)
    {
        Io io = { h, false };
        exchange(io, *this);
        GfParmReleaseHandle(h);
    }

    // The file may have been edited, or come from another version.
    mode = clamp(mode, 0, Network);
    practice.minutes = clamp(practice.minutes, 1, 180);
    qualif.minutes = clamp(qualif.minutes, 1, 180);
    laps = clamp(laps, 1, 500);
    minutes = clamp(minutes, 1, 1440);
    time = clamp(time, 0, 10);
    clouds = clamp(clouds, 0, 8);
    rain = clamp(rain, 0, 4);
    state = clamp(state, 0, 7);
    season = clamp(season, 0, 4);
    scenario = clamp(scenario, 0, 4);
    changeAt = clamp(changeAt, 0, 100);
    startType = clamp(startType, 0, 2);
    opponents = clamp(opponents, 0, 39);
    level = clamp(level, 70, 100);
    spread = clamp(spread, 0, 15);
    aggression = clamp(aggression, 0, 100);
    grid = clamp(grid, 0, 3);
    stageStart = clamp(stageStart, 0, 95);
    stageLength = clamp(stageLength, 5, 95);
    interval = clamp(interval, 0, 120);
    port = clamp(port, 1024, 65534);
}

void Race::save(const std::string &file) const
{
    void *h = GfParmReadFileLocal(file, GFPARM_RMODE_REREAD | GFPARM_RMODE_CREAT);

    if (h)
    {
        Io io = { h, true };
        Race copy(*this);
        GfParmClean(h);
        exchange(io, copy);
        GfParmWriteFileLocal(file, h, "OpenSimRacing race");
        GfParmReleaseHandle(h);
    }
}
