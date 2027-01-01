/***************************************************************************

    file                 : OsgTrackLight.cpp
    created              : Sun Oct 05 20:13:56 CEST 2014
    copyright            : (C) 2014 Xavier Bertaux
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

#include <cmath>
#include <iterator>
#include <set>
#include <string>
#include <vector>

#include <osg/Geometry>
#include <osg/Texture2D>
#include <osgDB/ReadFile>

#include "OsgScenery.h"

#include <car.h> // RM_FLAG_*

namespace osggraph {

class SDTrackLights::Internal
{
public:
    struct Light
    {
        const tGraphicLightInfo *info;
        int rank;       // of a red light of the start: 0 for the first one to be lit
        int shown;      // 0 off, 1 or 2 on: the two lamps of a post flash in turn
        osg::ref_ptr<osg::Geode> node;
        osg::ref_ptr<osg::StateSet> states[3];
    };

    std::vector<Light> lights;
    int nbReds;
    std::string folder;     // of the track

    Internal(): nbReds(0) { }

    osg::ref_ptr<osg::StateSet> initStateSet(char const *textureFilename);
    void addLight(const osg::ref_ptr<osg::Group> &group, tGraphicLightInfo *info);
    void rankReds();
    void update(const tSituation *s, const tTrackLocalInfo &local);
};

osg::ref_ptr<osg::StateSet>
SDTrackLights::Internal::initStateSet(char const *textureFilename)
{
    // Beside the track, or among the textures that all the tracks share
    osg::ref_ptr<osg::Image> image = osgDB::readImageFile(folder + textureFilename);

    if (!image)
        image = osgDB::readImageFile(std::string("data/textures/") + textureFilename);

    if (!image)
        GfLogError("Failed to load track lights texture: %s\n", textureFilename);

    osg::ref_ptr<osg::Texture2D> texture = new osg::Texture2D;
    texture->setDataVariance(osg::Object::STATIC);
    texture->setWrap(osg::Texture2D::WRAP_S, osg::Texture2D::CLAMP_TO_EDGE);
    texture->setWrap(osg::Texture2D::WRAP_T, osg::Texture2D::CLAMP_TO_EDGE);
    texture->setMaxAnisotropy(16);
    texture->setImage(image);

    osg::ref_ptr<osg::StateSet> stateSet = new osg::StateSet;
    stateSet->setMode(GL_LIGHTING, osg::StateAttribute::OFF | osg::StateAttribute::PROTECTED);
    stateSet->setMode(GL_CULL_FACE, osg::StateAttribute::OFF);
    stateSet->setMode(GL_BLEND, osg::StateAttribute::ON);
    stateSet->setMode(GL_ALPHA_TEST, osg::StateAttribute::OFF);
    stateSet->setTextureAttributeAndModes(0, texture, osg::StateAttribute::ON);

    return stateSet;
}

void
SDTrackLights::Internal::addLight(const osg::ref_ptr<osg::Group> &group, tGraphicLightInfo *info)
{
    if (!info->role)
        return;

    lights.push_back(Light());

    Light *new_light = &lights.back();

    int states = 2;

    osg::Vec3Array *vertexArray = new osg::Vec3Array;
    osg::Vec3Array *normalArray = new osg::Vec3Array;
    osg::Vec4Array *colourArray = new osg::Vec4Array;
    osg::Vec2Array *texArray    = new osg::Vec2Array;

    osg::Vec3 vertex;
    osg::Vec3 normal;
    osg::Vec4 colour;

    colour[ 0 ] = info->red;
    colour[ 1 ] = info->green;
    colour[ 2 ] = info->blue;
    colour[ 3 ] = 1.0f;
    colourArray->push_back( colour );

    vertex[ 0 ] = info->topleft.x;
    vertex[ 1 ] = info->topleft.y;
    vertex[ 2 ] = info->topleft.z;
    vertexArray->push_back( vertex );
    vertex[ 2 ] = info->bottomright.z;
    vertexArray->push_back( vertex );
    vertex[ 0 ] = info->bottomright.x;
    vertex[ 1 ] = info->bottomright.y;
    vertex[ 2 ] = info->topleft.z; //?
    vertexArray->push_back( vertex );
    vertex[ 2 ] = info->topleft.z;
    vertex[ 2 ] = info->bottomright.z; //?
    vertexArray->push_back( vertex );

    normal[ 0 ] = info->bottomright.y - info->topleft.y;
    normal[ 1 ] = info->topleft.x - info->bottomright.x;
    normal[ 2 ] = 0.0;
    normal.normalize();
    normalArray->push_back( normal );

    // The top of the image at the top
    texArray->push_back( osg::Vec2(0.0f, 1.0f) );
    texArray->push_back( osg::Vec2(0.0f, 0.0f) );
    texArray->push_back( osg::Vec2(1.0f, 1.0f) );
    texArray->push_back( osg::Vec2(1.0f, 0.0f) );

    if( info->role == GR_TRACKLIGHT_START_YELLOW || info->role == GR_TRACKLIGHT_POST_YELLOW ||
        info->role == GR_TRACKLIGHT_POST_GREEN || info->role == GR_TRACKLIGHT_POST_RED ||
        info->role == GR_TRACKLIGHT_POST_BLUE || info->role == GR_TRACKLIGHT_POST_WHITE ||
        info->role == GR_TRACKLIGHT_PIT_BLUE )
    {
        states = 3;
    }

    osg::Geometry *geometry = new osg::Geometry;
    geometry->setVertexArray(vertexArray);
    geometry->setTexCoordArray(0, texArray, osg::Array::BIND_PER_VERTEX);
    geometry->setNormalArray(normalArray, osg::Array::BIND_OVERALL);
    geometry->setColorArray(colourArray, osg::Array::BIND_OVERALL);
    geometry->addPrimitiveSet( new osg::DrawArrays(osg::PrimitiveSet::TRIANGLE_STRIP, 0, vertexArray->size()) );


    osg::ref_ptr<osg::StateSet> onState = initStateSet(info->onTexture);
    osg::ref_ptr<osg::StateSet> offState= initStateSet(info->offTexture);

    new_light->info = info;
    new_light->rank = new_light->shown = 0;
    if (states == 3 && info->index % 2)
    {
        new_light->states[0] = offState;
        new_light->states[1] = offState;
        new_light->states[2] = onState;
    }
    else
    {
        new_light->states[0] = offState;
        new_light->states[1] = onState;
        new_light->states[2] = offState;
    }

    new_light->node = new osg::Geode;
    new_light->node->addDrawable(geometry);

    new_light->node->setStateSet( new_light->states[0] );

    group->addChild( new_light->node );
}

// The greatest index is lit first. Those with the same one are lit together.
void
SDTrackLights::Internal::rankReds()
{
    std::set<int> known;

    for (const Light &l : lights)
        if (l.info->role == GR_TRACKLIGHT_START_RED)
            known.insert(-l.info->index);
    nbReds = (int)known.size();
    for (Light &l : lights)
        if (l.info->role == GR_TRACKLIGHT_START_RED)
            l.rank = (int)std::distance(known.begin(), known.find(-l.info->index));
}

void
SDTrackLights::Internal::update(const tSituation *s, const tTrackLocalInfo &local)
{
    const double now = s->currentTime;
    const bool race = s->_raceType == RM_TYPE_RACE, before = now < 0 || s->_formation;
    const bool open = now >= 0 && (s->_totTime < 0 || now < s->_totTime);
    const int phase = fmod(now + 120.0, 0.6) < 0.3 ? 1 : 2;

    for (Light &l : lights)
    {
        const int sector = l.info->sector;
        const int flags = sector >= 0 && sector < local.nbFlagSectors ? local.sectorFlags[sector] : 0;
        const bool yellow = flags & (RM_FLAG_YELLOW | RM_FLAG_DOUBLE_YELLOW);
        bool on = false, flashes = true;

        switch (l.info->role)
        {
        case GR_TRACKLIGHT_START_RED:
            flashes = false;
            if (!race)
                on = !open;
            else if (s->_startType == RM_START_LIGHTS)
                on = l.rank * 5 < s->_startLights * nbReds;
            else if (s->_startType == RM_START_ROLLING)
                on = before;    // red, then green
            else
                on = now < 0 && l.rank < -now * nbReds / 2;
            break;
        case GR_TRACKLIGHT_START_GREEN:
            flashes = false;
            on = race ? s->_startType == RM_START_ROLLING && !before && now < s->_greenTime + 30 : open;
            break;
        case GR_TRACKLIGHT_START_GREENSTART:
            flashes = false;
            on = open && !before && (!race || now < s->_greenTime + 30);
            break;
        case GR_TRACKLIGHT_START_YELLOW:
            on = race && now >= 0 && s->_formation;
            break;
        case GR_TRACKLIGHT_POST_YELLOW:
            on = yellow;
            break;
        case GR_TRACKLIGHT_POST_GREEN:
            on = flags & RM_FLAG_GREEN && !yellow;
            break;
        case GR_TRACKLIGHT_POST_RED:
            on = flags & RM_FLAG_RED;
            break;
        case GR_TRACKLIGHT_POST_BLUE:
            on = flags & RM_FLAG_BLUE && !yellow;
            break;
        case GR_TRACKLIGHT_POST_WHITE:
            on = flags & RM_FLAG_WHITE && !yellow;
            break;
        case GR_TRACKLIGHT_PIT_RED:
            flashes = false;
            on = local.pitExit == 0;
            break;
        case GR_TRACKLIGHT_PIT_GREEN:
            flashes = false;
            on = local.pitExit != 0;
            break;
        case GR_TRACKLIGHT_PIT_BLUE:
            on = local.pitExit == 2;
            break;
        default:
            break;
        }

        const int shown = !on ? 0 : flashes ? phase : 1;

        if (shown != l.shown)
        {
            l.shown = shown;
            l.node->setStateSet(l.states[shown]);
        }
    }
}

SDTrackLights::SDTrackLights(void):
    internal(), track(NULL)
{
}

SDTrackLights::~SDTrackLights(void)
{
    if (internal) delete internal;
}

void SDTrackLights::build(const tTrack *track)
{
    if (internal) delete internal;

    internal = new Internal;
    if (track->filename)
    {
        const std::string file = track->filename;

        internal->folder = file.substr(0, file.find_last_of("/\\") + 1);
    }
    _osgtracklight = new osg::Group;

    for(int i = 0; i < track->graphic.nb_lights; ++i)
        internal->addLight( _osgtracklight, &track->graphic.lights[i] );
    internal->rankReds();
    this->track = track;
}

void SDTrackLights::update(const tSituation *s)
{
    if (internal) internal->update(s, track->local);
}

} // namespace osggraph
