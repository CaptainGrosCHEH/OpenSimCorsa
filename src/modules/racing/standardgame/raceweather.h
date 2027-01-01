/***************************************************************************
    file      : raceweather.h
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

/** @file
    Weather that changes during a session (RM_ATTR_SCENARIO).

    Only the strength of the rain is decided here (track->local.rainLevel). The physics
    engine wets and dries the track from it, and the graphics engine draws both. */

#ifndef _RACEWEATHER_H_
#define _RACEWEATHER_H_

//! Prepare the weather of the current session. Before loading the cars.
extern void ReWeatherInit();

//! To be called at each simulation step.
extern void ReWeatherUpdate();

//! Lights of the cars, after their drivers gave their commands: night, rain, cars stopped on the track.
extern void ReLightsUpdate();

#endif /* _RACEWEATHER_H_ */
