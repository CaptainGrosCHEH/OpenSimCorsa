/***************************************************************************

    file                 : OsgCarLight.cpp
    created              : Tue Mar 31 15:34:18 CEST 2020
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


#include <algorithm>
#include <cmath>
#include <cstring>

#include <osg/BlendFunc>
#include <osg/Depth>
#include <osg/Geode>
#include <osg/Geometry>
#include <osg/MatrixTransform>
#include <osg/PolygonOffset>
#include <osg/TexEnv>
#include <osg/Texture2D>

#include <tgf.h>

#include "OsgCar.h"
#include "OsgCarLight.h"
#include "OsgEffects.h"
#include "OsgLightTransform.h"
#include "OsgLoader.h"
#include "OsgMain.h"
#include "OsgNodeMask.h"
#include "OsgRender.h"

// Its macros (_name...) upset the standard headers: last
#include <car.h>

namespace osggraph {

namespace {

// Colour and strength. The regulations say, in candela: rear position lamps 4 to 12 (UN R7), stop lamps
// 60 to 185 (UN R7), indicators 175 to 500 (UN R6), rear fog lamps 150 to 300 (UN R38). A screen has
// nothing like these ratios: the order is kept, and a stop lamp is far above a position lamp. Rain lights of
// race cars are above them all: 3269 cd for one approved to FIA 8874-2019 (Lifeline 421-100-011, by its maker).
struct Look
{
    const char *name, *image;
    osg::Vec3 color;
    float force;    // brightness, 1: white of the screen
    float size;     // of the halo
};

const Look Looks[CAR_LIGHT_TYPE_COUNT] =
{
    { "",                "",                osg::Vec3(1.0f, 1.0f, 1.0f),   0.0f, 1.0f },
    { VAL_LIGHT_HEAD1,   "frontlight1.png", osg::Vec3(1.0f, 0.97f, 0.90f), 2.0f, 1.0f },
    { VAL_LIGHT_HEAD2,   "frontlight2.png", osg::Vec3(1.0f, 0.97f, 0.90f), 3.0f, 1.5f },
    { VAL_LIGHT_REAR,    "rearlight1.png",  osg::Vec3(1.0f, 1.0f, 1.0f),   1.9f, 1.0f },
    { VAL_LIGHT_BRAKE,   "breaklight1.png", osg::Vec3(1.0f, 1.0f, 1.0f),   3.5f, 1.4f },
    { VAL_LIGHT_BRAKE2,  "breaklight2.png", osg::Vec3(1.0f, 1.0f, 1.0f),   3.5f, 1.2f },
    { VAL_LIGHT_REVERSE, "frontlight1.png", osg::Vec3(1.0f, 0.98f, 0.94f), 1.5f, 0.9f },
    { VAL_LIGHT_LEFT,    "frontlight1.png", osg::Vec3(1.0f, 0.42f, 0.02f), 2.4f, 1.0f },
    { VAL_LIGHT_RIGHT,   "frontlight1.png", osg::Vec3(1.0f, 0.42f, 0.02f), 2.4f, 1.0f },
    { VAL_LIGHT_RAIN,    "breaklight1.png", osg::Vec3(1.0f, 1.0f, 1.0f),   4.2f, 1.7f },
    { VAL_LIGHT_DRL,     "frontlight1.png", osg::Vec3(0.95f, 0.98f, 1.0f), 1.6f, 0.7f }
};

const osg::Vec3 Red(1.0f, 0.04f, 0.02f);

bool isRed(CarLightType type)
{
    return type == CAR_LIGHT_TYPE_REAR || type == CAR_LIGHT_TYPE_BRAKE || type == CAR_LIGHT_TYPE_BRAKE2
        || type == CAR_LIGHT_TYPE_RAIN;
}

osg::Geode *quad(double w, double h, const osg::Vec4 &color)
{
    osg::Vec3Array *vertices = new osg::Vec3Array;
    osg::Vec2Array *places = new osg::Vec2Array;
    osg::Vec4Array *colors = new osg::Vec4Array(1, &color);

    for (int i = 0; i < 4; i++)
    {
        const float u = i == 1 || i == 2 ? 1.0f : 0.0f, v = i >= 2 ? 1.0f : 0.0f;

        vertices->push_back(osg::Vec3((u - 0.5f) * w, (v - 0.5f) * h, 0.0f));
        places->push_back(osg::Vec2(u, v));
    }

    osg::Geometry *geometry = new osg::Geometry;
    osg::Geode *geode = new osg::Geode;

    geometry->setVertexArray(vertices);
    geometry->setTexCoordArray(0, places, osg::Array::BIND_PER_VERTEX);
    geometry->setColorArray(colors, osg::Array::BIND_OVERALL);
    geometry->addPrimitiveSet(new osg::DrawArrays(osg::PrimitiveSet::QUADS, 0, 4));
    geode->addDrawable(geometry);
    return geode;
}

osg::StateSet *lampState(osg::Image *image)
{
    osg::ref_ptr<osg::Texture2D> texture = new osg::Texture2D;

    texture->setDataVariance(osg::Object::STATIC);
    texture->setWrap(osg::Texture2D::WRAP_S, osg::Texture2D::CLAMP_TO_EDGE);
    texture->setWrap(osg::Texture2D::WRAP_T, osg::Texture2D::CLAMP_TO_EDGE);
    texture->setImage(image);

    osg::StateSet *state = new osg::StateSet;

    state->setMode(GL_LIGHTING, osg::StateAttribute::OFF | osg::StateAttribute::PROTECTED);
    state->setMode(GL_CULL_FACE, osg::StateAttribute::OFF | osg::StateAttribute::PROTECTED);
    state->setMode(GL_FOG, osg::StateAttribute::ON);
    state->setMode(GL_ALPHA_TEST, osg::StateAttribute::OFF | osg::StateAttribute::PROTECTED);
    state->setTextureAttributeAndModes(0, texture, osg::StateAttribute::ON);
    state->setTextureAttributeAndModes(0, new osg::TexEnv(osg::TexEnv::MODULATE), osg::StateAttribute::ON);
    state->setAttributeAndModes(new osg::BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA), osg::StateAttribute::ON);
    state->setAttributeAndModes(new osg::Depth(osg::Depth::LESS, 0.0, 1.0, false), osg::StateAttribute::ON);
    state->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);
    SDEffects::glow(state, 1.0f, true);
    return state;
}

// Each lamp has its own strength
osg::Uniform *ownForce(osg::Node *node, const osg::StateSet &shared)
{
    osg::ref_ptr<osg::StateSet> state = new osg::StateSet(shared, osg::CopyOp::SHALLOW_COPY);
    osg::Uniform *force = new osg::Uniform("force", 1.0f);

    force->setDataVariance(osg::Object::DYNAMIC);
    state->removeUniform("force");
    state->addUniform(force);
    node->setStateSet(state.get());
    return force;
}

// How much the fog hides it, compared to what gives no light. Estimates, from the law of Allard: in heavy rain
// 300 cd show a little farther than the bodywork, 3000 cd almost half as far again. Less than 0: light in the mist, and "force" then says how much of it there is.
void reach(osg::StateSet *state, float fog)
{
    state->removeUniform("brume");
    state->addUniform(new osg::Uniform("brume", fog));
}

} // namespace

/* ---- A lamp ---- */

CarLightType SDCarLight::typeOf(const char *name)
{
    for (int i = 1; i < CAR_LIGHT_TYPE_COUNT; i++)
        if (!strcmp(name, Looks[i].name))
            return (CarLightType)i;
    return CAR_LIGHT_TYPE_NONE;
}

osg::ref_ptr<osg::Node> SDCarLight::init(const Shape &shape, osg::StateSet *state)
{
    const Look &look = Looks[shape.type];
    const bool front = shape.position.x() > 0.0;
    const double a = osg::DegreesToRadians(shape.yaw), b = osg::DegreesToRadians(shape.pitch);
    const osg::Vec3d normal((front ? 1.0 : -1.0) * cos(a) * cos(b), sin(a) * cos(b), sin(b));
    const bool glass = shape.width != 0.0 && shape.height > 0.0;

    type = shape.type;
    flash = shape.flash;
    size = shape.size;
    node = new osg::Group;
    node->setDataVariance(osg::Object::DYNAMIC);

    if (state)
    {
        halo = new SDLightTransform;
        halo->setDataVariance(osg::Object::DYNAMIC);
        halo->setPosition(shape.position);
        halo->setNormal(normal);
        // Just enough to come out of the bodywork, the places given by the cars being a little inside
        halo->setShift(glass ? 0.05 : 0.20);
        halo->setReach(100.0);
        halo->setMatrix(osg::Matrix::scale(2.0 * size, 2.0 * size, 1.0));
        // With a real shape, the halo is only the dazzle around it
        halo->addChild(quad(1.0, 1.0, osg::Vec4(type == CAR_LIGHT_TYPE_RAIN ? osg::Vec3(1.0f, 0.30f, 0.25f) : look.color, glass ? 0.45f : 0.85f)));
        haloForce = ownForce(halo->getChild(0), *state);
        node->addChild(halo.get());

        if (type == CAR_LIGHT_TYPE_RAIN)
        {
            // Water in the air, which the lamp makes red all around: over the spray, so seen through it.
            // Not added to what is behind: on a green car, red and green gave orange
            osg::ref_ptr<osg::StateSet> mist = new osg::StateSet(*state, osg::CopyOp::SHALLOW_COPY);

            mist->setRenderBinDetails(12, "DepthSortedBin");
            reach(mist.get(), flash ? -0.55f : -0.70f);

            osg::Geode *wide = quad(3.4, 3.4, osg::Vec4(Red, 0.60f));
            mistForce = ownForce(wide, *mist);
            mistForce->set(0.0f);
            halo->addChild(wide);
            reach(halo->getChild(0)->getStateSet(), flash ? 0.55f : 0.70f);
        }
    }

    if (glass)
    {
        osg::ref_ptr<osg::Image> image;

        if (!shape.texture.empty())
        {
            osgLoader loader;

            image = loader.LoadImageFile(shape.texture);
            if (!image)
                GfLogError("No image %s for a light\n", shape.texture.c_str());
        }
        if (!image)
        {
            // Plain, with soft corners
            image = new osg::Image;
            image->allocateImage(32, 32, 1, GL_RGBA, GL_UNSIGNED_BYTE);
            for (int y = 0; y < 32; y++)
                for (int x = 0; x < 32; x++)
                {
                    const double dx = std::max(0.0, fabs(x - 15.5) - 9.0), dy = std::max(0.0, fabs(y - 15.5) - 9.0);
                    const double alpha = std::max(0.0, std::min(1.0, (6.5 - sqrt(dx * dx + dy * dy)) / 2.0));

                    memset(image->data(x, y), 255, 3);
                    image->data(x, y)[3] = (unsigned char)(255.0 * alpha);
                }
        }

        // Seen from outside: to the right of the image is the left of the lamp
        osg::Vec3d out = normal, right = osg::Vec3d(0.0, 0.0, 1.0) ^ out;
        right.normalize();
        const osg::Vec3d up = out ^ right, p = shape.position + out * 0.002;

        osg::MatrixTransform *place = new osg::MatrixTransform(osg::Matrix(
            right.x(), right.y(), right.z(), 0.0,
            up.x(), up.y(), up.z(), 0.0,
            out.x(), out.y(), out.z(), 0.0,
            p.x(), p.y(), p.z(), 1.0));
        osg::ref_ptr<osg::StateSet> own = lampState(image.get());

        own->setMode(GL_CULL_FACE, osg::StateAttribute::ON | osg::StateAttribute::PROTECTED);
        own->setAttributeAndModes(new osg::PolygonOffset(-2.0f, -8.0f), osg::StateAttribute::ON);
        place->setDataVariance(osg::Object::DYNAMIC);
        // A negative width turns the image over, not the face
        osg::Geode *lit = quad(fabs(shape.width), shape.height, osg::Vec4(isRed(type) ? Red : look.color, 1.0f));
        if (shape.width < 0.0)
            for (osg::Vec2 &uv : *static_cast<osg::Vec2Array *>(lit->getDrawable(0)->asGeometry()->getTexCoordArray(0)))
                uv.x() = 1.0f - uv.x();
        place->addChild(lit);
        glassForce = ownForce(lit, *own);
        if (type == CAR_LIGHT_TYPE_RAIN)
            reach(lit->getStateSet(), flash ? 0.55f : 0.70f);
        node->addChild(place);
    }

    // Off. Also keeps the optimizer of OSG from removing a group that seems useless.
    node->setNodeMask(NODE_MASK_NONE);

    return node;
}

void SDCarLight::update(const SDCar &car, double now)
{
    const tCarElt *c = car.getCar();
    const int lights = c->_lightCmd;
    const bool running = !(c->_state & RM_CAR_STATE_DNF);
    const bool head = (lights & (RM_LIGHT_HEAD1 | RM_LIGHT_HEAD2)) != 0;
    // 60 to 120 flashes a minute (UN R6)
    const bool blink = fmod(fabs(now), 0.667) < 0.36;
    bool lit = false;
    float level = 1.0f;

    switch (type)
    {
    case CAR_LIGHT_TYPE_BRAKE:
    case CAR_LIGHT_TYPE_BRAKE2:
        lit = running && (c->_brakeCmd > 0.01f || c->_ebrakeCmd > 0.05f);
        break;
    case CAR_LIGHT_TYPE_FRONT:
        lit = (lights & RM_LIGHT_HEAD1) != 0;
        break;
    case CAR_LIGHT_TYPE_FRONT2:
        lit = (lights & RM_LIGHT_HEAD2) != 0;
        break;
    case CAR_LIGHT_TYPE_REAR:
        lit = head;
        break;
    case CAR_LIGHT_TYPE_REVERSE:
        lit = running && c->_gear < 0;
        break;
    case CAR_LIGHT_TYPE_LEFT:
        lit = blink && lights & RM_LIGHT_LEFT;
        break;
    case CAR_LIGHT_TYPE_RIGHT:
        lit = blink && lights & RM_LIGHT_RIGHT;
        break;
    case CAR_LIGHT_TYPE_RAIN:
        lit = running && lights & RM_LIGHT_RAIN;
        if (flash)
        {
            // 4 Hz, 0.125 s on then 0.125 s off: LMGT3 technical regulations 2025, FIA and ACO, article 7.3.3.
            // Each car at its own moment.
            lit = lit && fmod(fabs(now) + 0.083 * c->index, 0.25) < 0.125;
            level = 1.35f;
        }
        break;
    case CAR_LIGHT_TYPE_DRL:
        lit = running && c->_enginerpm > 20.0f;
        // Dimmed when the headlights are on
        level = head ? 0.5f : 1.0f;
        break;
    default:
        break;
    }

    node->setNodeMask(lit ? NODE_MASK_ALL : NODE_MASK_NONE);
    if (!lit)
        return;

    const Look &look = Looks[type];
    const double night = getRender()->getNight();

    // The darker it is, the wider the dazzle
    if (halo)
        halo->setMatrix(osg::Matrix::scale(osg::Vec3d(2.0, 2.0, 0.0) * (size * look.size * (1.0 + 0.2 * night)) + osg::Z_AXIS));
    if (haloForce)
        haloForce->set(look.force * level);
    if (mistForce)
        mistForce->set( std::min(1.0f, 0.5f * c->priv.rainHere + 0.6f * c->priv.wetHere));
    if (glassForce)
        glassForce->set(look.force * level);
}

void SDCarLights::loadStates()
{
    osgLoader loader;

    loader.AddSearchPath("data/textures");
    loader.AddSearchPath("data/img");
    loader.AddSearchPath(".");

    for (int i = 1; i < CAR_LIGHT_TYPE_COUNT; i++)
    {
        osg::ref_ptr<osg::Image> image = loader.LoadImageFile(Looks[i].image);

        state_sets[i] = image ? lampState(image.get()) : NULL;
        if (!image)
            GfLogError("Failed to load car lights texture: %s\n", Looks[i].image);
    }
}

/* ---- Beams ---- */

SDBeams::SDBeams(osg::Group *root)
{
    for (int i = 0; i < Max; i++)
    {
        sources[i] = new osg::LightSource;
        sources[i]->setDataVariance(osg::Object::DYNAMIC);
        sources[i]->getLight()->setDataVariance(osg::Object::DYNAMIC);
        sources[i]->getLight()->setLightNum(First + i);
        sources[i]->setReferenceFrame(osg::LightSource::RELATIVE_RF);
        sources[i]->setCullingActive(false);
        root->addChild(sources[i].get());
    }
    count = new osg::Uniform("nbPhares", 0);
    count->setDataVariance(osg::Object::DYNAMIC);
    root->getOrCreateStateSet()->addUniform(count.get());
}

void SDBeams::update(std::vector<Beam> &beams, float night)
{
    std::sort(beams.begin(), beams.end(), [](const Beam &a, const Beam &b) { return a.distance < b.distance; });

    const int nb = night > 0.0f ? std::min((int)beams.size(), (int)Max) : 0;

    for (int i = 0; i < nb; i++)
    {
        osg::Light *light = sources[i]->getLight();

        light->setPosition(osg::Vec4(beams[i].position, 1.0f));
        light->setDirection(beams[i].direction);
        light->setDiffuse(osg::Vec4(1.0f, 0.95f, 0.86f, night));
        light->setAmbient(osg::Vec4(beams[i].half, beams[i].low ? 1.0f : 0.0f, beams[i].high ? 1.0f : 0.0f, 0.0f));
    }
    count->set(nb);
}

} // namespace osggraph
