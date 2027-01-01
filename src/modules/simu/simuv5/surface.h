/***************************************************************************
    surface.h -- grip of the tyres on the different grounds, dry or wet
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef _SURFACE_H_
#define _SURFACE_H_

#include <track.h>
#include <raceman.h>

// Tyre compounds, as numbered in the car setup.
enum
{
    TYRE_SOFT = 1, TYRE_MEDIUM, TYRE_HARD, TYRE_INTER, TYRE_RAIN, TYRE_DIRT, TYRE_SNOW,
    TYRE_NB // including the unused 0
};

typedef struct
{
    tdble wear;      // relative to the medium one
    tdble Topt;      // K
    tdble hydro;     // m/s, speed from which it may float on standing water
    tdble stiffness; // relative to the medium one
} tCompound;

typedef struct
{
    tdble grip;      // to be multiplied by the mu of the tyre
    tdble stiffness; // factor of the slope of the force before its peak
    tdble slide;     // least share of the force left when sliding: 1 if the
                     // tyre digs into the ground
} tGroundGrip;

extern const tCompound SimCompounds[TYRE_NB];

// How wet the track is: 0 dry, 0.5 fully wet, 1 flooded.
extern tdble SimWetness;

// Apply the state of the track chosen for the race. Before configuring cars.
void SimSurfaceInit(tTrack *track);

// Rain and drying.
void SimSurfaceUpdate(double dt);

// Tell the drivers what the weather changes for them.
void SimSurfaceAdvise(tSituation *s);

// ownDry: whether the mu of the tyre is already the one of its compound.
// Wet: of this place, or the one of the whole track.
tGroundGrip SimSurfaceGrip(const tTrackSurface *surface, int compound, tdble speed, bool ownDry, tdble wet = -1.0f);

// How wet the tarmac is at a place, where the cars have driven the water away or not.
tdble SimSurfaceWetAt(tdble x, tdble y);

// A tyre rolls there, over that distance.
void SimSurfaceRoll(tdble x, tdble y, tdble distance);

void SimSurfaceShutdown(void);

// The compound with the best grip on the main track now.
int SimSurfaceBestCompound(void);

#endif /* _SURFACE_H_ */
