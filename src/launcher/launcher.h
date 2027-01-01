/***************************************************************************
    file      : launcher.h
    copyright : (C) 2026 OpenSimRacing
    license   : GNU General Public License, version 2 or later
 ***************************************************************************/

/** @file
    OpenSimRacing launcher.

    The launcher never touches the game itself : it writes the same XML settings files
    as the menus of the game, plus the race to run (config/raceman/launcher.xml),
    and then starts the game with "--startrace launcher --oneshot". */

#ifndef _LAUNCHER_H_
#define _LAUNCHER_H_

#include <map>
#include <string>
#include <vector>

#include <SDL.h>

#include "imgui.h"

// ---------------------------------------------------------------- config.cpp

/** Settings files, from the user folder. Kept open, written when changed. */
namespace Cfg
{
    void *open(const std::string &file);
    std::string str(const std::string &file, const std::string &sect, const char *att, const char *def);
    float num(const std::string &file, const std::string &sect, const char *att, const char *unit, float def);
    void setStr(const std::string &file, const std::string &sect, const char *att, const std::string &val);
    void setNum(const std::string &file, const std::string &sect, const char *att, const char *unit, float val);
    void save();   ///< write the files that changed
    void reload(); ///< forget everything : another program may have written the files
}

struct Session
{
    bool on;
    int minutes;
};

/** Everything that is asked for in the launcher, but the settings of the game itself. */
struct Race
{
    enum Mode { Quick, Weekend, Practice, Rally, Network };

    int mode;
    std::string track, car, skin;

    // Length
    Session practice, qualif;
    bool timed;
    int laps, minutes;

    // Conditions
    int time, clouds, rain, state, season, scenario, changeAt;
    bool realWeather;

    // Opponents
    int opponents, level, spread, aggression, grid;
    std::vector<std::string> robots;      ///< modules in use
    std::map<std::string, int> classes;   ///< car category -> share of the grid (0 : none)

    // Rules
    int damage, fuel, tyres;
    bool cutPenalty, cutInvalid, wallInvalid;
    int startType;      ///< 0: five red lights, 1: rolling, 2: countdown
    bool flags;

    // Rally
    int stageStart, stageLength, interval;

    // Network
    bool host;
    std::string address, playerName;
    int port;

    Race();
    void load(const std::string &file);
    void save(const std::string &file) const;
};

extern Race race;

// ---------------------------------------------------------------- race.cpp

class GfTrack;

// What the track says of its special stage, in its section "Rally Stage"
struct Stage { bool given, only; float start, finish; int maxCars; };   // m ; maxCars 0: no limit
const Stage &stageOf(const GfTrack *track);
int opponentsOn(const GfTrack *track);  // those that the track has room for

struct Robot { const char *module, *name, *help; };
extern const Robot Robots[];
extern const int NbRobots;

/** Write the race for the game. @return the error message, or an empty string. */
std::string raceWrite();

struct ResultLine
{
    std::string name, car, category, module, time, best;
    int laps, pos, classPos, damage, pits;
    double total, bestLap;
};
struct ResultSession { std::string name; std::vector<ResultLine> lines; };
struct ResultFile { std::string file, title, track; std::vector<ResultSession> sessions; };

std::vector<std::string> resultList();
bool resultRead(const std::string &name, ResultFile &out);
std::string timeText(double seconds);

/** Data : cars, tracks, drivers. */
bool dataInit();
void dataReload();
void dataShutdown();

// ---------------------------------------------------------------- pages.cpp / settings.cpp

struct Texture { unsigned id; int w, h; };
const Texture &texture(const std::string &file);
void texturesFree();

extern float ui;              ///< scale of the interface
extern ImFont *fontText, *fontBig, *fontTitle;
extern const ImVec4 Red, Grey, Light;

enum Page { PgDrive, PgCar, PgTrack, PgOpponents, PgNetwork, PgControls, PgDisplay, PgResults, PgProfiles, PgContent, NbPages };
extern int page;
extern std::string notice;    ///< last message for the player
extern bool noticeBad;

void pageDrive();
void pageCar();
void pageTrack();
void pageOpponents();
void pageNetwork();
void pageResults();
void pageProfiles();
void pageContent();
void pageControls();
void pageDisplay();
void resultsLatest();         ///< show the results of the race that was just run

// ---------------------------------------------------------------- wheel.cpp

void wheelSection();          ///< wheel, pedals and buttons, in the driving page
bool wheelActive();           ///< the devices are open : keep drawing
void wheelClose();            ///< leave the devices to the game

void title(const char *text);
void help(const char *text);
bool combo(const char *label, int *value, const char *const *items, int n);
void image(const std::string &file, float w, float h);

// ---------------------------------------------------------------- process.cpp

/** Run the game. @return false if it could not be started. */
bool gameStart(const std::vector<std::string> &args);
bool gameRunning();
int gameExitCode();
void openFolder(const std::string &path);
void launchRace();
void launchMenus();

// ---------------------------------------------------------------- content.cpp

/** Install the cars and tracks found in a folder or a .zip file. @return what was done. */
std::string contentInstall(const std::string &path, bool &ok);

/** Same thing for a path in UTF-8 given by the player, who then sees the result. */
void contentDrop(const char *file);

/** List the names in a folder ("folders" : only sub-folders, else only files). */
std::vector<std::string> listDir(const std::string &path, bool folders);

#endif /* _LAUNCHER_H_ */
