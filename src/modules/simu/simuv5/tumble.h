/***************************************************************************
    tumble.h -- cars on their side or on their roof
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef _TUMBLE_H_
#define _TUMBLE_H_

// The rest of the engine takes the angles of roll and of pitch for small ones. All this only comes in beyond 14 degrees,
// little by little until 29, and does nothing at all below: no car gets there on tarmac.

// 0: on its wheels, 1: leaning so much that only this file is right
tdble SimTumble(const tCar *car);

// Place of a point of the car from its centre of gravity, along the heading of the car
void SimTumblePoint(const tCar *car, tdble x, tdble y, tdble z, tdble *out);

// Part of the height left between the floor and the centre of gravity: 1 upright, 0 on the side, -1 on the roof
tdble SimTumbleUp(const tCar *car);

// The body touches the ground
void SimTumbleForces(tCar *car, tForces *F);

// The angles go all around, and a car that stays on its roof is put back on its wheels
void SimTumbleUpdate(tCar *car);

// Where the car is drawn
void SimTumbleMatrix(const tCar *car);

#endif
