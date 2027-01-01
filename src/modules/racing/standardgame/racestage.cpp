/***************************************************************************
    file      : racestage.cpp
    copyright : (C) 2026 OpenSimRacing
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <vector>

#include <portability.h>
#include <raceman.h>
#include <tgf.h>
#include <track.h>

#include "standardgame.h"
#include "racesituation.h"
#include "racestage.h"

namespace
{
struct Entry
{
    tdble from;         // place on the grid, before the start of the stage (m)
    double startTime;   // s
    double time;        // s, < 0 before the finish
    double doneAt;      // s
    int told;           // next distance to tell
};

bool active = false;
bool hurried = false;
tdble start = 0, length = 0;
double interval = 0;
std::vector<Entry> entries;     // by index of car

const tdble Gap = 9.0f;                         // m between the cars that wait
const int Told[] = { 1000, 500, 200, 100 };     // m before the finish
const int NbTold = sizeof(Told) / sizeof(Told[0]);

// Distance driven since the place on the grid : the same for all at the finish.
tdble driven(const tCarElt *car)
{
    const tdble all = ReInfo->track->length;
    tdble d = car->_distFromStartLine - start + entries[car->index].from;

    if (d < -all / 2)
        d += all;
    return d;
}

std::string text(double t)
{
    char buf[32];
    snprintf(buf, sizeof(buf), "%d:%06.3f", (int)(t / 60), t - 60 * (int)(t / 60));
    return buf;
}
}

bool ReStageActive() { return active; }

bool ReStageQueue() { return active && interval > 0; }

void ReStageInit()
{
    void *params = ReInfo->params;
    const char *session = ReInfo->_reRaceName;
    tTrack *track = ReInfo->track;

    active = !strcmp(GfParmGetStr(params, session, RM_ATTR_STAGE, RM_VAL_NO), RM_VAL_YES);
    hurried = false;
    entries.clear();
    track->local.stageStart = track->local.stageFinish = -1.0f;
    if (!active)
        return;

    const int nCars = GfParmGetEltNb(params, RM_SECT_DRIVERS);
    const tdble room = 40.0f + 12.0f * nCars;

    interval = MAX(0.0f, GfParmGetNum(params, session, RM_ATTR_STAGE_INTERVAL, NULL, 0.0f));
    start = track->length * GfParmGetNum(params, session, RM_ATTR_STAGE_START, NULL, 0.0f) / 100.0f;
    length = track->length * GfParmGetNum(params, session, RM_ATTR_STAGE_LENGTH, NULL, 90.0f) / 100.0f;

    const tdble from = track->params ? GfParmGetNum(track->params, TRK_SECT_STAGE, TRK_ATT_STAGE_START, NULL, -1.0f) : -1.0f;
    const tdble to = track->params ? GfParmGetNum(track->params, TRK_SECT_STAGE, TRK_ATT_STAGE_FINISH, NULL, -1.0f) : -1.0f;
    if (from >= 0.0f && to > from + 100.0f && to <= track->length)
    {
        // The track knows where its stage is
        start = from;
        length = to - from;
    }
    else
    {
        // Neither the cars that wait nor the finish may be across the start line of the track.
        length = MAX(200.0f, MIN(length, track->length - room - 80.0f));
        start = MAX(room, MIN(start, track->length - length - 80.0f));
    }

    track->local.stageStart = start;
    track->local.stageFinish = start + length;
    GfLogInfo("Special stage : from %.0f m to %.0f m, a start each %.0f s\n", start, start + length, interval);
}

tdble ReStageStartPos(int rank, tdble gridOffset)
{
    return start - (interval > 0 ? 6.0f + rank * Gap : gridOffset);
}

void ReStageBegin()
{
    if (!active)
        return;

    tSituation *s = ReInfo->s;

    entries.assign(s->_ncars, Entry());
    for (int i = 0; i < s->_ncars; i++)
    {
        tCarElt *car = s->cars[i];
        Entry &e = entries[car->index];
        const tdble lg = car->_trkPos.seg->lgfromstart
            + (car->_trkPos.seg->type == TR_STR ? car->_trkPos.toStart : car->_trkPos.toStart * car->_trkPos.seg->radius);

        e.from = start - lg;
        e.startTime = i * interval;
        e.time = -1.0;
        e.doneAt = 0.0;
        e.told = 0;

        // It is on its only lap.
        car->_laps = 1;
        car->_remainingLaps = 0;
        car->_distFromStartLine = lg;
        ReInfo->_reCarInfo[car->index].sTime = (tdble)e.startTime;
    }
}

bool ReStageWaiting(const tCarElt *car)
{
    return active && car->index < (int)entries.size() && ReInfo->s->currentTime < entries[car->index].startTime;
}

bool ReStageDone(const tCarElt *car)
{
    return active && car->index < (int)entries.size() && entries[car->index].time >= 0;
}

void ReStageManage(tCarElt *car)
{
    tSituation *s = ReInfo->s;
    Entry &e = entries[car->index];

    if (e.time >= 0)
    {
        // The robots leave the road to those who are still driving.
        if (car->_driverType != RM_DRV_HUMAN && s->currentTime > e.doneAt + 3.0)
            car->_state |= RM_CAR_STATE_ELIMINATED;
        return;
    }
    if (car->_state & RM_CAR_STATE_DNF || s->currentTime < e.startTime)
        return;

    const tdble left = length - driven(car);
    const bool human = car->_driverType == RM_DRV_HUMAN;

    if (human && e.told < NbTold && left < Told[e.told])
    {
        char msg[64];
        if (left > Told[e.told] - 50)
        {
            snprintf(msg, sizeof(msg), "%d m", Told[e.told]);
            ReSituation::self().setRaceMessage(msg, 2, /*big=*/true);
        }
        e.told++;
    }

    if (left > 0)
        return;

    e.time = s->currentTime - e.startTime;
    e.doneAt = s->currentTime;
    car->_curTime = e.time;
    car->_lastLapTime = car->_bestLapTime = e.time;
    car->_bestLap = 1;
    car->_laps = 2;
    car->_remainingLaps = -1;
    car->_state |= RM_CAR_STATE_FINISH;
    s->_raceState |= RM_RACE_FINISHING;

    char msg[128];
    snprintf(msg, sizeof(msg), "%s : %s", car->_name, text(e.time).c_str());
    ReSituation::self().setRaceMessage(msg, human ? 8 : 4, /*big=*/human);

    // Once all the players have finished, do not make them wait for the others.
    bool players = false, robots = false;
    for (int i = 0; i < s->_ncars; i++)
        if (!(s->cars[i]->_state & RM_CAR_STATE_FINISH))
            (s->cars[i]->_driverType == RM_DRV_HUMAN ? players : robots) = true;
    if (human && !players && robots && !hurried)
    {
        hurried = true;
        ReInfo->_reTimeMult = 1.0 / 8;
    }
}

static bool before(const tCarElt *a, const tCarElt *b)
{
    const double ta = entries[a->index].time, tb = entries[b->index].time;

    if (ta >= 0 || tb >= 0)
        return ta >= 0 && (tb < 0 || ta < tb);

    const bool oa = (a->_state & RM_CAR_STATE_DNF) != 0, ob = (b->_state & RM_CAR_STATE_DNF) != 0;
    if (oa != ob)
        return ob;
    return driven(a) > driven(b);
}

bool ReStageSort()
{
    tSituation *s = ReInfo->s;
    bool all = true;

    std::stable_sort(s->cars, s->cars + s->_ncars, before);
    for (int i = 0; i < s->_ncars; i++)
    {
        tCarElt *car = s->cars[i];

        car->_pos = i + 1;
        all = all && (car->_state & RM_CAR_STATE_FINISH);
        if (ReStageDone(car))
        {
            car->_timeBehindLeader = car->_curTime - s->cars[0]->_curTime;
            car->_timeBehindPrev = i ? car->_curTime - s->cars[i - 1]->_curTime : 0;
            car->_lapsBehindLeader = 0;
        }
    }

    if (all && hurried)
        ReInfo->_reTimeMult = 1.0;
    return all;
}
