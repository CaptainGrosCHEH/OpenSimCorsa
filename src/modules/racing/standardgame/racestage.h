/***************************************************************************
    file      : racestage.h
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
    Special stages (RM_ATTR_STAGE), as in rally.

    A part of a track is driven once, from a start to a finish which are not the start line
    of the track. Cars may start one after the other ; the ranking is the one of their times.
    The start line of the track is never crossed on the way, so that nothing of the usual
    counting of the laps applies : it is replaced by what is here. */

#ifndef _RACESTAGE_H_
#define _RACESTAGE_H_

#include <car.h>

//! Read the stage of the current session if it is one. Before placing the cars.
extern void ReStageInit();

//! Is the current session a special stage ?
extern bool ReStageActive();

//! Where the nth car of the starting list is placed (m from the start line of the track).
extern tdble ReStageStartPos(int rank, tdble gridOffset);

//! Do the cars start one after the other ?
extern bool ReStageQueue();

//! Get ready to start. After placing the cars.
extern void ReStageBegin();

//! Is this car still waiting for its start ?
extern bool ReStageWaiting(const tCarElt *car);

//! Has this car reached the finish ?
extern bool ReStageDone(const tCarElt *car);

//! Watch a car. At each simulation step, in place of the start line crossing.
extern void ReStageManage(tCarElt *car);

//! Sort the cars by time. @return true when all of them have finished.
extern bool ReStageSort();

#endif /* _RACESTAGE_H_ */
