/***************************************************************************
    tumble.cpp -- cars on their side or on their roof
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
#include "sim.h"
#include "tumble.h"

tdble SimTumble(const tCar *car)
{
    const tdble lean = MAX((tdble)fabs(car->DynGCg.pos.ax), (tdble)fabs(car->DynGCg.pos.ay));

    return MAX(0.0f, MIN(1.0f, (lean - 0.25f) / 0.25f));
}

tdble SimTumbleUp(const tCar *car)
{
    return cos(car->DynGCg.pos.ax) * cos(car->DynGCg.pos.ay);
}

// Pitch, then roll: the order of the matrix with which the car is drawn
void SimTumblePoint(const tCar *car, tdble x, tdble y, tdble z, tdble *out)
{
    const tdble cp = cos(car->DynGCg.pos.ay), sp = sin(car->DynGCg.pos.ay);
    const tdble cr = cos(car->DynGCg.pos.ax), sr = sin(car->DynGCg.pos.ax);
    const tdble up = -x * sp + z * cp;

    out[0] = x * cp + z * sp;
    out[1] = y * cr - up * sr;
    out[2] = y * sr + up * cr;
}

// Body work against the ground: eight corners, the roof being narrower and shorter. Springs and dampers, an estimate: a
// body gives way by some 5 cm under the weight of the car. Friction of steel on earth or tarmac: 0.5, estimate too;
// cars slide on their roof at 0.3 to 0.5 g in accident reconstruction.
void SimTumbleForces(tCar *car, tForces *F)
{
    const tdble part = SimTumble(car);

    car->onBody = false;
    if (part <= 0.0f)
        return;

    const tdble weight = car->mass * G;
    const tdble stiff = weight / 0.05f / 2.0f, damp = 0.35f * 2.0f * sqrt(stiff * car->mass / 2.0f);
    const tdble low = -car->statGC.z + 0.14f, high = car->dimension.z - car->statGC.z;
    const tdble spin[3] = {car->DynGCg.vel.ax, car->DynGCg.vel.ay, car->DynGCg.vel.az};

    for (int i = 0; i < 8; i++)
    {
        const bool roof = i >= 4;
        const tdble x = (i & 1 ? 0.5f : -0.5f) * car->dimension.x * (roof ? 0.40f : 0.95f) - (roof ? 0.1f * car->dimension.x : 0.0f);
        const tdble y = (i & 2 ? 0.5f : -0.5f) * car->dimension.y * (roof ? 0.68f : 0.96f);
        tdble p[3];

        SimTumblePoint(car, x, y, roof ? high : low, p);

        const tdble gx = car->DynGCg.pos.x + p[0] * car->Cosz - p[1] * car->Sinz;
        const tdble gy = car->DynGCg.pos.y + p[0] * car->Sinz + p[1] * car->Cosz;
        const tdble deep = RtTrackHeightG(car->trkPos.seg, gx, gy) - (car->DynGCg.pos.z + p[2]);

        if (deep <= 0.0f)
            continue;

        // Speed of this corner
        const tdble vx = car->DynGC.vel.x + spin[1] * p[2] - spin[2] * p[1];
        const tdble vy = car->DynGC.vel.y + spin[2] * p[0] - spin[0] * p[2];
        const tdble vz = car->DynGCg.vel.z + spin[0] * p[1] - spin[1] * p[0];
        const tdble push = MAX(0.0f, MIN(12.0f * weight, stiff * MIN(deep, 0.5f) - damp * vz)) * part;
        const tdble slide = sqrt(vx * vx + vy * vy);
        const tdble rub = 0.5f * push / MAX(0.5f, slide);
        const tdble f[3] = {-rub * vx, -rub * vy, push};

        F->F.x += f[0];
        F->F.y += f[1];
        F->F.z += f[2];
        F->M.x += p[1] * f[2] - p[2] * f[1];
        F->M.y += p[2] * f[0] - p[0] * f[2];
        F->M.z += p[0] * f[1] - p[1] * f[0];
        car->onBody = true;

        // Hard knocks cost something
        if (vz < -3.0f && !(car->carElt->_state & RM_CAR_STATE_FINISH))
        {
            const int cost = (int)(1.2f * (-vz - 3.0f) * simDammageFactor[car->carElt->_skillLevel]);

            car->dammage += cost;
            car->collision |= SEM_COLLISION_Z | (cost > 4 ? SEM_COLLISION_Z_CRASH : 0);
        }
    }

    // The ground, soft, and the glass eat up the spin
    if (car->onBody)
    {
        F->M.x -= 0.6f * part * car->DynGCg.vel.ax / car->Iinv.x;
        F->M.y -= 0.6f * part * car->DynGCg.vel.ay / car->Iinv.y;
    }
}

void SimTumbleUpdate(tCar *car)
{
    FLOAT_NORM_PI_PI(car->DynGCg.pos.ax);
    FLOAT_NORM_PI_PI(car->DynGCg.pos.ay);

    // As in a stage, where the public does it, but faster: after three seconds at rest
    const bool down = SimTumbleUp(car) < 0.55f;
    const tdble turning = fabs(car->DynGCg.vel.ax) + fabs(car->DynGCg.vel.ay);

    if (!down)
        car->downTime = 0.0f;
    else
        car->downTime += (car->DynGC.vel.xy < 2.0f && turning < 0.8f ? 1.0f : 0.15f) * SimDeltaTime;
    if (car->downTime < 3.0f)
        return;

    car->downTime = 0.0f;
    car->DynGCg.pos.ax = car->DynGCg.pos.ay = 0.0f;
    car->DynGCg.pos.z = RtTrackHeightG(car->trkPos.seg, car->DynGCg.pos.x, car->DynGCg.pos.y) + car->statGC.z + 0.15f;
    car->DynGCg.vel.x = car->DynGCg.vel.y = car->DynGCg.vel.z = 0.0f;
    car->DynGCg.vel.ax = car->DynGCg.vel.ay = car->DynGCg.vel.az = 0.0f;
    car->DynGC.vel = car->DynGCg.vel;
    car->DynGC.vel.xy = car->DynGCg.vel.xy = 0.0f;
    GfLogInfo("Car %s put back on its wheels\n", car->carElt->_name);
}

void SimTumbleMatrix(const tCar *car)
{
    const tdble part = SimTumble(car);

    if (part <= 0.0f)
        return;

    // The origin of the model is under the centre of gravity, when the car is on its wheels
    tCarElt *const carElt = car->carElt;
    tdble p[3];

    SimTumblePoint(car, 0.0f, 0.0f, -car->statGC.z, p);
    carElt->_posMat[3][0] += part * (p[0] * car->Cosz - p[1] * car->Sinz);
    carElt->_posMat[3][1] += part * (p[0] * car->Sinz + p[1] * car->Cosz);
    carElt->_posMat[3][2] += part * (p[2] + car->statGC.z);
}
