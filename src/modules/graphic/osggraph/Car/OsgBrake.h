/***************************************************************************

    file                 : OsgBrake.h
    created              : Mon Dec 31 10:24:02 CEST 2012
    copyright            : (C) 2012 by Gaëtan André
    email                : gaetan.andre@gmail.com

***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef _OSGBRAKE_H_
#define _OSGBRAKE_H_

#include <osg/Geometry>
#include <osg/Group>
#include <osg/Uniform>
#include "OsgLoader.h"
#include <car.h>

namespace osggraph {

class SDBrakes
{
private :
    tCarElt *car;
    osg::ref_ptr<osg::Vec4Array> brake_colors[4];
    osg::ref_ptr<osg::Uniform> glow[4];    // models given by the car

    osg::Node *loadPart(const char *param, int wheelIndex, void *handle, osgLoader &loader,
        osgLoader::loadedModels &loaded);

public :
    SDBrakes() : car(nullptr) { }
    void setCar(tCarElt * car_elt);
    // What turns with the wheel goes to 'turning', the rest is returned
    osg::Node *initBrake(int wheelIndex, void *handle, osgLoader &loader,
        osgLoader::loadedModels &loaded, osg::Group *turning);
    void updateBrakes();
};

} // namespace osggraph

#endif /* _OSGBRAKE_H_ */
