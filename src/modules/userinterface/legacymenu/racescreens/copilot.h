/***************************************************************************
    copilot.h -- the co-driver: pace notes computed from the track
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef __COPILOT_H__
#define __COPILOT_H__

#include <car.h>
#include <raceman.h>

/// What the next metres are, at each frame of the race: says it when it is time.
void RmCopilotUpdate(const tSituation *s, const tCarElt *car);
/// True if there is something to draw.
bool RmCopilotShown();
/// The picture is 900 units high and W wide.
void RmCopilotDraw(const tCarElt *car, float W);
void RmCopilotStop();

// Shared with the telemetry
void RmOverlayBox(float x, float y, float w, float h, const float *color, float alpha);
void RmOverlayText(float x, float y, float size, const float *color, int align, const char *what);

#endif
