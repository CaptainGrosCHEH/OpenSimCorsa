/***************************************************************************
    hybrid.cpp -- electric motor and battery of hybrid cars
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
#include <cstring>
#include "sim.h"

static const char *Section = "Hybrid";

void SimHybridConfig(tCar *car)
{
    void *h = car->params;
    tHybrid *y = &(car->hybrid);
    tPrivCar *priv = &(car->carElt->priv);
    const auto num = [&](const char *key, tdble def) { return GfParmGetNum(h, Section, key, (char*)NULL, def); };

    memset(y, 0, sizeof(*y));
    priv->hybrid = 0;
    priv->motorSpeed = priv->motorLoad = 0.0f;
    priv->charge = priv->energyLap = priv->energyBack = priv->electricPower = 0.0f;

    y->power = 1000.0f * num("motor power", 0.0f);
    if (y->power <= 0.0f)
        return;

    const char *place = GfParmGetStr(h, Section, "motor", "rear");

    y->place = !strcmp(place, "front") ? tHybrid::Front : !strcmp(place, "gearbox") ? tHybrid::Gearbox : tHybrid::Rear;
    y->recovery = 1000.0f * num("recovery power", y->power / 1000.0f);
    y->lift = 1000.0f * num("lift recovery", 0.0f);
    y->ratio = MAX(0.01f, num("motor ratio", y->place == tHybrid::Gearbox ? 1.0f : 8.0f));
    y->maxRads = num("motor max speed", 25000.0f / 9.549f);
    // Without a figure: full power from a quarter of the highest speed
    y->torque = num("motor torque", 4.0f * y->power / y->maxRads);
    y->efficiency = MAX(0.1f, MIN(1.0f, num("motor efficiency", 0.95f)));
    y->batteryEfficiency = MAX(0.1f, MIN(1.0f, num("battery efficiency", 0.97f)));
    y->minSpeed = num("min speed", 0.0f);
    y->capacity = MAX(1000.0f, 3.6e6f * num("battery capacity", 1.35f));
    y->reserve = MAX(0.0f, MIN(0.9f, num("battery reserve", 0.10f)));
    y->perLap = 1.0e6f * num("energy per lap", 0.0f);
    y->totalPower = 1000.0f * num("total power", 0.0f);
    y->brakes = strcmp(GfParmGetStr(h, Section, "brake recovery", "yes"), "no") != 0;
    y->pits = strcmp(GfParmGetStr(h, Section, "electric pits", "yes"), "no") != 0;
    y->energy = y->capacity * MAX(0.0f, MIN(1.0f, num("start charge", 0.80f)));
    y->lap = -1;

    priv->hybrid = 1;
    priv->charge = (float)(y->energy / y->capacity);
    GfLogInfo("%s: hybrid, motor %s, %.0f kW (%.0f kW back), %.0f N.m x %.2f, from %.0f km/h, battery %.2f kWh\n", car->carElt->_carName, place,
              y->power / 1000.0f, y->recovery / 1000.0f, y->torque, y->ratio, y->minSpeed * 3.6f, y->capacity / 3.6e6f);
}

static bool inPits(const tCar *car)
{
    int nb = 0;

    for (int i = 0; i < 4; i++)
        nb += (car->wheel[i].trkPos.seg->raceInfo & TR_SPEEDLIMIT) && car->wheel[i].trkPos.seg->type2 != TR_MAIN;
    return nb >= 2;
}

// Wheels that the motor turns
static bool moved(const tCar *car, int i)
{
    switch (car->hybrid.place)
    {
    case tHybrid::Front: return i < 2;
    case tHybrid::Rear: return i >= 2;
    case tHybrid::Gearbox: return car->transmission.type == TRANS_4WD || (car->transmission.type == TRANS_RWD ? i >= 2 : i < 2);
    default: return false;
    }
}

bool SimHybridDrives(const tCar *car, int wheel)
{
    return car->hybrid.push > 1000.0f && moved(car, wheel);
}

tdble SimHybridEnginePower(const tCar *car)
{
    return car->hybrid.place == tHybrid::None || car->hybrid.totalPower <= 0.0f ? -1.0f
        : MAX(0.0f, car->hybrid.totalPower - MAX(0.0f, car->hybrid.push));
}

// The engine is stopped in the pit lane, and started again at its end or when the battery is empty
static void chooseEngine(tCar *car)
{
    tHybrid *y = &(car->hybrid);
    const bool electric = y->pits && inPits(car) && y->energy > (y->engineOff ? 0.005 : 0.03) * y->capacity
        && !SimFormation && !(car->carElt->_state & (RM_CAR_STATE_BROKEN | RM_CAR_STATE_ELIMINATED));

    if (electric)
        y->starting = 0.35f;    // s, estimate
    else if (y->starting > 0.0f)
        y->starting -= SimDeltaTime;
    y->engineOff = electric || y->starting > 0.0f;
}

void SimHybridUpdate(tCar *car)
{
    tHybrid *y = &(car->hybrid);

    if (y->place == tHybrid::None)
        return;

    tPrivCar *priv = &(car->carElt->priv);
    const int gear = car->transmission.gearbox.gear;
    const tdble v = fabs(car->DynGC.vel.x);

    chooseEngine(car);
    if (y->lap != car->carElt->_laps)
    {
        y->lap = car->carElt->_laps;
        y->used = y->back = 0.0;
    }

    // Speed of the motor, and the torque that each of its N.m gives to all its wheels together
    tdble turning = 0.0f, braked = 0.0f;
    int nb = 0;

    for (int i = 0; i < 4; i++)
    {
        car->wheel[i].brake.electric = 0.0f;
        if (moved(car, i))
        {
            turning += fabs(car->wheel[i].spinVel);
            braked += car->wheel[i].brake.Tq * fabs(car->wheel[i].spinVel);
            nb++;
        }
    }
    turning /= MAX(1, nb);

    const tdble gearing = y->place == tHybrid::Gearbox ? fabs(car->transmission.curOverallRatio) * y->ratio : y->ratio;
    const tdble rads = turning * gearing;
    const bool linked = gear != 0 && gearing > 0.0f && rads < y->maxRads;
    const double room = y->capacity - y->energy;

    y->push = y->boxTq = 0.0f;

    // Push. The battery rests below its reserve, as in the 499P Modificata, until the brakes have charged it a little.
    const double charge = y->energy / y->capacity;

    if (charge < y->reserve)
        y->resting = true;
    else if (charge > y->reserve + 0.05f)
        y->resting = false;

    tdble ask = car->ctrl->accelCmd;

    if (car->ctrl->tcs > 0)
        ask *= car->tcsFactor;
    if (!y->engineOff)
    {
        // Little by little above the limit of speed: no step for the driver
        if (y->minSpeed > 0.0f)
            ask *= MAX(0.0f, MIN(1.0f, (v - y->minSpeed) / 2.0f));
        if (y->resting || (y->perLap > 0.0f && y->used >= y->perLap) || car->engine.timeInLimiter > 0.0f || gear < 0)
            ask = 0.0f;
    }
    if (y->energy <= 0.0 || car->ctrl->brakeCmd > 0.05f)
        ask = 0.0f;

    tdble electric = 0.0f;  // W, out of the battery
    tdble torque = 0.0f;    // N.m of the motor

    if (linked && ask > 0.01f)
    {
        const tdble most = y->power * y->efficiency;

        torque = MIN(ask * y->torque, ask * most / MAX(1.0f, rads));
        electric = torque * rads / y->efficiency;
        y->push = torque * rads;
        y->energy -= electric / y->batteryEfficiency * SimDeltaTime;
        y->used += electric * SimDeltaTime;
    }
    else if (linked && y->brakes && car->ctrl->brakeCmd > 0.02f && braked > 0.0f && room > 0.0)
    {
        // The pedal asks for a torque, and gets it whole: the motor does a part of it, and the discs the rest. Nothing at
        // walking pace, where a motor cannot hold a car.
        const tdble slow = MAX(0.0f, MIN(1.0f, (v - 4.0f) / 6.0f));
        const tdble most = MIN(MIN(y->recovery / y->efficiency, y->torque * rads), (tdble)(room / SimDeltaTime));
        const tdble taken = MIN(0.95f * braked, most) * slow;

        for (int i = 0; i < 4; i++)
            if (moved(car, i))
                car->wheel[i].brake.electric = taken / braked;
        electric = -taken * y->efficiency;
    }
    else if (linked && y->lift > 0.0f && !y->engineOff && car->ctrl->accelCmd < 0.02f && room > 0.0)
    {
        const tdble slow = MAX(0.0f, MIN(1.0f, (v - 8.0f) / 8.0f));

        torque = -slow * MIN(y->torque, y->lift / y->efficiency / MAX(1.0f, rads));
        electric = torque * rads * y->efficiency;
    }
    if (electric < 0.0f)
    {
        y->energy -= electric * y->batteryEfficiency * SimDeltaTime;
        y->back -= electric * SimDeltaTime;
    }
    y->energy = MAX(0.0, MIN((double)y->capacity, y->energy));

    if (torque != 0.0f)
    {
        if (y->place == tHybrid::Gearbox)
            y->boxTq = torque * y->ratio;   // the gearbox knows which way to turn
        else
            for (int i = 0; i < 4; i++)
                if (moved(car, i))
                    // What the ground takes from the wheel, less what the motor gives
                    car->wheel[i].feedBack.Tq -= torque * y->ratio / nb * (gear < 0 ? -1.0f : 1.0f);
    }

    priv->motorSpeed = linked ? rads / 6.2831853f : 0.0f;
    priv->motorLoad = MIN(1.0f, fabs(priv->electricPower) * 1000.0f / y->power);
    priv->hybrid = y->engineOff && y->starting > 0.3f ? 2 : 1;
    priv->charge = (float)(y->energy / y->capacity);
    priv->energyLap = (float)(y->used / 1.0e6);
    priv->energyBack = (float)(y->back / 1.0e6);
    priv->electricPower += ((electric > 0.0f ? electric * y->efficiency : electric / y->efficiency) / 1000.0f - priv->electricPower) * MIN(1.0f, SimDeltaTime / 0.05f);
}
