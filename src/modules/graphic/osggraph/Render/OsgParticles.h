/***************************************************************************

    file        : OsgParticles.h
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
#include <osg/Geode>
#include <osg/Geometry>
#include <osg/MatrixTransform>
#include <osg/Switch>
#include <osg/Texture2D>

#include <vector>

#include <car.h>
#include <raceman.h>
#include <track.h>

namespace osggraph {

/** What the tyres leave on the ground. One pool for all the cars: the oldest marks go first. */
class SDSkidMarks
{
public:
    osg::Node *create(int nWheels);
    void add(int wheel, const osg::Vec3 &pos, float width, const osg::Vec3 &color, float strength);
    void flush(); ///< to be called once per frame, after all the wheels

private:
    struct Wheel
    {
        Wheel() : drawing(false), alpha(0.0f), along(0.0f) {}
        bool drawing;
        osg::Vec3 last, left, right;
        float alpha, along;
    };
    struct Block
    {
        osg::ref_ptr<osg::Geometry> geometry;
        osg::ref_ptr<osg::Vec3Array> vertices;
        osg::ref_ptr<osg::Vec4Array> colors;
        osg::ref_ptr<osg::Vec2Array> texCoords;
        bool dirty;
    };

    std::vector<Wheel> wheels;
    std::vector<Block> blocks;
    size_t next;
};

/** Puffs of smoke, drops, stones, all of one kind. Not osgParticle: its puffs cannot be lit by the
    headlights, nor fade near the eye. */
class SDPuffs
{
public:
    struct Puff
    {
        osg::Vec3 pos, speed, color;
        float life, age;        // s
        float size0, size1;     // m, half of a side, when it is born and when it dies
        float alpha0, alpha1;
        float angle, spin;      // rad, rad/s
        int owner;              // index of the car whose wheels threw it
        float ground;           // m, height of the track where it was born
    };

    osg::Node *create(osg::Texture2D *image, bool falls, bool glows);
    void advance(float dt);
    void add(const Puff &puff);
    void draw();    ///< once all of them have been added

private:
    enum { Most = 3000 };
    std::vector<Puff> puffs;
    bool falling;
    osg::ref_ptr<osg::Geometry> geometry;
    osg::ref_ptr<osg::Vec3Array> centres;
    osg::ref_ptr<osg::Vec4Array> corners;
    osg::ref_ptr<osg::Vec4Array> colors;
    osg::ref_ptr<osg::DrawArrays> quads;
};

/** Flames at the end of the exhaust pipes of a car. */
class SDFlames
{
public:
    void create(tCarElt *car, osg::Group *carRoot, osg::StateSet *side, osg::StateSet *front);
    void update(double now);

private:
    tCarElt *car;
    int seen;
    double end;
    float power;
    std::vector<osg::ref_ptr<osg::MatrixTransform> > pipes;
    std::vector<osg::Matrix> places;
    osg::ref_ptr<osg::Switch> visible;
};

/** Smoke, dust, stones, sparks, tyre marks and exhaust flames of all the cars. */
class SDParticleSystemManager
{
public:
    void initialize(tSituation *s, const tTrack *track);
    void update(tSituation *s);
    void shutdown();

private:
    enum { Smoke, Dust, Stones, Clods, Sparks, Spray, NbEffects };

    void emit(int effect, int wheel, float rate, float dt, const osg::Vec3 &pos, const osg::Vec3 &velocity,
              float size, float strength, const osg::Vec3 &color);

    osg::ref_ptr<osg::Group> node;
    SDPuffs systems[NbEffects];
    std::vector<float> pending;
    std::vector<SDFlames> flames;
    SDSkidMarks marks;
    const tTrack *track;
    double last;
};

} // namespace osggraph
