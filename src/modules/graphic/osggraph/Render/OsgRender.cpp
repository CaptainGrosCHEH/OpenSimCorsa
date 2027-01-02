/***************************************************************************

    file                 : OsgRender.cpp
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

#include <osgUtil/Optimizer>
#include <osg/MatrixTransform>
#include <osgDB/ReadFile>
#include <osgDB/WriteFile>
#include <osgDB/Registry>
#include <osg/Fog>
#include <osg/Light>
#include <osg/LightModel>
#include <osg/LightSource>
#include <osg/Camera>
#include <osgViewer/Viewer>
#include <osgParticle/PrecipitationEffect>
#include <osgShadow/ShadowedScene>
#include <osgShadow/ShadowTexture>
#include <osgShadow/ShadowMap>
#include <osgShadow/SoftShadowMap>
#include <osgShadow/ParallelSplitShadowMap>
#include <osgShadow/LightSpacePerspectiveShadowMap>
#include <osgShadow/StandardShadowMap>
#include <osgShadow/ViewDependentShadowMap>

#include "OsgMain.h"
#include "OsgRender.h"
#include "OsgEffects.h"
#include "TrackCover.h"
#include "OsgSky.h"
#include "OsgScenery.h"
#include "OsgMath.h"
#include "OsgColor.h"
#include "OsgNodeMask.h"

#include <glfeatures.h>         //gluXXX
#include <robottools.h>         //RtXXX()

namespace osggraph {

#define MAX_BODIES	2
#define MAX_CLOUDS	3
#define NMaxStars	3000
#define NPLANETS		0       //No planets displayed
#define NB_BG_FACES	36          //Background faces
#define BG_DIST			1.0f
#define SKYDYNAMIC_THR	12000	//Skydynamic setting threshold. No dynamic sky below that.
#define CLEAR_CLOUD 1
#define MORE_CLOUD 6
#define SCARCE_CLOUD 5
#define COVERAGE_CLOUD 8
#define MIN_MAIN_LIGHT_BRIGHTNESS 0.25f

static const char* ShadowValues[] = { GR_ATT_SHADOW_NONE, GR_ATT_SHADOW_SM, GR_ATT_SHADOW_SSM, GR_ATT_SHADOW_PSSM, GR_ATT_SHADOW_LSPM, GR_ATT_SHADOW_VDSM};
static const float ShadowRange = 400.0f; // m. Further, the plants are still darker inside, see OsgCanopy
static const int NbShadowValues = sizeof(ShadowValues) / sizeof(ShadowValues[0]);
static const char* TexSizeValues[] = { GR_ATT_SHADOW_512, GR_ATT_SHADOW_1024, GR_ATT_SHADOW_2048, GR_ATT_SHADOW_4096, GR_ATT_SHADOW_8192 };
static const int NbTexSizeValues = sizeof(TexSizeValues) / sizeof(TexSizeValues[0]);
static const char* QualityValues[] = { GR_ATT_AGR_LITTLE, GR_ATT_AGR_MEDIUM, GR_ATT_AGR_FULL };
static const int NbQualityValues = sizeof(QualityValues) / sizeof(QualityValues[0]);
static const char* ShadersValues[] = { GR_ATT_AGR_NULL, GR_ATT_AGR_LITTLE, GR_ATT_AGR_MEDIUM, GR_ATT_AGR_FULL, GR_ATT_AGR_HIGH, GR_ATT_AGR_ULTRA };
static const int NbShadersValues = sizeof(ShadersValues) / sizeof(ShadersValues[0]);
//static const int CloudsTextureIndices[TR_CLOUDS_FULL+1] = {1, 3, 5, 7, 8};
//static const int NCloudsTextureIndices = sizeof(CloudsTextureIndices) / sizeof(int);

float SDRender::rainFrom = 0.0f;
static float seenBrightness(float height);

namespace {

// Keeps the rain out of a car seen from inside: OSG fills all the space around the eye with drops. The
// near plane is moved forward for them alone, and the range of depths with it, so that what is left is
// hidden by the scene exactly as before. Applied after the matrices of a picture, undone by the default one.
class RainOutside : public osg::StateAttribute
{
public:
    RainOutside(bool s = false) : shifts(s) {}
    RainOutside(const RainOutside &o, const osg::CopyOp &op = osg::CopyOp::SHALLOW_COPY) : osg::StateAttribute(o, op), shifts(o.shifts) {}
    META_StateAttribute(osggraph, RainOutside, (osg::StateAttribute::Type)(osg::StateAttribute::CAPABILITY + 900));

    virtual int compare(const osg::StateAttribute &o) const
    {
        COMPARE_StateAttribute_Types(RainOutside, o)
        COMPARE_StateAttribute_Parameter(shifts)
        return 0;
    }

    virtual void apply(osg::State &state) const
    {
        osg::Matrixd m = state.getProjectionMatrix();
        double from = 0.0;
        const double a = m(2, 2), b = m(3, 2), nearest = b / (a - 1.0), furthest = b / (a + 1.0), wanted = SDRender::getRainFrom();

        // Perspective only
        if (shifts && m(2, 3) == -1.0 && wanted > nearest && wanted < furthest)
        {
            from = 0.5 * ((a * -wanted + b) / wanted + 1.0);    // depth of this distance, 0 to 1
            m(2, 2) = -(furthest + wanted) / (furthest - wanted);
            m(3, 2) = -2.0 * furthest * wanted / (furthest - wanted);
        }
        glMatrixMode(GL_PROJECTION);
        glLoadMatrixd(m.ptr());
        glMatrixMode(GL_MODELVIEW);
        glDepthRange(from, 1.0);
    }

private:
    bool shifts;
};

} // namespace

SDRender::SDRender(void) :
    m_Root(NULL),
    m_Scene(NULL),
    m_ShadowSlot(NULL),
    m_ShadowRoot(NULL),
    m_NonShadowRoot(NULL),
    m_CarRoot(NULL),
    m_CarLightsRoot(NULL),
    stateSet(NULL),
    skySS(NULL),
    m_Fog(NULL),
    sunLight(NULL),
    AStarsData(NULL),
    APlanetsData(NULL),
    thesky(NULL),
    scenery(NULL),
    track(NULL)
{
    BaseSkyColor = osg::Vec3f( 0.31f, 0.43f, 0.69f );
    BaseFogColor = osg::Vec3f( 0.84f, 0.84f, 1.0f );

    Scene_ambiant = osg::Vec4f( 0.8f, 0.8f, 0.8f, 1.0f);
    Scene_Specular = osg::Vec4f( 0.05f, 0.05f, 0.05f, 1.0f);
    Scene_Diffuse = osg::Vec4f( 0.6f, 0.6f, 0.6f, 1.0f);
    Scene_Emit = osg::Vec4f( 0.2f, 0.2f, 0.2f, 1.0f);

    SDSkyDomeDistance = 0;
    SDSkyDomeDistThresh = 12000;
    SDNbCloudLayers = 0;
    SDDynamicWeather = 0;
    SDDynamicSkyDome = false;

    cloudsTextureIndex = 0;
    carsShader = 0;
    shadowsOn = false;

    SDSunDeclination = 0.0f;
    SDMoonDeclination = 0.0f;
    SDMax_Visibility = 12000.0f;
    SDVisibility = 20000.0f;
    SDRain = 0;
    NStars = 0;
    NPlanets = 0;
    sol_angle = 0.0;
    moon_angle = 0.0;
    sky_brightness = 0.0;
}

SDRender::~SDRender(void)
{
    if (m_Root != NULL)
    {
        m_CarRoot->removeChildren(0, m_CarRoot->getNumChildren());
        m_CarLightsRoot->removeChildren(0, m_CarLightsRoot->getNumChildren());
        m_ShadowRoot->removeChildren(0, m_ShadowRoot->getNumChildren());
        m_ShadowSlot->removeChildren(0, m_ShadowSlot->getNumChildren());
        m_NonShadowRoot->removeChildren(0, m_NonShadowRoot->getNumChildren());
        m_Scene->removeChildren(0, m_Scene->getNumChildren());
        m_Root->removeChildren(0, m_Root->getNumChildren());
        stateSet->getTextureAttributeList().clear();
        stateSet->getTextureModeList().clear();
    }

    delete thesky;
}

/**
 * SDRender
 * Initialises a scene (ie a new view).
 *
 * @return 0 if OK, -1 if something failed
 */
void SDRender::Init(const tTrack *track)
{
    std::string datapath = GfDataDir();
    //datapath +="/";
    thesky = new SDSky;
    GfLogDebug("SDSky class\n");

    // Sky dome / background.
    SDSkyDomeDistance = 20000;
    if (SDSkyDomeDistance > 0 && SDSkyDomeDistance < SDSkyDomeDistThresh)
        SDSkyDomeDistance = SDSkyDomeDistThresh; // If user enabled it (>0), must be at least the threshold.

    SDDynamicSkyDome = strcmp(GfParmGetStr(grHandle, GR_SCT_GRAPHIC, GR_ATT_DYNAMICSKYDOME, GR_ATT_DYNAMICSKYDOME_DISABLED), GR_ATT_DYNAMICSKYDOME_ENABLED) == 0;

    GfLogDebug("Graphic options : Sky dome : distance = %u m, dynamic = %s\n",
              SDSkyDomeDistance, SDDynamicSkyDome ? "true" : "false");

    // Cloud layers.
    SDNbCloudLayers =
            (unsigned)(GfParmGetNum(grHandle, GR_SCT_GRAPHIC, GR_ATT_CLOUDLAYER, 0, 0) + 0.5);

    GfLogDebug("Graphic options : Number of cloud layers : %u\n", SDNbCloudLayers);

    SDMax_Visibility =
            (unsigned)(GfParmGetNum(grHandle, GR_SCT_GRAPHIC, GR_ATT_VISIBILITY, 0, 0));

    ShadowIndex = 0; // Default value index, in case file value not found in list.
    const char* pszShadow =
            GfParmGetStr(grHandle, GR_SCT_GRAPHIC, GR_ATT_SHADOW_TYPE, GR_ATT_SHADOW_NONE);

    for (int i = 0; i < NbShadowValues; i++)
    {
        if (!strcmp(pszShadow, ShadowValues[i]))
        {
            ShadowIndex = i;
            break;
        }
    }

    TexSizeIndex = 0; // Default value index, in case file value not found in list.
    // The launcher writes a number, and the menus of the game a text: only the text was read,
    // and the choice made in the launcher did nothing.
    const std::string strTexSize = std::to_string((int)GfParmGetNum(grHandle, GR_SCT_GRAPHIC, GR_ATT_SHADOW_SIZE, NULL, 1024.0f));
    const char* pszTexSize =
            GfParmGetStr(grHandle, GR_SCT_GRAPHIC, GR_ATT_SHADOW_SIZE, strTexSize.c_str());

    for (int i = 0; i < NbTexSizeValues; i++)
    {
        if (!strcmp(pszTexSize, TexSizeValues[i]))
        {
            TexSizeIndex = i;
            break;
        }
    }

    switch (TexSizeIndex)
    {
    case 0:
        ShadowTexSize = 512;
        break;

    case 1:
        ShadowTexSize = 1024;
        break;

    case 2:
        ShadowTexSize = 2048;
        break;

    case 3:
        ShadowTexSize = 4096;
        break;

    case 4:
        ShadowTexSize = 8192;
        break;

    default:
        ShadowTexSize = 1024;
        break;
    }

    QualityIndex = 0; // Default value index, in case file value not found in list.
    const char* pszQuality =
            GfParmGetStr(grHandle, GR_SCT_GRAPHIC, GR_ATT_AGR_QUALITY, GR_ATT_AGR_LITTLE);

    for (int i = 0; i < NbQualityValues; i++)
    {
        if (!strcmp(pszQuality, QualityValues[i]))
        {
            QualityIndex = i;
            break;
        }
    }

    carsShader = 0; // Default value index, in case file value not found in list.
    const char* pszShaders =
            GfParmGetStr(grHandle, GR_SCT_GRAPHIC, GR_ATT_SHADERS, GR_ATT_AGR_NULL);

    for (int i = 0; i < NbShadersValues; i++)
    {
        if (!strcmp(pszShaders, ShadersValues[i]))
        {
            carsShader = i;
            break;
        }
    }

    GfLogDebug("Graphic options : Shadow Type : %u (%s)\n", ShadowIndex, ShadowValues[ShadowIndex]);
    GfLogDebug("Graphic options : Shadow Texture Size : %u\n", ShadowTexSize);
    GfLogDebug("Graphic options : Shadow Quality : %u (%s)\n", QualityIndex, QualityValues[QualityIndex]);
    GfLogDebug("Graphic options : Shader Quality : %d (%s)\n", carsShader, ShadersValues[carsShader]);

    NStars = 3200; // TODO calculate based on time of day and weather
    if (AStarsData)
        delete [] AStarsData;

    AStarsData = new osg::Vec3d[NStars];

    for(int i= 0; i < NStars; i++)
    {
        AStarsData[i][0] = SDRandom() * PI;
        AStarsData[i][1] = SDRandom() * PI;
        AStarsData[i][2] = std::max(-1.0, 6.5 + 2.0 * log10(std::max(1e-4, (double)SDRandom()))); // three times more of them at each magnitude
        GfLogDebug(" # Star %i magnitude = %.2f\n", i, AStarsData[i][2]);
    }

    GfLogDebug("  Stars (random) : %d\n", NStars);

    NPlanets = 0;
    APlanetsData = NULL;

    GfLogDebug("  Planets : %d\n", NPlanets);

    const int timeOfDay = track->local.timeofday;
    //SDRain = (unsigned int)track->local.rain;
    const double domeSizeRatio = SDSkyDomeDistance / 80000.0;

    GfLogDebug("  domeSizeRation : %f\n", domeSizeRatio);

    thesky->build(datapath, SDSkyDomeDistance, SDSkyDomeDistance, 2000 * domeSizeRatio,
                  SDSkyDomeDistance, 0.0045 * SDSkyDomeDistance /* 0.52 degree wide */, SDSkyDomeDistance, NPlanets,
                  APlanetsData, NStars, AStarsData );
    GfLogDebug("Build SKY\n");
    GLfloat sunAscension = track->local.sunascension;
    SDSunDeclination = (float)(15 * (double)timeOfDay / 3600 - 90.0);

    thesky->setSD( DEG2RAD(SDSunDeclination));
    thesky->setSRA( sunAscension );

    GfLogDebug("  Sun : time of day = %02d:%02d:%02d (declination = %.1f deg), "
              "ascension = %.1f deg\n", timeOfDay / 3600, (timeOfDay % 3600) / 60, timeOfDay % 60,
              SDSunDeclination, RAD2DEG(sunAscension));

    // Almost full: opposite the sun, and high enough in the middle of the night. It was anywhere, often
    // under the ground.
    SDMoonDeclination = SDSunDeclination + 180.0f - 45.0f + (rand() % 20);
    while (SDMoonDeclination >= 360.0f)
        SDMoonDeclination -= 360.0f;

    const float moonAscension = track->local.sunascension;

    thesky->setMD( DEG2RAD(SDMoonDeclination) );
    thesky->setMRA( DEG2RAD(moonAscension) );

    GfLogDebug("  Moon : declination = %.1f deg, ascension = %.1f deg\n",
              SDMoonDeclination, moonAscension);

    // Initialize the whole sky dome.
    SDScenery * scenery = getScenery();
    double r_WrldX = scenery->getWorldX();
    double r_WrldY = scenery->getWorldY();
    //double r_WrldZ = SDScenery::getWorldZ();
    osg::Vec3d viewPos(r_WrldX / 2, r_WrldY/ 2, 0.0 );

    weather(track);

    // No shadow in thick rain or fog. Decided once, as the shaders must agree.
    shadowsOn = ShadowIndex > 0
        && (SDRain > 1 || track->local.changing ? rainVisibility(track) : SDVisibility) > 500;
    // Only this kind of shadow is known to our shaders, and the launcher offers no other one
    SDEffects::init(shadowsOn && ShadowIndex == 4, ShadowTexSize);

    thesky->set_visibility( SDVisibility ); // Visibility in meters

    thesky->reposition( viewPos, 0, 0);
    sol_angle = (float)thesky->getSA();
    moon_angle = (float)thesky->getMA();
    thesky->repaint(SkyColor, FogColor, CloudsColor, sol_angle, moon_angle, NPlanets,
                    APlanetsData, NStars, AStarsData);
    UpdateLight(track);

    osg::ref_ptr<osgShadow::ShadowMap> vdsm = new osgShadow::ShadowMap;
    m_Root = new osg::Group;
    m_Scene = new osg::Group;
    m_ShadowSlot = new osg::Group;
    m_ShadowRoot = new osg::Group;
    m_NonShadowRoot = new osg::Group;
    m_CarRoot = new osg::Group;
    m_CarLightsRoot = new osg::Group;

    // Without rain now but a changing weather, it is ready to be shown.
    precipitation = NULL;
    shownRain = -1.0f;
    if (SDRain > 0 || track->local.changing)
    {
        precipitation = new osgParticle::PrecipitationEffect;
        precipitation->getOrCreateStateSet()->setAttribute(new RainOutside(true));
        // Drops hide nothing: with their depth, they made holes in the reflections and in the hollows
        precipitation->getOrCreateStateSet()->setAttributeAndModes(new osg::Depth(osg::Depth::LESS, 0.0, 1.0, false),
            osg::StateAttribute::ON | osg::StateAttribute::OVERRIDE);
        m_Root->addChild(precipitation.get());
    }

    osg::ref_ptr<osg::Group> scene = new osg::Group;
    osg::ref_ptr<osg::Group> cargroup = new osg::Group;
    scene->addChild(scenery->getScene());
    SDEffects::lightScenery(scene.get(), QualityIndex >= 2, ShadowRange);
    cargroup->addChild(m_CarRoot.get());

    switch (QualityIndex)
    {
    case 0:
        scene->setNodeMask(~NODE_MASK_SHADOW_CAST);
        cargroup->setNodeMask(NODE_MASK_ALL);
        break;
    case 1:
        scene->setNodeMask(~NODE_MASK_SHADOW_CAST);
        cargroup->setNodeMask(NODE_MASK_ALL);
        break;
    case 2:
        scene->setNodeMask(NODE_MASK_ALL);
        cargroup->setNodeMask(NODE_MASK_ALL);
        break;
    default:
        break;
    }

    m_ShadowRoot->addChild( cargroup.get() );
    m_ShadowRoot->addChild( scene.get() );
    m_ShadowSlot->addChild( m_ShadowRoot.get() );

    m_NonShadowRoot->addChild( m_CarLightsRoot.get() );
    m_NonShadowRoot->addChild( scenery->getTracklight());
    m_NonShadowRoot->addChild( scenery->getBackground() );

    m_Scene->addChild( m_ShadowSlot.get() );
    m_Scene->addChild( m_NonShadowRoot.get() );
    m_Root->addChild(m_Scene.get());

    stateSet = new osg::StateSet;
    stateSet = m_Scene->getOrCreateStateSet();
    stateSet->setMode(GL_DEPTH_TEST, osg::StateAttribute::ON);

    sky_brightness = std::max(thesky->get_brightness(), seenBrightness(90.0f - (float)fabs(RAD2DEG(sol_angle))));
    float light_source_brightness = std::max(MIN_MAIN_LIGHT_BRIGHTNESS, sky_brightness);

    float emis = 0.5f * light_source_brightness;
    float ambian = 0.8f * light_source_brightness;
    osg::ref_ptr<osg::Material> material = new osg::Material;
    material->setColorMode(osg::Material::OFF); // switch glColor usage off
    Scene_ambiant = osg::Vec4f( ambian, ambian, ambian, 1.0f);            ;
    material->setEmission(osg::Material::FRONT_AND_BACK, osg::Vec4(emis, emis, emis, 1.0f));
    material->setAmbient(osg::Material::FRONT_AND_BACK, Scene_ambiant);
    stateSet->setAttributeAndModes(material, osg::StateAttribute::OVERRIDE|osg::StateAttribute::ON);
    stateSet->setMode(GL_LIGHTING, osg::StateAttribute::OVERRIDE|osg::StateAttribute::ON);

    osg::ref_ptr<osg::LightSource> lightSource = new osg::LightSource;
    lightSource->getLight()->setDataVariance(osg::Object::DYNAMIC);
    lightSource->getLight()->setLightNum(0);
    // relative because of CameraView being just a clever transform node
    lightSource->setReferenceFrame(osg::LightSource::RELATIVE_RF);
    lightSource->setLocalStateSetModes(osg::StateAttribute::ON);
    lightSource->getLight()->setAmbient(osg::Vec4(0.0f, 0.0f, 0.0f, 0.0f));
    lightSource->getLight()->setDiffuse(osg::Vec4( 0.2f, 0.2f, 0.2f, 1.0f));
    lightSource->getLight()->setSpecular(osg::Vec4(0.0f, 0.0f, 0.0f, 0.0f));
    m_Root->addChild(lightSource);

    // we need a white diffuse light for the phase of the moon
    sunLight = new osg::LightSource;
    sunLight->getLight()->setDataVariance(osg::Object::DYNAMIC);
    sunLight->getLight()->setLightNum(1);
    sunLight->setReferenceFrame(osg::LightSource::RELATIVE_RF);
    sunLight->setLocalStateSetModes(osg::StateAttribute::ON);
    sunLight->getLight()->setAmbient(SceneAmbiant);
    sunLight->getLight()->setDiffuse(SceneDiffuse);
    sunLight->getLight()->setSpecular(SceneSpecular);
    sunLight->setStateSetModes(*stateSet, osg::StateAttribute::ON);

    osg::Vec3f ls_position = thesky->get_main_light_source_position();
    osg::Vec3f ls_direction = -ls_position;
    osg::Vec4f position(ls_position, 1.0f);
    sunLight->getLight()->setPosition(position);
    sunLight->getLight()->setDirection(ls_direction);

    osg::ref_ptr<osg::Group> skyGroup = new osg::Group;
    skyGroup->setName("skyCloudsGroup");
    skyGroup->setNodeMask(NODE_MASK_SKY_BACKGROUND);
    skyGroup->addChild(thesky->getPreRoot());
    skyGroup->addChild(thesky->getCloudRoot());

    skySS = new osg::StateSet;
    skySS = skyGroup->getOrCreateStateSet();
    skySS->setMode(GL_LIGHT0, osg::StateAttribute::OFF);
    skySS->setAttributeAndModes( new osg::ColorMask( true, true, true, false ), osg::StateAttribute::ON );

    sunLight->addChild(skyGroup.get());

    m_Root->setStateSet(setFogState().get());
    m_Root->addChild(sunLight.get());
    m_Root->addChild(thesky->getCloudRoot());

    if (precipitation.valid())
        precipitation->setFog(m_Fog.get());

    //m_ShadowRoot->addChild(sunLight.get());

    // Clouds are added to the scene graph later
    osg::ref_ptr<osg::StateSet> stateSet2 = m_Root->getOrCreateStateSet();
    stateSet2->setMode(GL_ALPHA_TEST, osg::StateAttribute::ON);
    stateSet2->setMode(GL_LIGHTING, osg::StateAttribute::ON);
    stateSet2->setMode(GL_DEPTH_TEST, osg::StateAttribute::ON);
    //stateSet2->setMode(GL_FOG, osg::StateAttribute::ON);
    this->track = track;
    UpdateRain();
}//SDRender::Init

void SDRender::ShadowedScene()
{
    osg::ref_ptr<osgShadow::ShadowedScene> shadowScene = new osgShadow::ShadowedScene;
    osg::ref_ptr<osgShadow::ShadowSettings> shadowSettings = shadowScene->getShadowSettings();
    shadowSettings->setReceivesShadowTraversalMask(NODE_MASK_SHADOW_RECV);
    shadowSettings->setCastsShadowTraversalMask(NODE_MASK_SHADOW_CAST);

    osg::ref_ptr<osg::LightSource> light = new osg::LightSource;
    light->setLight( sunLight->getLight() );
    light->setReferenceFrame(osg::LightSource::RELATIVE_RF);
    light->setLocalStateSetModes(osg::StateAttribute::ON);
    shadowScene->addChild(light);

    if (ShadowIndex == 1)
    {
        osg::ref_ptr<osgShadow::ShadowMap> vdsm = new osgShadow::ShadowMap;
        vdsm->setLight(light.get());
        vdsm->setTextureSize(osg::Vec2s(ShadowTexSize, ShadowTexSize));
        vdsm->setPolygonOffset(osg::Vec2(-4, -2));
        shadowScene->setShadowTechnique(vdsm);
    }
    else if (ShadowIndex  == 2)
    {
        osg::ref_ptr<osgShadow::SoftShadowMap> ssm = new osgShadow::SoftShadowMap;
        ssm->setLight(light.get());
        ssm->setTextureSize(osg::Vec2s(ShadowTexSize, ShadowTexSize));
        ssm->setSoftnessWidth(1.0f);
        shadowScene->setShadowTechnique(ssm);
    }
    else if (ShadowIndex == 3)
    {
        osg::ref_ptr<osgShadow::ParallelSplitShadowMap> pssm =
                new osgShadow::ParallelSplitShadowMap(NULL, 3);
        pssm->setUserLight( light->getLight() );
        pssm->setTextureResolution(ShadowTexSize);
        pssm->setMinNearDistanceForSplits(0.25f);
        pssm->setMaxFarDistance(512);
        pssm->setPolygonOffset(osg::Vec2(10.0f, 20.0f));
        shadowScene->setShadowTechnique(pssm);
    }
    else if (ShadowIndex == 4)
    {
        osg::ref_ptr<osgShadow::LightSpacePerspectiveShadowMapCB> lspsm =
                new osgShadow::LightSpacePerspectiveShadowMapCB;

        unsigned int baseTexUnit = 0;
        unsigned int shadowTexUnit = 3;

        lspsm->setMinLightMargin(0.5f);
        lspsm->setMaxFarPlane(ShadowRange);
        lspsm->setTextureSize(osg::Vec2s(ShadowTexSize, ShadowTexSize));
        lspsm->setShadowTextureCoordIndex(shadowTexUnit);
        lspsm->setShadowTextureUnit(shadowTexUnit);
        lspsm->setBaseTextureCoordIndex(baseTexUnit);

        lspsm->setBaseTextureUnit(baseTexUnit);
        shadowScene->setShadowTechnique(lspsm);
    }
    else if (ShadowIndex == 5)
    {
        shadowSettings->setTextureSize(osg::Vec2s(ShadowTexSize, ShadowTexSize));
        shadowSettings->setBaseShadowTextureUnit(3);
        shadowSettings->setLightNum(1);
        shadowSettings->setShaderHint(osgShadow::ShadowSettings::NO_SHADERS);

        osg::ref_ptr<osgShadow::ViewDependentShadowMap> shadowTechnique = new osgShadow::ViewDependentShadowMap;
        shadowScene->setShadowTechnique(shadowTechnique);
    }

    m_ShadowSlot->removeChildren(0, m_ShadowSlot->getNumChildren());
    shadowScene->addChild( m_ShadowRoot.get() );
    m_ShadowSlot->addChild( shadowScene.get() );
}

void SDRender::addCars(osg::Node* cars, osg::Node* carLights)
{
    m_CarRoot->addChild(cars);
    m_CarLightsRoot->addChild(carLights);

    if (shadowsOn)
        ShadowedScene();

    osgUtil::Optimizer optimizer;
    optimizer.optimize(m_Root.get());
}

// How bright the day looks when the sun is low. Light on the ground under a clear sky, in lux, for heights of
// the sun in degrees: 400 at sunset and 3.4 at the end of the civil twilight are measured values, the others
// are rounded. The eye and the cameras make up for most of the difference: the power is an estimate.
static float seenBrightness(float height)
{
    static const float Table[][2] = { {-12, 0.01f}, {-6, 3.4f}, {-3, 40}, {0, 400}, {5, 6000}, {10, 12000}, {20, 30000}, {40, 75000}, {60, 100000}, {90, 120000} };
    const int nb = sizeof(Table) / sizeof(Table[0]);
    int i = 0;

    if (height <= Table[0][0])
        return 0.0f;
    while (i < nb - 2 && height > Table[i + 1][0])
        i++;

    const float k = std::min(1.0f, (height - Table[i][0]) / (Table[i + 1][0] - Table[i][0]));
    const float lux = expf(logf(Table[i][1]) * (1.0f - k) + logf(Table[i + 1][1]) * k);

    return std::min(1.0f, powf(lux / 75000.0f, 0.12f)) * std::min(1.0f, (height + 12.0f) / 4.0f);
}

const osg::Vec4f SDRender::Moon(0.15f, 0.18f, 0.25f, 1.0f);

void SDRender::UpdateLight(const tTrack *track)
{
    sol_angle = (float)thesky->getSA();
    moon_angle = (float)thesky->getMA();

    sky_brightness = std::max(thesky->get_brightness(), seenBrightness(90.0f - (float)fabs(RAD2DEG(sol_angle))));
    float light_source_brightness = std::max(MIN_MAIN_LIGHT_BRIGHTNESS, sky_brightness);

    // Grey and darker with the rain, little by little.
    const float grey = std::max(0.0f, std::min(1.0f, track->local.rainLevel));

    BaseFogColor = osg::Vec3f(0.84f, 0.87f, 1.00f) * (1.0f - grey) + osg::Vec3f(0.42f, 0.44f, 0.50f) * grey;
    sky_brightness = (float)pow(sky_brightness, 1.0f - 0.5f * grey);

    // Headlights count from the sunset on, and a little under black clouds.
    const float height = 90.0f - fabs(RAD2DEG(sol_angle));
    const float dusk = std::max(0.0f, std::min(1.0f, (4.0f - height) / 10.0f));
    night = std::max(dusk * dusk * (3.0f - 2.0f * dusk), 0.06f * grey);
    moonlight = std::max(0.0f, std::min(1.0f, (-2.0f - height) / 8.0f));

    SkyColor = BaseSkyColor * sky_brightness;

    UpdateFogColor(sol_angle);

    sd_gamma_correct_rgb( SkyColor._v );

    // 3a)cloud and fog color
    CloudsColor = FogColor = BaseFogColor * sky_brightness;

    //UpdateFogColor(sol_angle);
    sd_gamma_correct_rgb( CloudsColor._v );

    osg::Vec4f suncolor = thesky->get_sun_color();
    osg::Vec3f sun_color = osg::Vec3f(suncolor._v[0], suncolor._v[1], suncolor._v[2]);
    // A low sun is orange; what it lights also gets the blue of the sky, or it all turned brown.
    const float low = std::max(0.0f, std::min(1.0f, (18.0f - (90.0f - (float)fabs(RAD2DEG(sol_angle)))) / 14.0f));
    // The brightness is already in the colours of the sky: counted twice, the ground was too dark then
    light_source_brightness = powf(light_source_brightness, 1.0f - 0.8f * low);
    const float mean = (sun_color[0] + sun_color[1] + sun_color[2]) / 3.0f;
    const osg::Vec3f shared = sun_color * 0.5f + osg::Vec3f(0.95f, 0.98f, 1.15f) * (0.5f * std::max(mean, 0.55f));
    sun_color = sun_color * (1.0f - low) + shared * low;

    if (sol_angle > 1.0)
    {
        if (SDVisibility > 1000 /*&& cloudsTextureIndex < 8*/)
        {
        {
            // A low sun only tints them: they are mostly lit by the blue sky above. They were all
            // of one yellow or brown.
            const float most = std::max(0.01f, std::max(sun_color[0], std::max(sun_color[1], sun_color[2])));
            const osg::Vec3f tint = sun_color * (0.35f / most) + osg::Vec3f(0.90f, 0.92f, 1.02f) * 0.65f;

            CloudsColor = osg::componentMultiply(CloudsColor, sun_color * (1.0f - low) + tint * low);
        }
        }
        else
        {
            CloudsColor = CloudsColor * sun_color[0];
        }
    }

    sd_gamma_correct_rgb( CloudsColor._v );

    if (moonlight > 0.0f)
    {
        // Never quite black: the sky is a dark blue, paler at the horizon, and trees stand out against it.
        const float clear = moonlight * (1.0f - 0.6f * grey);
        SkyColor += osg::Vec3f(0.018f, 0.028f, 0.060f) * clear;
        FogColor += osg::Vec3f(0.060f, 0.078f, 0.120f) * clear;
        CloudsColor += osg::Vec3f(0.075f, 0.090f, 0.125f) * clear;
    }

    // 3b) repaint the sky (simply update geometrical, color, ... state, no actual redraw)
    thesky->repaint(SkyColor, FogColor, CloudsColor, sol_angle, moon_angle,
                    NPlanets, APlanetsData, NStars, AStarsData);

    // Same colour for the mist, the foot of the sky and the rain in front of the clouds
    thesky->repaintRain(FogColor, track->local.rainLevel);
    if (m_Fog.valid())
        m_Fog->setColor(osg::Vec4f(FogColor, 1.0f));

    // 3c) update scene colors.
    if (SDVisibility > 1000 /*&& cloudsTextureIndex < 8*/)
    {
        SceneAmbiant = osg::Vec4f((sun_color * 0.25f) + (CloudsColor * 0.75f) * light_source_brightness, 1.0f);
        SceneDiffuse = osg::Vec4f((sun_color * 0.25f) + (FogColor * 0.75f) * light_source_brightness, 1.0f);
        SceneSpecular = osg::Vec4f(sun_color * light_source_brightness, 1.0f);
    }
    else
    {
        SceneAmbiant = osg::Vec4f(((CloudsColor._v[0] * 0.75f) + (sun_color._v[0] * 0.25f)) * light_source_brightness,
                ((CloudsColor._v[1] * 0.75f) + (sun_color._v[0] * 0.25f)) * light_source_brightness,
                ((CloudsColor._v[2] * 0.75f) + (sun_color._v[0] * 0.25f)) * light_source_brightness, 1.0f);
        SceneDiffuse = osg::Vec4f(((FogColor._v[0] * 0.75f) + (sun_color._v[0] * 0.25f)) * light_source_brightness,
                ((FogColor._v[1] * 0.75f) + (sun_color._v[0] * 0.25f)) * light_source_brightness,
                ((FogColor._v[2] * 0.75f) + (sun_color._v[0] * 0.25f)) * light_source_brightness, 1.0f);
        SceneSpecular = osg::Vec4f(sun_color._v[0] * light_source_brightness, sun_color._v[0] * light_source_brightness,
                sun_color._v[0] * light_source_brightness, 1.0f);
    }
    if (moonlight > 0.0f)
    {
        SceneAmbiant = SceneAmbiant * (1.0f - moonlight) + osg::Vec4f(0.07f, 0.09f, 0.13f, 1.0f) * moonlight;
        SceneDiffuse = SceneDiffuse * (1.0f - moonlight) + Moon * (moonlight * (1.0f - 0.75f * grey));
        SceneSpecular = SceneSpecular * (1.0f - moonlight) + Moon * (moonlight * (1.0f - 0.75f * grey));
    }
}//grUpdateLight

osg::ref_ptr< osg::StateSet> SDRender::setFogState()
{
    static const double m_log01 = -log( 0.01 );
    static const double sqrt_m_log01 = sqrt( m_log01 );
    const GLfloat fog_exp2_density = sqrt_m_log01 / SDVisibility;

    SceneFog = osg::Vec4f(FogColor, 1.0f);

    m_Fog = new osg::Fog();                           // The fog object
    m_Fog->setMode(osg::Fog::EXP2);                   // Fog type
    m_Fog->setDensity(fog_exp2_density);              // Fog density
    m_Fog->setColor(SceneFog);                        // Fog color
    m_Fog->setFogCoordinateSource(osg::Fog::FRAGMENT_DEPTH);
    osg::ref_ptr< osg::StateSet> fogState (new osg::StateSet);
    fogState->setAttributeAndModes(m_Fog.get(), osg::StateAttribute::ON);

    fogState->setMode(GL_FOG, osg::StateAttribute::ON);

    return fogState.get();
}

void SDRender::UpdateFogColor(double angle)
{
    double rotation;

    // first determine the difference between our view angle and local
    // direction to the sun
    rotation = -(thesky->getSR() + SD_PI);
    while ( rotation < 0 )
    {
        rotation += SD_2PI;
    }

    while ( rotation > SD_2PI )
    {
        rotation -= SD_2PI;
    }

    // revert to unmodified values before usign them.
    //
    osg::Vec4f sun_color = thesky->get_sun_color();

    sd_gamma_correct_rgb( BaseFogColor._v );

    // Calculate the fog color in the direction of the sun for
    // sunrise/sunset effects.
    float s_red =   (BaseFogColor._v[0] + 2 * sun_color._v[0] * sun_color._v[0]) / 3;
    float s_green = (BaseFogColor._v[1] + 2 * sun_color._v[1] * sun_color._v[1]) / 3;
    float s_blue =  (BaseFogColor._v[2] + 2 * sun_color._v[2] * sun_color._v[2]) / 3;

    // interpolate beween the sunrise/sunset color and the color
    // at the opposite direction of this effect. Take in account
    // the current visibility.
    float av = thesky->get_visibility();
    if (av > 45000)
        av = 45000;

    float avf = 0.87 - (45000 - av) / 83333.33;
    float sif = 0.5 - cos( sol_angle * 2)/2;

    if (sif < 1e-4)
        sif = 1e-4;

    float rf1 = fabs((rotation - SD_PI) / SD_PI);             // 0.0 .. 1.0
    float rf2 = avf * pow(rf1 * rf1, 1 /sif);
    float rf3 = 0.94 - rf2;

    FogColor._v[0] = rf3 * BaseFogColor._v[0] + rf2 * s_red;
    FogColor._v[1] = rf3 * BaseFogColor._v[1] + rf2 * s_green;
    FogColor._v[2] = rf3 * BaseFogColor._v[2] + rf2 * s_blue;
    sd_gamma_correct_rgb( FogColor._v );

    // make sure the colors have their original value before they are being
    // used by the rest of the program.
    sd_gamma_correct_rgb( BaseFogColor._v );
}

void SDRender::UpdateSky(double currentTime, double accelTime, double X, double Y)
{
    // Detect first call (in order to initialize "last times").
    static bool bInitialized = false;
    static double lastTimeHighSpeed = 0;
    static int lastTimeLowSpeed = 0;

    if (currentTime < 0)
    {
        bInitialized = false;
        return;
    }

    if (!bInitialized)
    {
        if ( SDSkyDomeDistance )
        {
            // Ensure the sun and moon positions are reset
            const int timeOfDay = (int)track->local.timeofday;
            GLfloat sunAscension = track->local.sunascension;
            SDSunDeclination = (float)(15 * (double)timeOfDay / 3600 - 90.0);

            const float moonAscension = track->local.sunascension;
            //SDMoonDeclination = grUpdateMoonPos(timeOfDay);

            thesky->setSD( DEG2RAD(SDSunDeclination));
            thesky->setSRA( sunAscension );

            thesky->setMD( DEG2RAD(SDMoonDeclination) );
            thesky->setMRA( DEG2RAD(moonAscension) );
        }

        lastTimeHighSpeed = currentTime;
        lastTimeLowSpeed = 60 * (int)floor(accelTime / 60.0);

        bInitialized = true;
        return;
    }

    // At each call, update possibly high speed objects of the sky dome : the clouds.
    // scenery = getScenery();
    // double r_WrldX = scenery->getWorldX();
    // double r_WrldY = scenery->getWorldY();

    //osg::Vec3 viewPos(r_WrldX / 2, r_WrldY/ 2, 0.0 );
    osg::Vec3d viewPos(X, Y, 0.0 );
    thesky->reposition(viewPos, 0, currentTime - lastTimeHighSpeed);

    // Now, we are done for high speed objects.
    lastTimeHighSpeed = currentTime;

    // Check if time to update low speed objects : sun and moon (once every minute).
    int nextTimeLowSpeed = 60 * (int)floor((accelTime + 60.0) / 60.0);

    const float deltaTimeLowSpeed = (float)(nextTimeLowSpeed - lastTimeLowSpeed);

    // Update sun and moon, and thus global lighting / coloring parameters of the scene.
    if (nextTimeLowSpeed != lastTimeLowSpeed)
    {
        // 1) Update sun position
        const float deltaDecl = deltaTimeLowSpeed * 360.0f / (24.0f * 60.0f * 60.0f);
        SDSunDeclination += deltaDecl;
        if (SDSunDeclination >= 360.0f)
            SDSunDeclination -= 360.0f;

        thesky->setSD( DEG2RAD(SDSunDeclination) );

        // 2) Update moon position
        SDMoonDeclination += deltaDecl;
        if (SDMoonDeclination >= 360.0f)
            SDMoonDeclination -= 360.0f;

        thesky->setMD( DEG2RAD(SDMoonDeclination) );
        lastTimeLowSpeed = nextTimeLowSpeed;
    }

    // 3) Update scene color and light
    UpdateLight(track);
    UpdateRain();

    sunLight->getLight()->setAmbient(SceneAmbiant);
    sunLight->getLight()->setDiffuse(SceneDiffuse);
    sunLight->getLight()->setSpecular(SceneSpecular);
    sunLight->setStateSetModes(*stateSet,osg::StateAttribute::ON);

    float light_source_brightness = std::max(MIN_MAIN_LIGHT_BRIGHTNESS, sky_brightness);
    float emis = 0.5f * light_source_brightness;
    float ambian = 0.8f * light_source_brightness;

    Scene_ambiant = osg::Vec4f(ambian, ambian, ambian, 1.0f);
    osg::ref_ptr<osg::Material> material = new osg::Material;

    material->setEmission(osg::Material::FRONT_AND_BACK, osg::Vec4(emis, emis, emis, 1.0f));
    material->setAmbient(osg::Material::FRONT_AND_BACK, Scene_ambiant);
    stateSet->setAttributeAndModes(material, osg::StateAttribute::OVERRIDE|osg::StateAttribute::ON);
    stateSet->setMode(GL_LIGHTING, osg::StateAttribute::OVERRIDE|osg::StateAttribute::ON);

    osg::Vec3f ls_position = thesky->get_main_light_source_position();
    osg::Vec3f ls_direction = -ls_position;
    osg::Vec4f position(ls_position, 1.0f);
    sunLight->getLight()->setPosition(position);
    sunLight->getLight()->setDirection(ls_direction);

}//grUpdateSky

double SDRender::rainVisibility(const tTrack *track) const
{
    // Seen from a car: heavy rain hides what is far, but not the next corner.
    const double seen[] = {std::max(2500.0, (double)track->local.visibility), 2500.0, 500.0, 260.0};
    const double level = std::max(0.0, std::min(3.0, (double)track->local.rainLevel));
    const int i = std::min(2, (int)level);

    return exp(log(seen[i]) + (log(seen[i + 1]) - log(seen[i])) * (level - i));
}

void SDRender::UpdateRain()
{
    const float level = track->local.rainLevel;

    TrackCover::update(track->local.wetness);
    const int clouds = track->local.clouds;
    SDEffects::update(track->local.wetness, track->local.rainLevel, clouds == TR_CLOUDS_FULL ? 1.0f : clouds == TR_CLOUDS_BROKEN ? 0.5f : 0.0f, SkyColor);
    if (track->local.wetness > 0.02f)
        SDEffects::updateDrying(track->local.drying, track->local.dryingW, track->local.dryingH,
            track->local.dryingX, track->local.dryingY, track->local.dryingCell, GfTimeClock());

    // Building the drops takes time: not at each frame.
    if (!precipitation.valid() || (fabs(level - shownRain) < 0.2f && (level > 0.0f) == (shownRain > 0.0f)))
        return;

    const bool first = shownRain < 0.0f;
    shownRain = level;

    if (level > 0.05f)
    {
        precipitation->rain(std::min(1.0f, 0.12f + 0.25f * level));
        // White streaks by default. Drops have the colour of the sky behind them
        precipitation->setParticleColor(osg::Vec4(FogColor, 0.6f));
        precipitation->setFog(m_Fog.get());
        precipitation->setNodeMask(~0u);
    }
    else
        precipitation->setNodeMask(0);

    if (track->local.changing || first)
    {
        SDVisibility = SDRain > 1 || track->local.changing ? rainVisibility(track) : SDVisibility;
        thesky->set_visibility(SDVisibility);
        m_Fog->setDensity(sqrt(-log(0.01)) / SDVisibility);
    }
}

void SDRender::weather(const tTrack *track)
{
    std::string datapath = GfDataDir();
    double domeSizeRatio = SDSkyDomeDistance / 80000.0;

    // Cloud layers.
    SDNbCloudLayers =
            (unsigned)(GfParmGetNum(grHandle, GR_SCT_GRAPHIC, GR_ATT_CLOUDLAYER, 0, 0) + 0.5);

    GfLogDebug("Graphic options : Number of cloud layers : %u\n", SDNbCloudLayers);
    GfLogDebug("Graphic cloud alt 1 = %.3f\n", track->local.cloud_altitude);
    GfLogDebug("Graphic cloud alt 2 = %.3f\n", track->local.cloud_altitude2);
    GfLogDebug("Graphic cloud alt 3 = %.3f\n", track->local.cloud_altitude3);

    cloudsTextureIndex = track->local.clouds;
    cloudsTextureIndex2 = track->local.clouds2;
    cloudsTextureIndex3 = track->local.clouds3;

    switch (track->local.rain)
    {
    case TR_RAIN_NONE:
        SDVisibility = track->local.visibility;
        SDRain = 0;
        break;
    case TR_RAIN_LITTLE:
        SDVisibility = track->local.visibility;
        SDRain = 1;
        break;
    case TR_RAIN_MEDIUM:
        SDVisibility = rainVisibility(track);
        SDRain = 2;
        break;
    case TR_RAIN_HEAVY:
        SDVisibility = rainVisibility(track);
        SDRain = 3;
        break;
    default:
        GfLogDebug("Unsupported rain strength value %d (assuming none)",
                     track->local.rain);
        SDVisibility = track->local.visibility;
        break;
    }//switch Rain

    if (SDRain > 1 || track->local.changing)
    {
        SDCloudLayer *layer = new SDCloudLayer(datapath);
        layer->setCoverage(layer->SD_CLOUD_OVERCAST);
        layer->setSpeed(track->local.windspeed);
        layer->setDirection(track->local.winddir);
        layer->setElevation_m(track->local.cloud_altitude);
        layer->setThickness_m(100  / domeSizeRatio);
        layer->setTransition_m(100 / domeSizeRatio);
        layer->setSpan_m(SDSkyDomeDistance);
        thesky->add_cloud_layer(layer);
    }
    else if (SDNbCloudLayers == 1 && cloudsTextureIndex > 0)
    {
        SDCloudLayer *layer = new SDCloudLayer(datapath);

        switch (cloudsTextureIndex)
        {
        case 0:
            layer->setCoverage(layer->SD_CLOUD_CLEAR);
            break;
        case 1:
            layer->setCoverage(layer->SD_CLOUD_CIRRUS);
            break;
        case 2:
            layer->setCoverage(layer->SD_CLOUD_FEW);
            break;
        case 3:
            layer->setCoverage(layer->SD_CLOUD_MANY);
            break;
        case 4:
            layer->setCoverage(layer->SD_CLOUD_CUMULUS);
            break;
        case 5:
            layer->setCoverage(layer->SD_CLOUD_SCATTERED);
            break;
        case 6:
            layer->setCoverage(layer->SD_CLOUD_BROKEN);
            break;
        case 7:
            layer->setCoverage(layer->SD_CLOUD_OVERCAST);
            break;
        default:
            layer->setCoverage(layer->SD_CLOUD_CLEAR);
            break;
        }

        layer->setSpeed(track->local.windspeed);
        layer->setDirection(track->local.winddir);
        layer->setElevation_m(track->local.cloud_altitude);
        layer->setThickness_m(100  / domeSizeRatio);
        layer->setTransition_m(100  / domeSizeRatio);
        layer->setSpan_m(SDSkyDomeDistance);
        thesky->add_cloud_layer(layer);
    }
    else if (SDNbCloudLayers == 2 && cloudsTextureIndex > 0)
    {
        if (cloudsTextureIndex2 > 0)
        {
            SDCloudLayer *layer2 = new SDCloudLayer(datapath);
            switch (cloudsTextureIndex2)
            {
            case 0:
                layer2->setCoverage(layer2->SD_CLOUD_CLEAR);
                break;
            case 1:
                layer2->setCoverage(layer2->SD_CLOUD_CIRRUS);
                break;
            case 2:
                layer2->setCoverage(layer2->SD_CLOUD_FEW);
                break;
            case 3:
                layer2->setCoverage(layer2->SD_CLOUD_MANY);
                break;
            case 4:
                layer2->setCoverage(layer2->SD_CLOUD_CUMULUS);
                break;
            case 5:
                layer2->setCoverage(layer2->SD_CLOUD_SCATTERED);
                break;
            case 6:
                layer2->setCoverage(layer2->SD_CLOUD_BROKEN);
                break;
            case 7:
                layer2->setCoverage(layer2->SD_CLOUD_OVERCAST);
                break;
            default:
                layer2->setCoverage(layer2->SD_CLOUD_CLEAR);
                break;
            }

            layer2->setSpeed(track->local.windspeed / 2);
            layer2->setDirection(track->local.winddir);
            layer2->setElevation_m(track->local.cloud_altitude2);
            layer2->setThickness_m(100  / domeSizeRatio);
            layer2->setTransition_m(100  / domeSizeRatio);
            layer2->setSpan_m(SDSkyDomeDistance);
            thesky->add_cloud_layer(layer2);

            SDCloudLayer *layer = new SDCloudLayer(datapath);
            switch (cloudsTextureIndex)
            {
            case 0:
                layer->setCoverage(layer->SD_CLOUD_CLEAR);
                break;
            case 1:
                layer->setCoverage(layer->SD_CLOUD_CIRRUS);
                break;
            case 2:
                layer->setCoverage(layer->SD_CLOUD_FEW);
                break;
            case 3:
                layer2->setCoverage(layer->SD_CLOUD_MANY);
                break;
            case 4:
                layer->setCoverage(layer->SD_CLOUD_CUMULUS);
                break;
            case 5:
                layer->setCoverage(layer->SD_CLOUD_SCATTERED);
                break;
            case 6:
                layer->setCoverage(layer->SD_CLOUD_BROKEN);
                break;
            case 7:
                layer->setCoverage(layer->SD_CLOUD_OVERCAST);
                break;
            default:
                layer->setCoverage(layer->SD_CLOUD_CLEAR);
                break;
            }

            layer->setSpeed(track->local.windspeed);
            layer->setDirection(track->local.winddir);
            layer->setElevation_m(track->local.cloud_altitude);
            layer->setThickness_m(100  / domeSizeRatio);
            layer->setTransition_m(100  / domeSizeRatio);
            layer->setSpan_m(SDSkyDomeDistance);
            thesky->add_cloud_layer(layer2);
        }
        else
        {
            SDCloudLayer *layer = new SDCloudLayer(datapath);

            switch (cloudsTextureIndex)
            {
            case 0:
                layer->setCoverage(layer->SD_CLOUD_CLEAR);
                break;
            case 1:
                layer->setCoverage(layer->SD_CLOUD_CIRRUS);
                break;
            case 2:
                layer->setCoverage(layer->SD_CLOUD_FEW);
                break;
            case 3:
                layer->setCoverage(layer->SD_CLOUD_MANY);
                break;
            case 4:
                layer->setCoverage(layer->SD_CLOUD_CUMULUS);
                break;
            case 5:
                layer->setCoverage(layer->SD_CLOUD_SCATTERED);
                break;
            case 6:
                layer->setCoverage(layer->SD_CLOUD_BROKEN);
                break;
            case 7:
                layer->setCoverage(layer->SD_CLOUD_OVERCAST);
                break;
            default:
                layer->setCoverage(layer->SD_CLOUD_CLEAR);
                break;
            }

            layer->setSpeed(track->local.windspeed);
            layer->setDirection(track->local.winddir);
            layer->setElevation_m(track->local.cloud_altitude);
            layer->setThickness_m(100  / domeSizeRatio);
            layer->setTransition_m(100  / domeSizeRatio);
            layer->setSpan_m(SDSkyDomeDistance);
            thesky->add_cloud_layer(layer);

        }
    }
    else if (SDNbCloudLayers == 3 && cloudsTextureIndex > 0)
    {
        if (cloudsTextureIndex3 > 0)
        {
            SDCloudLayer *layer3 = new SDCloudLayer(datapath);
            if (cloudsTextureIndex3 > 0)
            {
                switch (cloudsTextureIndex3)
                {
                case 0:
                    layer3->setCoverage(layer3->SD_CLOUD_CLEAR);
                    break;
                case 1:
                    layer3->setCoverage(layer3->SD_CLOUD_CIRRUS);
                    break;
                case 2:
                    layer3->setCoverage(layer3->SD_CLOUD_FEW);
                    break;
                case 3:
                    layer3->setCoverage(layer3->SD_CLOUD_MANY);
                    break;
                case 4:
                    layer3->setCoverage(layer3->SD_CLOUD_CUMULUS);
                    break;
                case 5:
                    layer3->setCoverage(layer3->SD_CLOUD_SCATTERED);
                    break;
                case 6:
                    layer3->setCoverage(layer3->SD_CLOUD_BROKEN);
                    break;
                case 7:
                    layer3->setCoverage(layer3->SD_CLOUD_OVERCAST);
                    break;
                default:
                    layer3->setCoverage(layer3->SD_CLOUD_CLEAR);
                    break;
                }

                layer3->setSpeed(0);
                layer3->setDirection(track->local.winddir);
                layer3->setElevation_m(track->local.cloud_altitude3);
                layer3->setThickness_m(100  / domeSizeRatio);
                layer3->setTransition_m(100  / domeSizeRatio);
                layer3->setSpan_m(SDSkyDomeDistance);
                thesky->add_cloud_layer(layer3);

                SDCloudLayer *layer2 = new SDCloudLayer(datapath);
                switch (cloudsTextureIndex2)
                {
                case 0:
                    layer2->setCoverage(layer2->SD_CLOUD_CLEAR);
                    break;
                case 1:
                    layer2->setCoverage(layer2->SD_CLOUD_CIRRUS);
                    break;
                case 2:
                    layer2->setCoverage(layer2->SD_CLOUD_FEW);
                    break;
                case 3:
                    layer2->setCoverage(layer2->SD_CLOUD_MANY);
                    break;
                case 4:
                    layer2->setCoverage(layer2->SD_CLOUD_CUMULUS);
                    break;
                case 5:
                    layer2->setCoverage(layer2->SD_CLOUD_SCATTERED);
                    break;
                case 6:
                    layer2->setCoverage(layer2->SD_CLOUD_BROKEN);
                    break;
                case 7:
                    layer2->setCoverage(layer2->SD_CLOUD_OVERCAST);
                    break;
                default:
                    layer2->setCoverage(layer2->SD_CLOUD_CLEAR);
                    break;
                }

                layer2->setSpeed(track->local.windspeed / 2);
                layer2->setDirection(track->local.winddir);
                layer2->setElevation_m(track->local.cloud_altitude2);
                layer2->setThickness_m(100  / domeSizeRatio);
                layer2->setTransition_m(100  / domeSizeRatio);
                layer2->setSpan_m(SDSkyDomeDistance);
                thesky->add_cloud_layer(layer2);

                SDCloudLayer *layer = new SDCloudLayer(datapath);
                switch (cloudsTextureIndex)
                {
                case 0:
                    layer->setCoverage(layer->SD_CLOUD_CLEAR);
                    break;
                case 1:
                    layer->setCoverage(layer->SD_CLOUD_CIRRUS);
                    break;
                case 2:
                    layer->setCoverage(layer->SD_CLOUD_FEW);
                    break;
                case 3:
                    layer->setCoverage(layer->SD_CLOUD_MANY);
                    break;
                case 4:
                    layer->setCoverage(layer->SD_CLOUD_CUMULUS);
                    break;
                case 5:
                    layer->setCoverage(layer->SD_CLOUD_SCATTERED);
                    break;
                case 6:
                    layer->setCoverage(layer->SD_CLOUD_BROKEN);
                    break;
                case 7:
                    layer->setCoverage(layer->SD_CLOUD_OVERCAST);
                    break;
                default:
                    layer->setCoverage(layer->SD_CLOUD_CLEAR);
                    break;
                }

                layer->setSpeed(track->local.windspeed);
                layer->setDirection(track->local.winddir);
                layer->setElevation_m(track->local.cloud_altitude);
                layer->setThickness_m(100  / domeSizeRatio);
                layer->setTransition_m(100  / domeSizeRatio);
                layer->setSpan_m(SDSkyDomeDistance);
                thesky->add_cloud_layer(layer);
            }
        }
        else if (cloudsTextureIndex2 > 0)
        {
            SDCloudLayer *layer2 = new SDCloudLayer(datapath);
            switch (cloudsTextureIndex2)
            {
            case 0:
                layer2->setCoverage(layer2->SD_CLOUD_CLEAR);
                break;
            case 1:
                layer2->setCoverage(layer2->SD_CLOUD_CIRRUS);
                break;
            case 2:
                layer2->setCoverage(layer2->SD_CLOUD_FEW);
                break;
            case 3:
                layer2->setCoverage(layer2->SD_CLOUD_MANY);
                break;
            case 4:
                layer2->setCoverage(layer2->SD_CLOUD_CUMULUS);
                break;
            case 5:
                layer2->setCoverage(layer2->SD_CLOUD_SCATTERED);
                break;
            case 6:
                layer2->setCoverage(layer2->SD_CLOUD_BROKEN);
                break;
            case 7:
                layer2->setCoverage(layer2->SD_CLOUD_OVERCAST);
                break;
            default:
                layer2->setCoverage(layer2->SD_CLOUD_CLEAR);
                break;
            }

            layer2->setSpeed(track->local.windspeed /2);
            layer2->setDirection(track->local.winddir);
            layer2->setElevation_m(track->local.cloud_altitude2);
            layer2->setThickness_m(100  / domeSizeRatio);
            layer2->setTransition_m(100  / domeSizeRatio);
            layer2->setSpan_m(SDSkyDomeDistance);
            thesky->add_cloud_layer(layer2);

            SDCloudLayer *layer = new SDCloudLayer(datapath);
            switch (cloudsTextureIndex)
            {
            case 0:
                layer->setCoverage(layer->SD_CLOUD_CLEAR);
                break;
            case 1:
                layer->setCoverage(layer->SD_CLOUD_CIRRUS);
                break;
            case 2:
                layer->setCoverage(layer->SD_CLOUD_FEW);
                break;
            case 3:
                layer->setCoverage(layer->SD_CLOUD_MANY);
                break;
            case 4:
                layer->setCoverage(layer->SD_CLOUD_CUMULUS);
                break;
            case 5:
                layer->setCoverage(layer->SD_CLOUD_SCATTERED);
                break;
            case 6:
                layer->setCoverage(layer->SD_CLOUD_BROKEN);
                break;
            case 7:
                layer->setCoverage(layer->SD_CLOUD_OVERCAST);
                break;
            default:
                layer->setCoverage(layer->SD_CLOUD_CLEAR);
                break;
            }

            layer->setSpeed(track->local.windspeed);
            layer->setDirection(track->local.winddir);
            layer->setElevation_m(track->local.cloud_altitude);
            layer->setThickness_m(100  / domeSizeRatio);
            layer->setTransition_m(100  / domeSizeRatio);
            layer->setSpan_m(SDSkyDomeDistance);
            thesky->add_cloud_layer(layer);
        }
        else if (cloudsTextureIndex > 0)
        {
            SDCloudLayer *layer = new SDCloudLayer(datapath);
            switch (cloudsTextureIndex)
            {
            case 0:
                layer->setCoverage(layer->SD_CLOUD_CLEAR);
                break;
            case 1:
                layer->setCoverage(layer->SD_CLOUD_CIRRUS);
                break;
            case 2:
                layer->setCoverage(layer->SD_CLOUD_FEW);
                break;
            case 3:
                layer->setCoverage(layer->SD_CLOUD_MANY);
                break;
            case 4:
                layer->setCoverage(layer->SD_CLOUD_CUMULUS);
                break;
            case 5:
                layer->setCoverage(layer->SD_CLOUD_SCATTERED);
                break;
            case 6:
                layer->setCoverage(layer->SD_CLOUD_BROKEN);
                break;
            case 7:
                layer->setCoverage(layer->SD_CLOUD_OVERCAST);
                break;
            default:
                layer->setCoverage(layer->SD_CLOUD_CLEAR);
                break;
            }

            layer->setSpeed(track->local.windspeed);
            layer->setDirection(track->local.winddir);
            layer->setElevation_m(track->local.cloud_altitude);
            layer->setThickness_m(100  / domeSizeRatio);
            layer->setTransition_m(100  / domeSizeRatio);
            layer->setSpan_m(SDSkyDomeDistance);
            thesky->add_cloud_layer(layer);
        }
    }
}
osg::Vec4f SDRender::getSceneColor(void)
{
    return Scene_ambiant;
}

} // namespace osggraph
