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
#include <vector>
#include <osg/Image>
#include <osg/Texture2D>
#include <track.h>

class TrackCover
{
public:
    // To be called before loading a track, and when it is loaded.
    static void begin(const tTrack *track);
    static void end();
    // Once the track is loaded: the colours of the dry ground are kept only if it may get wet or dry
    static void forget();

    // To be added to the name of images in caches, as they are modified.
    static std::string suffix();

    // The image to load instead of this one: herbe-hiver.png beside herbe.png, if there is one
    static std::string file(const std::string &name);

    // Repaint an image if its name is the one of a ground or a tree.
    static void apply(osg::Image *image, const std::string &fileName);

    // Follow the wetness of the ground. To be called at each frame.
    static void update(float wetness);
    // Tell that a texture shows an image, which is ignored if it is not some ground.
    static void use(const osg::Image *image, osg::Texture2D *texture);

private:
    static int state;
    static int season;
    static bool ownSeason;      // the image of this season was found
    static float wetness;
    static bool steady;         // dry, and it will not rain

    // An image of the ground, with its colours when dry
    struct Ground
    {
        osg::ref_ptr<osg::Image> image;
        std::vector<osg::observer_ptr<osg::Texture2D> > textures;
        std::vector<unsigned char> dry;
        int channels;
        bool road;
    };

    static void paint(const Ground &ground, float wetness);

    static std::vector<Ground> grounds;
    static size_t toPaint;
    static float painted;
    static double lastPaint;
};

#endif // _TRACKCOVER_H_
