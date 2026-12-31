/***************************************************************************

    file        : OsgShader.cpp
    created     : Sat Feb 2013 15:52:19 CEST 2013
    copyright   : (C) 2013 by Gaëtan André
    email       : gaetan.andre@gmail.com
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include "OsgRender.h"

#include <osg/Program>
#include <osg/Node>
#include <osg/Uniform>
#include <osgDB/ReadFile>
#include <osgDB/FileUtils>

#include <tgf.h>

#include "OsgMain.h"
#include "OsgShader.h"
#include "OsgCar.h"
#include "OsgSky.h"

#include <osg/Geode>
#include <osgDB/FileNameUtils>
#include <osg/Material>
#include <osg/NodeVisitor>
#include <osg/Texture>

namespace osggraph {

namespace {

// Paint and its varnish are for the body. What is inside the car, or has a dull material,
// shines as its material says: the sun made white bands on the dashboard.
class DullParts : public osg::NodeVisitor
{
public:
    DullParts() : osg::NodeVisitor(TRAVERSE_ALL_CHILDREN) {}

    virtual void apply(osg::Node &node)
    {
        if (osg::StateSet *set = dull(node.getStateSet()))
            node.setStateSet(set);
        traverse(node);
    }

    virtual void apply(osg::Geode &geode)
    {
        if (osg::StateSet *set = dull(geode.getStateSet()))
            geode.setStateSet(set);
        for (unsigned int i = 0; i < geode.getNumDrawables(); i++)
            if (osg::StateSet *set = dull(geode.getDrawable(i)->getStateSet()))
                geode.getDrawable(i)->setStateSet(set);
    }

private:
    static osg::StateSet *dull(const osg::StateSet *set)
    {
        if (!set || set->getUniform("smoothness"))
            return NULL;

        const osg::Texture *texture = dynamic_cast<const osg::Texture *>
            (set->getTextureAttribute(0, osg::StateAttribute::TEXTURE));
        const osg::Image *image = texture ? texture->getImage(0) : NULL;
        const std::string name = image ? osgDB::getSimpleFileName(image->getFileName()) : "";
        const bool inside = name.find("-int.") != std::string::npos || name.compare(0, 9, "habitacle") == 0;
        const osg::Material *material = dynamic_cast<const osg::Material *>
            (set->getAttribute(osg::StateAttribute::MATERIAL));

        if (!inside && !material)
            return NULL;

        const osg::Vec4 specular = material ? material->getSpecular(osg::Material::FRONT) : osg::Vec4(0.1f, 0.1f, 0.1f, 1.0f);
        const float shine = material ? material->getShininess(osg::Material::FRONT) : 40.0f;
        float level = std::max(specular[0], std::max(specular[1], specular[2]));

        if (!inside && !(shine <= 48.0f && level <= 0.3f))
            return NULL;

        // The shader multiplies by the smoothness
        const float smoothness = std::max(1.0f, std::min(shine, 60.0f));

        level = std::min(level, 0.22f) / smoothness;

        osg::StateSet *own = new osg::StateSet(*set, osg::CopyOp::SHALLOW_COPY);

        own->addUniform(new osg::Uniform("specularColor", osg::Vec4(level, level, level, 1.0f)));
        own->addUniform(new osg::Uniform("smoothness", smoothness));
        own->addUniform(new osg::Uniform("reflectionMappingMethod", 0));

        return own;
    }
};

} // namespace

SDCarShader::SDCarShader(osg::Node *car, SDCar *c)
{
    std::string TmpPath = GfDataDir();

    program = new osg::Program;
    program->addShader(osgDB::readShaderFile(osg::Shader::VERTEX,
        osgDB::findDataFile(TmpPath + "data/shaders/car.vert")));
    program->addShader(osgDB::readShaderFile(osg::Shader::FRAGMENT,
        osgDB::findDataFile(TmpPath + "data/shaders/car.frag")));

    //pCar= dynamic_cast<osg::Group *> (car);
    pCar = car;
    this->pSdCar = c;
    stateset = pCar->getOrCreateStateSet();
    stateset->setAttributeAndModes(program);

    diffuseMap = new osg::Uniform("diffusemap", 0 );
    stateset->addUniform(diffuseMap);

    specularColor = new osg::Uniform("specularColor", osg::Vec4(0.8f, 0.8f, 0.8f, 1.0f));
    stateset->addUniform(specularColor);

    lightVector = stateset->getOrCreateUniform("lightvector",osg::Uniform::FLOAT_VEC3);
    lightPower = stateset->getOrCreateUniform("lightpower",osg::Uniform::FLOAT_VEC4);
    ambientColor = stateset->getOrCreateUniform("ambientColor",osg::Uniform::FLOAT_VEC4);
    shininess = new osg::Uniform("smoothness", 300.0f);
    stateset->addUniform(shininess);

    reflectionMappingMethod = new osg::Uniform("reflectionMappingMethod", this->pSdCar->getReflectionMappingMethod());
    reflectionMapCube = new osg::Uniform("reflectionMapCube", 2 );
    reflectionMap2DSampler = new osg::Uniform("reflectionMap2DSampler", 2 );
    reflectionMapStaticOffsetCoords = stateset->getOrCreateUniform("reflectionMapStaticOffsetCoords", osg::Uniform::FLOAT_VEC3);

    stateset->addUniform(reflectionMappingMethod);
    stateset->addUniform(reflectionMap2DSampler);
    stateset->addUniform(reflectionMapCube);

    DullParts dull;
    car->accept(dull);
}

void SDCarShader::update(const osg::Matrixf &view)
{
    SDRender * ren = getRender();
    osg::Vec3f sun_pos= ren->getSky()->getSun()->getSunPosition();
    osg::Vec4f sun_color = ren->getSky()->get_sun_color();
    osg::Vec4f scene_color = ren->getSceneColor();

    osg::Vec4f lv = osg::Vec4f(sun_pos.x(),sun_pos.y(),sun_pos.z(),0.0f);
    lv = lv*view;

    lightVector->set(osg::Vec3f(lv.x(),lv.y(),lv.z()));
    lightPower->set(sun_color);
    ambientColor->set(scene_color);
}

} // namespace osggraph
