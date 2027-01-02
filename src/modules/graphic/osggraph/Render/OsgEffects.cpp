/***************************************************************************
    OsgEffects.cpp -- light of the scenery, soft shadows, final image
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
#include <fstream>
#include <map>
#include <sstream>
#include <vector>

#include <osg/BlendFunc>
#include <osg/Geode>
#include <osg/GLExtensions>
#include <osg/GraphicsContext>
#include <osg/NodeVisitor>
#include <osg/Texture2D>
#include <osg/Viewport>
#include <osgDB/FileNameUtils>
#include <osgDB/FileUtils>
#include <osgDB/ReadFile>

#include <glfeatures.h>
#include <graphic.h>
#include <tgf.h>

#include "OsgCanopy.h"
#include "OsgEffects.h"
#include "../Sky/OsgDome.h"
#include "OsgMemory.h"
#include "OsgMain.h"

#ifndef GL_RGBA16F_ARB
#define GL_RGBA16F_ARB 0x881A
#endif
#ifndef GL_DEPTH24_STENCIL8_EXT
#define GL_DEPTH24_STENCIL8_EXT 0x88F0
#endif
#ifndef GL_DEPTH_STENCIL_EXT
#define GL_DEPTH_STENCIL_EXT 0x84F9
#endif
#ifndef GL_UNSIGNED_INT_24_8_EXT
#define GL_UNSIGNED_INT_24_8_EXT 0x84FA
#endif
#ifndef GL_MAX_SAMPLES
#define GL_MAX_SAMPLES 0x8D57
#endif

namespace osggraph {

bool SDEffects::finalImage = false;
bool SDEffects::hollows = false;
bool SDEffects::sceneryLight = false;
bool SDEffects::softShadows = false;
bool SDEffects::metallic = false;
int SDEffects::reflectionSize = 256;
int SDEffects::shadowSize = 1024;
osg::ref_ptr<osg::Uniform> SDEffects::water;
osg::ref_ptr<osg::Uniform> SDEffects::rainy;
osg::ref_ptr<osg::Uniform> SDEffects::covered;
osg::ref_ptr<osg::Uniform> SDEffects::veil;
osg::ref_ptr<osg::Uniform> SDEffects::sky;

// The last picture and its depth, half as wide, for what water reflects or bends. FinalImage puts them
// in these units itself: OSG never uses them.
enum { LastUnit = 10, LastDepthUnit = 11, DryingUnit = 7, LampsUnit = 8 };
static osg::ref_ptr<osg::Uniform> lastView, lastSize;
static bool lastWanted = false;

// Water left on each square of the ground, drawn by the shader
static osg::ref_ptr<osg::Texture2D> dryingTexture;
static osg::ref_ptr<osg::Uniform> dryingPlace;
static double dryingTime = -10.0;

const float SDEffects::LampLux = 400.0f;
static osg::ref_ptr<osg::Image> lampImage;
static osg::Vec4 lampPlace;
static osg::ref_ptr<osg::Uniform> lampsOn;

void SDEffects::setLamps(osg::Image *image, const osg::Vec4 &place)
{
    lampImage = image;
    lampPlace = place;
}

osg::Vec3 SDEffects::lampsAt(float x, float y)
{
    if (!lampImage)
        return osg::Vec3();

    const int i = (int)((x - lampPlace.x()) * lampPlace.z() * lampImage->s()), j = (int)((y - lampPlace.y()) * lampPlace.w() * lampImage->t());

    if (i < 0 || j < 0 || i >= lampImage->s() || j >= lampImage->t())
        return osg::Vec3();

    const unsigned char *p = lampImage->data(i, j);

    return osg::Vec3(p[0] * p[0], p[1] * p[1], p[2] * p[2]) * (LampLux / (255.0f * 255.0f));
}

void SDEffects::updateNight(float night)
{
    if (lampsOn)
        lampsOn->set(lampImage ? night : 0.0f);
}

/* ---- Shaders ---- */

static std::string readFile(const std::string &name)
{
    std::ifstream file((std::string(GfDataDir()) + "data/shaders/" + name).c_str(), std::ios::binary);
    std::ostringstream text;

    text << file.rdbuf();
    return file ? text.str() : "";
}

// Text of a shader, with its definitions after the version, and the shadows where it asks for them
static std::string source(const std::string &file, const std::string &defines)
{
    std::string text = readFile(file);

    if (text.empty())
    {
        GfLogError("Shader %s is missing\n", file.c_str());
        return text;
    }

    std::string head;
    std::istringstream list(defines);
    std::string name;

    while (std::getline(list, name, ','))
        if (!name.empty())
            head += "#define " + name + "\n";

    // Parts that several shaders share
    for (const std::string part : { "ombres", "phares", "reflets", "courbe", "propre" })
    {
        const std::string::size_type place = text.find("//@" + part);

        if (place != std::string::npos)
            text.replace(place, 3 + part.size(), readFile(part + ".glsl"));
    }

    const std::string::size_type version = text.find("#version");
    const std::string::size_type line = version == std::string::npos ? 0 : text.find('\n', version) + 1;

    return text.insert(line, head);
}

osg::Shader *SDEffects::shader(osg::Shader::Type type, const std::string &file, const std::string &defines)
{
    const std::string text = source(file, defines);

    return text.empty() ? NULL : new osg::Shader(type, text);
}

osg::Program *SDEffects::program(const std::string &vertex, const std::string &fragment, const std::string &defines)
{
    osg::ref_ptr<osg::Shader> v = vertex.empty() ? NULL : shader(osg::Shader::VERTEX, vertex, defines);
    osg::ref_ptr<osg::Shader> f = shader(osg::Shader::FRAGMENT, fragment, defines);

    if (!f || (!vertex.empty() && !v))
        return NULL;

    osg::Program *p = new osg::Program;

    p->setName(fragment);
    if (v)
        p->addShader(v.get());
    p->addShader(f.get());
    return p;
}

// Compile and link for real. Returns 0, with the reason in the log, if the card refuses.
static GLuint link(osg::GLExtensions *gl, const std::string &vertex, const std::string &fragment, const std::string &defines)
{
    const GLuint p = gl->glCreateProgram();
    GLint ok = GL_TRUE;

    for (int i = 0; i < 2; i++)
    {
        const std::string &file = i ? fragment : vertex;

        if (file.empty())
            continue;

        const std::string text = source(file, defines);
        const GLchar *lines = text.c_str();
        const GLuint s = gl->glCreateShader(i ? GL_FRAGMENT_SHADER : GL_VERTEX_SHADER);

        gl->glShaderSource(s, 1, &lines, NULL);
        gl->glCompileShader(s);
        gl->glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
        if (!ok || text.empty())
        {
            char why[1024] = "";

            gl->glGetShaderInfoLog(s, sizeof(why), NULL, why);
            GfLogError("Shader %s (%s) refused by the graphics card: %s\n", file.c_str(), defines.c_str(), why);
            gl->glDeleteShader(s);
            gl->glDeleteProgram(p);
            return 0;
        }
        gl->glAttachShader(p, s);
        gl->glDeleteShader(s); // once the program goes
    }

    gl->glLinkProgram(p);
    gl->glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok)
    {
        char why[1024] = "";

        gl->glGetProgramInfoLog(p, sizeof(why), NULL, why);
        GfLogError("Shader %s (%s) not linked: %s\n", fragment.c_str(), defines.c_str(), why);
        gl->glDeleteProgram(p);
        return 0;
    }

    return p;
}

static bool works(osg::GLExtensions *gl, const std::string &vertex, const std::string &fragment, const std::string &defines)
{
    const GLuint p = link(gl, vertex, fragment, defines);

    if (p)
        gl->glDeleteProgram(p);
    return p != 0;
}

/* ---- Settings ---- */

static bool wanted(const char *name)
{
    return !strcmp(GfParmGetStr(grHandle, GR_SCT_GRAPHIC, name, GR_VAL_YES), GR_VAL_YES);
}

std::string SDEffects::carDefines()
{
    std::string defines;

    if (softShadows)
        defines += "OMBRES,";
    if (metallic)
        defines += "METAL,";
    if (finalImage)
        defines += "LUMINEUX,";
    return defines;
}

void SDEffects::init(bool shadowMaps, int shadowTextureSize)
{
    finalImage = wanted(GR_ATT_FINALIMAGE);
    hollows = finalImage && wanted(GR_ATT_HOLLOWS);
    sceneryLight = wanted(GR_ATT_SCENERYLIGHT);
    softShadows = shadowMaps && wanted(GR_ATT_SOFTSHADOWS);
    metallic = wanted(GR_ATT_METALLIC);
    shadowSize = shadowTextureSize;

    reflectionSize = atoi(GfParmGetStr(grHandle, GR_SCT_GRAPHIC, GR_ATT_REFLECTIONS, "512"));
    if (reflectionSize != 512 && reflectionSize != 1024)
        reflectionSize = 256;

    osg::ref_ptr<osg::GLExtensions> gl = glGetString(GL_VERSION) ? osg::GLExtensions::Get(0, true) : NULL;

    if (!gl || !gl->isGlslSupported)
    {
        GfLogError("No shaders here: image effects switched off\n");
        finalImage = hollows = sceneryLight = softShadows = metallic = false;
        return;
    }

    if (finalImage && (!gl->isFrameBufferObjectSupported || !gl->glBlitFramebuffer
        || !works(gl.get(), "image.vert", "image-finale.frag", "")
        || !works(gl.get(), "image.vert", "image-halo.frag", "ETAPE 0")
        || !works(gl.get(), "image.vert", "image-halo.frag", "ETAPE 1")
        || !works(gl.get(), "image.vert", "image-halo.frag", "ETAPE 2")
        || !works(gl.get(), "", "eclat.frag", "")))
        finalImage = hollows = false;
    if (hollows && (!works(gl.get(), "image.vert", "image-creux.frag", "")
        || !works(gl.get(), "image.vert", "image-finale.frag", "CREUX")))
        hollows = false;
    if (softShadows && (!works(gl.get(), "car.vert", "car.frag", "OMBRES")
        || !works(gl.get(), "decor.vert", "decor.frag", "OMBRES")))
        softShadows = false;
    if (sceneryLight && !works(gl.get(), "decor.vert", "decor.frag", softShadows ? "OMBRES" : ""))
        sceneryLight = false;
    // The scenery lit by our shader without its shadows would lose those it has
    if (shadowMaps && !softShadows)
        sceneryLight = sceneryLight && works(gl.get(), "decor.vert", "decor.frag", "OMBRES");
    if ((metallic || softShadows) && (!works(gl.get(), "car.vert", "car.frag", carDefines())
        || !works(gl.get(), "car.vert", "car-matiere.frag", carDefines())))
        metallic = softShadows = false;

    shadows = shadowMaps;
    GfLogInfo("Image effects: final image %d, hollows %d, scenery light %d, soft shadows %d, metallic paint %d, reflections %d\n",
        finalImage, hollows, sceneryLight, softShadows, metallic, reflectionSize);
}

void SDEffects::receiveShadows(osg::StateSet *state)
{
    state->addUniform(new osg::Uniform("carteOmbres", 3));
    state->addUniform(new osg::Uniform("finesseOmbres", 1.0f / shadowSize));
}

/* ---- Light of the scenery ---- */

static float cell(int x, int y, int period, unsigned seed)
{
    x = ((x % period) + period) % period;
    y = ((y % period) + period) % period;
    unsigned h = (unsigned)x * 374761393u + (unsigned)y * 668265263u + seed * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return ((h ^ (h >> 16)) & 0xffff) / 65535.0f;
}

static float smoothNoise(float u, float v, int period, unsigned seed)
{
    const float x = u * period, y = v * period;
    const int ix = (int)floorf(x), iy = (int)floorf(y);
    float fx = x - ix, fy = y - iy;

    fx = fx * fx * (3.0f - 2.0f * fx);
    fy = fy * fy * (3.0f - 2.0f * fy);
    return (cell(ix, iy, period, seed) * (1.0f - fx) + cell(ix + 1, iy, period, seed) * fx) * (1.0f - fy)
        + (cell(ix, iy + 1, period, seed) * (1.0f - fx) + cell(ix + 1, iy + 1, period, seed) * fx) * fy;
}

// Small stones held in tar, as round bumps of various heights. Repeats itself without a seam.
static osg::Texture2D *grainTexture()
{
    static const int Size = 512, Stones = 96;
    std::vector<float> height(Size * Size);

    for (int y = 0; y < Size; y++)
        for (int x = 0; x < Size; x++)
        {
            const float u = (x + 0.5f) / Size * Stones, v = (y + 0.5f) / Size * Stones;
            const int cx = (int)floorf(u), cy = (int)floorf(v);
            float h = 0.0f;

            for (int j = -1; j <= 1; j++)
                for (int i = -1; i <= 1; i++)
                {
                    const float dx = cx + i + 0.15f + 0.7f * cell(cx + i, cy + j, Stones, 1) - u;
                    const float dy = cy + j + 0.15f + 0.7f * cell(cx + i, cy + j, Stones, 2) - v;
                    const float size = 0.45f + 0.35f * cell(cx + i, cy + j, Stones, 3);
                    const float d = 1.0f - (dx * dx + dy * dy) / (size * size);

                    if (d > 0.0f)
                        h = std::max(h, sqrtf(d) * (0.35f + 0.65f * cell(cx + i, cy + j, Stones, 4)));
                }
            height[y * Size + x] = h;
        }

    osg::ref_ptr<osg::Image> image = new osg::Image;

    image->allocateImage(Size, Size, 1, GL_RGBA, GL_UNSIGNED_BYTE);
    for (int y = 0; y < Size; y++)
        for (int x = 0; x < Size; x++)
        {
            const float u = (x + 0.5f) / Size, v = (y + 0.5f) / Size;
            const float dx = height[y * Size + (x + Size - 1) % Size] - height[y * Size + (x + 1) % Size];
            const float dy = height[((y + Size - 1) % Size) * Size + x] - height[((y + 1) % Size) * Size + x];
            const float patch = 0.6f * smoothNoise(u, v, 4, 7) + 0.3f * smoothNoise(u, v, 11, 8) + 0.1f * smoothNoise(u, v, 29, 9);
            const float value[] = { 0.5f + 0.5f * dx, 0.5f + 0.5f * dy, height[y * Size + x], patch };
            unsigned char *p = image->data(x, y);

            for (int c = 0; c < 4; c++)
                p[c] = (unsigned char)(255.0f * std::max(0.0f, std::min(1.0f, value[c])) + 0.5f);
        }

    osg::Texture2D *texture = new osg::Texture2D(image.get());

    texture->setWrap(osg::Texture::WRAP_S, osg::Texture::REPEAT);
    texture->setWrap(osg::Texture::WRAP_T, osg::Texture::REPEAT);
    texture->setFilter(osg::Texture::MIN_FILTER, osg::Texture::LINEAR_MIPMAP_LINEAR);
    texture->setFilter(osg::Texture::MAG_FILTER, osg::Texture::LINEAR);
    texture->setMaxAnisotropy(8.0f);
    return texture;
}

namespace {

// Tells the shader what each part of the track is made of.
class Describe : public osg::NodeVisitor
{
public:
    enum { Grain = 4, Relief = 5, Gloss = 6, Pools = 9 };

    Describe() : osg::NodeVisitor(TRAVERSE_ALL_CHILDREN)
    {
        road = new osg::Uniform("route", 1.0f);
        leaves = new osg::Uniform("feuillage", 1.0f);
        bumpy = new osg::Uniform("relief", 1.0f);
        shiny = new osg::Uniform("gloss", 1.0f);
        pools = new osg::Uniform("cuvette", 1.0f);
        for (int i = 0; i < 8; i++)
            images[i] = new osg::Uniform("images", osg::Vec3(i & 1, (i >> 1) & 1, (i >> 2) & 1));
    }

    virtual void apply(osg::Node &node)
    {
        describe(node.getStateSet());
        traverse(node);
    }

    virtual void apply(osg::Geode &geode)
    {
        describe(geode.getStateSet());
        for (unsigned int i = 0; i < geode.getNumDrawables(); i++)
            describe(geode.getDrawable(i)->getStateSet());
    }

private:
    osg::Texture2D *find(const std::string &image, const char *what)
    {
        const std::string file = osgDB::getFilePath(image) + "/" + osgDB::getStrippedName(image) + what + ".png";
        const std::map<std::string, osg::ref_ptr<osg::Texture2D> >::iterator known = textures.find(file);

        if (known != textures.end())
            return known->second.get();

        osg::ref_ptr<osg::Image> picture;
        osg::ref_ptr<osg::Texture2D> texture;

        if (osgDB::fileExists(file))
            picture = osgDB::readRefImageFile(file);
        if (picture)
        {
            texture = new osg::Texture2D(picture.get());
            texture->setWrap(osg::Texture::WRAP_S, osg::Texture::REPEAT);
            texture->setWrap(osg::Texture::WRAP_T, osg::Texture::REPEAT);
            texture->setFilter(osg::Texture::MIN_FILTER, osg::Texture::LINEAR_MIPMAP_LINEAR);
            texture->setMaxAnisotropy(8.0f);
            GfLogInfo("Material of the track: %s\n", file.c_str());
        }
        textures[file] = texture;
        return texture.get();
    }

    static bool has(const std::string &name, const char *part)
    {
        return name.find(part) != std::string::npos;
    }

    void describe(osg::StateSet *set)
    {
        if (!set || set->getUniform("images"))
            return;

        int present = 0;

        for (int unit = 0; unit < 3; unit++)
            if (dynamic_cast<osg::Texture2D *>(set->getTextureAttribute(unit, osg::StateAttribute::TEXTURE))
                && (set->getTextureMode(unit, GL_TEXTURE_2D) & osg::StateAttribute::ON))
                present |= 1 << unit;
        if (!present)
            return;
        set->addUniform(images[present].get());

        const osg::Texture2D *texture = dynamic_cast<osg::Texture2D *>(set->getTextureAttribute(0, osg::StateAttribute::TEXTURE));
        const osg::Image *image = texture ? texture->getImage() : NULL;
        std::string name = image ? osgDB::getSimpleFileName(image->getFileName()) : "";

        if (set->getAttribute(osg::StateAttribute::ALPHAFUNC) || (set->getMode(GL_BLEND) & osg::StateAttribute::ON))
            set->addUniform(leaves.get());

        if (name.empty())
            return;
        if (osg::Texture2D *t = find(image->getFileName(), "-relief"))
        {
            set->setTextureAttribute(Relief, t);
            set->addUniform(bumpy.get());
        }
        if (osg::Texture2D *t = find(image->getFileName(), "-brillance"))
        {
            set->setTextureAttribute(Gloss, t);
            set->addUniform(shiny.get());
        }
        if (osg::Texture2D *t = find(image->getFileName(), "-flaques"))
        {
            set->setTextureAttribute(Pools, t);
            set->addUniform(pools.get());
        }

        // Same names as in TrackCover, which darkens the wet ground
        std::transform(name.begin(), name.end(), name.begin(), ::tolower);
        if (!has(name, "wall") && !has(name, "barrier") && !has(name, "fence") && !has(name, "logo")
            && (has(name, "asphalt") || has(name, "road") || has(name, "tarmac") || has(name, "concrete-pit") || has(name, "bitume")))
            set->addUniform(road.get());
    }

    osg::ref_ptr<osg::Uniform> road, leaves, bumpy, shiny, pools, images[8];
    std::map<std::string, osg::ref_ptr<osg::Texture2D> > textures;
};

} // namespace

bool SDEffects::shadows = false;

void SDEffects::lightScenery(osg::Node *scenery, bool allShadows, float range)
{
    if (!sceneryLight)
        return;

    osg::ref_ptr<osg::Program> light = program("decor.vert", "decor.frag", shadows ? "OMBRES" : "");

    if (!light)
        return;

    Describe describe;

    scenery->accept(describe);

    const bool plants = Canopy::measure(scenery);

    light->addBindAttribLocation("abrite", Canopy::Attribute);

    osg::StateSet *state = scenery->getOrCreateStateSet();

    water = new osg::Uniform("eau", 0.0f);
    rainy = new osg::Uniform("pluie", 0.0f);
    sky = new osg::Uniform("zenith", osg::Vec3(0.31f, 0.43f, 0.69f));
    water->setDataVariance(osg::Object::DYNAMIC);
    covered = new osg::Uniform("couvert", 0.0f);
    covered->setDataVariance(osg::Object::DYNAMIC);
    state->addUniform(covered.get());
    state->addUniform(new osg::Uniform("plantes", plants ? 1.0f : 0.0f));
    state->addUniform(new osg::Uniform("decorOmbres", shadows && allShadows ? 1.0f : 0.0f));
    state->addUniform(new osg::Uniform("porteeOmbres", range));
    veil = new osg::Uniform("voile", 0.0f);
    veil->setDataVariance(osg::Object::DYNAMIC);
    state->addUniform(veil.get());
    rainy->setDataVariance(osg::Object::DYNAMIC);
    sky->setDataVariance(osg::Object::DYNAMIC);

    state->setAttributeAndModes(light.get());
    state->addUniform(water.get());
    state->addUniform(rainy.get());
    state->addUniform(sky.get());

    dryingTexture = new osg::Texture2D;
    dryingTexture->setDataVariance(osg::Object::DYNAMIC);
    dryingTexture->setResizeNonPowerOfTwoHint(false);
    dryingTexture->setFilter(osg::Texture::MIN_FILTER, osg::Texture::LINEAR);
    dryingTexture->setFilter(osg::Texture::MAG_FILTER, osg::Texture::LINEAR);
    dryingTexture->setWrap(osg::Texture::WRAP_S, osg::Texture::CLAMP_TO_EDGE);
    dryingTexture->setWrap(osg::Texture::WRAP_T, osg::Texture::CLAMP_TO_EDGE);
    osg::ref_ptr<osg::Image> full = new osg::Image;
    full->allocateImage(1, 1, 1, GL_LUMINANCE, GL_UNSIGNED_BYTE);
    full->data()[0] = 255;
    dryingTexture->setImage(full.get());
    dryingTime = -10.0;
    dryingPlace = new osg::Uniform("placeSechage", osg::Vec4(0.0f, 0.0f, 0.0f, 0.0f));
    dryingPlace->setDataVariance(osg::Object::DYNAMIC);
    state->setTextureAttribute(DryingUnit, dryingTexture.get());
    state->addUniform(new osg::Uniform("sechage", (int)DryingUnit));
    state->addUniform(dryingPlace.get());

    osg::ref_ptr<osg::Image> lit = lampImage;
    if (!lit)
    {
        lit = new osg::Image;
        lit->allocateImage(1, 1, 1, GL_RGB, GL_UNSIGNED_BYTE);
        memset(lit->data(), 0, 3);
    }
    osg::Texture2D *lamps = new osg::Texture2D(lit.get());
    lamps->setResizeNonPowerOfTwoHint(false);
    lamps->setFilter(osg::Texture::MIN_FILTER, osg::Texture::LINEAR);
    lamps->setFilter(osg::Texture::MAG_FILTER, osg::Texture::LINEAR);
    lamps->setWrap(osg::Texture::WRAP_S, osg::Texture::CLAMP_TO_EDGE);
    lamps->setWrap(osg::Texture::WRAP_T, osg::Texture::CLAMP_TO_EDGE);
    state->setTextureAttribute(LampsUnit, lamps);
    state->addUniform(new osg::Uniform("carteMats", (int)LampsUnit));
    state->addUniform(new osg::Uniform("placeMats", lampPlace));
    lampsOn = new osg::Uniform("matsAllumes", 0.0f);
    lampsOn->setDataVariance(osg::Object::DYNAMIC);
    state->addUniform(lampsOn.get());
    state->addUniform(new osg::Uniform("flaquesmap", (int)Describe::Pools));
    state->addUniform(new osg::Uniform("cuvette", 0.0f));
    receiveLastImage(state);
    state->setTextureAttribute(Describe::Grain, grainTexture());
    for (int i = 0; i < 3; i++)
        state->addUniform(new osg::Uniform(i == 0 ? "image0" : i == 1 ? "image1" : "image2", i));
    state->addUniform(new osg::Uniform("grain", (int)Describe::Grain));
    state->addUniform(new osg::Uniform("reliefmap", (int)Describe::Relief));
    state->addUniform(new osg::Uniform("glossmap", (int)Describe::Gloss));
    state->addUniform(new osg::Uniform("images", osg::Vec3(0.0f, 0.0f, 0.0f)));
    state->addUniform(new osg::Uniform("route", 0.0f));
    state->addUniform(new osg::Uniform("feuillage", 0.0f));
    state->addUniform(new osg::Uniform("relief", 0.0f));
    state->addUniform(new osg::Uniform("gloss", 0.0f));
    receiveShadows(state);
}

void SDEffects::receiveLastImage(osg::StateSet *state)
{
    if (!lastView)
    {
        lastView = new osg::Uniform("vueDerniere", osg::Vec4(0.0f, 0.0f, 0.0f, 0.0f));
        lastSize = new osg::Uniform("tailleDerniere", osg::Vec2(1.0f, 1.0f));
        lastView->setDataVariance(osg::Object::DYNAMIC);
        lastSize->setDataVariance(osg::Object::DYNAMIC);
    }
    state->addUniform(lastView.get());
    state->addUniform(lastSize.get());
    state->addUniform(new osg::Uniform("derniere", (int)LastUnit));
    state->addUniform(new osg::Uniform("dernierFond", (int)LastDepthUnit));
}

void SDEffects::updateDrying(const float *left, int w, int h, float x, float y, float cell, double now)
{
    if (!dryingTexture || !left || w < 2 || h < 2 || fabs(now - dryingTime) < 1.0)
        return;
    dryingTime = now;

    osg::Image *image = dryingTexture->getImage();

    if (!image || image->s() != w || image->t() != h)
    {
        osg::ref_ptr<osg::Image> bigger = new osg::Image;

        bigger->allocateImage(w, h, 1, GL_LUMINANCE, GL_UNSIGNED_BYTE);
        image = bigger.get();
        dryingTexture->setImage(image);
        dryingPlace->set(osg::Vec4(x, y, 1.0f / (w * cell), 1.0f / (h * cell)));
    }
    for (int j = 0; j < h; j++)
    {
        unsigned char *p = image->data(0, j);

        for (int i = 0; i < w; i++)
            p[i] = (unsigned char)(255.0f * std::max(0.0f, std::min(1.0f, *left++)) + 0.5f);
    }
    image->dirty();
}

void SDEffects::update(float wetness, float rain, float cover, const osg::Vec3 &zenith)
{
    lastWanted = finalImage && (wetness > 0.02f || rain > 0.02f);

    if (!sceneryLight || !water)
        return;
    water->set(std::max(0.0f, std::min(1.0f, wetness)));
    veil->set(SDSkyDome::veilDepth(rain));
    rainy->set(std::max(0.0f, std::min(1.0f, rain)));
    covered->set(std::max(0.0f, std::min(1.0f, std::max(rain, cover))));
    // Clouds are grey, and water shows them: no blue on a wet road
    const float clouds = std::max(0.0f, std::min(1.0f, rain)), grey = (zenith.x() + zenith.y() + zenith.z()) / 3.0f;
    sky->set(zenith * (1.0f - 0.85f * clouds) + osg::Vec3(grey, grey, grey * 1.03f) * (1.15f * 0.85f * clouds));
}

void SDEffects::glow(osg::StateSet *state, float strength, bool fog)
{
    if (!finalImage)
        return;

    static osg::observer_ptr<osg::Program> shared;
    osg::ref_ptr<osg::Program> p;

    if (!shared.lock(p))
    {
        p = program("", "eclat.frag", "");
        shared = p.get();
    }
    if (!p)
        return;
    state->setAttributeAndModes(p.get());
    state->addUniform(new osg::Uniform("image0", 0));
    state->addUniform(new osg::Uniform("force", strength));
    state->addUniform(new osg::Uniform("brume", fog ? 1.0f : 0.0f));
}

/* ---- Final image ---- */

namespace {

// Everything that is drawn goes to the window through the "default framebuffer" of the graphics
// context. It is replaced with ours from the start of the scene to the start of the HUD: the
// mirror, the split screens and the images of the reflections need no change.
class FinalImage : public osg::Referenced
{
public:
    FinalImage(osg::Camera *s, osg::Camera *m) : scene(s), mirror(m), width(0), height(0), samples(0),
        broken(false), ready(false), target(0), resolved(0), colour(0), depth(0), sceneTexture(0), depthTexture(0),
        aoBuffer(0), aoTexture(0), finalProgram(0), darkProgram(0)
    {
        for (int i = 0; i < Levels; i++)
            haloBuffer[i] = haloTexture[i] = haloWidth[i] = haloHeight[i] = 0;
        haloProgram[0] = haloProgram[1] = haloProgram[2] = 0;
    }

    void begin(osg::RenderInfo &info)
    {
        osg::State &state = *info.getState();
        osg::GraphicsContext *context = state.getGraphicsContext();
        osg::GLExtensions *gl = state.get<osg::GLExtensions>();

        ready = false;
        if (broken || !context || !context->getTraits())
            return;

        const int w = context->getTraits()->width, h = context->getTraits()->height;

        if (w < 16 || h < 16)
            return;
        if (w != width || h != height)
            resize(gl, w, h);
        if (broken)
            return;

        // What water reflects: the former picture, as the new one is not there yet
        const osg::Viewport *v = scene->getViewport();
        const bool last = lastKept && lastWanted && v;

        if (lastView)
        {
            lastView->set(last ? osg::Vec4(v->x() / w, v->y() / h, v->width() / w, v->height() / h) : osg::Vec4());
            lastSize->set(osg::Vec2(w, h));
        }
        if (last)
        {
            use(gl, LastUnit, lastTexture);
            use(gl, LastDepthUnit, lastDepth);
            gl->glActiveTexture(GL_TEXTURE0 + state.getActiveTextureUnit());
        }

        context->setDefaultFboId(target);
        gl->glBindFramebuffer(GL_FRAMEBUFFER_EXT, target);
        // The scene only clears the parts of its cameras
        ready = true;
    }

    void end(osg::RenderInfo &info)
    {
        osg::State &state = *info.getState();
        osg::GLExtensions *gl = state.get<osg::GLExtensions>();

        if (!ready)
            return;
        ready = false;
        state.getGraphicsContext()->setDefaultFboId(0);

        // The buffer to draw to is one of the attributes, and not the same in the window and in
        // our image: go back to the window before keeping them. The vertex arrays are left alone,
        // glPopClientAttrib() would bring back a buffer that the state believes released.
        gl->glBindFramebuffer(GL_FRAMEBUFFER_EXT, 0);
        glPushAttrib(GL_ALL_ATTRIB_BITS);
        state.unbindVertexBufferObject();
        state.unbindElementBufferObject();

        gl->glBindFramebuffer(GL_READ_FRAMEBUFFER_EXT, target);
        gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER_EXT, resolved);
        glDisable(GL_SCISSOR_TEST);
        gl->glBlitFramebuffer(0, 0, width, height, 0, 0, width, height,
            GL_COLOR_BUFFER_BIT | (withDepth() ? GL_DEPTH_BUFFER_BIT : 0), GL_NEAREST);

        lastKept = lastWanted && lastBuffer && lastProgram;
        if (lastKept)
        {
            gl->glBindFramebuffer(GL_READ_FRAMEBUFFER_EXT, resolved);
            gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER_EXT, lastBuffer);
            gl->glBlitFramebuffer(0, 0, width, height, 0, 0, width / 2, height / 2, GL_DEPTH_BUFFER_BIT, GL_NEAREST);
        }

        glDisable(GL_DEPTH_TEST);
        glDisable(GL_BLEND);
        glDisable(GL_ALPHA_TEST);
        glDisable(GL_CULL_FACE);
        glDisable(GL_LIGHTING);
        glDisable(GL_FOG);
        glDepthMask(GL_FALSE);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

        if (lastKept)
        {
            // Without the points that are not a colour
            pass(gl, lastProgram, lastBuffer, width / 2, height / 2);
            use(gl, 0, sceneTexture);
            gl->glUniform1i(gl->glGetUniformLocation(lastProgram, "scene"), 0);
            gl->glUniform2f(gl->glGetUniformLocation(lastProgram, "pas"), 1.0f / width, 1.0f / height);
            fill();
        }

        if (SDEffects::hollows)
            drawHollows(gl);

        // Smaller and smaller, then back
        for (int i = 0; i < Levels; i++)
        {
            pass(gl, haloProgram[i ? 1 : 0], haloBuffer[i], haloWidth[i], haloHeight[i]);
            use(gl, 0, i ? haloTexture[i - 1] : sceneTexture);
            gl->glUniform1i(gl->glGetUniformLocation(haloProgram[i ? 1 : 0], "source"), 0);
            gl->glUniform2f(gl->glGetUniformLocation(haloProgram[i ? 1 : 0], "pas"),
                1.0f / (i ? haloWidth[i - 1] : width), 1.0f / (i ? haloHeight[i - 1] : height));
            fill();
        }
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE, GL_ONE);
        for (int i = Levels - 1; i > 0; i--)
        {
            pass(gl, haloProgram[2], haloBuffer[i - 1], haloWidth[i - 1], haloHeight[i - 1]);
            use(gl, 0, haloTexture[i]);
            gl->glUniform1i(gl->glGetUniformLocation(haloProgram[2], "source"), 0);
            gl->glUniform2f(gl->glGetUniformLocation(haloProgram[2], "pas"), 1.0f / haloWidth[i], 1.0f / haloHeight[i]);
            fill();
        }
        glDisable(GL_BLEND);

        const GLuint p = SDEffects::hollows ? darkProgram : finalProgram;

        pass(gl, p, 0, width, height);
        use(gl, 2, aoTexture);
        use(gl, 1, haloTexture[0]);
        use(gl, 0, sceneTexture);
        gl->glUniform1i(gl->glGetUniformLocation(p, "scene"), 0);
        gl->glUniform1i(gl->glGetUniformLocation(p, "halo"), 1);
        gl->glUniform1i(gl->glGetUniformLocation(p, "creux"), 2);
        gl->glUniform2f(gl->glGetUniformLocation(p, "pas"), 1.0f / width, 1.0f / height);
        gl->glUniform1f(gl->glGetUniformLocation(p, "forceCreux"), 0.85f);
        gl->glUniform2f(gl->glGetUniformLocation(p, "tailleCreux"), std::max(1, width / 2), std::max(1, height / 2));
        fill();

        // The scene cleared the depth of our image, not the one of the window
        glDepthMask(GL_TRUE);
        glClearDepth(1.0);
        glClear(GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

        gl->glUseProgram(0);
        gl->glActiveTexture(GL_TEXTURE0);
        glPopAttrib();

        // All is back in place but the program. Not dirtyAllModes(): it says the contrary of
        // what OpenGL has, and the HUD lost its textures.
        state.setLastAppliedProgramObject(NULL);
        state.haveAppliedAttribute(osg::StateAttribute::PROGRAM);
    }

private:
    enum { Levels = 6 };

    static bool withDepth() { return SDEffects::hollows || SDEffects::sceneryLight; }

    static void fill()
    {
        glBegin(GL_TRIANGLES);
        glVertex2f(-1.0f, -1.0f);
        glVertex2f(3.0f, -1.0f);
        glVertex2f(-1.0f, 3.0f);
        glEnd();
    }

    static void use(osg::GLExtensions *gl, int unit, GLuint texture)
    {
        gl->glActiveTexture(GL_TEXTURE0 + unit);
        glBindTexture(GL_TEXTURE_2D, texture);
    }

    static void pass(osg::GLExtensions *gl, GLuint program, GLuint buffer, int w, int h)
    {
        gl->glBindFramebuffer(GL_FRAMEBUFFER_EXT, buffer);
        glViewport(0, 0, w, h);
        gl->glUseProgram(program);
    }

    void drawHollows(osg::GLExtensions *gl)
    {
        const osg::Matrixd &m = scene->getProjectionMatrix();
        const osg::Viewport *v = scene->getViewport();
        const int w = std::max(1, width / 2), h = std::max(1, height / 2);

        pass(gl, aoProgram, aoBuffer, w, h);
        use(gl, 0, depthTexture);
        gl->glUniform1i(gl->glGetUniformLocation(aoProgram, "profondeur"), 0);
        gl->glUniform4f(gl->glGetUniformLocation(aoProgram, "projection"), m(0, 0), m(1, 1), m(2, 2), m(3, 2));
        gl->glUniform2f(gl->glGetUniformLocation(aoProgram, "centre"), m(2, 0), m(2, 1));
        gl->glUniform2f(gl->glGetUniformLocation(aoProgram, "taille"), w, h);
        if (v)
            gl->glUniform4f(gl->glGetUniformLocation(aoProgram, "vue"), v->x() / width, v->y() / height,
                v->width() / width, v->height() / height);
        else
            gl->glUniform4f(gl->glGetUniformLocation(aoProgram, "vue"), 0.0f, 0.0f, 1.0f, 1.0f);
        fill();

        // The mirror has another point of view
        if (mirror.valid() && mirror->getNodeMask() && mirror->getViewport())
        {
            const osg::Viewport *r = mirror->getViewport();

            glEnable(GL_SCISSOR_TEST);
            glScissor((int)r->x() / 2, (int)r->y() / 2, (int)r->width() / 2 + 1, (int)r->height() / 2 + 1);
            glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
            glDisable(GL_SCISSOR_TEST);
        }
    }

    static GLuint texture(GLint format, int w, int h, GLenum layout, GLenum type, GLint filter)
    {
        GLuint t = 0;

        glGenTextures(1, &t);
        glBindTexture(GL_TEXTURE_2D, t);
        glTexImage2D(GL_TEXTURE_2D, 0, format, w, h, 0, layout, type, NULL);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        return t;
    }

    static GLuint buffer(osg::GLExtensions *gl, GLuint texture)
    {
        GLuint f = 0;

        gl->glGenFramebuffers(1, &f);
        gl->glBindFramebuffer(GL_FRAMEBUFFER_EXT, f);
        gl->glFramebufferTexture2D(GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT, GL_TEXTURE_2D, texture, 0);
        return f;
    }

    static bool complete(osg::GLExtensions *gl)
    {
        return gl->glCheckFramebufferStatus(GL_FRAMEBUFFER_EXT) == GL_FRAMEBUFFER_COMPLETE_EXT;
    }

    void release(osg::GLExtensions *gl)
    {
        GLuint buffers[] = { target, resolved, aoBuffer }, textures[] = { sceneTexture, depthTexture, aoTexture };

        gl->glDeleteFramebuffers(3, buffers);
        gl->glDeleteFramebuffers(1, &lastBuffer);
        glDeleteTextures(1, &lastTexture);
        glDeleteTextures(1, &lastDepth);
        lastBuffer = lastTexture = lastDepth = 0;
        lastKept = false;
        glDeleteTextures(3, textures);
        gl->glDeleteRenderbuffers(1, &colour);
        gl->glDeleteRenderbuffers(1, &depth);
        gl->glDeleteFramebuffers(Levels, haloBuffer);
        glDeleteTextures(Levels, haloTexture);
        target = resolved = aoBuffer = sceneTexture = depthTexture = aoTexture = colour = depth = 0;
        for (int i = 0; i < Levels; i++)
            haloBuffer[i] = haloTexture[i] = 0;
    }

    bool sceneBuffer(osg::GLExtensions *gl, int n)
    {
        if (target)
        {
            gl->glDeleteFramebuffers(1, &target);
            gl->glDeleteRenderbuffers(1, &colour);
            gl->glDeleteRenderbuffers(1, &depth);
        }
        gl->glGenFramebuffers(1, &target);
        gl->glGenRenderbuffers(1, &colour);
        gl->glGenRenderbuffers(1, &depth);
        gl->glBindFramebuffer(GL_FRAMEBUFFER_EXT, target);

        gl->glBindRenderbuffer(GL_RENDERBUFFER_EXT, colour);
        if (n > 1 && gl->glRenderbufferStorageMultisample)
            gl->glRenderbufferStorageMultisample(GL_RENDERBUFFER_EXT, n, GL_RGBA16F_ARB, width, height);
        else
            gl->glRenderbufferStorage(GL_RENDERBUFFER_EXT, GL_RGBA16F_ARB, width, height);
        gl->glFramebufferRenderbuffer(GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT, GL_RENDERBUFFER_EXT, colour);

        gl->glBindRenderbuffer(GL_RENDERBUFFER_EXT, depth);
        if (n > 1 && gl->glRenderbufferStorageMultisample)
            gl->glRenderbufferStorageMultisample(GL_RENDERBUFFER_EXT, n, GL_DEPTH24_STENCIL8_EXT, width, height);
        else
            gl->glRenderbufferStorage(GL_RENDERBUFFER_EXT, GL_DEPTH24_STENCIL8_EXT, width, height);
        gl->glFramebufferRenderbuffer(GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT, GL_RENDERBUFFER_EXT, depth);
        gl->glFramebufferRenderbuffer(GL_FRAMEBUFFER_EXT, GL_STENCIL_ATTACHMENT_EXT, GL_RENDERBUFFER_EXT, depth);

        for (GLenum e = glGetError(); e != GL_NO_ERROR; e = glGetError())
            SDMemory::glError(e, "while preparing the final image");
        return complete(gl);
    }

    void resize(osg::GLExtensions *gl, int w, int h)
    {
        glPushAttrib(GL_TEXTURE_BIT);

        if (!finalProgram)
        {
            // Smooth edges: as many samples as chosen in the launcher, if the card can
            GLint most = 0;

            samples = GfglFeatures::self().isSelected(GfglFeatures::MultiSampling) ?
                GfglFeatures::self().getSelected(GfglFeatures::MultiSamplingSamples) : 0;
            glGetIntegerv(GL_MAX_SAMPLES, &most);
            samples = samples > 1 ? std::min(samples, most) : 0;
            lastProgram = link(gl, "image.vert", "image-derniere.frag", "");
            finalProgram = link(gl, "image.vert", "image-finale.frag", "");
            haloProgram[0] = link(gl, "image.vert", "image-halo.frag", "ETAPE 0");
            haloProgram[1] = link(gl, "image.vert", "image-halo.frag", "ETAPE 1");
            haloProgram[2] = link(gl, "image.vert", "image-halo.frag", "ETAPE 2");
            if (SDEffects::hollows)
            {
                aoProgram = link(gl, "image.vert", "image-creux.frag", "");
                darkProgram = link(gl, "image.vert", "image-finale.frag", "CREUX");
            }
            broken = !finalProgram || !haloProgram[0] || !haloProgram[1] || !haloProgram[2]
                || (SDEffects::hollows && (!aoProgram || !darkProgram));
        }
        else
            release(gl);

        width = w;
        height = h;

        if (!broken)
        {
            while (!sceneBuffer(gl, samples) && samples > 0)
                samples = samples > 2 ? samples / 2 : 0;
            broken = !complete(gl);
        }
        if (!broken)
        {
            sceneTexture = texture(GL_RGBA16F_ARB, w, h, GL_RGBA, GL_FLOAT, GL_LINEAR);
            resolved = buffer(gl, sceneTexture);
            if (withDepth())
            {
                depthTexture = texture(GL_DEPTH24_STENCIL8_EXT, w, h, GL_DEPTH_STENCIL_EXT, GL_UNSIGNED_INT_24_8_EXT, GL_NEAREST);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_NONE);
                gl->glFramebufferTexture2D(GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT, GL_TEXTURE_2D, depthTexture, 0);
                gl->glFramebufferTexture2D(GL_FRAMEBUFFER_EXT, GL_STENCIL_ATTACHMENT_EXT, GL_TEXTURE_2D, depthTexture, 0);
            }
            broken = !complete(gl);

            if (SDEffects::sceneryLight && !broken)
            {
                lastTexture = texture(GL_RGBA16F_ARB, w / 2, h / 2, GL_RGBA, GL_FLOAT, GL_LINEAR);
                lastBuffer = buffer(gl, lastTexture);
                lastDepth = texture(GL_DEPTH24_STENCIL8_EXT, w / 2, h / 2, GL_DEPTH_STENCIL_EXT, GL_UNSIGNED_INT_24_8_EXT, GL_NEAREST);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_NONE);
                gl->glFramebufferTexture2D(GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT, GL_TEXTURE_2D, lastDepth, 0);
                gl->glFramebufferTexture2D(GL_FRAMEBUFFER_EXT, GL_STENCIL_ATTACHMENT_EXT, GL_TEXTURE_2D, lastDepth, 0);
                if (!complete(gl))
                {
                    GfLogError("No reflections on water: refused by the graphics card\n");
                    gl->glDeleteFramebuffers(1, &lastBuffer);
                    lastBuffer = 0;
                }
            }

            int a = w, b = h;

            for (int i = 0; i < Levels && !broken; i++)
            {
                haloWidth[i] = a = std::max(1, a / 2);
                haloHeight[i] = b = std::max(1, b / 2);
                haloTexture[i] = texture(GL_RGBA16F_ARB, a, b, GL_RGBA, GL_FLOAT, GL_LINEAR);
                haloBuffer[i] = buffer(gl, haloTexture[i]);
                broken = !complete(gl);
            }
            if (SDEffects::hollows && !broken)
            {
                aoTexture = texture(GL_RGBA8, std::max(1, w / 2), std::max(1, h / 2), GL_RGBA, GL_UNSIGNED_BYTE, GL_LINEAR);
                aoBuffer = buffer(gl, aoTexture);
                broken = !complete(gl);
            }
        }

        gl->glBindFramebuffer(GL_FRAMEBUFFER_EXT, 0);
        gl->glBindRenderbuffer(GL_RENDERBUFFER_EXT, 0);
        for (GLenum e = glGetError(); e != GL_NO_ERROR; e = glGetError())
            SDMemory::glError(e, "while preparing the final image");
        glPopAttrib();

        if (broken)
        {
            GfLogError("Final image: refused by the graphics card, back to the simple one\n");
            release(gl);
        }
        else
            GfLogInfo("Final image: %d x %d, %d samples\n", w, h, samples);
    }

    osg::observer_ptr<osg::Camera> scene, mirror;
    int width, height;
    GLint samples;
    bool broken, ready;
    GLuint target, resolved, colour, depth, sceneTexture, depthTexture;
    GLuint aoBuffer, aoTexture, aoProgram = 0;
    GLuint haloBuffer[Levels], haloTexture[Levels], haloProgram[3];
    int haloWidth[Levels], haloHeight[Levels];
    GLuint finalProgram, darkProgram;
    GLuint lastBuffer = 0, lastTexture = 0, lastDepth = 0;
    GLuint lastProgram = 0;
    bool lastKept = false;
};

class Begin : public osg::Camera::DrawCallback
{
public:
    Begin(FinalImage *i) : image(i) {}
    virtual void operator()(osg::RenderInfo &info) const { image->begin(info); }
private:
    osg::ref_ptr<FinalImage> image;
};

class End : public osg::Camera::DrawCallback
{
public:
    End(FinalImage *i) : image(i) {}
    virtual void operator()(osg::RenderInfo &info) const { image->end(info); }
private:
    osg::ref_ptr<FinalImage> image;
};

} // namespace

void SDEffects::correctImage(osg::Camera *scene, osg::Camera *mirror, osg::Camera *hud)
{
    if (!finalImage)
        return;

    osg::ref_ptr<FinalImage> image = new FinalImage(scene, mirror);

    scene->setInitialDrawCallback(new Begin(image.get()));
    hud->setInitialDrawCallback(new End(image.get()));
}

} // namespace osggraph
