/***************************************************************************
    file      : raceweather.cpp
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

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <ctime>

#include <portability.h>
#include <raceman.h>
#include <tgf.h>
#include <track.h>

#include "standardgame.h"
#include "racesituation.h"
#include "raceweather.h"

static const char *const Scenarios[] = RM_VALS_SCENARIO;
static const char *const Rains[] = RM_VALS_RAIN;

// How long the rain takes to get one level stronger or weaker.
static const double SecondsPerLevel = 30.0;

static int scenario = RM_SCENARIO_STEADY;
static double peak = 0.0;       // level of the heaviest rain
static double changeAt = 0.0;   // s
static double duration = 0.0;   // s, expected
static double lastUpdate = 0.0; // s
static double cycle = 0.0;     // s, from a shower to the next one
static double ahead = 0.0;     // s, place in the cycle when the session starts
static double target = 0.0;     // level the rain is going to
static double nextTarget = 0.0; // s, "unsettled" only

static double random01()
{
    return rand() / (RAND_MAX + 1.0);
}

static double wanted(double t)
{
    switch (scenario)
    {
    case RM_SCENARIO_RAIN:
        return t < changeAt ? 0.0 : peak;
    case RM_SCENARIO_CLEAR:
        return t < changeAt ? peak : 0.0;
    case RM_SCENARIO_SHOWERS:
        // The first 40 % of each cycle is a shower
        return fmod(t + ahead, cycle) < 0.4 * cycle ? peak : 0.0;
    case RM_SCENARIO_UNSETTLED:
        if (t >= nextTarget)
        {
            nextTarget = t + 60.0 + 180.0 * random01();
            target = random01() < 0.45 ? 0.0 : peak * (0.3 + 0.7 * random01());
        }
        return target;
    default:
        return ReInfo->track->local.rainLevel;
    }
}

static void publish(double level)
{
    tTrackLocalInfo *local = &ReInfo->track->local;

    local->rainLevel = (tdble)level;
    local->rain = (int)(level + 0.5);
}

void ReWeatherInit()
{
    tTrackLocalInfo *local = &ReInfo->track->local;
    void *params = ReInfo->params;
    const char *session = ReInfo->_reRaceName;
    const char *name = GfParmGetStr(params, session, RM_ATTR_SCENARIO,
        GfParmGetStr(params, RM_VAL_ANYRACE, RM_ATTR_SCENARIO, Scenarios[RM_SCENARIO_STEADY]));

    scenario = RM_SCENARIO_STEADY;
    for (int i = 0; i < RM_NB_SCENARIO; i++)
        if (!strcmp(name, Scenarios[i]))
            scenario = i;

    // Rain cannot do anything to these grounds.
    if (local->state >= TR_STATE_SNOW)
        scenario = RM_SCENARIO_STEADY;

    local->changing = scenario != RM_SCENARIO_STEADY;
    if (!local->changing)
    {
        local->rainLevel = (tdble)local->rain;
        return;
    }

    const char *rain = GfParmGetStr(params, session, RM_ATTR_RAIN, RM_VAL_RAIN_MEDIUM);
    peak = 2.0;
    for (int i = TR_RAIN_LITTLE; i <= TR_RAIN_HEAVY; i++)
        if (!strcmp(rain, Rains[i]))
            peak = i;

    duration = ReInfo->s->_totTime > 0 ? ReInfo->s->_totTime : ReInfo->s->_totLaps * ReInfo->s->_lapTime;
    changeAt = duration * GfParmGetNum(params, session, RM_ATTR_SCENARIO_AT, NULL, 30.0f) / 100.0;
    lastUpdate = 0.0;
    nextTarget = 0.0;

    // Two or three showers, or one every ten minutes in a long race. One time out of three the session
    // starts under the first one, else it comes within a minute and a half. Not rand(): over the
    // network, all the computers must have the same one.
    unsigned dice = (unsigned)(time(NULL) / 86400) * 2654435761u + (unsigned)duration * 40503u;
    for (const char *c = ReInfo->track->name; c && *c; c++)
        dice = dice * 31u + (unsigned char)*c;
    for (int i = 0; i < 2; i++)
        dice = (dice ^ dice >> 16) * 0x45d9f3bu;
    dice ^= dice >> 16;
    cycle = MAX(200.0, MIN(900.0, duration / 2.5));
    ahead = dice % 3 == 0 ? 0.02 * cycle : cycle - 20.0 - (dice / 3) % 70;
    target = scenario == RM_SCENARIO_UNSETTLED && dice % 3 == 0 ? peak : 0.0;
    if (scenario == RM_SCENARIO_UNSETTLED)
        nextTarget = 20.0 + (dice / 3) % 70;

    const bool raining = scenario == RM_SCENARIO_CLEAR || target > 0.0
        || (scenario == RM_SCENARIO_SHOWERS && wanted(0.0) > 0.0);
    publish(raining ? peak : 0.0);
    local->water = local->rain;
    if (local->clouds < TR_CLOUDS_BROKEN)
        local->clouds = TR_CLOUDS_BROKEN;

    GfLogInfo("Weather scenario : %s, peak %.0f, change at %.0f s of %.0f s\n", name, peak, changeAt, duration);
}

void ReWeatherUpdate()
{
    const double t = ReInfo->s->currentTime;

    if (!ReInfo->track->local.changing || t < lastUpdate + 0.2)
        return;

    const double step = MIN(5.0, t - lastUpdate) / SecondsPerLevel;
    const double level = ReInfo->track->local.rainLevel, goal = wanted(t);

    lastUpdate = t;
    publish(goal > level ? MIN(goal, level + step) : MAX(goal, level - step));
}

void ReLightsUpdate()
{
    const tTrackLocalInfo *local = &ReInfo->track->local;
    tSituation *s = ReInfo->s;

    // As in SDRender: the sun rises at 6, sets at 18, and passes over our heads at noon.
    const double hour = fmod(local->timeofday + s->accelTime, 86400.0) / 3600.0;
    const double height = 90.0 - 15.0 * fabs(hour - 12.0);
    const bool wet = local->rainLevel > 0.3f || local->wetness > 0.35f;
    // The water thrown by the cars hides them: when it rains hard, or on a flooded track
    const bool spray = local->rainLevel > 1.5f || local->wetness > 0.55f;
    const bool dim = height < 8.0 || wet || local->visibility < 1500.0f, night = height < -1.0;

    for (int i = 0; i < s->_ncars; i++)
    {
        tCarElt *car = s->cars[i];
        int lights = car->_lightCmd;

        if (car->_state & RM_CAR_STATE_NO_SIMU)
        {
            // Left beside the track, or in its pit
            if (car->_state & RM_CAR_STATE_DNF)
                car->_lightCmd = lights & ~(RM_LIGHT_HEAD1 | RM_LIGHT_HEAD2 | RM_LIGHT_RAIN);
            continue;
        }

        // The robots know nothing of the weather: they had their lights on all the time, or never.
        if (car->_driverType != RM_DRV_HUMAN)
            lights = RM_LIGHT_AUTO1 | RM_LIGHT_AUTO2 | RM_LIGHT_AUTO3;
        if (lights & RM_LIGHT_AUTO1)
            lights = dim ? lights | RM_LIGHT_HEAD1 : lights & ~RM_LIGHT_HEAD1;
        if (lights & RM_LIGHT_AUTO2)
            lights = night && lights & RM_LIGHT_HEAD1 ? lights | RM_LIGHT_HEAD2 : lights & ~RM_LIGHT_HEAD2;
        if (lights & RM_LIGHT_AUTO3)
            lights = spray ? lights | RM_LIGHT_RAIN : lights & ~RM_LIGHT_RAIN;

        // In trouble: hazard lights
        if (s->currentTime > 15.0 && fabs(car->_speed_x) < 2.0f && !(car->_state & RM_CAR_STATE_FINISH)
            && !(car->_trkPos.seg->raceInfo & (TR_PITLANE | TR_PIT)))
            lights |= RM_LIGHT_LEFT | RM_LIGHT_RIGHT;
        car->_lightCmd = lights;
    }
}
