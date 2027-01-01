/***************************************************************************

    file                 : OsgCarLight.h
    created              : Tue Mar 31 15:32:14 CEST 2020
    .........            : ...2020 Ivan Mahonin
    email                : bh@icystar.com

***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef _OSGCARLIGHT_H_
#define _OSGCARLIGHT_H_


#include <osg/Group>
#include <osg/StateSet>

#include <string>
#include <vector>

#include <osg/Group>
#include <osg/LightSource>
#include <osg/Uniform>

#include "OsgLightTransform.h"

struct CarElt;
typedef struct CarElt tCarElt;

namespace osggraph {

enum CarLightType
{
    CAR_LIGHT_TYPE_NONE,
    CAR_LIGHT_TYPE_FRONT,
    CAR_LIGHT_TYPE_FRONT2,
    CAR_LIGHT_TYPE_REAR,
    CAR_LIGHT_TYPE_BRAKE,
    CAR_LIGHT_TYPE_BRAKE2,
    CAR_LIGHT_TYPE_REVERSE,
    CAR_LIGHT_TYPE_LEFT,
    CAR_LIGHT_TYPE_RIGHT,
    CAR_LIGHT_TYPE_RAIN,
    CAR_LIGHT_TYPE_DRL,
    CAR_LIGHT_TYPE_COUNT
};

class SDCar;


// A lamp of a car: a halo that faces the camera, and the lit part of the glass if the car gives its size.
class SDCarLight
{
public:
    // What a car says of a lamp, see habillage/COCKPIT.md
    struct Shape
    {
        CarLightType type;
        osg::Vec3d position;
        double size, width, height; // m
        double yaw, pitch;          // degrees
        std::string texture;
        bool flash;                 // rain light of race cars: see SDCarLight::update
    };

    static CarLightType typeOf(const char *name);

    osg::ref_ptr<osg::Node> init(const Shape &shape, osg::StateSet *halo);
    void update(const SDCar &car, double now);

private:
    CarLightType type = CAR_LIGHT_TYPE_NONE;
    osg::ref_ptr<osg::Group> node;
    osg::ref_ptr<osg::Uniform> haloForce, glassForce, mistForce;
    bool flash = false;
    osg::ref_ptr<SDLightTransform> halo;
    double size = 0.0;
};

class SDCarLights
{
private:
    osg::ref_ptr<osg::Group> lights_root;
    osg::ref_ptr<osg::StateSet> state_sets[CAR_LIGHT_TYPE_COUNT];

public:
    SDCarLights(): lights_root(new osg::Group) {}

    void loadStates();

    osg::ref_ptr<osg::Group> getLightsRoot() const { return lights_root; }
    osg::StateSet *getStateSet(CarLightType type) const { return state_sets[type].get(); }
};

// Headlights that light the track, the scenery and the cars. The beams are OpenGL lights, never switched
// on for the fixed lighting: only their place, kept right by OSG in every camera, is read by phares.glsl.
class SDBeams
{
public:
    enum { First = 2, Max = 6 }; // the lights 0 and 1 are those of SDRender

    struct Beam
    {
        osg::Vec3 position, direction;
        float half;     // m, from the middle to each lamp
        bool low, high;
        float distance; // from the camera, squared
    };

    explicit SDBeams(osg::Group *root);

    // The nearest ones. Night: 0 in daylight, 1 when nothing else gives light.
    void update(std::vector<Beam> &beams, float night);

private:
    osg::ref_ptr<osg::LightSource> sources[Max];
    osg::ref_ptr<osg::Uniform> count;
};

} // namespace osggraph

#endif
