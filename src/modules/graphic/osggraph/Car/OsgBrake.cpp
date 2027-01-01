/***************************************************************************

    file                 : OsgBrake.cpp
    created              : Mon Dec 31 10:24:02 CEST 2012
    copyright            : (C) 2012 by Gaëtan André
    email                : gaetan.andre@gmail.com

***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include <osg/Geometry>
#include <osg/FrontFace>
#include <osg/Geode>
#include <osg/MatrixTransform>
#include <osg/NodeVisitor>
#include <osg/Program>
#include <osg/Texture2D>

#include <portability.h>

#include "OsgBrake.h"
#include "OsgMath.h"

namespace osggraph {

namespace {

// Hot metal shines by itself, whatever the light: the fixed lighting cannot do it on top of
// an image.
osg::Program *partProgram()
{
    static osg::ref_ptr<osg::Program> program;

    if (!program)
    {
        program = new osg::Program;
        program->addShader(new osg::Shader(osg::Shader::VERTEX,
            "varying vec3 normal, pos;\n"
            "varying vec4 paint;\n"
            "void main() {\n"
            "    paint = gl_Color;\n"
            "    gl_TexCoord[0] = gl_MultiTexCoord0;\n"
            "    gl_TexCoord[1] = gl_MultiTexCoord1;\n"
            "    normal = gl_NormalMatrix * gl_Normal;\n"
            "    pos = vec3(gl_ModelViewMatrix * gl_Vertex);\n"
            "    gl_FogFragCoord = -pos.z;\n"
            "    gl_Position = ftransform();\n"
            "}\n"));
        program->addShader(new osg::Shader(osg::Shader::FRAGMENT,
            "varying vec3 normal, pos;\n"
            "varying vec4 paint;\n"
            "uniform sampler2D image;\n"
            "uniform float heat;\n"
            "void main() {\n"
            "    vec3 n = normalize(normal), l = normalize(gl_LightSource[1].position.xyz);\n"
            "    vec3 h = normalize(l + normalize(-pos));\n"
            "    vec4 tex = texture2D(image, gl_TexCoord[0].xy);\n"
            "    vec3 ambient = gl_LightSource[1].ambient.rgb + gl_LightModel.ambient.rgb;\n"
            "    vec3 sun = gl_LightSource[1].diffuse.rgb;\n"
            "    vec3 color = tex.rgb * paint.rgb * (1.6 * ambient + 1.5 * sun * (0.3 + 0.7 * max(dot(n, l), 0.0)))\n"
            "        + 0.5 * gl_FrontMaterial.specular.rgb * sun\n"
            "        * pow(max(dot(n, h), 0.0), max(gl_FrontMaterial.shininess, 1.0));\n"
            // The pads rub the outer part: dark red first, then orange
            "    float ring = smoothstep(0.45, 0.70, gl_TexCoord[1].x) * heat;\n"
            "    color *= 1.0 - 0.7 * min(ring, 1.0);\n"
            "    color += pow(ring, 1.5) * vec3(1.4, 0.12 + 0.42 * ring * ring, 0.05 * ring);\n"
            "    float fog = clamp(exp(-pow(gl_Fog.density * gl_FogFragCoord, 2.0)), 0.0, 1.0);\n"
            "    gl_FragColor = vec4(mix(gl_Fog.color.rgb, color, fog), tex.a);\n"
            "}\n"));
    }

    return program.get();
}

// Gives each point its distance to the axle, 1 at the edge of the disc, and a white image to
// the materials that have none. The transforms of the loader are not always kept later: this
// is done once, on the model as it is loaded.
class PartSetup : public osg::NodeVisitor
{
public:
    explicit PartSetup(float r) : osg::NodeVisitor(TRAVERSE_ALL_CHILDREN), radius(r)
    {
        osg::ref_ptr<osg::Image> image = new osg::Image;

        image->allocateImage(1, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE);
        std::fill(image->data(), image->data() + 4, 255);
        white = new osg::Texture2D(image.get());
    }

    virtual void apply(osg::Geode &geode)
    {
        const osg::Matrix m = osg::computeLocalToWorld(getNodePath());

        for (unsigned int i = 0; i < geode.getNumDrawables(); i++)
        {
            osg::Geometry *geometry = geode.getDrawable(i)->asGeometry();
            osg::Vec3Array *v = geometry ? dynamic_cast<osg::Vec3Array *>(geometry->getVertexArray()) : NULL;

            if (!v)
                continue;

            osg::ref_ptr<osg::Vec2Array> distance = new osg::Vec2Array;

            for (size_t k = 0; k < v->size(); k++)
            {
                const osg::Vec3 p = (*v)[k] * m;
                distance->push_back(osg::Vec2(std::sqrt(p.x() * p.x() + p.z() * p.z()) / radius, 0.0f));
            }
            geometry->setTexCoordArray(1, distance.get(), osg::Array::BIND_PER_VERTEX);
        }
    }

    osg::ref_ptr<osg::Texture2D> white;

private:
    const float radius;
};

} // namespace

// Models in metres, for the left wheels: the centre of the wheel is the origin and y goes
// outwards. The right wheels get them as in a mirror.
osg::Node *SDBrakes::loadPart(const char *param, int wheelIndex, void *handle, osgLoader &loader,
    osgLoader::loadedModels &loaded)
{
    const bool rear = wheelIndex == REAR_RGT || wheelIndex == REAR_LFT;
    const bool right = wheelIndex == FRNT_RGT || wheelIndex == REAR_RGT;
    const std::string own = std::string(rear ? "rear " : "front ") + param;
    std::string file = GfParmGetStr(handle, SECT_GROBJECTS, own.c_str(), "");
    bool turned = false;

    if (file.empty())
    {
        file = GfParmGetStr(handle, SECT_GROBJECTS, param, "");
        // One caliper for all: behind the axle at the front, before it at the rear
        turned = rear && !strcmp(param, PRM_BRAKE_CALIPER_3D);
    }
    if (file.empty())
        return NULL;

    osg::ref_ptr<osg::Node> shared = loader.Load3dFile(loaded, file, true, car->_carName, "");

    if (!shared)
    {
        GfLogError("Failed to load %s of %s\n", file.c_str(), car->_carName);
        return NULL;
    }

    osg::ref_ptr<osg::Node> node = osg::clone(shared.get(),
        osg::CopyOp::DEEP_COPY_NODES | osg::CopyOp::DEEP_COPY_DRAWABLES);
    PartSetup setup(MAX(car->_brakeDiskRadius(wheelIndex), 0.05f));
    node->accept(setup);

    osg::MatrixTransform *part = new osg::MatrixTransform;
    osg::StateSet *state = part->getOrCreateStateSet();

    part->setName(param);
    part->setDataVariance(osg::Object::DYNAMIC);
    part->setMatrix(osg::Matrix::scale(turned ? -1.0 : 1.0, right ? -1.0 : 1.0, 1.0));
    part->addChild(node.get());
    // A mirror turns the faces over
    if (turned != right)
        state->setAttributeAndModes(new osg::FrontFace(osg::FrontFace::CLOCKWISE));
    state->setTextureAttributeAndModes(0, setup.white.get());
    state->setAttributeAndModes(partProgram(), osg::StateAttribute::ON | osg::StateAttribute::PROTECTED);
    state->addUniform(new osg::Uniform("image", 0));
    state->addUniform(new osg::Uniform("heat", 0.0f));

    return part;
}

void SDBrakes::setCar(tCarElt * car_elt)
{
    this->car = car_elt;
}

osg::Node *SDBrakes::initBrake(int wheelIndex, void *handle, osgLoader &loader,
    osgLoader::loadedModels &loaded, osg::Group *turning)
{
    float	alpha;
    osg::Vec3 vtx;
    osg::Vec4 clr;
    osg::Vec2 tex;
    float	b_offset = 0;
    tdble	curAngle = 0.0;
    int i;

    tdble tireWidth = car->_tireWidth(wheelIndex);
    tdble brakeDiskRadius = car->_brakeDiskRadius(wheelIndex);

    osg::Node *disc = loadPart(PRM_BRAKE_DISC_3D, wheelIndex, handle, loader, loaded);
    osg::Node *caliper = loadPart(PRM_BRAKE_CALIPER_3D, wheelIndex, handle, loader, loaded);

    osg::Geode *pBrake = new osg::Geode;
    pBrake->setName("Brake Assembly");
    pBrake->setCullingActive(false);
    osg::StateSet* stateSet = pBrake->getOrCreateStateSet();
    stateSet->setMode(GL_LIGHTING, osg::StateAttribute::OFF | osg::StateAttribute::PROTECTED);
    stateSet->setMode(GL_CULL_FACE, osg::StateAttribute::OFF);
    stateSet->setMode(GL_BLEND, osg::StateAttribute::OFF);
    stateSet->setMode(GL_ALPHA_TEST, osg::StateAttribute::OFF);

    int brakeBranch = 32;
    float brakeAngle = 2.0 * SD_PI / (tdble)brakeBranch;
    float brakeOffset = 0.1;

    switch(wheelIndex)
    {
    case FRNT_RGT:
        curAngle = -(SD_PI / 2.0 + brakeAngle);
        b_offset = brakeOffset - tireWidth / 2.0;
        break;
    case FRNT_LFT:
        curAngle = -(SD_PI / 2.0 + brakeAngle);
        b_offset = tireWidth / 2.0 - brakeOffset;
        break;
    case REAR_RGT:
        curAngle = (SD_PI / 2.0 - brakeAngle);
        b_offset = brakeOffset - tireWidth / 2.0;
        break;
    case REAR_LFT:
        curAngle = (SD_PI / 2.0 - brakeAngle);
        b_offset = tireWidth / 2.0 - brakeOffset;
        break;
    }

    /* hub */
    osg::Vec3Array *hub_vtx = new osg::Vec3Array();
    osg::Vec4Array *hub_clr = new osg::Vec4Array();

    tdble hubRadius;

    /* center */
    vtx[0] = vtx[2] = 0.0;
    vtx[1] = b_offset;
    hub_vtx->push_back(vtx);

    hubRadius = brakeDiskRadius * 0.6;
    for (i = 0; i < brakeBranch; i++)
    {
        alpha = (float)i * 2.0 * SD_PI / (float)(brakeBranch - 1);
        vtx[0] = hubRadius * cos(alpha);
        vtx[1] = b_offset;
        vtx[2] = hubRadius * sin(alpha);
        hub_vtx->push_back(vtx);
    }

    clr[0] = clr[1] = clr[2] = 0.0;
    clr[3] = 1.0;
    hub_clr->push_back(clr);

    osg::Geometry *pHub = new osg::Geometry;
    pHub->setName("Hub");
    pHub->setVertexArray(hub_vtx);
    pHub->setColorArray(hub_clr, osg::Array::BIND_OVERALL);
    pHub->addPrimitiveSet( new osg::DrawArrays(osg::PrimitiveSet::TRIANGLE_FAN, 0, hub_vtx->size()) );

    if (!disc)
        pBrake->addDrawable(pHub);

    /* Brake disk */
    osg::Vec3Array *brk_vtx = new osg::Vec3Array();
    osg::Vec4Array *brk_clr = new osg::Vec4Array();

    for (i = 0; i < (brakeBranch / 2 + 2); i++)
    {
        alpha = curAngle + (float)i * 2.0 * M_PI / (float)(brakeBranch - 1);
        vtx[0] = brakeDiskRadius * cos(alpha);
        vtx[1] = b_offset;
        vtx[2] = brakeDiskRadius * sin(alpha);
        brk_vtx->push_back(vtx);
        vtx[0] = brakeDiskRadius * cos(alpha) * 0.6;
        vtx[1] = b_offset;
        vtx[2] = brakeDiskRadius * sin(alpha) * 0.6;
        brk_vtx->push_back(vtx);
    }

    clr[0] = clr[1] = clr[2] = 0.1;
    clr[3] = 1.0;
    brk_clr->push_back(clr);

    osg::Geometry *pBDisc = new osg::Geometry;
    pBDisc->setName("Disc Brake");
    pBDisc->setUseDisplayList(false);
    pBDisc->setVertexArray(brk_vtx);
    pBDisc->setColorArray(brk_clr, osg::Array::BIND_OVERALL);
    pBDisc->addPrimitiveSet( new osg::DrawArrays(osg::PrimitiveSet::TRIANGLE_STRIP, 0, brk_vtx->size()) );

    if (!disc)
        pBrake->addDrawable(pBDisc);
    brake_colors[wheelIndex] = brk_clr;

    /* Brake caliper */
    osg::Vec3Array *cal_vtx = new osg::Vec3Array();
    osg::Vec4Array *cal_clr = new osg::Vec4Array();

    for (i = 0; i < (brakeBranch / 2 - 2); i++)
    {
        alpha = - curAngle + (float)i * 2.0 * SD_PI / (float)(brakeBranch - 1);
        vtx[0] = (brakeDiskRadius + 0.02) * cos(alpha);
        vtx[1] = b_offset;
        vtx[2] = (brakeDiskRadius + 0.02) * sin(alpha);
        cal_vtx->push_back(vtx);
        vtx[0] = brakeDiskRadius * cos(alpha) * 0.6;
        vtx[1] = b_offset;
        vtx[2] = brakeDiskRadius * sin(alpha) * 0.6;
        cal_vtx->push_back(vtx);
    }

    clr[0] = clr[1] = clr[2] = 0.2;
    clr[3] = 1.0;
    cal_clr->push_back(clr);

    osg::Geometry *pCaliper = new osg::Geometry;
    pCaliper->setName("Caliper");
    pCaliper->setVertexArray(cal_vtx);
    pCaliper->setColorArray(cal_clr, osg::Array::BIND_OVERALL);
    pCaliper->addPrimitiveSet( new osg::DrawArrays(osg::PrimitiveSet::TRIANGLE_STRIP, 0, cal_vtx->size()) );

    if (!caliper)
        pBrake->addDrawable(pCaliper);

    if (disc)
    {
        glow[wheelIndex] = disc->getStateSet()->getUniform("heat");
        glow[wheelIndex]->setDataVariance(osg::Object::DYNAMIC);
        turning->addChild(disc);
    }

    osg::Group *fixed = new osg::Group;

    fixed->addChild(pBrake);
    if (caliper)
        fixed->addChild(caliper);

    return fixed;
}

void SDBrakes::updateBrakes()
{
    for(int i=0; i<4; i++)
    {
        osg::Vec4 clr;
        tdble temp = car->_brakeTemp(i);

        clr[0] = 0.1 + temp * 1.5;
        clr[1] = 0.1 + temp * 0.3;
        clr[2] = 0.1 - temp * 0.3;
        clr[3] = 1.0;
        (*brake_colors[i])[0] = clr;
        brake_colors[i]->dirty();
        // Steel starts to glow in daylight around 450 degrees
        if (glow[i])
            glow[i]->set(MIN(MAX((temp - 0.35f) / 0.5f, 0.0f), 1.3f));

        //GfLogInfo("brake temp %i = %f\n", i, temp);
    }
}

} // namespace osggraph
