/***************************************************************************
    hybrid.h -- electric motor and battery of hybrid cars
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef _HYBRID_H_
#define _HYBRID_H_

// A car without "motor power" in the section "Hybrid" of its file has none of this. In W, J, N.m, rad/s and m/s.
typedef struct
{
    enum Place { None, Front, Rear, Gearbox } place;

    tdble power;        // of the battery towards the motor, at most
    tdble recovery;     // the other way, when braking
    tdble lift;         // the same with the throttle released, without the brakes
    tdble torque;       // at the shaft of the motor
    tdble ratio;        // from the motor to the wheels, or to the shaft that enters the gearbox
    tdble maxRads;
    tdble efficiency;   // motor and its electronics
    tdble batteryEfficiency;
    tdble minSpeed;     // no push below
    tdble capacity;
    tdble reserve;      // part of the battery kept for the pits
    tdble perLap;       // that the motor may use, 0: no limit
    tdble totalPower;   // of the engine and of the motor at the wheels, 0: no limit
    bool  brakes;
    bool  pits;         // electric drive there

    double energy;
    double used, back;  // since the start of the lap
    int   lap;
    bool  resting;      // the battery got low: no push until the brakes have given some back
    bool  engineOff;    // electric drive
    tdble starting;     // s left until the engine runs again
    tdble push;         // W at the wheels at this step
    tdble boxTq;        // N.m on the shaft that enters the gearbox
} tHybrid;

#endif
