/***************************************************************************
    OsgCanopy.h -- how much the plants hide the sky, at each point of the track
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef _OSGCANOPY_H_
#define _OSGCANOPY_H_

#include <osg/Node>

namespace osggraph {

// Done once, as the track is loaded: the leaves are counted in small cubes, and each point of the scenery gets the
// part of the sky that they hide, and the side where there are fewest of them. decor.vert reads that as "abrite".
// It costs nothing while driving.
struct Canopy
{
    enum { Attribute = 6 }; // xyz: open side, as a colour; w: hidden part of the sky

    // False if there are no plants: nothing is added
    static bool measure(osg::Node *scenery);
};

} // namespace osggraph

#endif // _OSGCANOPY_H_
