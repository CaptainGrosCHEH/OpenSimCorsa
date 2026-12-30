/***************************************************************************
    TrackCover.h -- repaint the ground of a track as snow, dirt or wet tarmac
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef _TRACKCOVER_H_
#define _TRACKCOVER_H_

#include <string>
#include <osg/Image>
#include <track.h>

class TrackCover
{
public:
    // To be called before loading a track, and when it is loaded.
    static void begin(const tTrack *track);
    static void end();

    // To be added to the name of images in caches, as they are modified.
    static std::string suffix();

    // Repaint an image if its name is the one of a ground or a tree.
    static void apply(osg::Image *image, const std::string &fileName);

private:
    static int state;
    static float wetness;
};

#endif // _TRACKCOVER_H_
