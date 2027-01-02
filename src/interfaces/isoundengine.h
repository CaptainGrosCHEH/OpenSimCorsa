/***************************************************************************
                 isoundengine.h -- Interface for sound engines

    created              : Mon Jul 28 19:48:14 CEST 2012
    copyright            : (C) 2012 by Gaëtan André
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

 #ifndef __ISOUNDENGINE__H__
 #define __ISOUNDENGINE__H__


#include "camera.h"

class ISoundEngine
{
public:

    virtual void init(struct Situation* s) = 0;
    virtual void shutdown() = 0;
    virtual void refresh(struct Situation *s, Camera *camera) = 0;
    virtual void mute(bool bOn = true) = 0;
    virtual float getVolume() const = 0;
    virtual void setVolume(float g) = 0;
    // Level of what is really sent to the sound card (0 to 1), or -1 if unknown.
    virtual float getLevel() const { return -1.0f; }
    // Volume of this game in the mixer of the system (0 to 1), or -1 if unknown.
    virtual float getSystemVolume() const { return -1.0f; }
    virtual void setSystemVolume(float) {}
    // Voice of the co-driver: names of files of data/sound/copilote, separated by spaces, said one after the other.
    virtual void say(const char *, float /* volume, 1: normal */) {}
    virtual bool speaking() const { return false; }
};

 #endif // __ISOUNDENGINE__H__
