/***************************************************************************
    file      : race.cpp
    copyright : (C) 2026 OpenSimRacing
    license   : GNU General Public License, version 2 or later
 ***************************************************************************/

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <set>

#include <itrackloader.h>
#include <playerpref.h>
#include <raceman.h>
#include <robot.h>
#include <tgf.h>
#include <tgf.hpp>
#include <tgfdata.h>
#include <cars.h>
#include <drivers.h>
#include <tracks.h>

#include "launcher.h"

static const char RaceFile[] = "config/raceman/launcher.xml";
static const char SkillFile[] = "config/raceman/extra/skill.xml";
static const char DriverTeam[] = "OpenSimRacing";

const Robot Robots[] =
{
    { "shadow",   "Shadow",   "Rapide et régulier" },
    { "simplix",  "Simplix",  "Le plus rapide, trajectoires calculées" },
    { "usr",      "USR",      "Agressif au dépassement" },
    { "dandroid", "Dandroid", "Prudent" },
    { "axiom",    "Axiom",    "Lent, pour s'échauffer" }
};
const int NbRobots = sizeof(Robots) / sizeof(Robots[0]);

static const char *const TimeSpec[] = RM_VALS_TIME;
static const char *const CloudSpec[] = RM_VALS_CLOUDS;
static const char *const RainSpec[] = RM_VALS_RAIN;
static const char *const StateSpec[] = RM_VALS_TRACKSTATE;
static const char *const SeasonSpec[] = RM_VALS_SEASONS;
static const char *const ScenarioSpec[] = RM_VALS_SCENARIO;

// ---------------------------------------------------------------- data

const Stage &stageOf(const GfTrack *track)
{
    static std::map<std::string, Stage> known;
    std::map<std::string, Stage>::iterator it = known.find(track->getId());

    if (it == known.end())
    {
        Stage s = { false, false, 0, 0, 0 };
        if (void *h = GfParmReadFile(track->getDescriptorFile(), GFPARM_RMODE_STD))
        {
            s.start = GfParmGetNum(h, TRK_SECT_STAGE, TRK_ATT_STAGE_START, NULL, -1);
            s.finish = GfParmGetNum(h, TRK_SECT_STAGE, TRK_ATT_STAGE_FINISH, NULL, -1);
            s.given = s.start >= 0 && s.finish > s.start;
            s.only = GfParmGetStr(h, TRK_SECT_STAGE, TRK_ATT_STAGE_ONLY, RM_VAL_NO) == std::string(RM_VAL_YES);
            s.maxCars = (int)GfParmGetNum(h, TRK_SECT_STAGE, TRK_ATT_STAGE_CARS, NULL, 0);
            GfParmReleaseHandle(h);
        }
        it = known.insert(std::make_pair(track->getId(), s)).first;
    }
    return it->second;
}

int opponentsOn(const GfTrack *track)
{
    const int most = stageOf(track).maxCars;

    return most > 0 ? std::min(race.opponents, most - 1) : race.opponents;
}

static ITrackLoader *trackLoader = NULL;
static GfModule *trackModule = NULL;

bool dataInit()
{
    void *h = GfParmReadFileLocal(RACE_ENG_CFG, GFPARM_RMODE_REREAD | GFPARM_RMODE_CREAT);
    const std::string mod = GfParmGetStr(h, RM_SECT_MODULES, RM_ATTR_MOD_TRACK, "trackv1");
    GfParmReleaseHandle(h);

    GfData::initialize();

    if ((trackModule = GfModule::load("modules/track", mod)))
        trackLoader = trackModule->getInterface<ITrackLoader>();
    if (!trackLoader)
        return false;

    GfTracks::self()->setTrackLoader(trackLoader);
    return !GfCars::self()->getCarsInCategory().empty() && !GfTracks::self()->getTracksInCategory().empty();
}

void dataReload()
{
    texturesFree();
    GfDrivers::shutdown();
    GfCars::reload();
    GfTracks::reload();
    GfTracks::self()->setTrackLoader(trackLoader);
}

void dataShutdown()
{
    GfData::shutdown();
    if (trackModule)
        GfModule::unload(trackModule);
}

// ---------------------------------------------------------------- drivers

namespace
{
struct Opponent
{
    std::string module, car, skin, name;
    double pace;
};

double random01() { return rand() / (RAND_MAX + 1.0); }

/* Our own drivers are recognised by their team : the ones of the game are left alone. */
void ownDrivers(std::map<std::string, std::vector<std::string> > &out)
{
    const std::vector<GfDriver *> all = GfDrivers::self()->getDriversWithTypeAndCategory();
    for (size_t i = 0; i < all.size(); i++)
    {
        const std::string dir = "drivers/" + all[i]->getModuleName() + "/"
            + std::to_string(all[i]->getInterfaceIndex()) + "/driver.xml";
        void *h = GfParmReadFileLocal(dir, GFPARM_RMODE_REREAD, false);
        if (!h)
            continue;
        const std::string team = GfParmGetStr(h, "driver", ROB_ATTR_TEAM, "");
        if (team == DriverTeam || team == "OpenSimCorsa") // former name of the game
            out[all[i]->getModuleName()].push_back(all[i]->getName());
        GfParmReleaseHandle(h);
    }
}

std::string driverDir(const std::string &module, const std::string &name)
{
    const GfDriver *d = GfDrivers::self()->getDriverWithName(name, module.c_str());
    return d ? "drivers/" + module + "/" + std::to_string(d->getInterfaceIndex()) + "/" : "";
}

bool setTeam(const std::string &module, const std::string &name)
{
    const std::string dir = driverDir(module, name);
    if (dir.empty())
        return false;
    void *h = GfParmReadFileLocal(dir + "driver.xml", GFPARM_RMODE_REREAD);
    if (!h)
        return false;
    GfParmSetStr(h, "driver", ROB_ATTR_TEAM, DriverTeam);
    GfParmWriteFileLocal(dir + "driver.xml", h, module.c_str());
    GfParmReleaseHandle(h);
    return true;
}

/* Choose the car of each opponent, following the share of each category. */
std::vector<std::string> pickCars(int n)
{
    struct Class { std::vector<GfCar *> cars; double share, given; };
    std::vector<Class> classes;

    for (std::map<std::string, int>::const_iterator it = race.classes.begin(); it != race.classes.end(); ++it)
    {
        Class c;
        c.cars = GfCars::self()->getCarsInCategory(it->first);
        c.share = it->second;
        c.given = 0;
        if (it->second > 0 && !it->first.empty() && !c.cars.empty())
            classes.push_back(c);
    }
    if (classes.empty())
    {
        // Nothing chosen : same category as the player.
        Class c;
        const GfCar *own = GfCars::self()->getCar(race.car);
        c.cars = GfCars::self()->getCarsInCategory(own ? own->getCategoryId() : "");
        c.share = 1;
        c.given = 0;
        classes.push_back(c);
    }

    std::vector<std::string> out;
    for (int i = 0; i < n; i++)
    {
        size_t best = 0;
        for (size_t j = 1; j < classes.size(); j++)
            if ((classes[j].given + 0.5) / classes[j].share < (classes[best].given + 0.5) / classes[best].share)
                best = j;
        Class &c = classes[best];
        out.push_back(c.cars[(size_t)(random01() * c.cars.size())]->getId());
        c.given++;
    }
    for (size_t i = out.size(); i > 1; i--)
        std::swap(out[i - 1], out[(size_t)(random01() * i)]);
    return out;
}

/* Get enough drivers, creating the missing ones, and fit them for the race. */
std::string prepareOpponents(std::vector<Opponent> &opp, int opponents)
{
    if (!opponents)
        return "";

    const std::vector<std::string> &types = GfDrivers::self()->getTypes();
    std::vector<std::string> modules;
    for (size_t i = 0; i < race.robots.size(); i++)
        if (std::find(types.begin(), types.end(), race.robots[i]) != types.end())
            modules.push_back(race.robots[i]);
    if (modules.empty())
        return "Choisis au moins un type de pilote dans la page Adversaires.";

    const std::vector<std::string> cars = pickCars(opponents);
    std::map<std::string, std::vector<std::string> > pool;
    ownDrivers(pool);

    std::map<std::string, size_t> used;
    std::vector<std::pair<std::string, std::string> > created;
    for (int i = 0; i < opponents; i++)
    {
        Opponent o;
        o.module = modules[i % modules.size()];
        o.car = cars[i];
        std::vector<std::string> &names = pool[o.module];
        size_t &n = used[o.module];
        if (n >= names.size())
        {
            const GfCar *car = GfCars::self()->getCar(o.car);
            const size_t before = names.size();
            if (GfDrivers::self()->gen(names, o.module, car->getCategoryId(), o.car) || names.size() == before)
                return "Impossible de créer les adversaires.";
            created.push_back(std::make_pair(o.module, names.back()));
        }
        o.name = names[n++];
        // The slowest one is "spread" % slower than the level asked for.
        o.pace = 1.0 - race.spread / 100.0 * (opponents > 1 ? (double)i / (opponents - 1) : 0.0);
        opp.push_back(o);
    }

    if (!created.empty())
    {
        GfDrivers::self()->reload();
        for (size_t i = 0; i < created.size(); i++)
            if (!setTeam(created[i].first, created[i].second))
                return "Impossible de créer les adversaires.";
    }

    std::map<std::string, size_t> skinTurn;
    for (size_t i = 0; i < opp.size(); i++)
    {
        Opponent &o = opp[i];
        const GfDriver *d = GfDrivers::self()->getDriverWithName(o.name, o.module.c_str());
        const std::string dir = driverDir(o.module, o.name);
        if (!d || dir.empty())
            return "Adversaire introuvable : " + o.name;

        const std::vector<GfDriverSkin> skins = d->getPossibleSkins(o.car);
        if (!skins.empty())
            o.skin = skins[skinTurn[o.car]++ % skins.size()].getName();

        void *h = GfParmReadFileLocal(dir + "driver.xml", GFPARM_RMODE_REREAD);
        if (!h)
            return "Adversaire illisible : " + o.name;
        GfParmSetStr(h, "driver", ROB_ATTR_CAR, o.car.c_str());
        GfParmSetStr(h, "driver", ROB_ATTR_LIVERY, o.skin.c_str());
        GfParmSetNum(h, "driver", ROB_ATTR_RACENUM, NULL, (tdble)(i + 2));
        GfParmWriteFileLocal(dir + "driver.xml", h, o.module.c_str());
        GfParmReleaseHandle(h);

        h = GfParmReadFileLocal(dir + "skill.xml", GFPARM_RMODE_REREAD | GFPARM_RMODE_CREAT);
        GfParmSetNum(h, "skill", "level", NULL, 0.0f);
        GfParmSetNum(h, "skill", "pace", NULL, (tdble)o.pace);
        // -3 : never attacks, 0 : normal, above : causes accidents.
        GfParmSetNum(h, "skill", "aggression", NULL, (tdble)(-0.3 + 0.4 * race.aggression / 100.0));
        GfParmWriteFileLocal(dir + "skill.xml", h, "Skill");
        GfParmReleaseHandle(h);
    }
    GfDrivers::self()->reload();
    return "";
}

// ---------------------------------------------------------------- race file

struct Out
{
    void *h;
    void str(const std::string &s, const char *a, const std::string &v) { GfParmSetStr(h, s.c_str(), a, v.c_str()); }
    void num(const std::string &s, const char *a, double v) { GfParmSetNum(h, s.c_str(), a, NULL, (tdble)v); }
    void yes(const std::string &s, const char *a, bool v) { str(s, a, v ? RM_VAL_YES : RM_VAL_NO); }
};

void session(Out &out, int index, const std::string &name, const char *type, int seconds, int laps,
             const char *order)
{
    const bool rally = race.mode == Race::Rally;

    out.str(std::string(RM_SECT_RACES) + "/" + std::to_string(index), RM_ATTR_NAME, name);
    out.str(name, RM_ATTR_TYPE, type);
    out.num(name, RM_ATTR_LAPS, laps);
    out.num(name, RM_ATTR_DISTANCE, 0);
    out.num(name, RM_ATTR_SESSIONTIME, seconds);
    out.str(name, RM_ATTR_START_ORDER, order);
    out.str(name, RM_ATTR_ALLOW_RESTART, race.mode == Race::Network ? RM_VAL_NO : RM_VAL_YES);
    out.str(name, RM_ATTR_DISPRES, RM_VAL_YES);
    out.str(name, RM_ATTR_SPLASH_MENU, RM_VAL_NO);
    out.str(name, RM_ATTR_DISPMODE, RM_VAL_VISIBLE);

    out.str(name, RM_ATTR_TIME_OF_DAY, TimeSpec[race.time]);
    out.str(name, RM_ATTR_CLOUDS, CloudSpec[race.clouds]);
    out.str(name, RM_ATTR_RAIN, RainSpec[race.rain]);
    out.str(name, RM_ATTR_TRACKSTATE, StateSpec[race.state]);
    out.str(name, RM_ATTR_SEASON, SeasonSpec[race.season]);
    out.str(name, RM_ATTR_WEATHER, race.realWeather ? RM_VAL_WEATHER_REAL : RM_VAL_WEATHER_CONFIG);
    out.str(name, RM_ATTR_SCENARIO, ScenarioSpec[race.scenario]);
    out.num(name, RM_ATTR_SCENARIO_AT, race.changeAt);

    out.num(name, RM_ATTR_DAMAGE_FACTOR, race.damage / 100.0);
    out.num(name, RM_ATTR_FUEL_FACTOR, race.fuel / 100.0);
    out.num(name, RM_ATTR_TIRE_FACTOR, race.tyres / 100.0);
    // Cutting a corner is part of the game in rally.
    out.yes(name, RM_ATTR_CORNER_CUT_TIME_PENALTY, race.cutPenalty && !rally);
    out.yes(name, RM_ATTR_INVALIDATE_BEST_LAP_CORNER_CUT, race.cutInvalid && !rally);
    out.yes(name, RM_ATTR_INVALIDATE_BEST_LAP_WALL_TOUCH, race.wallInvalid && !rally);

    static const char *const StartSpec[] = { RM_VAL_START_LIGHTS, RM_VAL_START_ROLLING, RM_VAL_START_COUNTDOWN };
    out.str(name, RM_ATTR_START_TYPE, StartSpec[race.startType]);
    out.yes(name, RM_ATTR_FLAGS, race.flags && !rally);

    if (rally)
    {
        out.yes(name, RM_ATTR_STAGE, true);
        out.num(name, RM_ATTR_STAGE_START, race.stageStart);
        out.num(name, RM_ATTR_STAGE_LENGTH, race.stageLength);
        out.num(name, RM_ATTR_STAGE_INTERVAL, race.interval);
    }

    const std::string grid = name + "/" + RM_SECT_STARTINGGRID;
    out.num(grid, RM_ATTR_ROWS, 2);
    out.num(grid, RM_ATTR_TOSTART, 25);
    out.num(grid, RM_ATTR_COLDIST, 20);
    out.num(grid, RM_ATTR_COLOFFSET, 10);
    out.num(grid, RM_ATTR_INITSPEED, 0);
    out.num(grid, RM_ATTR_INITHEIGHT, 0.2);
}
}

std::string raceWrite()
{
    if (!race.realWeather && race.scenario && !race.rain)
        race.rain = 2;

    const GfCar *car = GfCars::self()->getCar(race.car);
    const GfTrack *track = GfTracks::self()->getTrack(race.track);
    if (!car)
        return "Choisis une voiture.";
    if (!track)
        return "Choisis un circuit.";
    if (stageOf(track).only && race.mode != Race::Rally)
        return "Ce circuit est une route ouverte, d'un point à un autre : il ne se roule qu'en mode Rallye.";

    // The player drives the chosen car.
    const std::string player = std::string(ROB_SECT_ROBOTS) + "/" + ROB_LIST_INDEX + "/1";
    Cfg::setStr(HM_DRV_FILE, player, ROB_ATTR_CAR, car->getId());
    Cfg::setNum(SkillFile, "skill", "level", NULL, (float)(100 - race.level));
    Cfg::save();

    if (race.mode == Race::Network)
    {
        const std::string sect = race.host ? "Network Server Settings" : "Network Client Settings";
        Cfg::setNum("config/networking.xml", sect, "port", NULL, (float)race.port);
        if (!race.host)
            Cfg::setStr("config/networking.xml", sect, "ip4", race.address);
        Cfg::save();
    }

    // In a network race there are only players, and all must get the same weather.
    std::vector<Opponent> opp;
    if (race.mode == Race::Network && race.scenario == RM_SCENARIO_UNSETTLED)
        race.scenario = RM_SCENARIO_SHOWERS;
    const std::string error = race.mode == Race::Network ? "" : prepareOpponents(opp, opponentsOn(track));
    if (!error.empty())
        return error;

    Out out;
    const char *file = race.mode == Race::Network ? "config/raceman/netserver.xml" : RaceFile;
    if (race.mode == Race::Network && !race.host)
        return "";
    out.h = GfParmReadFileLocal(file, GFPARM_RMODE_REREAD | GFPARM_RMODE_CREAT);
    if (!out.h)
        return "Impossible d'écrire la course.";

    if (race.mode != Race::Network)
    {
        GfParmClean(out.h);
        out.str(RM_SECT_HEADER, RM_ATTR_NAME, "Launcher");
        out.str(RM_SECT_HEADER, RM_ATTR_TYPE, "Launcher");
        out.str(RM_SECT_HEADER, RM_ATTR_DESCR, "Race prepared by the launcher");
        out.num(RM_SECT_HEADER, RM_ATTR_PRIO, 10);
        out.str(RM_SECT_HEADER, RM_ATTR_BGIMG, "data/img/splash-quickrace.jpg");
        out.str(RM_SECT_HEADER, RM_ATTR_RUNIMG, "data/img/splash-run-practice.jpg");
    }
    else
        GfParmListClean(out.h, RM_SECT_DRIVERS);

    out.num(RM_SECT_TRACKS, RM_ATTR_MAXNUM, 1);
    out.str(std::string(RM_SECT_TRACKS) + "/1", RM_ATTR_NAME, track->getId());
    out.str(std::string(RM_SECT_TRACKS) + "/1", RM_ATTR_CATEGORY, track->getCategoryId());

    const int raceTime = race.timed ? race.minutes * 60 : 0, raceLaps = race.timed ? 0 : race.laps;
    if (race.mode == Race::Network)
    {
        session(out, 1, "Online Race", RM_VAL_RACE, raceTime, raceLaps, RM_VAL_DRV_LIST_ORDER);
    }
    else if (race.mode == Race::Practice)
        session(out, 1, "Essais", RM_VAL_PRACTICE, race.practice.minutes * 60, 0, RM_VAL_DRV_LIST_ORDER);
    else if (race.mode == Race::Rally)
        session(out, 1, "Speciale", RM_VAL_RACE, 0, 1, RM_VAL_DRV_LIST_ORDER);
    else
    {
        int n = 1;
        if (race.mode == Race::Weekend && race.practice.on)
            session(out, n++, "Essais", RM_VAL_PRACTICE, race.practice.minutes * 60, 0, RM_VAL_DRV_LIST_ORDER);
        const bool qualif = race.mode == Race::Weekend && race.qualif.on;
        if (qualif)
            session(out, n++, "Qualifications", RM_VAL_QUALIF, race.qualif.minutes * 60, 0, RM_VAL_DRV_LIST_ORDER);
        session(out, n++, "Course", RM_VAL_RACE, raceTime, raceLaps,
                qualif ? RM_VAL_LAST_RACE_ORDER : RM_VAL_DRV_LIST_ORDER);
    }

    // Starting grid : opponents from the fastest to the slowest, and the player among them.
    int place = (int)opp.size();
    switch (race.grid)
    {
    case 1: place = 0; break;
    case 2: place = (int)opp.size() / 2; break;
    case 3: place = (int)(random01() * (opp.size() + 1)); break;
    }

    // One after the other : the player goes first, instead of waiting for all the others.
    if (race.mode == Race::Rally && race.interval > 0)
        place = 0;

    out.num(RM_SECT_DRIVERS, RM_ATTR_MAXNUM, 40);
    out.str(RM_SECT_DRIVERS, RM_ATTR_REJECT_TYPES, race.mode == Race::Network ? "" : "networkhuman");
    int n = 1;
    for (int i = 0; i <= (int)opp.size(); i++)
    {
        if (i == place)
        {
            const std::string s = std::string(RM_SECT_DRIVERS) + "/" + std::to_string(n++);
            out.str(s, RM_ATTR_MODULE, "human");
            out.str(s, RM_ATTR_DRIVERNAME, Cfg::str(HM_DRV_FILE, player, ROB_ATTR_NAME, "Player"));
            out.str(s, RM_ATTR_SKINNAME, race.skin);
        }
        if (i < (int)opp.size())
        {
            const std::string s = std::string(RM_SECT_DRIVERS) + "/" + std::to_string(n++);
            out.str(s, RM_ATTR_MODULE, opp[i].module);
            out.str(s, RM_ATTR_DRIVERNAME, opp[i].name);
            out.str(s, RM_ATTR_SKINNAME, opp[i].skin);
        }
    }

    const int failed = GfParmWriteFileLocal(file, out.h, NULL);
    GfParmReleaseHandle(out.h);
    return failed ? "Impossible d'écrire la course." : "";
}

// ---------------------------------------------------------------- results

std::string timeText(double t)
{
    char buf[32];
    if (t <= 0)
        return "-";
    const int h = (int)(t / 3600), m = (int)(t / 60) % 60;
    const double s = t - 3600.0 * h - 60.0 * m;
    if (h)
        snprintf(buf, sizeof(buf), "%d:%02d:%06.3f", h, m, s);
    else
        snprintf(buf, sizeof(buf), "%d:%06.3f", m, s);
    return buf;
}

std::vector<std::string> resultList()
{
    // Sorted by date, which is in the name of the files.
    std::vector<std::pair<std::string, std::string> > all;
    const std::string root = std::string(GfLocalDir()) + "results/";
    const std::vector<std::string> dirs = listDir(root, true);
    for (size_t i = 0; i < dirs.size(); i++)
    {
        const std::vector<std::string> files = listDir(root + dirs[i], false);
        for (size_t j = 0; j < files.size(); j++)
            if (files[j].size() > 4 && files[j].substr(files[j].size() - 4) == PARAMEXT)
                all.push_back(std::make_pair(files[j], dirs[i] + "/" + files[j]));
    }
    std::sort(all.rbegin(), all.rend());

    std::vector<std::string> out;
    for (size_t i = 0; i < all.size() && i < 200; i++)
        out.push_back(all[i].second);
    return out;
}

bool resultRead(const std::string &name, ResultFile &out)
{
    void *h = GfParmReadFileLocal("results/" + name, GFPARM_RMODE_REREAD, false);
    if (!h)
        return false;

    out = ResultFile();
    out.file = name;

    // The section of the event is the only one with results inside.
    const std::vector<std::string> sects = GfParmListGetSectionNamesList(h);
    for (size_t i = 0; i < sects.size(); i++)
    {
        const std::string res = sects[i] + "/" + RE_SECT_RESULTS;
        if (GfParmListSeekFirst(h, res.c_str()))
            continue;
        out.track = sects[i];
        do
        {
            ResultSession ses;
            ses.name = GfParmListGetCurEltName(h, res.c_str());
            const std::string rank = res + "/" + ses.name + "/" + RE_SECT_RANK;
            std::map<std::string, int> places;
            const int n = GfParmGetEltNb(h, rank.c_str());
            for (int p = 1; p <= n; p++)
            {
                const std::string s = rank + "/" + std::to_string(p);
                ResultLine l;
                l.pos = p;
                l.name = GfParmGetStr(h, s.c_str(), RE_ATTR_NAME, "?");
                l.car = GfParmGetStr(h, s.c_str(), RE_ATTR_CAR, "");
                l.module = GfParmGetStr(h, s.c_str(), RE_ATTR_MODULE, "");
                const GfCar *car = GfCars::self()->getCar(GfParmGetStr(h, s.c_str(), ROB_ATTR_CAR, ""));
                l.category = car ? car->getCategoryName() : "";
                l.classPos = ++places[l.category];
                l.laps = (int)GfParmGetNum(h, s.c_str(), RE_ATTR_LAPS, NULL, 0);
                l.damage = (int)GfParmGetNum(h, s.c_str(), RE_ATTR_DAMMAGES, NULL, 0);
                l.pits = (int)GfParmGetNum(h, s.c_str(), RE_ATTR_NB_PIT_STOPS, NULL, 0);
                l.total = GfParmGetNum(h, s.c_str(), RE_ATTR_TIME, NULL, 0);
                l.bestLap = GfParmGetNum(h, s.c_str(), RE_ATTR_BEST_LAP_TIME, NULL, 0);
                l.time = GfParmGetNum(h, s.c_str(), RE_ATTR_DNF, NULL, 0) > 0 ? "abandon" : timeText(l.total);
                l.best = timeText(l.bestLap);
                ses.lines.push_back(l);
            }
            if (!ses.lines.empty())
                out.sessions.push_back(ses);
        }
        while (!GfParmListSeekNext(h, res.c_str()));
    }
    GfParmReleaseHandle(h);
    return !out.sessions.empty();
}
