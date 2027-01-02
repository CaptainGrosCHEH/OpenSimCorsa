/***************************************************************************
    OsgEffects.h -- light of the scenery, soft shadows, final image
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef _OSGEFFECTS_H_
#define _OSGEFFECTS_H_

#include <string>
#include <osg/Camera>
#include <osg/Program>
#include <osg/StateSet>
#include <osg/Uniform>

namespace osggraph {

// Each effect can be switched off in the launcher. With none of them, the image is the one of
// the fixed OpenGL lighting. An effect whose shader the graphics card refuses is switched off.
class SDEffects
{
public:
    // Read the settings, and try the shaders. Needs the OpenGL context.
    static void init(bool shadowMaps, int shadowTextureSize);

    static bool finalImage, hollows, sceneryLight, softShadows, metallic;
    static int reflectionSize;

    // A program from data/shaders, NULL if a file is missing. Defines: "OMBRES,METAL"
    static osg::Program *program(const std::string &vertex, const std::string &fragment, const std::string &defines);
    static osg::Shader *shader(osg::Shader::Type type, const std::string &file, const std::string &defines);
    static std::string carDefines();

    // For the state of the cars: the shadow map, if they receive it
    static void receiveShadows(osg::StateSet *state);

    // Light of the track and of what is around
    // allShadows: the scenery is drawn in the shadow map too, up to "range" metres
    static void lightScenery(osg::Node *scenery, bool allShadows, float range);
    // cover: part of the sky hidden by the clouds, whether it rains or not
    static void update(float wetness, float rain, float cover, const osg::Vec3 &zenith);

    // Dry line: see tTrackLocalInfo
    static void updateDrying(const float *left, int w, int h, float x, float y, float cell, double now);

    // Light of the fixed lamps on the ground, seen from above: square root of lux / LampLux, and its place as
    // in updateDrying. Before lightScenery
    static const float LampLux;
    static void setLamps(osg::Image *image, const osg::Vec4 &place);
    static osg::Vec3 lampsAt(float x, float y);
    static void updateNight(float night);

    // For what is seen in water, or through it
    static void receiveLastImage(osg::StateSet *state);

    // Things that give their own light: they glow in the final image
    static void glow(osg::StateSet *state, float strength, bool fog);

    // The scene goes to an image, shown corrected before the HUD
    static void correctImage(osg::Camera *scene, osg::Camera *mirror, osg::Camera *hud);

private:
    static osg::ref_ptr<osg::Uniform> water, rainy, covered, sky, veil;
    static int shadowSize;
    static bool shadows;
};

} // namespace osggraph

#endif // _OSGEFFECTS_H_
