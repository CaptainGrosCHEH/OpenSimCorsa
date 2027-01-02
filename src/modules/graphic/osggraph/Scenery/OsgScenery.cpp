/***************************************************************************

    file                 : OsgScenery.cpp
    created              : Mon Aug 21 20:13:56 CEST 2012
    copyright            : (C) 2012 Xavier Bertaux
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

#include <osg/MatrixTransform>
#include <osgDB/ReadFile>
#include <osgDB/WriteFile>
#include <osgDB/Registry>
#include <osg/Light>
#include <osg/LightSource>
#include <osg/Camera>
#include <osg/Depth>
#include <osg/Geode>
#include <osg/LOD>
#include <osg/TriangleFunctor>
#include <osg/ShapeDrawable>
#include <osg/Texture2D>

#include "OsgMain.h"
#include "OsgScenery.h"
#include "OsgLoader.h"

#include <glfeatures.h>	//gluXXX
#include <robottools.h>	//RtXXX()
#include <portability.h>

namespace osggraph {

double SDScenery::grWrldX = 0.0;
double SDScenery::grWrldY = 0.0;
double SDScenery::grWrldZ = 0.0;
double SDScenery::grWrldMaxSize = 0.0;

SDScenery::SDScenery(void) :
    m_background(NULL),
    m_pit(NULL),
    m_tracklights(NULL),
    _scenery(NULL)
{
    _max_visibility = 0;
    _nb_cloudlayer = 0;
    _DynamicSkyDome = 0;
    _SkyDomeDistance = 0;
    _SkyDomeDistThresh = 12000;

    _bgsky =  false;
    _speedWay = false;
    _speedWayLong = false;
}

SDScenery::~SDScenery(void)
{
    delete	m_background;
    delete  m_pit;
    delete  m_tracklights;

    if(_scenery != NULL)
    {
        _scenery->removeChildren(0, _scenery->getNumChildren());
        _scenery = NULL;
    }
}

// A gate across the road, at the start (green) or at the finish (chequered) of a special stage.
static osg::ref_ptr<osg::Node> stageGate(const tTrack *track, tdble at, bool finish)
{
    tTrackSeg *seg = track->seg; // the last one
    while (at < seg->lgfromstart)
        seg = seg->prev;

    tTrkLocPos pos;
    memset(&pos, 0, sizeof(pos));
    pos.seg = seg;
    pos.type = TR_LPOS_MAIN;
    pos.toStart = (at - seg->lgfromstart) / (seg->type == TR_STR ? 1.0f : seg->radius);

    osg::Vec3 foot[2];
    for (int side = 0; side < 2; side++)
    {
        // Beside the road, on the ground next to it
        tdble x, y;
        pos.toRight = side ? track->width : 0.0f;
        RtTrackLocal2Global(&pos, &x, &y, TR_TORIGHT);
        foot[side].set(x, y, RtTrackHeightL(&pos));
    }
    osg::Vec3 across = foot[1] - foot[0];
    across.normalize();
    foot[0] -= across * 1.2f;
    foot[1] += across * 1.2f;

    osg::ref_ptr<osg::Image> image = new osg::Image;
    image->allocateImage(8, 8, 1, GL_RGB, GL_UNSIGNED_BYTE);
    for (int i = 0; i < 64; i++)
    {
        const bool light = !finish || ((i / 8 / 2 + i % 8 / 2) & 1);
        unsigned char *p = image->data(i % 8, i / 8);
        p[0] = finish ? (light ? 240 : 15) : 20;
        p[1] = finish ? (light ? 240 : 15) : 170;
        p[2] = finish ? (light ? 240 : 15) : 60;
    }
    osg::ref_ptr<osg::Texture2D> texture = new osg::Texture2D(image.get());
    texture->setFilter(osg::Texture::MIN_FILTER, osg::Texture::LINEAR);
    texture->setFilter(osg::Texture::MAG_FILTER, osg::Texture::NEAREST);

    osg::ref_ptr<osg::Geode> gate = new osg::Geode;
    gate->getOrCreateStateSet()->setTextureAttributeAndModes(0, texture.get(), osg::StateAttribute::ON);
    gate->getOrCreateStateSet()->setMode(GL_CULL_FACE, osg::StateAttribute::OFF);

    const float height = 6.0f, wide = (foot[1] - foot[0]).length();
    osg::Quat turn;
    turn.makeRotate(osg::Vec3(1, 0, 0), osg::Vec3(across.x(), across.y(), 0));
    for (int side = 0; side < 2; side++)
        gate->addDrawable(new osg::ShapeDrawable(new osg::Box(foot[side] + osg::Vec3(0, 0, height / 2 - 0.5f), 0.4f, 0.4f, height + 1.0f)));
    osg::ref_ptr<osg::Box> banner = new osg::Box((foot[0] + foot[1]) / 2 + osg::Vec3(0, 0, height), wide, 0.3f, 1.2f);
    banner->setRotation(turn);
    gate->addDrawable(new osg::ShapeDrawable(banner.get()));

    return gate;
}

int SDScenery::LoadScene(const tTrack *track)
{
    void		*hndl = grTrackHandle;
    const char	*acname;
    TrackCover::begin(track);
    char 		buf[256];

    GfLogDebug("Initialisation class SDScenery\n");

    m_background = new SDBackground;
    m_pit = new SDPit;
    m_tracklights = new SDTrackLights;
    _scenery = new osg::Group;

    // Load graphics options.
    LoadGraphicsOptions();

    if(grHandle == NULL)
    {
        grHandle = GfParmReadFileLocal(GR_PARAM_FILE, GFPARM_RMODE_STD | GFPARM_RMODE_REREAD);
    }//if grHandle

    /* Determine the world limits */
    grWrldX = (int)(track->max.x - track->min.x + 1);
    grWrldY = (int)(track->max.y - track->min.y + 1);
    grWrldZ = (int)(track->max.z - track->min.z + 1);
    grWrldMaxSize = (int)(MAX(MAX(grWrldX, grWrldY), grWrldZ));

    if (strcmp(track->category, "speedway") == 0)
    {
        _speedWay = true;
        if (strcmp(track->subcategory, "long") == 0)
            _speedWayLong = true;
        else
            _speedWayLong = false;
    }
    else
        _speedWay = false;

    GfLogDebug("SpeedWay = %d - SubCategory = %d\n", _speedWay, _speedWayLong);

    acname = GfParmGetStr(hndl, TRK_SECT_GRAPH, TRK_ATT_3DDESC, "track.ac");

    GfLogDebug("ACname = %s\n", acname);

    if (strlen(acname) == 0)
    {
        GfLogError("No specified track 3D model file\n");
    }

    _bgsky = strcmp(GfParmGetStr(grHandle, GR_SCT_GRAPHIC, GR_ATT_DYNAMICSKYDOME, GR_ATT_DYNAMICSKYDOME_DISABLED), GR_ATT_DYNAMICSKYDOME_ENABLED) == 0;
    if (_bgsky)
    {
        snprintf(buf, 256, "tracks/%s/%s/", track->category, track->internalname);
        m_background->build(grWrldX, grWrldY, grWrldZ, buf);
        GfLogDebug("Background loaded\n");
    }

    snprintf(buf, 256, "tracks/%s/%s/", track->category, track->internalname);

    std::string ext = osgDB::getFileExtension(acname);

    if (ext == "acc")
    {
        GfLogDebug("Load 3D Model Scene ACC\n");
        if (!LoadTrack(buf, acname))
        {
            GfLogError("LoadTrack %s%s failed\n", buf, acname);
            return -1;
        }
    }
    else
    {
        std::string localdir = GfLocalDir(), datadir = GfDataDir();
        osgDB::FilePathList pathList = osgDB::Registry::instance()->getDataFilePathList();
        pathList.push_back(localdir + buf);
        pathList.push_back(datadir + buf);
        pathList.push_back(datadir + "data/objects/");
        pathList.push_back(datadir + "data/textures/");
        osgDB::Registry::instance()->setDataFilePathList(pathList);
        osg::ref_ptr<osg::Node> pTrack = osgDB::readNodeFile(acname);

        if (ext =="ac")
        {
            osg::ref_ptr<osg::MatrixTransform> rot = new osg::MatrixTransform;
            osg::Matrix mat( 1.0f,  0.0f, 0.0f, 0.0f,
                0.0f,  0.0f, 1.0f, 0.0f,
                0.0f, -1.0f, 0.0f, 0.0f,
                0.0f,  0.0f, 0.0f, 1.0f);
            rot->setMatrix(mat);
            rot->addChild(pTrack);
            _scenery->addChild(rot.get());
        }
        else
        {
            _scenery->addChild(pTrack.get());
        }
    }

    m_pit->build(track);
    _scenery->addChild(m_pit->getPit());

    if (track->local.stageFinish > 0)
    {
        _scenery->addChild(stageGate(track, track->local.stageStart, false));
        _scenery->addChild(stageGate(track, track->local.stageFinish, true));
    }

    m_tracklights->build(track);
    //_scenery->addChild(m_tracklights->getTrackLight());

    osgDB::Registry::instance()->setDataFilePathList( osgDB::FilePathList() );
    osgDB::Registry::instance()->clearObjectCache();
    TrackCover::end();
    return 0;
}

void SDScenery::LoadSkyOptions()
{
    // Sky dome / background.
    _SkyDomeDistance = (unsigned)(GfParmGetNum(grHandle, GR_SCT_GRAPHIC, GR_ATT_SKYDOMEDISTANCE, 0, 0) + 0.5);
    if (_SkyDomeDistance > 0 && _SkyDomeDistance < _SkyDomeDistThresh)
        _SkyDomeDistance = _SkyDomeDistThresh; // If user enabled it (>0), must be at least the threshold.

    _DynamicSkyDome = _SkyDomeDistance > 0 && strcmp(GfParmGetStr(grHandle, GR_SCT_GRAPHIC, GR_ATT_DYNAMICSKYDOME, GR_ATT_DYNAMICSKYDOME_DISABLED),
                                                     GR_ATT_DYNAMICSKYDOME_ENABLED) == 0;

    GfLogDebug("Graphic options : Sky dome : distance = %u m, dynamic = %s\n",
              _SkyDomeDistance, _DynamicSkyDome ? "true" : "false");

    _max_visibility = (unsigned)(GfParmGetNum(grHandle, GR_SCT_GRAPHIC, GR_ATT_VISIBILITY, 0, 0));
}

void SDScenery::LoadGraphicsOptions()
{
    if (!grHandle)
    {
        grHandle = GfParmReadFileLocal(GR_PARAM_FILE, GFPARM_RMODE_STD | GFPARM_RMODE_REREAD);
    }//if grHandle

    LoadSkyOptions();
}

void SDScenery::ShutdownScene(void)
{
    //delete loader;
    _scenery->removeChildren(0, _scenery->getNumChildren());
    _scenery = NULL;
}

namespace
{

// Mean length of the sides of the triangles: tells grass and stones from trees
struct MeanSide
{
    double sum = 0.0;
    unsigned nb = 0;

    void operator()(const osg::Vec3 &a, const osg::Vec3 &b, const osg::Vec3 &c, bool = false)
    {
        sum += (b - a).length() + (c - b).length() + (a - c).length();
        nb += 3;
    }
};

// The plants of a track come in blocks some 100 m wide, named FL and a number. Small ones, which cannot be seen from afar,
// are not drawn beyond some distance, nor the soft edges of the leaves, which are drawn on top of the leaves themselves.
class Plants : public osg::NodeVisitor
{
public:
    Plants(float small, float edges) : osg::NodeVisitor(TRAVERSE_ALL_CHILDREN), small(small), edges(edges) {}

    void apply(osg::Group &group) override
    {
        if (group.getName().compare(0, 2, "FL") == 0)
            found.push_back(&group);
        else
            traverse(group);
    }

    unsigned finish()
    {
        for (osg::ref_ptr<osg::Group> &group : found)
        {
            const osg::BoundingSphere ball = group->getBound();
            std::vector<osg::ref_ptr<osg::Node> > kids;

            for (unsigned i = 0; i < group->getNumChildren(); i++)
                kids.push_back(group->getChild(i));
            group->removeChildren(0, group->getNumChildren());

            for (osg::ref_ptr<osg::Node> &kid : kids)
            {
                osg::Geode *geode = kid->asGeode();
                osg::TriangleFunctor<MeanSide> size;

                for (unsigned i = 0; geode && i < geode->getNumDrawables(); i++)
                    geode->getDrawable(i)->accept(size);

                const osg::StateSet *state = geode ? geode->getStateSet() : NULL;
                const osg::Depth *depth = state ? dynamic_cast<const osg::Depth *>(state->getAttribute(osg::StateAttribute::DEPTH)) : NULL;
                const bool soft = depth && !depth->getWriteMask();
                const bool little = size.nb && size.sum / size.nb < 1.0;
                float range = soft ? edges : 1e9f;

                if (little)
                    range = std::min(range, small);
                if (range <= 0.0f)
                    continue;
                if (range > 1e8f)
                {
                    group->addChild(kid.get());
                    continue;
                }

                osg::ref_ptr<osg::LOD> lod = new osg::LOD;

                lod->setCenterMode(osg::LOD::USER_DEFINED_CENTER);
                lod->setCenter(ball.center());
                lod->setRadius(ball.radius());
                lod->addChild(kid.get(), 0.0f, range + ball.radius());
                group->addChild(lod.get());
            }
        }

        return found.size();
    }

private:
    const float small, edges; // m from the edge of the block
    std::vector<osg::ref_ptr<osg::Group> > found;
};

} // namespace

bool SDScenery::LoadTrack(const std::string &dir, const std::string &file)
{
    std::string localdir = GfLocalDir();
    osgLoader loader;
    loader.AddSearchPath(localdir + dir);
    loader.AddSearchPath(dir);
    loader.AddSearchPath("data/textures/");

    std::string path = dir + file;
    osg::Node *pTrack;
    osgLoader::loadedModels loaded;

    if ((pTrack = loader.Load3dFile(loaded, GfLocalDir() + path))
        || (pTrack = loader.Load3dFile(loaded, path)))
    {
        const std::string level = GfParmGetStr(grHandle, GR_SCT_GRAPHIC, GR_ATT_VEGETATION, "medium");
        Plants plants(level == "low" ? 40.0f : level == "high" ? 220.0f : 100.0f, level == "low" ? 0.0f : level == "high" ? 400.0f : 60.0f);

        pTrack->accept(plants);
        GfLogInfo("Plants: %u blocks, %s\n", plants.finish(), level.c_str());
        pTrack->getOrCreateStateSet()->setRenderBinDetails(TRACKBIN,"RenderBin");
        _scenery->addChild(pTrack);
#if 0
        std::string Tpath = GfLocalDir();
        Tpath = Tpath+"/track.osg";
        osgDB::writeNodeFile( *pTrack, Tpath);
#endif
    }
    else
        return false;

    return true;
}

void SDScenery::reposition(double X, double Y, double Z)
{
    m_background->reposition(X, Y, getWorldZ() / 2);
}

void SDScenery::update_tracklights(const tSituation *s)
{
    m_tracklights->update(s);
}

} // namespace osggraph
