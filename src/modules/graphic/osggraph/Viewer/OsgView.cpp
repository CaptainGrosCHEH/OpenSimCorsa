/***************************************************************************

    file        : OsgViewer.cpp
    created     : Sun Jan 13 22:11:03 CEST 2013
    copyright   : (C) 2013 by Xavier Bertaux
    email       : bertauxx@yahoo.fr

 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

// include RenderInfo first which contains a word "_style"
// which can be replaced by the same preprocessor definition from <car.h>
// and GCC will raise a strange untrackable compilation error
#include <osg/RenderInfo>
#include <osg/Camera>
#include <osg/Geometry>
#include <osg/Program>

#include <tgfclient.h>
#include <graphic.h>

#include "OsgMain.h"
#include "OsgView.h"
#include "OsgCar.h"
#include "OsgEffects.h"
#include "OsgRender.h"
#include "OsgNodeMask.h"

#include <raceman.h>        	//tSituation
#include <car.h>		//tCarElt

namespace osggraph {

static char buf[1024];
static char path[1024];
static char path2[1024];

static const float MirrorShape = 4.2f; // width / height, of the one at the top of the screen

SDView::SDView(int id, osg::Camera * c, int x, int y, int width, int height,
                osg::Camera * mc)
{
    this->x =x;
    this->y =y;
    this->width= width;
    this->height = height;
    viewOffset =0;
    cam = c;
    camFrontFace = new osg::FrontFace();
    cam->getOrCreateStateSet()->setAttribute(camFrontFace);

    mirrorCam = mc;
    mirrors = GfParmGetStr(grHandle, GR_SCT_GRAPHIC, GR_ATT_MIRRORS, GR_VAL_MIRRORS_CAR);
    mirrorWidth = GfParmGetNum(grHandle, GR_SCT_GRAPHIC, GR_ATT_MIRROR_WIDTH, "%", 32.0f) / 100.0f;
    mirrorTop = GfParmGetNum(grHandle, GR_SCT_GRAPHIC, GR_ATT_MIRROR_TOP, "%", 7.0f) / 100.0f;
    mirrorField = GfParmGetNum(grHandle, GR_SCT_GRAPHIC, GR_ATT_MIRROR_FIELD, NULL, 50.0f);
    mirrorEveryOther = !strcmp(GfParmGetStr(grHandle, GR_SCT_GRAPHIC, GR_ATT_MIRROR_QUALITY, GR_VAL_MIRROR_MEDIUM), GR_VAL_MIRROR_LOW);
    frames = 0;


    tdble fovFactor = 1;
    tdble fixedFar = 80000.0;
    mirror = new SDCarCamMirror(
                this,
                -1,
                0,					// drawCurr
                1,					// drawBG
                50.0,				// fovy
                0.0,				// fovymin
                360.0,				// fovymax
                0.3,				// near
                fixedFar ? fixedFar : 300.0 * fovFactor, // far
                fixedFar ? 2*fixedFar/3 : 200.0 * fovFactor,	// fogstart
                fixedFar ? fixedFar : 300.0 * fovFactor	// fogend
                           );
    // mirror->setProjection();

    this->id = id;
    curCar = NULL;
    cars = 0;
    selectNextFlag=false;
    selectPrevFlag=false;
}

SDView::~SDView()
{
    delete cameras;
}

// The next choice, among those that make a difference here
void SDView::switchMirror(void)
{
    static const struct { const char *name, *text; } Choices[] =
    {
        { GR_VAL_MIRRORS_CAR, "ceux de la voiture" }, { GR_VAL_MIRRORS_VIRTUAL, "en haut de l'\xC3\xA9" "cran" },
        { GR_VAL_MIRRORS_BOTH, "les deux" }, { GR_VAL_MIRRORS_NONE, "aucun" }
    };
    const SDCar *car = getCars()->getCar(curCar);
    const bool real = inCabin() && car && car->hasMirrors();
    int now = 0;

    for (int i = 0; i < 4; i++)
        if (mirrors == Choices[i].name)
            now = i;
    if (real)
        now = (now + 1) % 4;
    else
        now = now == 3 ? 0 : 3;
    mirrors = Choices[now].name;
    GfuiNotice((std::string("R\xC3\xA9troviseurs : ") + (real || now ? Choices[now].text : Choices[1].text)).c_str());
    GfParmSetStr(grHandle, GR_SCT_GRAPHIC, GR_ATT_MIRRORS, mirrors.c_str());
    GfParmWriteFile(NULL, grHandle, "Graph");
}

// See the lists in SDCameras: driver (2), bonnet, bumper, two looking back, dashboard
bool SDView::inCabin() const
{
    const int list = cameras->getIntSelectedList(), number = cameras->getIntSelectedCamera();

    return list == 0 && (number < 2 || number == 6);
}

void SDView::Init(tSituation *s)
{
    cameras = new SDCameras(this, s->_ncars);
    loadParams(s);
}

void SDView::setCurrentCar(tCarElt *newCurCar)
{
    curCar = newCurCar;
    ((SDCars*)getCars())->markCarCurrent(curCar);
}

/* Update screen display */
void SDView::update(tSituation *s, const SDFrameInfo* frameInfo)
{
    int carChanged = 0;
    if (selectNextFlag)
    {
        for (int i = 0; i < (s->_ncars - 1); i++)
        {
            if (curCar == s->cars[i])
            {
                curCar = s->cars[i + 1];
                carChanged = 1;
                GfOut("Car Next\n");
                break;
            }
        }

        selectNextFlag = false;
    }

    if (selectPrevFlag)
    {
        for (int i = 1; i < s->_ncars; i++)
        {
            if (curCar == s->cars[i])
            {
                curCar = s->cars[i - 1];
                carChanged = 1;
                GfOut("Car Previous\n");
                break;
            }
        }

        selectPrevFlag = false;
    }

    if (carChanged)
    {
        sprintf(path, "%s/%d", GR_SCT_DISPMODE, id);
        GfParmSetStr(grHandle, path, GR_ATT_CUR_DRV, curCar->_name);
        loadParams (s);
        //board->setWidth(fakeWidth);
        GfParmWriteFile(NULL, grHandle, "Graph");
        ((SDCars*)getCars())->markCarCurrent(curCar);
    }

    cameras->update(curCar, s);
    updateMirrors(s);

    // Rain and spray stay outside
    if (!ownCar)
    {
        ownCar = new osg::Uniform("voitureVue", -1.0f);
        fromInside = new osg::Uniform("dansVoiture", 0.0f);
        ownCar->setDataVariance(osg::Object::DYNAMIC);
        fromInside->setDataVariance(osg::Object::DYNAMIC);
        for (osg::Camera *c : { cam, mirrorCam })
        {
            c->getOrCreateStateSet()->addUniform(ownCar.get());
            c->getOrCreateStateSet()->addUniform(fromInside.get());
        }
        cam->getOrCreateStateSet()->addUniform(new osg::Uniform("vueMiroir", 0.0f));
        mirrorCam->getOrCreateStateSet()->addUniform(new osg::Uniform("vueMiroir", 1.0f));
    }
    ownCar->set(curCar ? (float)curCar->index : -1.0f);
    fromInside->set(inCabin() ? 1.0f : 0.0f);
    if (id == 0)
        SDRender::setRainFrom(inCabin() ? 2.5f : 0.0f);
    cam->setCullMask( cameras->getSelectedCamera()->getCullMask() );
    mirrorCam->setCullMask( mirror->getCullMask() );
}

void SDView::activate(int x, int y, int width, int height, float v)
{
    this->x =x;
    this->y =y;
    this->width= width;
    this->height = height;
    cameras->getSelectedCamera()->setViewOffset(v);
    viewOffset =v;
    cam->setViewport(new osg::Viewport(x,y,width,height));
    cameras->getSelectedCamera()->setProjection();
    cam->setNodeMask(NODE_MASK_ALL);
}

void SDView::deactivate()
{
    cam->setNodeMask(NODE_MASK_NONE);
    mirrorCam->setNodeMask(NODE_MASK_NONE);
}

// In use or not, and where
void SDView::updateMirrors(tSituation *s)
{
    SDCar *car = getCars()->getCar(curCar);
    const int list = cameras->getIntSelectedList(), number = cameras->getIntSelectedCamera();
    const bool inside = inCabin();
    const bool ofCar = mirrors == GR_VAL_MIRRORS_CAR || mirrors == GR_VAL_MIRRORS_BOTH;
    const bool real = ofCar && inside && car && car->hasMirrors();
    const bool drawn = (inside || (list == 0 && number < 4) || (list == 1 && number < 2))
        && (mirrors == GR_VAL_MIRRORS_VIRTUAL || mirrors == GR_VAL_MIRRORS_BOTH || (ofCar && !real));

    for (int i = 0; i < s->_ncars; i++)
        if (SDCar *other = getCars()->getCar(s->cars[i]))
            other->useMirrors(real && other == car);
    if (virtualMirror)
        virtualMirror->setNodeMask(drawn ? NODE_MASK_ALL : NODE_MASK_NONE);
    // Messages are always under this: there are flags and times at the top too
    GfuiSetTopUsed(std::max(0.205f, drawn ? mirrorTop + mirrorWidth * width / height / MirrorShape : 0.0f));

    frames++;
    if ((!real && !drawn) || (mirrorEveryOther && frames % 2))
    {
        mirrorCam->setNodeMask(NODE_MASK_NONE);
        return;
    }
    mirrorCam->setNodeMask(NODE_MASK_ALL);

    // As narrow as it can be: sharper
    mirror->setField(std::max(real ? car->getMirrorField() : 0.0f, drawn ? mirrorField * 1.05f : 0.0f));
    mirror->update(curCar, s);
    mirror->setModelView();
    if (real)
        car->setMirrorTangents(mirror->tangents());
    if (virtualField)
        virtualField->set(mirror->tangents());
}

osg::Geode *SDView::createVirtualMirror(osg::Texture2D *behind)
{
    const float w = floorf(width * std::max(0.1f, std::min(0.9f, mirrorWidth))), h = floorf(w / MirrorShape);
    const float x0 = x + floorf((width - w) / 2.0f), y0 = y + height - floorf(height * mirrorTop) - h;
    static const float Edge = 2.0f;

    virtualMirror = new osg::Geode;
    for (int i = 0; i < 2; i++)
    {
        // Its frame, then the glass
        const float e = i ? 0.0f : Edge;
        osg::Geometry *g = osg::createTexturedQuadGeometry(osg::Vec3(x0 - e, y0 - e, 0.0f),
            osg::Vec3(w + 2.0f * e, 0.0f, 0.0f), osg::Vec3(0.0f, h + 2.0f * e, 0.0f));
        osg::StateSet *state = g->getOrCreateStateSet();
        osg::Vec4Array *colors = new osg::Vec4Array;

        colors->push_back(osg::Vec4(0.02f, 0.02f, 0.02f, 1.0f));
        g->setColorArray(colors, osg::Array::BIND_OVERALL);
        state->setMode(GL_DEPTH_TEST, osg::StateAttribute::OFF);
        state->setMode(GL_LIGHTING, osg::StateAttribute::OFF);
        state->setRenderBinDetails(-10 + i, "RenderBin");
        if (i)
        {
            osg::ref_ptr<osg::Program> program = SDEffects::program("", "retro.frag", SDEffects::finalImage ? "ECRAN,COURBE" : "ECRAN");

            if (!program)
                break;
            virtualField = new osg::Uniform("champ", mirror->tangents());
            virtualField->setDataVariance(osg::Object::DYNAMIC);
            state->setAttributeAndModes(program.get());
            state->setTextureAttributeAndModes(0, behind);
            state->addUniform(new osg::Uniform("arriere", 0));
            state->addUniform(new osg::Uniform("miroir", osg::Vec4(0.0f, 0.0f, DEG2RAD(mirrorField), h / w)));
            state->addUniform(virtualField.get());
        }
        virtualMirror->addDrawable(g);
    }
    virtualMirror->setNodeMask(NODE_MASK_NONE);
    return virtualMirror.get();
}

Camera* SDView::getCamera()
{
    Camera *camera = cameras->getSelectedCamera()->getGenericCamera();
    const int list = cameras->getIntSelectedList(), number = cameras->getIntSelectedCamera();

    // See the lists in SDCameras: bonnet, bumper ; GoPro
    camera->place = inCabin() ? Camera::InCabin :
        (list == 0 && number < 4) || list == 6 ? Camera::OnBody : Camera::Away;
    camera->car = curCar ? curCar->index : -1;

    return camera;
}

void SDView::loadParams(tSituation *s)
{
    int camNum;
    int camList;
    int i;

    const char *carName;
    const char *pszSpanSplit;

    // Initialize the screen "current car" if not already done.
    sprintf(path, "%s/%d", GR_SCT_DISPMODE, id);

    if (!curCar)
    {
        // Load the name of the "current driver", and search it in the race competitors.
        carName = GfParmGetStr(grHandle, path, GR_ATT_CUR_DRV, "");
        for (i = 0; i < s->_ncars; i++)
        {
            if (!strcmp(s->cars[i]->_name, carName))
            {
                break;
            }
        }

        // Found : this is the "current driver".
        if (i < s->_ncars)
        {
            curCar = s->cars[i];
        } else if (id < s->_ncars)
        {
            curCar = s->cars[id];
        } else
        {
            curCar = s->cars[0];
        }

        GfLogTrace("Screen #%d : Assigned to %s\n", id, curCar->_name);
    }

    // Load "current camera" settings (attached to the "current car").
    camList	= (int)GfParmGetNum(grHandle, path, GR_ATT_CAM_HEAD, NULL, 9);
    camNum	= (int)GfParmGetNum(grHandle, path, GR_ATT_CAM, NULL, 0);

    // Only apply driver preferences when not spanning split screens
    pszSpanSplit = GfParmGetStr(grHandle, GR_SCT_GRAPHIC, GR_ATT_SPANSPLIT, GR_VAL_NO);

    if (strcmp(pszSpanSplit, GR_VAL_YES) && curCar->_driverType == RM_DRV_HUMAN)
    {
        sprintf(path2, "%s/%s", GR_SCT_DISPMODE, curCar->_name);
        camList	= (int)GfParmGetNum(grHandle, path2, GR_ATT_CAM_HEAD, NULL, (tdble)camNum);
        camNum	= (int)GfParmGetNum(grHandle, path2, GR_ATT_CAM, NULL, (tdble)camList);
    }

    // Retrieve the "current camera".
    cameras->selectCamera(camList, camNum);

    // Back to the default camera if not found (and save it as the new current one).
    cameras->getIntSelectedListAndCamera(&camList,&camNum);
    GfParmSetNum(grHandle, path, GR_ATT_CAM, NULL, (tdble)camNum);
    GfParmSetNum(grHandle, path, GR_ATT_CAM_HEAD, NULL, (tdble)camList);

    sprintf(buf, "%s-%d-%d", GR_ATT_FOVY, camList, camNum);
    cameras->getSelectedCamera()->loadDefaults(buf);
}

void SDView::saveCamera()
{
    int camList, camNum;

    cameras->getIntSelectedListAndCamera(&camList, &camNum);

    sprintf(path, "%s/%d", GR_SCT_DISPMODE, id);
    GfParmSetStr(grHandle, path, GR_ATT_CUR_DRV, curCar->_name);
    GfParmSetNum(grHandle, path, GR_ATT_CAM, (char*)NULL, (tdble)camNum);
    GfParmSetNum(grHandle, path, GR_ATT_CAM_HEAD, (char*)NULL, (tdble)camList);

    /* save also as user's preference if human */
    if (curCar->_driverType == RM_DRV_HUMAN)
    {
        sprintf(path2, "%s/%s", GR_SCT_DISPMODE, curCar->_name);
        GfParmSetNum(grHandle, path2, GR_ATT_CAM, (char*)NULL, (tdble)camNum);
        GfParmSetNum(grHandle, path2, GR_ATT_CAM_HEAD, (char*)NULL, (tdble)camList);
    }

    sprintf(buf, "%s-%d-%d", GR_ATT_FOVY, camList, camNum);
    GfParmWriteFile(NULL, grHandle, "Graph");
    GfLogDebug("Written screen=%d camList=%d camNum=%d\n",id,camList,camNum);
}

} // namespace osggraph
