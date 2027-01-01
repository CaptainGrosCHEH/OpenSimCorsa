/***************************************************************************
                 camera.h -- A generic camera

    created              : Sun Jan 6 19:48:14 CEST 2013
    copyright            : (C) 2013 by Gaëtan André
    web                  : http://www.speed-dreams.org
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef __CAMERA__H__
#define __CAMERA__H__

typedef float sndVec3[3];

struct Camera
{
    sndVec3 * Posv;
    sndVec3 * Speedv;
    sndVec3 * Centerv;
    sndVec3 * Upv;

    // Where it is, for the sound: inside a car, fixed on its body, or anywhere else.
    enum Place { Unknown, InCabin, OnBody, Away } place;
    int car; // index of the car it follows, -1: not known

    Camera() : Posv(0), Speedv(0), Centerv(0), Upv(0), place(Unknown), car(-1) {}
};


#endif // __CAMERA__H__
