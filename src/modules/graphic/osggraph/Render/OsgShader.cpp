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
#include "OsgEffects.h"
#include "OsgCar.h"
#include "OsgSky.h"

#include <osg/Geode>
#include <osgDB/FileNameUtils>
#include <osg/Material>
#include <osg/NodeVisitor>
#include <osg/Texture>
#include <osg/Texture2D>

#include <map>
#include <string>
#include <vector>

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

// Relief and gloss of a material: images next to the colour one, "cuir-relief.png" and
// "cuir-brillance.png" for "cuir.png". Nothing changes for the materials that have none.
class Materials : public osg::NodeVisitor
{
public:
    Materials(const tCarElt *c, osg::Shader *v) : osg::NodeVisitor(TRAVERSE_ALL_CHILDREN),
        car(c), vertex(v) {}

    virtual void apply(osg::Node &node)
    {
        if (osg::StateSet *set = detailed(node.getStateSet()))
            node.setStateSet(set);
        traverse(node);
    }

    virtual void apply(osg::Geode &geode)
    {
        if (osg::StateSet *set = detailed(geode.getStateSet()))
            geode.setStateSet(set);
        for (unsigned int i = 0; i < geode.getNumDrawables(); i++)
            if (osg::StateSet *set = detailed(geode.getDrawable(i)->getStateSet()))
                geode.getDrawable(i)->setStateSet(set);
    }

private:
    enum { ReliefUnit = 5, GlossUnit = 6, NightUnit = 7 }; // 0 to 3: the model, 2: reflections too

    osg::Texture2D *find(const std::string &image, const char *what)
    {
        const std::string dir = osgDB::getFilePath(image), name = osgDB::getStrippedName(image),
            skin = std::string("-") + car->_skinName;
        std::vector<std::string> names(1, name);

        // The paints share the relief of the first one, unless they have their own
        if (skin.size() > 1 && name.size() > skin.size()
            && !name.compare(name.size() - skin.size(), skin.size(), skin))
            names.push_back(name.substr(0, name.size() - skin.size()));

        for (const std::string &n : names)
            for (const std::string &d : { dir, std::string(GfDataDir()) + "cars/models/" + car->_carName })
            {
                const std::string file = d + "/" + n + what + ".png";
                const auto known = textures.find(file);

                if (known != textures.end())
                {
                    if (known->second.valid())
                        return known->second.get();
                    continue;
                }

                osg::ref_ptr<osg::Image> picture;

                if (osgDB::fileExists(file))
                    picture = osgDB::readRefImageFile(file);
                if (!picture)
                {
                    textures[file] = NULL;
                    continue;
                }

                osg::Texture2D *texture = new osg::Texture2D(picture.get());

                texture->setWrap(osg::Texture::WRAP_S, osg::Texture::REPEAT);
                texture->setWrap(osg::Texture::WRAP_T, osg::Texture::REPEAT);
                texture->setFilter(osg::Texture::MIN_FILTER, osg::Texture::LINEAR_MIPMAP_LINEAR);
                texture->setFilter(osg::Texture::MAG_FILTER, osg::Texture::LINEAR);
                texture->setMaxAnisotropy(8.0f);
                textures[file] = texture;
                GfLogInfo("Material of %s: %s\n", car->_carName, file.c_str());

                return texture;
            }

        return NULL;
    }

    osg::StateSet *detailed(const osg::StateSet *set)
    {
        // Two cars of the same model share their parts
        if (!set || set->getUniform("relief"))
            return NULL;

        const osg::Texture *texture = dynamic_cast<const osg::Texture *>
            (set->getTextureAttribute(0, osg::StateAttribute::TEXTURE));
        const osg::Image *image = texture ? texture->getImage(0) : NULL;

        if (!image || image->getFileName().empty())
            return NULL;

        osg::Texture2D *relief = find(image->getFileName(), "-relief"),
            *gloss = find(image->getFileName(), "-brillance");

        // What is lit by itself at night: the dials, "cadran-nuit.png"
        osg::Texture2D *night = find(image->getFileName(), "-nuit");

        if (!relief && !gloss && !night)
            return NULL;

        if (!program)
        {
            osg::ref_ptr<osg::Shader> fragment = SDEffects::shader(osg::Shader::FRAGMENT,
                "car-matiere.frag", SDEffects::carDefines());

            if (!fragment || !vertex)
            {
                GfLogError("car-matiere.frag is missing\n");
                return NULL;
            }
            program = new osg::Program;
            program->addShader(vertex.get());
            program->addShader(fragment.get());
        }

        osg::StateSet *own = new osg::StateSet(*set, osg::CopyOp::SHALLOW_COPY);

        own->setAttributeAndModes(program.get());
        if (relief)
            own->setTextureAttribute(ReliefUnit, relief);
        if (gloss)
            own->setTextureAttribute(GlossUnit, gloss);
        if (night)
            own->setTextureAttribute(NightUnit, night);
        own->addUniform(new osg::Uniform("nightmap", (int)NightUnit));
        own->addUniform(new osg::Uniform("nuit", night ? 1.0f : 0.0f));
        own->addUniform(new osg::Uniform("reliefmap", (int)ReliefUnit));
        own->addUniform(new osg::Uniform("glossmap", (int)GlossUnit));
        own->addUniform(new osg::Uniform("relief", relief ? 1.0f : 0.0f));
        own->addUniform(new osg::Uniform("gloss", gloss ? 1.0f : 0.0f));

        return own;
    }

    const tCarElt *car;
    osg::ref_ptr<osg::Shader> vertex;
    osg::ref_ptr<osg::Program> program;
    std::map<std::string, osg::ref_ptr<osg::Texture2D> > textures;
};

} // namespace

SDCarShader::SDCarShader(osg::Node *car, SDCar *c)
{
    program = new osg::Program;
    if (osg::ref_ptr<osg::Shader> vertex = SDEffects::shader(osg::Shader::VERTEX, "car.vert", ""))
        program->addShader(vertex.get());
    if (osg::ref_ptr<osg::Shader> fragment = SDEffects::shader(osg::Shader::FRAGMENT, "car.frag", SDEffects::carDefines()))
        program->addShader(fragment.get());

    //pCar= dynamic_cast<osg::Group *> (car);
    pCar = car;
    this->pSdCar = c;
    stateset = pCar->getOrCreateStateSet();
    stateset->setAttributeAndModes(program);

    SDEffects::receiveShadows(stateset);

    // "metallic paint" of the car: yes, or the names of the paints which are, such as "gris;bleu"
    // ("standard" for the one without a name). Most racing reds and yellows are solid colours.
    const tCarElt *carElt = pSdCar->getCar();
    const std::string metallic = std::string(";")
        + GfParmGetStr(carElt->_carHandle, SECT_GROBJECTS, "metallic paint", "no") + ";";
    const std::string skin = std::string(";") + (carElt->_skinName[0] ? carElt->_skinName : "standard") + ";";

    stateset->addUniform(new osg::Uniform("paillettes",
        metallic == ";yes;" || metallic.find(skin) != std::string::npos ? 1.0f : 0.0f));

    diffuseMap = new osg::Uniform("diffusemap", 0 );
    stateset->addUniform(diffuseMap);

    specularColor = new osg::Uniform("specularColor", osg::Vec4(0.8f, 0.8f, 0.8f, 1.0f));
    stateset->addUniform(specularColor);

    dials = new osg::Uniform("cadrans", 0.0f);
    dials->setDataVariance(osg::Object::DYNAMIC);
    stateset->addUniform(dials);
    glint = new osg::Uniform("astre", 1.0f);
    glint->setDataVariance(osg::Object::DYNAMIC);
    stateset->addUniform(glint);
    lampsOn = new osg::Uniform("matsAllumes", 0.0f);
    lamps = new osg::Uniform("lueurMats", osg::Vec3());
    lampsOn->setDataVariance(osg::Object::DYNAMIC);
    lamps->setDataVariance(osg::Object::DYNAMIC);
    stateset->addUniform(lampsOn);
    stateset->addUniform(lamps);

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

    Materials materials(pSdCar->getCar(), program->getNumShaders() ? program->getShader(0) : NULL);
    car->accept(materials);
}

void SDCarShader::setDials(float level)
{
    dials->set(level);
}

void SDCarShader::update(const osg::Matrixf &view)
{
    SDRender * ren = getRender();
    // At night, the moon. The sun went on lighting the cars, from under the ground.
    const float night = ren->getMoonlight();
    osg::Vec3f sun_pos = ren->getSky()->get_main_light_source_position();
    osg::Vec4f sun_color = ren->getSky()->get_sun_color() * (1.0f - night) + SDRender::Moon * night;
    osg::Vec4f scene_color = ren->getSceneColor();

    osg::Vec4f lv = osg::Vec4f(sun_pos.x(),sun_pos.y(),sun_pos.z(),0.0f);
    lv = lv*view;

    lightVector->set(osg::Vec3f(lv.x(),lv.y(),lv.z()));
    lightPower->set(sun_color);
    // The moon is 400 000 times weaker than the sun: its light is exaggerated here, not its reflection
    glint->set(1.0f - 0.985f * std::max(night, ren->getNight()));
    ambientColor->set(scene_color);

    const osg::Vec3 place = pSdCar->getPlace();
    const osg::Vec3 lux = ren->getNight() > 0.02f ? SDEffects::lampsAt(place.x(), place.y()) : osg::Vec3();

    lamps->set(lux);
    lampsOn->set(lux.length2() > 0.0f ? ren->getNight() : 0.0f);
}

} // namespace osggraph
