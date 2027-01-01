/***************************************************************************
    file      : racecontrol.cpp
    copyright : (C) 2027 OpenSimRacing
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

/** @file
    See racecontrol.h */

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <random>
#include <vector>

#include <robottools.h>
#include <raceman.h>
#include <robot.h>
#include <translation.h>
#include <track.h>

#ifndef CLIENT_SERVER
#include <network.h>
#else
#include <csnetwork.h>
#endif

#include "standardgame.h"
#include "racesituation.h"
#include "racestage.h"
#include "racecontrol.h"

namespace
{

// What is known of each car, by index
struct File
{
    // Limits of the track
    bool out = false;
    double outAt = 0, backAt = -1;  // s
    float outSpeed = 0, slowest = 0, outPlace = 0, outLap = 0;

    // Hazards
    double slowFor = 0, crawlFor = 0, calmFor = 0;  // s
    bool inYellow = false;
    double greenUntil = -1;
    double blueFor = 0;
    bool orangeTold = false, blackTold = false;
    double yellowSpeed = 0;         // m/s, when it came to the flag

    // Start
    float gridX = 0, gridY = 0;
    bool jumped = false, startJudged = false;
    bool dropped = false;           // has lost its place on the formation lap
    double stoppedFor = 0;
    std::vector<float> before;      // m, how far the others were ahead
    int offence = -1;               // index of the car overtaken under a yellow flag
    double offenceAt = 0;
};

std::vector<File> files;
std::vector<tCarElt *> grid;        // in the order of the start
double lightsOut = 0;               // s: no light until the time 0
double greenAt = 0;                 // m before the line, where the leader gets the green light
double toldAt = -10;
bool rowsOfTwo = false;
bool halfway = false;               // on the formation lap
std::mt19937 dice;

const float FormationSpeed = 110 / 3.6f;    // an estimate: the GT3 follow a car which drives so
const float LineUpSpeed = 50 / 3.6f;        // at the last corner, GT World Challenge Europe
const float StartSpeed = 110 / 3.6f;        // out of it: the same
const float Row = 13.0f;                    // m between rows of two: an estimate
const float File1 = 9.0f;                   // m between cars, one behind the other, and more with the speed: the same

float roll(float from, float to)
{
    return std::uniform_real_distribution<float>(from, to)(dice);
}

bool present(const tCarElt *car)
{
    return !(car->_state & RM_CAR_STATE_NO_SIMU) && !(car->_state & RM_CAR_STATE_ELIMINATED);
}

bool isHuman(const tCarElt *car)
{
    return car->_driverType == RM_DRV_HUMAN;
}

float place(const tCarElt *car)
{
    const tTrackSeg *seg = car->_trkPos.seg;

    return seg->lgfromstart + (seg->type == TR_STR ? car->_trkPos.toStart : car->_trkPos.toStart * seg->radius);
}

// From a to b, along the track: between minus and plus half a lap
float ahead(float a, float b)
{
    const float all = ReInfo->track->length;
    float d = b - a;

    if (d > all / 2) d -= all;
    if (d < -all / 2) d += all;
    return d;
}

bool atPits(const tCarElt *car)
{
    const tTrackSeg *seg = RtTrackGetSeg(&const_cast<tCarElt *>(car)->_trkPos);

    return car->_state & RM_CAR_STATE_PIT || (seg && seg->raceInfo & (TR_PIT | TR_PITLANE | TR_SPEEDLIMIT | TR_PITENTRY | TR_PITEXIT))
        || car->_trkPos.seg->raceInfo & (TR_PITENTRY | TR_PITEXIT);
}

// Where the road is wider than its main strip, the border holds the rest of the tarmac, up to the
// white line: flat, and with the very surface of the track. Another tarmac is a run-off area.
float tarmac(const tTrackSeg *seg, int side)
{
    const tTrackSeg *border = seg->side[side];

    if (!border || (border->type2 != TR_LBORDER && border->type2 != TR_RBORDER) || border->style != TR_PLAN
        || border->surface != seg->surface || border->surface->kind != TR_KIND_ASPHALT)
        return 0;
    return border->width;
}

bool racing()
{
    return ReInfo->s->_raceType == RM_TYPE_RACE;
}

void tell(const tCarElt *car, double seconds, bool big, const char *text)
{
    if (isHuman(car))
        ReSituation::self().setRaceMessage(text, seconds, big);
    GfLogInfo("Race control, %s: %s\n", car->_name, text);
}

void penalty(tCarElt *car, int seconds, const char *why)
{
    char msg[128];

    car->_penaltyTime += seconds;
    snprintf(msg, sizeof(msg), GfuiTranslate("%s: +%d s"), GfuiTranslate(why), seconds);
    tell(car, 6, false, msg);
}

// ---------------------------------------------------------------- marshal posts

void setPosts()
{
    tTrack *track = ReInfo->track;
    tTrackLocalInfo &local = track->local;
    std::vector<float> posts;

    for (int i = 0; i < track->graphic.nb_lights; i++)
    {
        tGraphicLightInfo &light = track->graphic.lights[i];

        light.sector = -1;
        if (light.role < GR_TRACKLIGHT_POST_YELLOW || light.role > GR_TRACKLIGHT_POST_WHITE)
            continue;

        // The nearest place on the track
        const float x = (light.topleft.x + light.bottomright.x) / 2, y = (light.topleft.y + light.bottomright.y) / 2;
        float best = 1e9f, where = 0;
        tTrackSeg *seg = track->seg;

        for (int k = 0; k < track->nseg; k++, seg = seg->next)
            for (float part = 0.05f; part < 1.0f; part += 0.1f)
            {
                const float mx[2] = { (seg->vertex[TR_SL].x + seg->vertex[TR_SR].x) / 2, (seg->vertex[TR_EL].x + seg->vertex[TR_ER].x) / 2 };
                const float my[2] = { (seg->vertex[TR_SL].y + seg->vertex[TR_SR].y) / 2, (seg->vertex[TR_EL].y + seg->vertex[TR_ER].y) / 2 };
                const float d = hypotf(mx[0] + part * (mx[1] - mx[0]) - x, my[0] + part * (my[1] - my[0]) - y);

                if (d < best)
                {
                    best = d;
                    where = seg->lgfromstart + part * seg->length;
                }
            }
        posts.push_back(where);
        light.sector = (int)posts.size() - 1;   // for now, which one of them
    }

    std::vector<float> sorted(posts), starts;

    std::sort(sorted.begin(), sorted.end());
    for (float p : sorted)
        if ((starts.empty() || p - starts.back() > 30.0f) && starts.size() < TR_MAX_FLAG_SECTORS)
            starts.push_back(p);
    for (int i = 0; i < track->graphic.nb_lights; i++)
    {
        tGraphicLightInfo &light = track->graphic.lights[i];

        if (light.sector >= 0)
            light.sector = std::max(0, (int)(std::upper_bound(starts.begin(), starts.end(), posts[light.sector] + 0.01f) - starts.begin()) - 1);
    }

    // None, or not enough to watch it all: one each 300 m or so, as on the circuits of the grand prix
    if (starts.size() < 3)
    {
        const int n = std::max(3, std::min((int)TR_MAX_FLAG_SECTORS, (int)(track->length / 300.0f + 0.5f)));

        starts.clear();
        for (int i = 0; i < n; i++)
            starts.push_back(i * track->length / n);
        for (int i = 0; i < track->graphic.nb_lights; i++)
            if (track->graphic.lights[i].sector >= 0)
                track->graphic.lights[i].sector = std::min(n - 1, (int)(posts[track->graphic.lights[i].sector] * n / track->length));
    }

    local.nbFlagSectors = (int)starts.size();
    for (size_t i = 0; i < starts.size(); i++)
    {
        local.flagSector[i] = starts[i];
        local.sectorFlags[i] = 0;
    }
    local.pitExit = 0;
    GfLogInfo("Race control: %d sectors, %d panels\n", local.nbFlagSectors, (int)posts.size());
}

int sectorOf(float where)
{
    const tTrackLocalInfo &local = ReInfo->track->local;
    int i = (int)(std::upper_bound(local.flagSector, local.flagSector + local.nbFlagSectors, where) - local.flagSector) - 1;

    return i < 0 ? local.nbFlagSectors - 1 : i;     // before the first post: watched by the last one
}

// From the post that shows the flag to the next one after the danger
struct Zone
{
    const tCarElt *who;
    float from, length;
    int first, last;    // sectors
    int flag;

    Zone(const tCarElt *c, int f) : who(c), flag(f)
    {
        const tTrackLocalInfo &local = ReInfo->track->local;
        const float all = ReInfo->track->length, where = place(c);

        // The drivers must see the flag at least 100 m before
        last = sectorOf(where);
        first = sectorOf(where >= 100 ? where - 100 : where - 100 + all);
        from = local.flagSector[first];

        float to = local.flagSector[(last + 1) % local.nbFlagSectors];

        length = to - from;
        if (length <= 0)
            length += all;
    }
    bool holds(const tCarElt *car) const
    {
        float d = place(car) - from;

        if (d < 0)
            d += ReInfo->track->length;
        return d < length;
    }
};

void flags(double dt)
{
    tSituation *s = ReInfo->s;
    tTrackLocalInfo &local = ReInfo->track->local;
    std::vector<Zone> zones;
    const double since = s->currentTime - s->_greenTime;

    for (int i = 0; i < local.nbFlagSectors; i++)
        local.sectorFlags[i] = 0;
    for (int i = 0; i < s->_ncars; i++)
        s->cars[i]->_marshalFlags = 0;

    if (s->currentTime < 0)
        return;

    // The exit of the pits
    local.pitExit = s->_formation ? 0 : 1;
    if (local.pitExit && ReInfo->track->pits.type != TR_PIT_NONE && ReInfo->track->pits.pitExit)
        for (int i = 0; i < s->_ncars; i++)
        {
            const float d = ahead(place(s->cars[i]), ReInfo->track->pits.pitExit->lgfromstart);

            if (present(s->cars[i]) && !atPits(s->cars[i]) && d > 0 && d < 250 && s->cars[i]->_speed_x > 10)
                local.pitExit = 2;
        }

    if (!(ReInfo->raceRules.enabled & RmRaceRules::FLAGS) || ReStageActive())
        return;

    // Who is in danger, and where
    for (int i = 0; i < s->_ncars && since > 8.0 && !s->_formation; i++)
    {
        tCarElt *car = s->cars[i];
        File &f = files[car->index];

        if (!present(car) || atPits(car) || car->_state & RM_CAR_STATE_FINISH)
        {
            f.slowFor = f.crawlFor = 0;
            continue;
        }

        const float speed = hypotf(car->_speed_x, car->_speed_y);
        // Stopped, or across the track
        const bool stuck = speed < 4.0f || (speed < 15.0f && fabs(car->_speed_x) < 0.5f * speed);

        f.slowFor = stuck ? f.slowFor + dt : 0;
        f.crawlFor = !stuck && speed < 11.0f ? f.crawlFor + dt : 0;

        const float outside = -std::min(car->_trkPos.toLeft, car->_trkPos.toRight);

        if (f.slowFor > 1.0 && outside < 15.0f)
            zones.push_back(Zone(car, outside < car->_dimension_y / 2 ? RM_FLAG_DOUBLE_YELLOW : RM_FLAG_YELLOW));
        else if (f.crawlFor > 3.0 && outside < 0)
            zones.push_back(Zone(car, RM_FLAG_WHITE));
    }

    // The posts
    for (const Zone &z : zones)
        for (int k = z.first; ; k = (k + 1) % local.nbFlagSectors)
        {
            local.sectorFlags[k] |= z.flag;
            if (k == z.last)
                break;
        }
    for (int k = 0; k < local.nbFlagSectors; k++)
        if (local.sectorFlags[k] & (RM_FLAG_YELLOW | RM_FLAG_DOUBLE_YELLOW))
        {
            int &next = local.sectorFlags[(k + 1) % local.nbFlagSectors];

            local.sectorFlags[k] &= ~RM_FLAG_WHITE;
            if (!(next & (RM_FLAG_YELLOW | RM_FLAG_DOUBLE_YELLOW)))
                next |= RM_FLAG_GREEN;
        }

    for (int i = 0; i < s->_ncars; i++)
    {
        tCarElt *car = s->cars[i];
        File &f = files[car->index];

        if (car->_state & RM_CAR_STATE_ELIMINATED)
        {
            car->_marshalFlags = RM_FLAG_BLACK;
            continue;
        }
        if (racing() && car->_state & RM_CAR_STATE_FINISH)
        {
            car->_marshalFlags = RM_FLAG_CHEQUERED;
            continue;
        }
        if (!present(car) || s->_formation)
            continue;

        for (const Zone &z : zones)
            if (z.who != car && z.holds(car))
                car->_marshalFlags |= z.flag;
        if (car->_marshalFlags & RM_FLAG_DOUBLE_YELLOW)
            car->_marshalFlags &= ~RM_FLAG_YELLOW;

        const bool yellow = car->_marshalFlags & (RM_FLAG_YELLOW | RM_FLAG_DOUBLE_YELLOW);

        if (yellow)
            car->_marshalFlags &= ~RM_FLAG_WHITE;
        if (yellow && !f.inYellow)
            f.yellowSpeed = car->_speed_x;
        if (!yellow && f.inYellow)
            f.greenUntil = s->currentTime + 3;
        f.inYellow = yellow;
        if (racing() && s->_startType && since < 5)
            f.greenUntil = std::max(f.greenUntil, s->_greenTime + 5);
        if (!yellow && s->currentTime < f.greenUntil)
            car->_marshalFlags |= RM_FLAG_GREEN;

        // About to be lapped: 1.2 s behind, as in Formula 1
        bool blue = false;

        for (int j = 0; j < s->_ncars && racing() && !atPits(car); j++)
        {
            const tCarElt *other = s->cars[j];
            const float d = ahead(place(other), place(car));

            if (other != car && present(other) && !atPits(other) && !(other->_state & RM_CAR_STATE_FINISH) && car->_laps > 0
                && other->_distRaced - car->_distRaced > ReInfo->track->length / 2
                && d > 0 && d < std::max(10.0f, 1.2f * other->_speed_x))
                blue = true;
        }
        if (blue)
        {
            const int k = sectorOf(place(car));

            car->_marshalFlags |= RM_FLAG_BLUE;
            local.sectorFlags[k] |= RM_FLAG_BLUE;
            f.blueFor += dt;
            f.calmFor = 0;
            if (isHuman(car) && f.blueFor > 20)
            {
                f.blueFor = 0;
                penalty(car, 5, "Blue flag ignored");
            }
        }
        else if ((f.calmFor += dt) > 5)
            f.blueFor = 0;

        if (racing() && s->_maxDammage > 0 && car->_dammage > 0.7f * s->_maxDammage)
        {
            car->_marshalFlags |= RM_FLAG_ORANGE;
            if (!f.orangeTold)
                tell(car, 6, false, GfuiTranslate("Damaged car: stop at the pits"));
            f.orangeTold = true;
        }
        else
            f.orangeTold = false;
        if (racing() && car->_trackLimits >= 3)
            car->_marshalFlags |= RM_FLAG_WARNING;
    }

    // Overtaking under a yellow flag
    for (int i = 0; i < s->_ncars; i++)
    {
        tCarElt *car = s->cars[i];
        File &f = files[car->index];

        if (!isHuman(car) || !racing())
            continue;
        for (int j = 0; j < s->_ncars; j++)
        {
            const tCarElt *other = s->cars[j];

            if (other == car)
                continue;

            const float d = ahead(place(car), place(other));
            float &was = f.before[other->index];

            // Not the ones in trouble, nor the ones at the pits
            if (f.inYellow && was > 1 && was < 60 && d < -2 && d > -60 && present(other) && !atPits(other) && !atPits(car)
                && other->_speed_x > 0.6f * car->_speed_x && other->_speed_x > 11 && f.offence < 0)
            {
                f.offence = other->index;
                f.offenceAt = s->currentTime;
                tell(car, 5, false, GfuiTranslate("Overtaking under a yellow flag: give the place back"));
            }
            if (f.offence == other->index)
            {
                if (d > 1 || !present(other))
                    f.offence = -1;
                else if (s->currentTime - f.offenceAt > 12)
                {
                    f.offence = -1;
                    penalty(car, 10, "Overtaking under a yellow flag");
                }
            }
            if (d > 1 || d < -2)
                was = d;
        }
    }
}

// ---------------------------------------------------------------- formation lap

// Cars which still have their place, in order
std::vector<tCarElt *> queue()
{
    std::vector<tCarElt *> cars;

    for (tCarElt *car : grid)
        if (present(car) && !files[car->index].dropped)
            cars.push_back(car);
    return cars;
}

float wetness()
{
    return std::min(1.0f, std::max(0.0f, (float)ReInfo->track->local.wetness));
}

// How much faster than the one in front, this far from the place behind it: soft brakes must be enough
float closing(float d)
{
    return d <= 0 ? 0.35f * d : std::min(0.35f * d, sqrtf(2 * (1.6f - 0.8f * wetness()) * d));
}

// Steady speed on a slope, with enough grip for everybody
void holdSpeed(tCarElt *car, float speed)
{
    const float miss = speed - car->_speed_x;
    float accel = 0, brake = 0;

    if (miss > -0.3f)
        accel = std::min(0.7f, std::max(0.0f, 0.12f + 0.18f * miss + 0.004f * car->_speed_x));
    else if (miss < -0.6f)
        brake = std::min(0.6f - 0.2f * wetness(), -0.15f * (miss + 0.6f));
    if (speed < 0.5f)
    {
        accel = 0;
        brake = 0.5f;
    }

    // Wheels that spin
    float fastest = 0;

    for (int i = 0; i < 4; i++)
        fastest = std::max(fastest, car->_wheelSpinVel(i) * car->_wheelRadius(i));
    if (fastest > car->_speed_x * 1.08f + 1.5f)
        accel *= 0.3f;

    car->_accelCmd = accel;
    car->_brakeCmd = brake;
    car->ctrl.brakeFrontLeftCmd = car->ctrl.brakeFrontRightCmd = car->ctrl.brakeRearLeftCmd = car->ctrl.brakeRearRightCmd = brake;
    car->ctrl.singleWheelBrakeMode = 0;
    car->ctrl.ebrakeCmd = 0;
}

void changeGear(tCarElt *car)
{
    const float red = car->_enginerpmRedLine;
    int gear = car->_gear;

    if (gear < 1)
        gear = 1;
    else if (car->_enginerpm > 0.62f * red && gear < car->_gearNb - 1 && car->_speed_x > 4)
        gear++;
    else if (gear > 1)
    {
        const float below = car->_speed_x / car->_wheelRadius(2) * car->_gearRatio[gear - 1 + car->_gearOffset];

        if (car->_enginerpm < 0.30f * red && below < 0.60f * red)
            gear--;
    }
    car->_gearCmd = gear;
    car->_clutchCmd = gear == 1 && car->_speed_x < 5 ? 0.55f * (1 - car->_speed_x / 5) : 0;
}

// Fastest speed allowed by the corners ahead
float cornerSpeed(const tCarElt *car)
{
    const tTrackSeg *seg = car->_trkPos.seg;
    const float grip = 4.5f * (1 - 0.45f * wetness());   // m/s2, far from the limit
    float speed = 1000, d = -(seg->type == TR_STR ? car->_trkPos.toStart : car->_trkPos.toStart * seg->radius);

    while (d < 200)
    {
        if (seg->type != TR_STR)
        {
            const float v = sqrtf(grip * std::max(12.0f, seg->radius));

            speed = std::min(speed, sqrtf(v * v + 2 * 2.0f * std::max(0.0f, d - 5)));
        }
        d += seg->length;
        seg = seg->next;
    }
    return speed;
}

// To a place d metres ahead, this far on the left of the middle
void steerTo(tCarElt *car, float d, float left)
{
    tTrkLocPos p = car->_trkPos;
    float to = d + (p.seg->type == TR_STR ? p.toStart : p.toStart * p.seg->radius);
    tdble x, y;

    while (to > p.seg->length)
    {
        to -= p.seg->length;
        p.seg = p.seg->next;
    }
    p.type = TR_LPOS_MAIN;
    p.toStart = p.seg->type == TR_STR ? to : to / p.seg->radius;
    p.toMiddle = left;
    RtTrackLocal2Global(&p, &x, &y, TR_TOMIDDLE);

    float angle = atan2f(y - car->_pos_Y, x - car->_pos_X) - car->_yaw;
    const float base = std::max(1.5f, (float)(car->priv.wheel[0].relPos.x - car->priv.wheel[2].relPos.x));

    NORM_PI_PI(angle);
    car->_steerCmd = std::max(-1.0f, std::min(1.0f, atanf(2 * base * sinf(angle) / d) / (float)car->_steerLock));
}

float leaderLeft(const std::vector<tCarElt *> &cars)
{
    const float where = place(cars[0]);

    return ReInfo->track->length - where;
}

void followFormation(tCarElt *car)
{
    const std::vector<tCarElt *> cars = queue();
    const float width = car->_trkPos.seg->width;
    size_t rank = 0;

    while (rank < cars.size() && cars[rank] != car)
        rank++;

    float speed = cornerSpeed(car);
    float side = 0;

    if (rank >= cars.size())        // has lost its place: behind everybody
        speed = std::min(speed, 0.7f * FormationSpeed);
    else
    {
        // Those of the grid: the sides they start from
        const float right = files[car->index].gridX;    // see ReControlBegin
        const tCarElt *front = rank ? cars[rank - 1] : NULL;
        float gap = File1 + 0.35f * car->_speed_x;

        if (rowsOfTwo)
        {
            side = (right > 0 ? -1 : 1) * std::min(0.23f * width, 2.7f);
            if (rank >= 2)
                front = cars[rank - 2];
            gap = Row;
        }
        if (front)
        {
            const float d = ahead(place(car), place(front)), room = std::max(0.0f, d - 7);

            speed = std::min(speed, std::max(0.0f, front->_speed_x + closing(d - gap)));
            // And it may stop at once
            speed = std::min(speed, sqrtf(front->_speed_x * front->_speed_x + 2 * (2.0f - 0.8f * wetness()) * room));
            speed = std::min(speed, FormationSpeed + 12 - 8 * wetness());
            // Level with the other one of the row, a little behind
            if (rowsOfTwo && rank % 2)
                speed = std::min(speed, std::max(0.0f, cars[rank - 1]->_speed_x + 0.5f * (ahead(place(car), place(cars[rank - 1])) - 3.0f)));
        }
        else
        {
            const float left = leaderLeft(cars);

            speed = std::min(speed, FormationSpeed);
            // Everybody closes up, then the leader speeds up to the line
            if (rowsOfTwo)
            {
                const float length = ahead(place(cars.back()), place(car)), planned = Row * (cars.size() / 2);

                if (left > 250)
                    speed = std::min(speed, length > planned + 40 || left < 450 ? LineUpSpeed : LineUpSpeed + 6);
                else
                    speed = std::min(speed, LineUpSpeed + (StartSpeed - LineUpSpeed) * (250 - left) / 200);
            }
        }
    }

    // Somebody in the way: around it, slowly
    for (int i = 0; i < ReInfo->s->_ncars; i++)
    {
        const tCarElt *other = ReInfo->s->cars[i];
        const float d = ahead(place(car), place(other));

        if (other == car || !present(other) || !files[other->index].dropped || d < -4 || d > 70
            || fabs(other->_trkPos.toMiddle) > width / 2 + 2)
            continue;
        side = (other->_trkPos.toMiddle > 0 ? -1 : 1) * 0.3f * width;
        speed = std::min(speed, std::max(50 / 3.6f, other->_speed_x));
    }

    steerTo(car, 9 + 0.55f * car->_speed_x, side);
    holdSpeed(car, speed);
    changeGear(car);
}

void green()
{
    tSituation *s = ReInfo->s;

    s->_formation = 0;
    s->_greenTime = s->currentTime;
    if (s->_totTime > 0)
        s->_totTime += s->currentTime;
    for (int i = 0; i < s->_ncars; i++)
    {
        tCarElt *car = s->cars[i];
        tReCarInfo &info = ReInfo->_reCarInfo[car->index];

        GfLogInfo("  %s: %.0f m before the line, %.1f m from the middle, %.0f km/h, damage %d\n", car->_name,
                   ahead(place(car), 0), car->_trkPos.toMiddle, car->_speed_x * 3.6f, car->_dammage);
        car->_laps = 0;
        car->_curTime = 0;
        car->_curLapTime = 0;
        car->_commitBestLapTime = true;
        info.sTime = s->currentTime;
        info.lapFlag = 0;
        // He did not wait: this is not one more lap to drive
        if (place(car) < ReInfo->track->length / 4)
        {
            car->_laps = 1;
            car->_remainingLaps--;
            if (!files[car->index].startJudged)
                penalty(car, 5, "Start too early");
            files[car->index].startJudged = true;
        }
    }
    ReSituation::self().setRaceMessage(GfuiTranslate("Green! Go!"), 2, true);
    GfLogInfo("Race control: green light at %.1f s\n", s->currentTime);
}

void formation(double dt)
{
    tSituation *s = ReInfo->s;
    std::vector<tCarElt *> cars = queue();

    for (size_t i = 0; i < cars.size(); i++)
    {
        tCarElt *car = cars[i];
        File &f = files[car->index];
        // Stopped behind another one: not its fault
        const bool blocked = i && ahead(place(car), place(cars[i - 1])) < 40 && ahead(place(car), place(cars[i - 1])) > 0;
        const bool lost = car->_speed_x < 3 || std::min(car->_trkPos.toLeft, car->_trkPos.toRight) < -2;

        f.stoppedFor = lost && !blocked && s->currentTime > 15 ? f.stoppedFor + dt : 0;
        if (f.stoppedFor > 7)
        {
            f.dropped = true;
            tell(car, 5, false, GfuiTranslate("Too slow: you start from the last place"));
            break;      // The next one is the leader now: let it go
        }
    }
    cars = queue();
    if (cars.empty())
    {
        green();
        return;
    }

    const float left = leaderLeft(cars), all = ReInfo->track->length;

    halfway = halfway || (left > 0.3f * all && left < 0.7f * all);

    const bool away = halfway && left < 0.5f * all;

    rowsOfTwo = away && left < std::min(900.0f + 30.0f * cars.size(), 0.45f * all);
    if (away && left < greenAt)
    {
        green();
        return;
    }

    // What the player has to do
    if (s->currentTime - toldAt < 0.4)
        return;
    toldAt = s->currentTime;
    for (const tCarElt *car : grid)
        if (isHuman(car) && present(car) && files[car->index].dropped)
            ReSituation::self().setRaceMessage(GfuiTranslate("Catch up with the field: you start last"), 1);
    for (size_t i = 0; i < cars.size(); i++)
    {
        char msg[160];
        const tCarElt *car = cars[i];

        if (!isHuman(car))
            continue;
        if (!i)
            snprintf(msg, sizeof(msg), GfuiTranslate(rowsOfTwo ? "You lead: %.0f km/h, green light soon" : "Formation lap, you lead: %.0f km/h"),
                     3.6f * (rowsOfTwo ? (left > 250 ? LineUpSpeed : StartSpeed) : FormationSpeed));
        else
        {
            const size_t front = rowsOfTwo && i >= 2 ? i - 2 : i - 1;
            const float d = ahead(place(car), place(cars[front]));
            bool passed = false;

            for (size_t k = 0; k < front + 1; k++)
                passed = passed || ahead(place(car), place(cars[k])) < -3;
            if (passed)
                snprintf(msg, sizeof(msg), "%s", GfuiTranslate("Do not overtake: take your place again"));
            else
                snprintf(msg, sizeof(msg), GfuiTranslate(rowsOfTwo ? "Rows of two, %s: %s %.0f m ahead" : "Formation lap%s: follow %s, %.0f m ahead"),
                         rowsOfTwo ? GfuiTranslate(files[car->index].gridX > 0 ? "on the right" : "on the left") : "", cars[front]->_name, d);
        }
        ReSituation::self().setRaceMessage(msg, 1);
    }
}

// No faster than this, with the wheel left to the robot
void limit(tCarElt *car, float speed)
{
    const float over = car->_speed_x - speed;

    if (over > -1)
        car->_accelCmd = std::min((float)car->_accelCmd, std::max(0.0f, -0.3f * over));
    if (over > 2)
    {
        const float brake = std::min(0.4f, 0.05f * (over - 2));

        car->_brakeCmd = std::max((float)car->_brakeCmd, brake);
    }
}

} // namespace

// ----------------------------------------------------------------

double ReControlBegin()
{
    tSituation *s = ReInfo->s;
    const char *type = GfParmGetStr(ReInfo->params, ReInfo->_reRaceName, RM_ATTR_START_TYPE, RM_VAL_START_COUNTDOWN);

    dice.seed((unsigned)time(NULL));
    files.assign(s->_ncars, File());
    grid.assign(s->cars, s->cars + s->_ncars);
    for (tCarElt *car : grid)
    {
        File &f = files[car->index];

        f.before.assign(s->_ncars, 0);
        f.gridX = car->_trkPos.toMiddle < 0 ? 1 : -1;   // the side: 1 on the right
        car->_marshalFlags = 0;
        car->_trackLimits = 0;
        car->_penaltyTime = 0;
    }
    setPosts();

    s->_startType = RM_START_COUNTDOWN;
    s->_startLights = 0;
    s->_formation = 0;
    s->_greenTime = 0;
    rowsOfTwo = halfway = false;
    toldAt = -10;

    // Neither rally nor network: all the computers must agree
    if (!racing() || ReStageActive() || NetGetNetwork())
        return -2;
    if (!strcmp(type, RM_VAL_START_LIGHTS))
    {
        s->_startType = RM_START_LIGHTS;
        // One more light each second. Then the director waits, nobody knows how long: an estimate
        lightsOut = roll(0.5f, 3.0f);
        return -(2 + 5 + lightsOut);
    }
    if (!strcmp(type, RM_VAL_START_ROLLING) && ReInfo->track->length > 1000)
    {
        s->_startType = RM_START_ROLLING;
        s->_formation = 1;
        greenAt = roll(20, 90);
        // Side by side from the first row
        for (size_t i = 1; i < grid.size(); i += 2)
            if (files[grid[i]->index].gridX == files[grid[i - 1]->index].gridX)
                files[grid[i]->index].gridX = -files[grid[i - 1]->index].gridX;
        return -3;
    }
    return -2;
}

bool ReControlFormation()
{
    return ReInfo->s->_formation != 0;
}

void ReControlStep(double dt)
{
    tSituation *s = ReInfo->s;

    if ((int)files.size() != s->_ncars)
        return;

    if (s->_startType == RM_START_LIGHTS)
    {
        int lights = 0;

        if (s->currentTime < 0)
            lights = std::max(0, std::min(5, (int)floor(s->currentTime + 5 + lightsOut) + 1));
        if (lights != s->_startLights)
            GfLogInfo("Race control: %d red lights at %.3f s\n", lights, s->currentTime);
        s->_startLights = lights;
    }
    if (s->_formation && s->currentTime >= 0)
        formation(dt);
    flags(dt);
}

void ReControlDrive(tCarElt *car)
{
    tSituation *s = ReInfo->s;

    if ((int)files.size() != s->_ncars || car->_networkPlayer)
        return;
    File &f = files[car->index];

    if (isHuman(car))
    {
        // The car must not creep while he waits for the lights
        if (s->_startType == RM_START_LIGHTS && s->currentTime < 0 && car->_accelCmd < 0.05f)
            car->_brakeCmd = std::max((float)car->_brakeCmd, 0.4f);
        return;
    }
    if (s->currentTime < 0)
    {
        car->_brakeCmd = 1;
        car->_clutchCmd = 1;
        car->ctrl.singleWheelBrakeMode = 0;
        return;
    }
    if (s->_formation)
    {
        followFormation(car);
        return;
    }

    // Green, but nobody overtakes before the line
    if (s->_startType == RM_START_ROLLING && car->_laps == 0)
    {
        for (const tCarElt *other : grid)
        {
            if (other == car)
                break;
            const float d = ahead(place(car), place(other));

            if (present(other) && !files[other->index].dropped && other->_laps == 0 && d > 0 && d < 25 && other->_speed_x > 8)
                limit(car, other->_speed_x + 0.4f * (d - 5));
        }
        return;
    }

    if (f.inYellow)
    {
        // Appendix H: reduce your speed ; double: significantly, and be ready to stop. How much is an estimate
        const bool twice = car->_marshalFlags & RM_FLAG_DOUBLE_YELLOW;

        limit(car, std::max(22.0f, (float)f.yellowSpeed * (twice ? 0.6f : 0.85f)));
        for (int i = 0; i < s->_ncars; i++)
        {
            const tCarElt *other = s->cars[i];
            const float d = ahead(place(car), place(other));

            if (other != car && present(other) && !atPits(other) && d > 0 && d < 10 + 0.5f * car->_speed_x && other->_speed_x > 11)
                limit(car, other->_speed_x + 0.3f * (d - 8));
        }
    }
    else if (car->_marshalFlags & RM_FLAG_BLUE && fabs(car->_steerCmd) < 0.1f)
        car->_accelCmd = std::min((float)car->_accelCmd, 0.7f);
}

void ReControlCar(tCarElt *car)
{
    tSituation *s = ReInfo->s;

    if ((int)files.size() != s->_ncars)
        return;
    File &f = files[car->index];

    // The lights: 30 cm are enough for the sensors of the grid
    if (s->_startType == RM_START_LIGHTS && s->currentTime < 0 && s->_startLights > 0)
    {
        if (!f.jumped && !f.gridY)
        {
            f.gridX = car->_pos_X;
            f.gridY = car->_pos_Y;
        }
        else if (!f.jumped && hypotf(car->_pos_X - f.gridX, car->_pos_Y - f.gridY) > 0.3f)
        {
            f.jumped = true;
            penalty(car, 5, "Jump start");
        }
        return;
    }

    if (ReStageActive() || s->currentTime < 0 || !present(car) || car->_state & RM_CAR_STATE_FINISH)
        return;

    const int rules = ReInfo->raceRules.enabled;
    const float left = car->_trkPos.toLeft + tarmac(car->_trkPos.seg, TR_SIDE_LFT);
    const float right = car->_trkPos.toRight + tarmac(car->_trkPos.seg, TR_SIDE_RGT), half = car->_dimension_y / 2;
    const bool out = std::min(left, right) < -half - 0.1f;     // the four wheels over the white line

    if (out && !f.out)
    {
        f.out = !atPits(car);
        f.outAt = s->currentTime;
        f.outSpeed = f.slowest = hypotf(car->_speed_x, car->_speed_y);
        f.outPlace = place(car);
        f.outLap = car->_laps;
        f.backAt = -1;
    }
    if (!f.out)
        return;
    f.slowest = std::min(f.slowest, hypotf(car->_speed_x, car->_speed_y));
    if (out)
    {
        f.backAt = -1;
        return;
    }
    // Once he is back for good: what he lost in the gravel shows a little later
    if (f.backAt < 0)
        f.backAt = s->currentTime;
    if (s->currentTime - f.backAt < 1.5)
        return;

    // Did he gain by it?
    const double spent = s->currentTime - f.outAt;
    const float driven = ahead(f.outPlace, place(car));
    double lost = 0;

    f.out = false;
    if (atPits(car) || f.outSpeed < 10 || f.backAt - f.outAt < 0.15)
        return;
    if (car->_bestLapTime > 0 && car->_laps == (int)f.outLap && driven > 5)
    {
        // Against his own best lap, at the same place
        const int a = std::max(0, std::min(car->_trackPositionCount - 1, (int)f.outPlace));
        const int b = std::max(0, std::min(car->_trackPositionCount - 1, (int)place(car)));
        const double usual = car->_bestLapTimeAtTrackPosition[b] - car->_bestLapTimeAtTrackPosition[a];

        if (usual > 0.05)
            lost = spent - usual;
    }

    const bool slower = lost > 0.3 || f.slowest < 0.7f * f.outSpeed || driven < 0;

    if (slower)
    {
        if (isHuman(car) && rules & RmRaceRules::CORNER_CUTTING_TIME_PENALTY && spent > 0.5)
            tell(car, 3, false, GfuiTranslate("Off the track, but no time gained: no penalty"));
        return;
    }

    char msg[128] = "";

    if (rules & RmRaceRules::CORNER_CUTTING_TIME_INVALIDATE && car->_commitBestLapTime)
    {
        car->_commitBestLapTime = false;
        snprintf(msg, sizeof(msg), "%s", GfuiTranslate("Track limits: this lap does not count"));
    }
    if (racing() && rules & RmRaceRules::CORNER_CUTTING_TIME_PENALTY && !(car->_disabledPenalties & (1 << RM_PENALTY_SLOWDOWN)))
    {
        // Three warnings, the third one with the black and white flag, then 5 s each time
        if (++car->_trackLimits > 3)
        {
            penalty(car, 5, "Track limits");
            return;
        }
        snprintf(msg, sizeof(msg), GfuiTranslate("Track limits: warning %d of 3"), car->_trackLimits);
    }
    if (msg[0])
        tell(car, 4, false, msg);
}

void ReControlLine(tCarElt *car)
{
    tSituation *s = ReInfo->s;

    if (s->_startType != RM_START_ROLLING || s->_formation || (int)files.size() != s->_ncars || car->_laps != 1)
        return;
    File &f = files[car->index];

    if (f.startJudged)
        return;
    f.startJudged = true;
    if (!isHuman(car))
        return;
    for (const tCarElt *other : grid)
    {
        if (other == car)
            break;
        // The one beside him may be a little behind
        if (present(other) && !files[other->index].dropped && other->_laps == 0 && other->_speed_x > 0.6f * car->_speed_x
            && ahead(place(other), place(car)) > 4)
        {
            penalty(car, 5, "Overtaking before the line");
            return;
        }
    }
}

void ReControlResults()
{
    tSituation *s = ReInfo->s;

    if (!racing() || ReStageActive() || (int)files.size() != s->_ncars)
        return;

    bool any = false;
    int n = 0;

    for (int i = 0; i < s->_ncars; i++)
    {
        tCarElt *car = s->cars[i];

        any = any || car->_penaltyTime > 0;
        if (car->_state & RM_CAR_STATE_FINISH && !(car->_state & RM_CAR_STATE_DNF) && i == n)
            n++;
    }
    if (!any)
        return;
    for (int i = 0; i < s->_ncars; i++)
    {
        s->cars[i]->_curTime += s->cars[i]->_penaltyTime;
        s->cars[i]->_penaltyTime = 0;
    }
    std::stable_sort(s->cars, s->cars + n, [](const tCarElt *a, const tCarElt *b)
    {
        return a->_laps != b->_laps ? a->_laps > b->_laps : a->_curTime < b->_curTime;
    });
    for (int i = 0; i < n; i++)
    {
        tCarElt *car = s->cars[i];

        car->_pos = i + 1;
        car->_lapsBehindLeader = s->cars[0]->_laps - car->_laps;
        car->_timeBehindLeader = i ? car->_curTime - s->cars[0]->_curTime : 0;
        car->_timeBehindPrev = i ? car->_curTime - s->cars[i - 1]->_curTime : 0;
    }
}
