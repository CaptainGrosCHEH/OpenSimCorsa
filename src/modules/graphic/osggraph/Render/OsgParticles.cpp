/***************************************************************************

    file        : OsgParticles.cpp
    created     : Sat May 2024 15:52:19 CEST 2024
    copyright   : (C) 2024 by MADBAD
    email       : madbad82@gmail.com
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
#include <cstdlib>

#include <osg/BlendFunc>
#include <osg/Depth>
#include <osg/PolygonOffset>
#include <osg/Program>
#include <osg/Texture2D>
#include <osgDB/ReadFile> // before car.h, which defines _name

#include <robottools.h>
#include <track.h>

#include "Car/OsgCar.h"
#include "OsgMain.h"
#include "OsgRender.h"
#include "OsgEffects.h"
#include "OsgParticles.h"

namespace osggraph {

static float clamp01(float v)
{
    return std::max(0.0f, std::min(1.0f, v));
}

static float random01()
{
    return rand() / (float)RAND_MAX;
}

static float random11()
{
    return 2.0f * random01() - 1.0f;
}

// A soft and uneven puff: the pictures of the game have visible square borders.
static osg::Texture2D *puffTexture(bool round)
{
    static const int Size = 64;
    osg::ref_ptr<osg::Image> image = new osg::Image;

    image->allocateImage(Size, Size, 1, GL_RGBA, GL_UNSIGNED_BYTE);
    for (int y = 0; y < Size; y++)
        for (int x = 0; x < Size; x++)
        {
            const float u = (x + 0.5f) / Size * 2.0f - 1.0f, v = (y + 0.5f) / Size * 2.0f - 1.0f;
            const float r = sqrtf(u * u + v * v);
            const float uneven = round ? 0.0f : 0.16f * sinf(5.0f * u + 2.0f) * cosf(6.0f * v - 1.0f)
                + 0.10f * sinf(11.0f * v + 7.0f * u);
            float a = clamp01((1.0f - r) * (round ? 4.0f : 1.35f) + (1.0f - r) * uneven);
            unsigned char *p = image->data(x, y);

            a = r >= 1.0f ? 0.0f : a * a * (3.0f - 2.0f * a);
            p[0] = p[1] = p[2] = 255;
            p[3] = (unsigned char)(255.0f * a);
        }

    osg::Texture2D *texture = new osg::Texture2D(image.get());

    texture->setWrap(osg::Texture2D::WRAP_S, osg::Texture2D::CLAMP_TO_EDGE);
    texture->setWrap(osg::Texture2D::WRAP_T, osg::Texture2D::CLAMP_TO_EDGE);

    return texture;
}

/* ---- Marks on the ground ---- */

static const size_t MarksPerBlock = 512;
static const size_t NbBlocks = 24;
static const float MarkLength = 0.22f; // m

osg::Node *SDSkidMarks::create(int nWheels)
{
    osg::ref_ptr<osg::Geode> geode = new osg::Geode;

    wheels.assign(nWheels, Wheel());
    blocks.clear();
    next = 0;

    for (size_t b = 0; b < NbBlocks; b++)
    {
        Block block;

        block.vertices = new osg::Vec3Array(4 * MarksPerBlock);
        block.colors = new osg::Vec4Array(4 * MarksPerBlock);
        block.texCoords = new osg::Vec2Array(4 * MarksPerBlock);
        block.geometry = new osg::Geometry;
        block.geometry->setDataVariance(osg::Object::DYNAMIC);
        block.geometry->setUseDisplayList(false);
        block.geometry->setUseVertexBufferObjects(true);
        block.geometry->setVertexArray(block.vertices.get());
        block.geometry->setColorArray(block.colors.get(), osg::Array::BIND_PER_VERTEX);
        block.geometry->setTexCoordArray(0, block.texCoords.get());
        block.geometry->addPrimitiveSet(new osg::DrawArrays(GL_QUADS, 0, 4 * MarksPerBlock));
        block.geometry->setCullingActive(false);
        block.dirty = false;
        geode->addDrawable(block.geometry.get());
        blocks.push_back(block);
    }

    // Rubber is not laid evenly: streaks along the mark, softer on its borders
    osg::ref_ptr<osg::Image> image = new osg::Image;

    image->allocateImage(32, 64, 1, GL_RGBA, GL_UNSIGNED_BYTE);
    for (int y = 0; y < 64; y++)
        for (int x = 0; x < 32; x++)
        {
            const float u = (x + 0.5f) / 32.0f;
            const float border = clamp01(std::min(u, 1.0f - u) * 7.0f);
            const float streak = 0.80f + 0.20f * sinf(u * 47.0f) * sinf(u * 23.0f + 1.0f);
            unsigned char *p = image->data(x, y);

            p[0] = p[1] = p[2] = 255;
            p[3] = (unsigned char)(255.0f * border * streak * (0.86f + 0.14f * random01()));
        }

    osg::Texture2D *texture = new osg::Texture2D(image.get());
    osg::StateSet *state = geode->getOrCreateStateSet();

    texture->setWrap(osg::Texture2D::WRAP_S, osg::Texture2D::CLAMP_TO_EDGE);
    texture->setWrap(osg::Texture2D::WRAP_T, osg::Texture2D::REPEAT);
    texture->setMaxAnisotropy(8);
    state->setTextureAttributeAndModes(0, texture, osg::StateAttribute::ON);
    state->setMode(GL_LIGHTING, osg::StateAttribute::OFF);
    state->setMode(GL_CULL_FACE, osg::StateAttribute::OFF);
    state->setMode(GL_BLEND, osg::StateAttribute::ON);
    state->setAttributeAndModes(new osg::BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA), osg::StateAttribute::ON);
    state->setAttributeAndModes(new osg::Depth(osg::Depth::LEQUAL, 0.0, 1.0, false), osg::StateAttribute::ON);
    state->setAttributeAndModes(new osg::PolygonOffset(-2.0f, -8.0f), osg::StateAttribute::ON);
    state->setRenderBinDetails(3, "RenderBin"); // over the track
    geode->setCullingActive(false);
    geode->setDataVariance(osg::Object::DYNAMIC);

    return geode.release();
}

void SDSkidMarks::add(int index, const osg::Vec3 &pos, float width, const osg::Vec3 &color, float strength)
{
    Wheel &w = wheels[index];

    if (strength <= 0.01f && w.alpha <= 0.01f)
    {
        w.drawing = false;
        w.alpha = 0.0f;
        return;
    }
    if (!w.drawing)
    {
        w.drawing = true;
        w.last = pos;
        w.left = w.right = pos;
        w.alpha = -1.0f; // the direction is not known yet
        return;
    }

    osg::Vec3 way = pos - w.last;
    const float length = way.normalize();

    if (length < MarkLength)
        return;
    if (length > 4.0f) // moved by hand, or too few frames per second
    {
        w.drawing = false;
        w.alpha = 0.0f;
        return;
    }

    const osg::Vec3 across = osg::Vec3(-way.y(), way.x(), 0.0f) * (width * 0.5f);
    const osg::Vec3 left = pos + across, right = pos - across;

    if (w.alpha < 0.0f)
    {
        w.left = w.last + across;
        w.right = w.last - across;
        w.alpha = 0.0f;
    }

    Block &block = blocks[next / MarksPerBlock];
    const size_t v = 4 * (next % MarksPerBlock);
    const float along = w.along + length;

    (*block.vertices)[v] = w.left;
    (*block.vertices)[v + 1] = w.right;
    (*block.vertices)[v + 2] = right;
    (*block.vertices)[v + 3] = left;
    (*block.colors)[v] = (*block.colors)[v + 1] = osg::Vec4(color, w.alpha);
    (*block.colors)[v + 2] = (*block.colors)[v + 3] = osg::Vec4(color, strength);
    (*block.texCoords)[v] = osg::Vec2(0.0f, w.along);
    (*block.texCoords)[v + 1] = osg::Vec2(1.0f, w.along);
    (*block.texCoords)[v + 2] = osg::Vec2(1.0f, along);
    (*block.texCoords)[v + 3] = osg::Vec2(0.0f, along);
    block.dirty = true;
    next = (next + 1) % (MarksPerBlock * NbBlocks);

    w.left = left;
    w.right = right;
    w.last = pos;
    w.alpha = strength;
    w.along = fmodf(along, 64.0f);
}

void SDSkidMarks::flush()
{
    for (size_t b = 0; b < blocks.size(); b++)
        if (blocks[b].dirty)
        {
            blocks[b].vertices->dirty();
            blocks[b].colors->dirty();
            blocks[b].texCoords->dirty();
            blocks[b].dirty = false;
        }
}

/* ---- Exhaust ---- */

// A flame seen from the side, its root on the right, or from behind: a yellow heart in an
// orange body with ragged borders, blue at the end of the pipe.
static osg::StateSet *flameState(bool side)
{
    static const int Size = 64;
    osg::ref_ptr<osg::Image> image = new osg::Image;

    image->allocateImage(Size, Size, 1, GL_RGBA, GL_UNSIGNED_BYTE);
    for (int y = 0; y < Size; y++)
        for (int x = 0; x < Size; x++)
        {
            const float u = (x + 0.5f) / Size, v = (y + 0.5f) / Size * 2.0f - 1.0f;
            float r, root = 0.0f;

            if (side)
            {
                const float d = 1.0f - u; // 0 at the pipe, 1 at the tip
                const float half = 0.16f + 1.5f * d * (1.0f - d) * (1.0f - 0.45f * d)
                    + 0.06f * sinf(19.0f * d) + 0.04f * sinf(41.0f * d + 2.0f);

                r = fabsf(v) / std::max(0.05f, half * 1.4f) + 0.55f * d * d * d;
                root = clamp01(1.0f - d * 4.0f);
            }
            else
            {
                const float w = u * 2.0f - 1.0f, angle = atan2f(v, w);

                r = sqrtf(w * w + v * v) * (1.08f + 0.10f * sinf(5.0f * angle) + 0.07f * sinf(9.0f * angle + 1.0f));
            }

            const float body = clamp01((1.0f - r) * 1.6f), heart = clamp01((0.55f - r) * 2.4f);
            unsigned char *p = image->data(x, y);

            p[0] = (unsigned char)(255.0f * (1.0f - 0.70f * root));
            p[1] = (unsigned char)(255.0f * clamp01(0.36f * (1.0f - 0.2f * root) + 0.52f * heart));
            p[2] = (unsigned char)(255.0f * clamp01(0.05f + 0.40f * heart * heart + 0.90f * root));
            p[3] = (unsigned char)(255.0f * body * body * (3.0f - 2.0f * body));
        }

    osg::Texture2D *texture = new osg::Texture2D(image.get());
    osg::StateSet *state = new osg::StateSet;

    texture->setWrap(osg::Texture2D::WRAP_S, osg::Texture2D::CLAMP_TO_EDGE);
    texture->setWrap(osg::Texture2D::WRAP_T, osg::Texture2D::CLAMP_TO_EDGE);
    state->setTextureAttributeAndModes(0, texture, osg::StateAttribute::ON);
    // Light adds up
    state->setAttributeAndModes(new osg::BlendFunc(GL_SRC_ALPHA, GL_ONE), osg::StateAttribute::ON);
    state->setAttributeAndModes(new osg::Depth(osg::Depth::LEQUAL, 0.0, 1.0, false), osg::StateAttribute::ON);
    state->setMode(GL_LIGHTING, osg::StateAttribute::OFF);
    state->setMode(GL_FOG, osg::StateAttribute::OFF);
    state->setMode(GL_CULL_FACE, osg::StateAttribute::OFF);
    state->setRenderBinDetails(12, "DepthSortedBin");
    SDEffects::glow(state, 2.0f, false);

    return state;
}

static osg::Geometry *quad(const osg::Vec3 &corner, const osg::Vec3 &u, const osg::Vec3 &v, osg::StateSet *state)
{
    osg::Geometry *geometry = osg::createTexturedQuadGeometry(corner, u, v);
    osg::ref_ptr<osg::Vec4Array> white = new osg::Vec4Array;

    white->push_back(osg::Vec4(1.0f, 1.0f, 1.0f, 1.0f));
    geometry->setColorArray(white.get(), osg::Array::BIND_OVERALL);
    geometry->setStateSet(state);

    return geometry;
}

void SDFlames::create(tCarElt *c, osg::Group *carRoot, osg::StateSet *side, osg::StateSet *front)
{
    car = c;
    seen = car->priv.backfires;
    end = -1.0;
    power = 0.0f;
    pipes.clear();
    places.clear();
    visible = new osg::Switch;

    // One flame, 1 m long towards the back, seen from the side, from above and from behind.
    osg::ref_ptr<osg::Geode> flame = new osg::Geode;

    flame->addDrawable(quad(osg::Vec3(-1.0f, 0.0f, -0.32f), osg::Vec3(1.0f, 0.0f, 0.0f), osg::Vec3(0.0f, 0.0f, 0.64f), side));
    flame->addDrawable(quad(osg::Vec3(-1.0f, -0.32f, 0.0f), osg::Vec3(1.0f, 0.0f, 0.0f), osg::Vec3(0.0f, 0.64f, 0.0f), side));
    flame->addDrawable(quad(osg::Vec3(-0.35f, -0.36f, -0.36f), osg::Vec3(0.0f, 0.72f, 0.0f), osg::Vec3(0.0f, 0.0f, 0.72f), front));

    const int nb = std::min(2, (int)GfParmGetEltNb(car->_carHandle, SECT_EXHAUST));

    for (int i = 0; i < nb; i++)
    {
        char path[64];

        snprintf(path, sizeof(path), "%s/%d", SECT_EXHAUST, i + 1);

        const osg::Matrix place = osg::Matrix::translate(
            GfParmGetNum(car->_carHandle, path, PRM_XPOS, NULL, -car->_dimension_x / 2.0f),
            -GfParmGetNum(car->_carHandle, path, PRM_YPOS, NULL, 0.0f),
            GfParmGetNum(car->_carHandle, path, PRM_ZPOS, NULL, 0.1f));
        osg::ref_ptr<osg::MatrixTransform> pipe = new osg::MatrixTransform(place);

        pipe->setDataVariance(osg::Object::DYNAMIC);
        pipe->addChild(flame.get());
        visible->addChild(pipe.get());
        pipes.push_back(pipe);
        places.push_back(place);
    }
    visible->setAllChildrenOff();
    carRoot->addChild(visible.get());
}

void SDFlames::update(double now)
{
    if (pipes.empty())
        return;

    if (car->priv.backfires != seen && !car->priv.backfireFlame)
        seen = car->priv.backfires; // heard, not seen
    else if (car->priv.backfires != seen)
    {
        seen = car->priv.backfires;
        power = car->priv.backfirePower;
        end = now + 0.05 + 0.06 * power;

        for (size_t i = 0; i < pipes.size(); i++)
        {
            const float length = (0.22f + 0.50f * power) * sqrtf(std::max(0.3f, (float)car->_exhaustPower))
                * (0.75f + 0.5f * random01());
            const float width = length * (0.75f + 0.4f * random01());

            pipes[i]->setMatrix(osg::Matrix::scale(length, width, random01() < 0.5f ? width : -width)
                * places[i]);
            visible->setValue(i, power > 0.45f || random01() < 0.7f);
        }
    }
    else if (now > end || now < end - 1.0)
        visible->setAllChildrenOff();
}

/* ---- Puffs ---- */

osg::Node *SDPuffs::create(osg::Texture2D *image, bool falls, bool glows)
{
    falling = falls;
    puffs.clear();
    geometry = new osg::Geometry;
    centres = new osg::Vec3Array(4 * Most);
    corners = new osg::Vec4Array(4 * Most);
    colors = new osg::Vec4Array(4 * Most);

    osg::ref_ptr<osg::Vec2Array> places = new osg::Vec2Array(4 * Most);

    for (int i = 0; i < 4 * Most; i++)
        (*places)[i].set(i % 4 == 1 || i % 4 == 2 ? 1.0f : 0.0f, i % 4 >= 2 ? 1.0f : 0.0f);
    geometry->setDataVariance(osg::Object::DYNAMIC);
    geometry->setUseDisplayList(false);
    geometry->setUseVertexBufferObjects(true);
    geometry->setVertexArray(centres.get());
    geometry->setTexCoordArray(0, places.get(), osg::Array::BIND_PER_VERTEX);
    geometry->setTexCoordArray(1, corners.get(), osg::Array::BIND_PER_VERTEX);
    geometry->setColorArray(colors.get(), osg::Array::BIND_PER_VERTEX);
    quads = new osg::DrawArrays(GL_QUADS, 0, 0);
    geometry->addPrimitiveSet(quads.get());

    osg::Geode *geode = new osg::Geode;
    osg::StateSet *state = geode->getOrCreateStateSet();

    geode->setCullingActive(false);
    geometry->setCullingActive(false);
    geode->addDrawable(geometry.get());
    if (osg::ref_ptr<osg::Program> program = SDEffects::program("bouffee.vert", "bouffee.frag", ""))
        state->setAttributeAndModes(program.get());
    state->addUniform(new osg::Uniform("image0", 0));
    state->addUniform(new osg::Uniform("lueur", glows ? 1.0f : 0.0f));
    state->setTextureAttributeAndModes(0, image);
    state->setMode(GL_LIGHTING, osg::StateAttribute::OFF);
    state->setMode(GL_CULL_FACE, osg::StateAttribute::OFF);
    // Else the threshold of whatever was drawn before would rub out the faint ones
    state->setMode(GL_ALPHA_TEST, osg::StateAttribute::OFF | osg::StateAttribute::PROTECTED);
    state->setAttributeAndModes(new osg::BlendFunc(GL_SRC_ALPHA, glows ? GL_ONE : GL_ONE_MINUS_SRC_ALPHA));
    state->setAttributeAndModes(new osg::Depth(osg::Depth::LESS, 0.0, 1.0, false));
    state->setRenderBinDetails(11, "DepthSortedBin");
    return geode;
}

void SDPuffs::add(const Puff &puff)
{
    if (puffs.size() < Most)
        puffs.push_back(puff);
}

void SDPuffs::advance(float dt)
{
    size_t left = 0;

    for (Puff &p : puffs)
    {
        p.age += dt;
        if (p.age >= p.life)
            continue;
        if (falling)
            p.speed.z() -= 9.81f * dt;
        else
            p.speed *= std::max(0.0f, 1.0f - 0.9f * dt); // the air slows them down
        p.pos += p.speed * dt;
        p.angle += p.spin * dt;
        puffs[left++] = p;
    }
    puffs.resize(left);
}

void SDPuffs::draw()
{
    const size_t left = puffs.size();

    for (size_t i = 0; i < left; i++)
    {
        const Puff &p = puffs[i];
        const float k = p.age / p.life, size = p.size0 + (p.size1 - p.size0) * sqrtf(k);
        const float c = cosf(p.angle) * size, s = sinf(p.angle) * size;
        const osg::Vec4 color(p.color, (p.alpha0 + (p.alpha1 - p.alpha0) * k) * std::min(1.0f, 0.5f + 8.0f * k));
        const osg::Vec2 corner[] = { osg::Vec2(-c + s, -s - c), osg::Vec2(c + s, s - c), osg::Vec2(c - s, s + c), osg::Vec2(-c - s, -s + c) };

        for (int q = 0; q < 4; q++)
        {
            (*centres)[4 * i + q] = p.pos;
            (*corners)[4 * i + q].set(corner[q].x(), corner[q].y(), (float)p.owner, p.pos.z() - p.ground);
            (*colors)[4 * i + q] = color;
        }
    }
    quads->setCount((GLsizei)(4 * left));
    quads->dirty();
    centres->dirty();
    corners->dirty();
    colors->dirty();
}

/* ---- All of them ---- */

void SDParticleSystemManager::initialize(tSituation *s, const tTrack *t)
{
    shutdown();
    track = t;

    node = new osg::Group;
    node->setDataVariance(osg::Object::DYNAMIC);

    osg::ref_ptr<osg::Texture2D> soft = puffTexture(false), round = puffTexture(true);

    node->addChild(marks.create(4 * s->_ncars));
    for (int e = 0; e < NbEffects; e++)
    {
        osg::Node *puffs = systems[e].create(e == Smoke || e == Dust || e == Spray ? soft.get() : round.get(),
            e == Stones || e == Clods || e == Sparks, e == Sparks);

        puffs->getOrCreateStateSet()->addUniform(new osg::Uniform("embruns", e == Spray ? 1.0f : 0.0f));
        node->addChild(puffs);
    }

    osg::ref_ptr<osg::StateSet> side = flameState(true), front = flameState(false);

    pending.assign(NbEffects * 4 * s->_ncars, 0.0f);
    flames.assign(s->_ncars, SDFlames());
    for (int i = 0; i < s->_ncars; i++)
        flames[i].create(s->cars[i], getCars()->getCar(s->cars[i])->getCarOsgGroup().get(), side.get(), front.get());

    last = s->currentTime;
}

void SDParticleSystemManager::emit(int effect, int wheel, float rate, float dt, const osg::Vec3 &pos,
    const osg::Vec3 &velocity, float size, float strength, const osg::Vec3 &color)
{
    float &due = pending[NbEffects * wheel + effect];

    due += rate * dt;

    // Few pictures a second must not mean little spray
    const int most = effect == Spray ? 200 : 12;

    for (int n = 0; due >= 1.0f && n < most; due -= 1.0f, n++)
    {
        SDPuffs::Puff puff;
        osg::Vec3 v = velocity;
        const float shade = 0.90f + 0.10f * random01();
        // Smoke and dust give no light: dark at night, a little lit by the lamps around
        const float night = effect == Sparks ? 0.0f : getRender()->getNight();
        // Water takes the colour of the mist in bouffee.vert, already dark at night
        const osg::Vec3 c = effect == Spray ? osg::Vec3(shade, shade, shade) : color * (shade * (1.0f - 0.72f * night));

        switch (effect)
        {
        case Smoke:
            puff.life = 1.0f + 1.6f * strength + 0.6f * random01();
            puff.size0 = 0.35f * size;
            puff.size1 = (1.6f + 1.8f * strength) * size;
            puff.alpha0 = 0.07f + 0.15f * strength;
            puff.alpha1 = 0.0f;
            v += osg::Vec3(0.7f * random11(), 0.7f * random11(), 0.4f + 0.8f * random01());
            break;
        case Dust:
            puff.life = 1.2f + 1.2f * random01() + 1.6f * strength;
            puff.size0 = 0.35f * size;
            puff.size1 = (1.8f + 1.4f * strength) * size;
            puff.alpha0 = 0.10f + 0.24f * strength;
            puff.alpha1 = 0.0f;
            v += osg::Vec3(0.9f * random11(), 0.9f * random11(), 0.4f + 1.0f * random01());
            break;
        case Stones:
        case Clods:
            puff.life = 0.55f + 0.35f * random01();
            puff.size0 = size;
            puff.size1 = size;
            puff.alpha0 = 1.0f;
            puff.alpha1 = 0.9f;
            v += osg::Vec3(1.2f * random11(), 1.2f * random11(), 1.6f + 2.2f * random01());
            break;
        case Spray:
            // Fine drops, which the air behind the car carries along
            // A slow car stirs little air: its water falls back at once. Estimates, looked at beside photographs.
            puff.life = 0.45f + 2.2f * strength + 0.4f * random01();
            puff.size0 = 0.55f * size;
            puff.size1 = (1.1f + 4.9f * strength) * size;
            puff.alpha0 = 0.10f + 0.70f * strength;
            puff.alpha1 = 0.0f;
            v += osg::Vec3(0.8f * random11(), 0.8f * random11(), 0.25f + 2.6f * strength * random01());
            break;
        default:
            puff.life = 0.25f + 0.35f * random01();
            puff.size0 = size;
            puff.size1 = size * 0.6f;
            puff.alpha0 = 1.0f;
            puff.alpha1 = 0.3f;
            v += osg::Vec3(2.5f * random11(), 2.5f * random11(), 0.5f + 2.5f * random01());
            break;
        }
        puff.color = c;
        puff.owner = wheel / 4;
        puff.ground = pos.z();
        // All along the way since the last picture, not in a heap. What is thrown has 0.45 of the speed of the car.
        puff.pos = pos + osg::Vec3(0.12f * random11(), 0.12f * random11(), 0.04f);
        puff.age = 0.0f;
        if (effect == Spray)
        {
            puff.age = dt * random01();
            if (puff.age >= puff.life)
                continue;
            puff.pos += (v - velocity / 0.45f) * puff.age;
        }
        puff.speed = v;
        puff.angle = 6.28f * random01();
        puff.spin = effect <= Dust || effect == Spray ? random11() : 0.0f;
        systems[effect].add(puff);
    }
    if (due >= 1.0f)
        due = 0.0f;
}

void SDParticleSystemManager::update(tSituation *s)
{
    static const osg::Vec3 White(0.86f, 0.87f, 0.89f), Sand(0.74f, 0.62f, 0.45f), Earth(0.42f, 0.33f, 0.22f),
        Snow(0.95f, 0.96f, 1.0f), Rubber(0.035f, 0.035f, 0.04f), Furrow(0.33f, 0.25f, 0.16f),
        Spark(1.0f, 0.62f, 0.18f), Pebble(0.55f, 0.47f, 0.36f), Clod(0.20f, 0.14f, 0.07f);

    if (!node)
        return;
    // Not before: the scene is optimized before the first picture, which merges and copies
    // the arrays of the marks.
    if (node->getNumParents() == 0)
        getRender()->getRoot()->addChild(node.get());

    const float dt = (float)(s->currentTime - last);

    last = s->currentTime;
    for (size_t i = 0; i < flames.size(); i++)
        flames[i].update(s->currentTime);
    if (dt <= 0.0f || dt > 4.0f)
        return;
    for (int e = 0; e < NbEffects; e++)
        systems[e].advance(dt);

    for (int i = 0; i < s->_ncars; i++)
    {
        tCarElt *car = s->cars[i];

        if (car->_state & RM_CAR_STATE_NO_SIMU || car->index < 0 || car->index >= (int)flames.size())
            continue;

        const float cosY = cosf(car->_yaw), sinY = sinf(car->_yaw);

        for (int k = 0; k < 4; k++)
        {
            const tWheelState &w = car->priv.wheel[k];
            const int wheel = 4 * car->index + k;

            if (!w.seg || !w.seg->surface || !car->_trkPos.seg)
                continue;

            const int kind = w.seg->surface->kind;
            const float x = car->_pos_X + w.relPos.x * cosY - w.relPos.y * sinY;
            const float y = car->_pos_Y + w.relPos.x * sinY + w.relPos.y * cosY;
            const osg::Vec3 ground(x, y, RtTrackHeightG(car->_trkPos.seg, x, y) + 0.015f);

            // How fast the tread slides on the ground
            const float vx = car->_speed_x - car->_yaw_rate * w.relPos.y;
            const float vy = car->_speed_y + car->_yaw_rate * w.relPos.x;
            const float cosW = cosf(w.relPos.az), sinW = sinf(w.relPos.az);
            const float along = vx * cosW + vy * sinW, across = -vx * sinW + vy * cosW;
            const float spin = w.spinVel * car->_wheelRadius(k);
            const float slide = sqrtf((spin - along) * (spin - along) + across * across);
            const float speed = sqrtf(vx * vx + vy * vy);
            const float load = clamp01(w.Fz / 3500.0f);
            const float excess = w.slipOpt > 0.0f ? w.slipNorm / w.slipOpt : 0.0f; // 1 at the limit
            const bool touching = w.Fz > 50.0f;

            // What is thrown goes the way of the tread
            const float back = (spin - along) * 0.25f;
            const osg::Vec3 thrown(-(cosY * cosW - sinY * sinW) * back + 0.15f * car->_speed_X,
                                   -(sinY * cosW + cosY * sinW) * back + 0.15f * car->_speed_Y, 0.0f);

            // Marks: as wide as the tyre is, or as long as its contact when it slides sideways
            const float sideways = speed > 0.5f ? fabsf(across) / (fabsf(along) + fabsf(across) + 0.01f) : 0.0f;
            const float width = car->_tireWidth(k) * (1.0f - 0.35f * sideways);
            osg::Vec3 color = Rubber;
            float strength = 0.0f;

            if (touching && kind <= TR_KIND_KERB)
            {
                const float wet = clamp01(track->local.wetness * 2.0f);

                // Grip is lost beyond 1: this is where rubber is torn off.
                if (slide > 0.8f && excess > 1.15f)
                    strength = (0.12f + 0.62f * clamp01((excess - 1.15f) / 2.2f)) * (0.35f + 0.65f * load) * (1.0f - wet);

                const float heat = clamp01((slide - 2.0f) / 9.0f) * clamp01((excess - 1.3f) / 1.5f) * (0.3f + 0.7f * load);

                if (heat > 0.02f)
                    emit(Smoke, wheel, (8.0f + 34.0f * heat) * (1.0f - 0.8f * wet), dt, ground, thrown,
                         0.45f + 0.35f * heat, heat, White);

                // Water thrown up by the treads, from 50 km/h on (arXiv 2212.08558): light at 80, thick at 150.
                // It depends on the speed and on the depth of the water (FHWA-HRT-15-062). Few and large puffs:
                // each of them covers the picture of the car behind.
                const float deep = clamp01(w.wet * 1.6f - 0.10f), fast = clamp01((speed - 14.0f) / 28.0f);
                const float cloud = deep * fast * sqrtf(fast);

                if (cloud > 0.01f)
                    emit(Spray, wheel, 14.0f + 46.0f * cloud, dt, ground, osg::Vec3(0.45f * car->_speed_X, 0.45f * car->_speed_Y, 0.0f),
                         0.7f, cloud, White);
            }
            else if (touching && kind == TR_KIND_GRAVEL)
            {
                color = Furrow;
                strength = speed > 0.4f || slide > 0.6f ? 0.30f + 0.25f * load : 0.0f;

                const float churn = clamp01(std::max(speed / 22.0f, slide / 9.0f)) * (0.4f + 0.6f * load);

                if (speed > 1.5f || slide > 1.5f)
                {
                    emit(Dust, wheel, 6.0f + 34.0f * churn, dt, ground, thrown, 0.5f + 0.5f * churn, churn, Sand);
                    emit(Stones, wheel, 10.0f + 110.0f * churn, dt, ground, thrown * 1.6f, 0.006f + 0.009f * random01(), 1.0f, Pebble);
                }
            }
            else if (touching && (kind == TR_KIND_GRASS || kind == TR_KIND_DIRT))
            {
                const float churn = clamp01(slide / 8.0f) * (0.4f + 0.6f * load);
                const bool dirt = kind == TR_KIND_DIRT;
                // Gravel left there, 1 on an earth road that nobody swept; mud, which makes no dust
                const float gravel = dirt ? std::min(2.0f, (float)w.loose / 0.012f) : 0.0f;
                const float mud = clamp01(track->local.wetness * 2.5f), fast = clamp01(speed / 30.0f);

                color = dirt ? (mud > 0.4f ? Clod : Furrow) : Clod;
                strength = 0.45f * clamp01((slide - 0.8f) / 4.0f) + (dirt ? 0.25f * mud * clamp01(speed) : 0.0f);
                if (dirt && speed > 4.0f && mud < 0.8f)
                {
                    // Dust grows with the speed (it does as its square or so behind cars on unpaved roads) and with the slide
                    const float cloud = clamp01(fast * fast + 0.8f * churn) * (0.45f + 0.35f * gravel) * (1.0f - mud);

                    emit(Dust, wheel, 8.0f + 48.0f * cloud, dt, ground, thrown, 0.45f + 0.35f * cloud, std::max(cloud, 0.10f), Earth);
                }
                if (dirt && mud < 0.6f && gravel > 0.1f && (slide > 1.0f || speed > 8.0f))
                    emit(Stones, wheel, 70.0f * gravel * clamp01(churn + 0.25f * fast), dt, ground, thrown * 1.5f,
                         0.005f + 0.008f * random01(), 1.0f, Pebble);
                if (slide > 1.5f || (mud > 0.2f && speed > 6.0f))
                    emit(Clods, wheel, 60.0f * churn + (dirt ? 90.0f * mud * clamp01(fast + churn) : 0.0f), dt, ground,
                         thrown * 1.4f, (0.009f + 0.012f * random01()) * (1.0f + 0.6f * mud), 1.0f, Clod);
            }
            else if (touching && kind == TR_KIND_SNOW)
            {
                const float deep = clamp01((float)w.loose / 0.10f); // 0 where it is packed
                const float churn = clamp01(std::max(slide / 8.0f, speed / 40.0f)) * (0.55f + 0.45f * deep);

                color = osg::Vec3(0.55f, 0.57f, 0.62f);
                strength = speed > 0.5f ? 0.25f + 0.25f * deep : 0.0f;
                if (churn > 0.1f)
                    emit(Dust, wheel, 60.0f * churn, dt, ground, thrown, 0.45f + 0.35f * deep, churn, Snow);
                if (slide > 1.5f || (deep > 0.3f && speed > 5.0f))
                    emit(Clods, wheel, 70.0f * clamp01(slide / 8.0f + deep * speed / 30.0f), dt, ground, thrown * 1.4f,
                         0.012f + 0.018f * random01(), 1.0f, Snow);
            }

            marks.add(wheel, ground, width, color, strength);
        }

        // Metal against a wall
        if (car->priv.collision && car->_speed_xy > 2.0f)
        {
            const float *hit = car->priv.collision_state.pos;
            const float hx = hit[0], hy = hit[1];

            if (fabsf(hx) < car->_dimension_x && fabsf(hy) < car->_dimension_y)
                emit(Sparks, 4 * car->index, 25.0f * std::min(6.0f, (float)car->_speed_xy), dt,
                     osg::Vec3(car->_pos_X + hx * cosY - hy * sinY, car->_pos_Y + hx * sinY + hy * cosY,
                               car->_pos_Z - 0.1f),
                     osg::Vec3(0.5f * car->_speed_X, 0.5f * car->_speed_Y, 0.5f), 0.014f, 1.0f, Spark);
        }
    }
    marks.flush();
    for (int e = 0; e < NbEffects; e++)
        systems[e].draw();
}

void SDParticleSystemManager::shutdown()
{
    if (node)
        while (node->getNumParents() > 0)
            node->getParent(0)->removeChild(node.get());
    node = NULL;
    flames.clear();
    pending.clear();
}

} // namespace osggraph
