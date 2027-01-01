/***************************************************************************
    OsgMemory.h -- memory of the process, and images already in the graphics card
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef _OSGMEMORY_H_
#define _OSGMEMORY_H_

#include <vector>
#include <osg/Texture2D>
#include <osg/observer_ptr>

namespace osg { class Node; class GLExtensions; }

namespace osggraph {

// A 32-bit game has 4 GB at most, whatever the computer has: what is in the graphics card is not
// kept twice, and the journal says how much is used.
class SDMemory
{
public:
    static void begin();                            ///< catches the messages of OSG
    static void log(const char *when);              ///< memory used now, in the journal
    static void scene(osg::Node *root);             ///< its images are given up once they are in the card
    static void frame(osg::Node *root);             ///< after each picture; root: everything that is drawn
    static void glError(unsigned int error, const char *where);
    static void end();

private:
    static void release();
    static void sendAgain(osg::Node *root);

    static std::vector<osg::observer_ptr<osg::Texture2D> > textures;
    static int frames;
};

} // namespace osggraph

#endif // _OSGMEMORY_H_
