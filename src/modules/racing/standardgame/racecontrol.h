/***************************************************************************
    file      : racecontrol.h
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
    The race director and his marshals: how a race starts, flags, limits of the track.

    Sources: Appendix H of the International Sporting Code of the FIA (flags), penalty guidelines of
    Formula 1, 2025 and 2026 (limits of the track, yellow flags), notes of the race director of the
    GT World Challenge Europe (rolling start). What is an estimate is told where it is. */

#ifndef _RACECONTROL_H_
#define _RACECONTROL_H_

#include <car.h>

//! Once the cars are on the grid. Returns the time the session begins at (s, < 0).
extern double ReControlBegin();

//! Each step of the simulation, once the time has changed.
extern void ReControlStep(double dt);

//! After a robot has decided what to do: what the marshals make it do.
extern void ReControlDrive(tCarElt *car);

//! On the formation lap, neither laps nor places count.
extern bool ReControlFormation();

//! Limits of the track, and a start too early.
extern void ReControlCar(tCarElt *car);

//! A car has just crossed the start line. Called once its lap is counted.
extern void ReControlLine(tCarElt *car);

//! Add the penalties to the time of the race, and sort the cars again.
extern void ReControlResults();

#endif /* _RACECONTROL_H_ */
