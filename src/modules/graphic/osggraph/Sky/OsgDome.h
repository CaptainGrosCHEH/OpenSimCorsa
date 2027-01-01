/***************************************************************************

    file                 : OsgDome.h
    created              : Mon Aug 21 18:24:02 CEST 2012
    copyright            : (C)2012 by Xavier Bertaux
    email                : bertauxx@yahoo.fr

***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/
#ifndef _OSGSKYDOME_H
#define _OSGSKYDOME_H

#include <osg/ref_ptr>
#include <osg/Array>
#include <osg/Geode>
#include <osg/MatrixTransform>

#include "OsgReferenced.h"
#include "OsgMath.h"

namespace osggraph {

//class osg::DrawElementsUShort;

class SDSkyDome : public osg::Referenced
{
    osg::ref_ptr<osg::MatrixTransform> dome_transform;
    double asl;

    osg::ref_ptr<osg::Vec3Array> dome_vl;
    osg::ref_ptr<osg::Vec3Array> dome_cl;

    // Rain between the eye and the clouds, drawn over them
    osg::ref_ptr<osg::Geode> veil;
    osg::ref_ptr<osg::Vec4Array> veil_cl;
public:

    // Constructor
    SDSkyDome( void );

    // Destructor
    ~SDSkyDome( void );

    osg::Node *build( double hscale = 80000.0, double vscale = 80000.0 );
    bool repaint( const osg::Vec3f &sky_color, const osg::Vec3f &fog_color, double sun_angle, double vis );

    // How much rain hides the sky straight above: 0 not at all. Level of the rain: 0 to 3
    static float veilDepth(float rain);
    void repaintVeil(const osg::Vec3f &fog_color, float rain);

    bool reposition( const osg::Vec3f& p, double spin );
private:
    void makeDome(int rings, int bands, osg::DrawElementsUShort& elements);
};

} // namespace osggraph

#endif // OSGSKYDOME_H
