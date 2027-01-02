/***************************************************************************

    file      : OsgCockpit.cpp
    copyright : (C) 2026 OpenSimRacing
    license   : GNU General Public License, version 2 or later

 ***************************************************************************/

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include <osg/BlendFunc>
#include <osg/Depth>
#include <osg/Geode>
#include <osg/Geometry>
#include <osg/MatrixTransform>
#include <osg/PolygonOffset>
#include <osg/Program>
#include <osg/Texture2D>
#include <osgDB/ReadFile>
#include <osgText/Text>

#include <tgf.h>
#include <car.h>
#include <raceman.h>

#include "OsgCockpit.h"

namespace osggraph {

namespace {

// Cells of data/img/voyants.png, drawn by habillage/logo/voyants.py
enum Icon { IcPlain, IcAbs, IcTcs, IcEsp, IcHandbrake, IcEngine, IcFuel, IcWater, IcOil, IcLights,
            IcHighBeam, IcLimiter, IcWing, IcDisc, IcBattery, IcAlert };

enum Signal { None, Handbrake, Abs, Tcs, Esp, EngineLight, Fuel, Water, Oil, Lights, HighBeam, Limiter,
              Aero, Battery, Alert, Gear, Speed, Rpm, FuelLaps, LapTime, LastLap, BestLap, Lap, Position,
              BrakeBias, AirTemp, Boost, BoostGauge, Charge, EnergyLap, ElectricPower };

const struct { const char *name; Signal signal; Icon icon; } Signals[] =
{
    { "handbrake", Handbrake, IcHandbrake }, { "abs", Abs, IcAbs }, { "tcs", Tcs, IcTcs }, { "esp", Esp, IcEsp },
    { "engine", EngineLight, IcEngine }, { "fuel", Fuel, IcFuel }, { "water temperature", Water, IcWater },
    { "oil temperature", Oil, IcOil }, { "lights", Lights, IcLights }, { "high beam", HighBeam, IcHighBeam },
    { "limiter", Limiter, IcLimiter }, { "aero", Aero, IcWing }, { "battery", Battery, IcBattery },
    { "alert", Alert, IcAlert }, { "gear", Gear, IcPlain }, { "speed", Speed, IcPlain }, { "rpm", Rpm, IcPlain },
    { "fuel laps", FuelLaps, IcFuel }, { "lap time", LapTime, IcPlain }, { "last lap", LastLap, IcPlain },
    { "best lap", BestLap, IcPlain }, { "lap", Lap, IcPlain }, { "position", Position, IcPlain },
    { "brake bias", BrakeBias, IcPlain }, { "air temperature", AirTemp, IcPlain },
    // Turbo: bar, absolute, then above the air outside, as most gauges show it
    { "boost", Boost, IcPlain }, { "boost gauge", BoostGauge, IcPlain },
    // Hybrid cars: %, MJ used since the start of the lap, kW (negative: the battery is charged)
    { "charge", Charge, IcBattery }, { "energy lap", EnergyLap, IcPlain }, { "electric power", ElectricPower, IcPlain }
};

const unsigned int Off = 0xffffff16, Red = 0xff2418ff, Amber = 0xffa012ff, Green = 0x30e050ff, Blue = 0x3a7dffff,
    White = 0xf2f4f8ff, Dark = 0x07080af2, Grey = 0x9aa2adff;

osg::Vec4 rgba(unsigned int c)
{
    return osg::Vec4((c >> 24) / 255.0f, ((c >> 16) & 255) / 255.0f, ((c >> 8) & 255) / 255.0f, (c & 255) / 255.0f);
}

unsigned int color(void *h, const char *path, const char *key, unsigned int by_default)
{
    const char *s = GfParmGetStr(h, path, key, "");

    if (*s == '#' && strlen(s) >= 7)
    {
        const unsigned int v = (unsigned int)strtoul(s + 1, NULL, 16);

        return strlen(s) >= 9 ? v : v << 8 | 255;
    }

    return by_default;
}

std::string lapTime(double t)
{
    char buf[32];

    if (t <= 0.0)
        return "-:--.---";
    snprintf(buf, sizeof(buf), "%d:%06.3f", (int)(t / 60.0), fmod(t, 60.0));

    return buf;
}

// The rest of the car leaves textures and shaders behind: what we draw depends on none.
osg::Program *plainProgram()
{
    static osg::ref_ptr<osg::Program> program;

    if (!program)
    {
        program = new osg::Program;
        program->addShader(new osg::Shader(osg::Shader::VERTEX,
            "#version 110\nvarying vec2 uv; varying vec4 tint;\n"
            "void main() { uv = gl_MultiTexCoord0.xy; tint = gl_Color; gl_Position = ftransform(); }\n"));
        program->addShader(new osg::Shader(osg::Shader::FRAGMENT,
            "#version 110\nuniform sampler2D symbols; varying vec2 uv; varying vec4 tint;\n"
            "void main() { gl_FragColor = vec4(tint.rgb, tint.a * texture2D(symbols, uv).a); }\n"));
    }

    return program.get();
}

// Everything is drawn in metres, in the plane of the display: x to the right of the driver,
// y up, z towards him.
class Sheet
{
public:
    Sheet() : vertices(new osg::Vec3Array), uvs(new osg::Vec2Array), colors(new osg::Vec4Array),
        draw(new osg::DrawArrays(GL_QUADS, 0, 0)), geometry(new osg::Geometry)
    {
        geometry->setDataVariance(osg::Object::DYNAMIC);
        geometry->setUseDisplayList(false);
        geometry->setVertexArray(vertices.get());
        geometry->setTexCoordArray(0, uvs.get());
        geometry->setColorArray(colors.get(), osg::Array::BIND_PER_VERTEX);
        geometry->addPrimitiveSet(draw.get());
        geometry->setCullingActive(false);

        osg::StateSet *state = geometry->getOrCreateStateSet();

        state->setAttributeAndModes(plainProgram(), osg::StateAttribute::ON | osg::StateAttribute::PROTECTED);
        state->addUniform(new osg::Uniform("symbols", 0));
    }

    void clear()
    {
        vertices->clear();
        uvs->clear();
        colors->clear();
    }

    void quad(const osg::Vec2 &a, const osg::Vec2 &b, const osg::Vec2 &c, const osg::Vec2 &d, unsigned int col, float z,
              Icon icon = IcPlain)
    {
        // The plain cell is used by its centre: no border
        const float in = icon == IcPlain ? 0.1f : 0.002f;
        const float u0 = (icon % 4 + in) / 4.0f, u1 = (icon % 4 + 1 - in) / 4.0f;
        const float v1 = 1.0f - (icon / 4 + in) / 4.0f, v0 = 1.0f - (icon / 4 + 1 - in) / 4.0f;
        const osg::Vec4 c4 = rgba(col);

        vertices->push_back(osg::Vec3(a, z));
        vertices->push_back(osg::Vec3(b, z));
        vertices->push_back(osg::Vec3(c, z));
        vertices->push_back(osg::Vec3(d, z));
        uvs->push_back(osg::Vec2(u0, v0));
        uvs->push_back(osg::Vec2(u1, v0));
        uvs->push_back(osg::Vec2(u1, v1));
        uvs->push_back(osg::Vec2(u0, v1));
        colors->insert(colors->end(), 4, c4);
    }

    void rect(float x, float y, float w, float h, unsigned int col, float z = 0.0f, Icon icon = IcPlain)
    {
        const float l = x - w / 2, r = x + w / 2, b = y - h / 2, t = y + h / 2;

        quad(osg::Vec2(l, b), osg::Vec2(r, b), osg::Vec2(r, t), osg::Vec2(l, t), col, z, icon);
    }

    // From the centre towards an angle, counted as on the dials: 0 on the right, 90 up
    void spoke(float angle, float r0, float r1, float w0, float w1, unsigned int col, float z)
    {
        const float a = angle * osg::PI / 180.0f;
        const osg::Vec2 d(cosf(a), sinf(a)), n(-d.y(), d.x());

        quad(d * r0 - n * (w0 / 2), d * r1 - n * (w1 / 2), d * r1 + n * (w1 / 2), d * r0 + n * (w0 / 2), col, z);
    }

    void done()
    {
        draw->setCount(vertices->size());
        vertices->dirty();
        uvs->dirty();
        colors->dirty();
        geometry->dirtyBound();
    }

    osg::Geometry *get() { return geometry.get(); }

private:
    osg::ref_ptr<osg::Vec3Array> vertices;
    osg::ref_ptr<osg::Vec2Array> uvs;
    osg::ref_ptr<osg::Vec4Array> colors;
    osg::ref_ptr<osg::DrawArrays> draw;
    osg::ref_ptr<osg::Geometry> geometry;
};

} // namespace

struct SDCockpit::Display
{
    enum Type { Text, Lamp, Bar, Gauge, ShiftLights, Screen } type;
    Signal signal;
    Icon icon;
    float width, height;
    float min, max, warning;
    float minAngle, maxAngle;   // of a needle, degrees
    int count;                  // lights or ticks
    unsigned int color, background;
    bool face, below;           // draw the dial ; warn below the threshold instead of above
    float shown;                // smoothed value of a needle
    Sheet sheet;
    std::vector<osg::ref_ptr<osgText::Text> > texts;
    std::vector<std::string> strings;
    osg::ref_ptr<osg::Geode> geode;

    osgText::Text *addText(float x, float y, float size, unsigned int col, osgText::Text::AlignmentType align = osgText::Text::CENTER_CENTER)
    {
        static osg::ref_ptr<osgText::Font> font;
        osg::ref_ptr<osgText::Text> t = new osgText::Text;

        if (!font)
            font = osgText::readRefFontFile(std::string(GfDataDir()) + "data/fonts/LiberationSans/LiberationSans-Bold.ttf");
        t->setFont(font);
        t->setFontResolution(64, 64);
        t->setCharacterSize(size);
        t->setAxisAlignment(osgText::Text::XY_PLANE);
        t->setAlignment(align);
        t->setPosition(osg::Vec3(x, y, 0.0009f));
        t->setColor(rgba(col));
        t->setDataVariance(osg::Object::DYNAMIC);
        t->setCullingActive(false);
        t->getOrCreateStateSet()->setRenderBinDetails(13, "RenderBin");
        geode->addDrawable(t.get());
        texts.push_back(t);
        strings.push_back("");

        return t.get();
    }

    void write(size_t i, const std::string &s)
    {
        if (strings[i] != s)
        {
            strings[i] = s;
            texts[i]->setText(s, osgText::String::ENCODING_UTF8);
        }
    }

    float angle(float v) const
    {
        const float share = max > min ? std::max(0.0f, std::min(1.0f, (v - min) / (max - min))) : 0.0f;

        return minAngle + (maxAngle - minAngle) * share;
    }

    bool warn(float v) const { return warning != 0.0f && (below ? v < warning : v > warning); }
};

SDCockpit::SDCockpit(tCarElt *c) : car(c), root(new osg::Switch), last(-1000.0), fuelLap(-1), fuelAtLap(0.0f), fuelPerLap(0.0f)
{
    active[0] = active[1] = active[2] = -1000.0;

    // In cockpit.xml, in the folder of the car, or in the file of the car itself
    const std::string file = std::string("cars/models/") + car->_carName + "/cockpit.xml";
    void *own = NULL, *h = car->_carHandle;
    std::string section = std::string(SECT_GROBJECTS) + "/" + SECT_COCKPITDISPLAYS;

    if (GfParmGetEltNb(h, section.c_str()) <= 0
        && (GfFileExists((GfLocalDir() + file).c_str()) || GfFileExists((GfDataDir() + file).c_str())))
    {
        h = own = GfParmReadFileBoth(file, GFPARM_RMODE_STD);
        section = SECT_COCKPITDISPLAYS;
    }

    const int nb = h ? GfParmGetEltNb(h, section.c_str()) : 0;

    if (nb > 0)
    {
        osg::ref_ptr<osg::Image> image = osgDB::readRefImageFile(std::string(GfDataDir()) + "data/img/voyants.png");
        osg::ref_ptr<osg::StateSet> state = new osg::StateSet;

        if (!image)
            GfLogError("No data/img/voyants.png for the lights of the cockpit\n");
        else
        {
            // White, only the transparency draws: no dark fringe
            if (image->getPixelFormat() == GL_RGBA && image->getDataType() == GL_UNSIGNED_BYTE)
                for (int y = 0; y < image->t(); y++)
                    for (int x = 0; x < image->s(); x++)
                        memset(image->data(x, y), 255, 3);

            osg::ref_ptr<osg::Texture2D> texture = new osg::Texture2D(image.get());

            texture->setFilter(osg::Texture::MIN_FILTER, osg::Texture::LINEAR_MIPMAP_LINEAR);
            texture->setMaxAnisotropy(8);
            state->setTextureAttributeAndModes(0, texture.get(), osg::StateAttribute::ON);
        }
        // They give their own light: no sun, no shadow
        state->setAttributeAndModes(new osg::Program, osg::StateAttribute::ON | osg::StateAttribute::PROTECTED);
        state->setAttributeAndModes(new osg::BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA), osg::StateAttribute::ON);
        state->setAttributeAndModes(new osg::Depth(osg::Depth::LEQUAL, 0.0, 1.0, false), osg::StateAttribute::ON);
        state->setAttributeAndModes(new osg::PolygonOffset(-1.0f, -2.0f), osg::StateAttribute::ON);
        state->setMode(GL_LIGHTING, osg::StateAttribute::OFF | osg::StateAttribute::PROTECTED);
        state->setMode(GL_CULL_FACE, osg::StateAttribute::OFF);
        state->setMode(GL_FOG, osg::StateAttribute::OFF);
        state->setRenderBinDetails(12, "RenderBin");
        root->setStateSet(state.get());
    }
    root->setName("COCKPITDISPLAYS");
    root->setDataVariance(osg::Object::DYNAMIC);

    for (int i = 1; i <= nb; i++)
    {
        const std::string s = section + "/" + std::to_string(i);
        const char *path = s.c_str();
        const std::string type = GfParmGetStr(h, path, PRM_TYPE, "");
        const auto num = [h, path](const char *key, float by_default) { return GfParmGetNum(h, path, key, NULL, by_default); };
        std::string signal = GfParmGetStr(h, path, "signal", "");
        std::unique_ptr<Display> d(new Display);

        if (type == "gear" || type == "speed" || type == "text")
        {
            d->type = Display::Text;
            if (signal.empty())
                signal = type;
        }
        else if (type == "lamp")
            d->type = Display::Lamp;
        else if (type == "bar")
            d->type = Display::Bar;
        else if (type == "gauge")
            d->type = Display::Gauge;
        else if (type == "shift lights")
            d->type = Display::ShiftLights;
        else if (type == "screen")
            d->type = Display::Screen;
        else
        {
            GfLogError("%s, %s: unknown type '%s'\n", car->_carName, path, type.c_str());
            continue;
        }

        d->signal = None;
        d->icon = IcPlain;
        for (size_t k = 0; k < sizeof(Signals) / sizeof(Signals[0]); k++)
            if (signal == Signals[k].name)
            {
                d->signal = Signals[k].signal;
                d->icon = Signals[k].icon;
            }
        if (d->signal == None && d->type != Display::ShiftLights && d->type != Display::Screen)
        {
            GfLogError("%s, %s: unknown signal '%s'\n", car->_carName, path, signal.c_str());
            continue;
        }

        d->width = num("width", 0.012f);
        d->height = num("height", d->width);
        d->min = num("min", d->type == Display::ShiftLights ? 0.80f : d->signal == Water ? 50.0f : d->signal == Oil ? 50.0f
                     : d->signal == ElectricPower ? -200.0f : 0.0f);
        d->max = num("max", d->type == Display::ShiftLights ? 0.98f : d->signal == Water ? 130.0f : d->signal == Oil ? 170.0f
                     : d->signal == Fuel ? (float)car->_tank : d->signal == Speed ? 300.0f : d->signal == Boost ? 3.0f : d->signal == BoostGauge ? 2.0f
                     : d->signal == Charge ? 100.0f : d->signal == EnergyLap ? 5.0f : d->signal == ElectricPower ? 200.0f : 10000.0f);
        d->warning = num("warning", d->signal == Water ? (float)car->_engineMaxTempWater + 2.0f : d->signal == Oil ? 140.0f : d->signal == Fuel ? 5.0f : 0.0f);
        d->below = d->signal == Fuel || d->signal == FuelLaps;
        d->minAngle = num("min angle", 225.0f);
        d->maxAngle = num("max angle", -45.0f);
        d->count = std::max(1, std::min(40, (int)num("count", d->type == Display::Gauge ? 9 : 10)));
        d->color = color(h, path, "color", d->type == Display::Gauge ? 0xff3a22ff : White);
        d->background = color(h, path, "background", d->type == Display::Screen || d->type == Display::Gauge ? Dark : 0);
        d->face = strcmp(GfParmGetStr(h, path, "face", "yes"), "no") != 0;
        d->shown = -1.0e9f;
        d->geode = new osg::Geode;
        d->geode->setCullingActive(false);
        d->geode->setDataVariance(osg::Object::DYNAMIC);

        const float w = d->width, hh = d->height;

        if (d->type == Display::Text)
            d->addText(0.0f, 0.0f, hh, d->color);
        else if (d->type == Display::Gauge && d->face)
        {
            // Numbers at both ends and in the middle
            for (int k = 0; k < 3; k++)
            {
                const float a = (d->minAngle + (d->maxAngle - d->minAngle) * k / 2.0f) * osg::PI / 180.0f;
                char buf[16];

                snprintf(buf, sizeof(buf), "%.0f", d->min + (d->max - d->min) * k / 2.0f);
                d->addText(cosf(a) * 0.27f * w, sinf(a) * 0.27f * w, 0.115f * w, White);
                d->write(k, buf);
            }
        }
        else if (d->type == Display::Screen)
        {
            const osgText::Text::AlignmentType L = osgText::Text::LEFT_CENTER, R = osgText::Text::RIGHT_CENTER;
            static const char *const Labels[] = { "ESSENCE", "TOURS", "TOUR", "DERNIER", "MEILLEUR", "EAU", "HUILE" };

            for (int k = 0; k < 4; k++) // front left, front right, rear left, rear right
            {
                const float x = (k % 2 ? -0.14f : -0.37f) * w, y = (k < 2 ? 0.24f : -0.24f) * hh;

                d->addText(x, y + 0.09f * hh, 0.125f * hh, White);
                d->addText(x, y - 0.05f * hh, 0.080f * hh, Grey);
                d->addText(x, y - 0.155f * hh, 0.080f * hh, Grey);
            }
            for (int k = 0; k < 7; k++)
            {
                const float y = (0.40f - k * 0.133f) * hh;

                d->addText(0.03f * w, y, 0.080f * hh, Grey, L);
                d->write(12 + 2 * k, Labels[k]);
                d->addText(0.47f * w, y, 0.105f * hh, White, R);
            }
        }

        const float tilt = num("angle", 0.0f) * osg::PI / 180.0f;
        osg::ref_ptr<osg::MatrixTransform> place = new osg::MatrixTransform(
            osg::Matrix(0, -1, 0, 0,  0, 0, 1, 0,  -1, 0, 0, 0,  0, 0, 0, 1)
            * osg::Matrix::rotate(tilt, osg::Y_AXIS)
            * osg::Matrix::translate(num(PRM_XPOS, 0.0f), num(PRM_YPOS, 0.0f), num(PRM_ZPOS, 0.0f)));

        place->setDataVariance(osg::Object::DYNAMIC);
        place->addChild(d->geode.get());
        root->addChild(place.get());
        displays.push_back(std::move(d));
    }

    root->setAllChildrenOff();
    if (own)
        GfParmReleaseHandle(own);
    if (!displays.empty())
        GfLogInfo("%s: %zu instruments in the cockpit\n", car->_carName, displays.size());
}

SDCockpit::~SDCockpit()
{
}

double SDCockpit::value(int signal) const
{
    switch (signal)
    {
    case Fuel: return car->_fuel;
    case FuelLaps: return fuelPerLap > 0.0f ? car->_fuel / fuelPerLap : 0.0;
    case Water: return car->priv.waterTemp;
    case Oil: return car->priv.oilTemp;
    case Speed: return fabs(car->_speed_x) * 3.6;
    case Rpm: return car->_enginerpm * 30.0 / osg::PI;
    case Gear: return car->_gear;
    case Lap: return car->_laps;
    case Position: return car->_pos;
    case LapTime: return car->_curLapTime;
    case LastLap: return car->_lastLapTime;
    case BestLap: return car->_bestLapTime;
    case AirTemp: return K2C(car->_airtemp);
    case Boost: return car->priv.boost;
    case BoostGauge: return car->priv.boostMax > 0.0f ? car->priv.boost - 1.0 : 0.0;
    case Charge: return car->priv.charge * 100.0;
    case EnergyLap: return car->priv.energyLap;
    case ElectricPower: return car->priv.electricPower;
    case BrakeBias: return car->setup.brakeRepartition.value * 100.0;
    default: return 0.0;
    }
}

std::string SDCockpit::text(int signal) const
{
    char buf[32];
    const double v = value(signal);

    switch (signal)
    {
    case Gear:
        return v < 0.0 ? "R" : v == 0.0 ? "N" : std::to_string((int)v);
    case LapTime:
    case LastLap:
    case BestLap:
        return lapTime(v);
    case FuelLaps:
        if (v <= 0.0)
            return "--";
        snprintf(buf, sizeof(buf), "%.1f", v);
        return buf;
    case Fuel:
    case BrakeBias:
        snprintf(buf, sizeof(buf), "%.1f", v);
        return buf;
    case Boost:
    case BoostGauge:
    case EnergyLap:
        snprintf(buf, sizeof(buf), "%.2f", v);
        return buf;
    case Water:
    case Oil:
    case AirTemp:
        snprintf(buf, sizeof(buf), "%.0f\xC2\xB0", v);
        return buf;
    default:
        snprintf(buf, sizeof(buf), "%.0f", v);
        return buf;
    }
}

// Color of a light. As in a real car, all of them are lit for a moment before the start.
unsigned int SDCockpit::lamp(int signal, double now, float warning) const
{
    const int aids = car->priv.aids;
    const bool test = now < -0.7;
    // A light that says that something works flashes, long enough to be seen
    const bool flash = fmod(fabs(now), 0.24) < 0.14;
    const auto aid = [&](int which, int on, int off)
    {
        if (aids & on)
            active[which] = now;
        if (now < active[which])
            active[which] = -1000.0;
        return test || aids & off || (now - active[which] < 0.45 && flash) ? Amber : Off;
    };

    switch (signal)
    {
    case Abs:
        return aid(0, RM_AID_ABS, RM_AID_ABS_OFF);
    case Tcs:
        return aid(1, RM_AID_TCS, RM_AID_TCS_OFF);
    case Esp:
        return aid(2, RM_AID_ESP | RM_AID_TCS, RM_AID_TCS_OFF);
    case Handbrake:
        return test || car->_ebrakeCmd > 0.05f ? Red : Off;
    case EngineLight:
        return car->_dammage > 7000 || car->_state & RM_CAR_STATE_BROKEN ? Red : test || car->_dammage > 3000 ? Amber : Off;
    case Fuel:
        return test || car->_fuel < warning ? Amber : Off;
    case Water:
        return test || car->priv.waterTemp > warning ? Red : Off;
    case Oil:
        return test || car->priv.oilTemp > warning ? Red : Off;
    case Lights:
        return car->_lightCmd & RM_LIGHT_HEAD1 ? Green : Off;
    case HighBeam:
        return car->_lightCmd & RM_LIGHT_HEAD2 ? Blue : Off;
    case Limiter:
        return test || aids & RM_AID_LIMITER ? Red : Off;
    case Aero:
        return car->priv.aeroFlap > 0.5f ? Green : Off;
    case Battery:
        return test || car->_enginerpm < 20.0f ? Red : Off;
    case Alert:
        return test || car->_dammage > 0 ? Amber : Off;
    default:
        return Off;
    }
}

void SDCockpit::updateFuel()
{
    if (car->_laps == fuelLap)
        return;
    // Fuel may have been added at the pits
    if (fuelLap > 0 && car->_laps == fuelLap + 1 && fuelAtLap > car->_fuel)
        fuelPerLap = fuelAtLap - car->_fuel;
    fuelLap = car->_laps;
    fuelAtLap = car->_fuel;
}

void SDCockpit::updateScreen(Display &d)
{
    // The same unit as on the screen
    static const bool psi = []
    {
        void *h = GfParmReadFileLocal("config/osghudconfig.xml", GFPARM_RMODE_STD);
        const bool chosen = h && !strcmp(GfParmGetStr(h, "settings/pressure", "unit", "bar"), "psi");

        if (h)
            GfParmReleaseHandle(h);
        return chosen;
    }();

    static const int Wheels[] = { FRNT_LFT, FRNT_RGT, REAR_LFT, REAR_RGT };
    const float w = d.width, h = d.height;
    char buf[32];

    d.sheet.rect(0.0f, 0.0f, w, h, d.background);
    d.sheet.rect(0.0f, 0.0f, 0.0015f, 0.88f * h, 0xffffff30, 0.0003f);

    for (int k = 0; k < 4; k++)
    {
        const int i = Wheels[k];
        const float t = K2C(car->_tyreT_mid(i)), best = K2C(car->_tyreT_opt(i));
        const float x = (k % 2 ? -0.14f : -0.37f) * w, y = (k < 2 ? 0.24f : -0.24f) * h;
        const unsigned int c = t < best - 25.0f ? Blue : t > best + 20.0f ? Red : Green;

        // Tread left, beside the numbers
        const float left = std::max(0.0f, std::min(1.0f, (float)car->_tyreTreadDepth(i)));
        const float side = k % 2 ? 0.095f * w : -0.095f * w, full = 0.36f * h;

        d.sheet.rect(x + side, y - 0.03f * h, 0.018f * w, full, 0xffffff26, 0.0003f);
        d.sheet.rect(x + side, y - 0.03f * h - full * (1.0f - left) / 2.0f, 0.018f * w, full * left, c, 0.0005f);
        snprintf(buf, sizeof(buf), "%.0f\xC2\xB0", t);
        d.write(3 * k, buf);
        d.texts[3 * k]->setColor(rgba(c));
        if (psi)
            snprintf(buf, sizeof(buf), "%.1f psi", car->_tyreCurrentPressure(i) / 6894.76f);
        else
            snprintf(buf, sizeof(buf), "%.2f bar", car->_tyreCurrentPressure(i) / 100000.0f);
        d.write(3 * k + 1, buf);
        snprintf(buf, sizeof(buf), "frein %.0f\xC2\xB0", car->_brakeTemp(i) * 1000.0f);
        d.write(3 * k + 2, buf);
    }

    static const int Right[] = { Fuel, FuelLaps, Lap, LastLap, BestLap, Water, Oil };

    for (int k = 0; k < 7; k++)
    {
        std::string s = text(Right[k]);

        if (Right[k] == Fuel)
            s += " l";
        d.write(13 + 2 * k, s);
    }
}

void SDCockpit::update(bool visible, double now)
{
    if (displays.empty())
        return;

    updateFuel();
    if (!visible)
    {
        root->setAllChildrenOff();
        return;
    }
    root->setAllChildrenOn();

    const float dt = (float)std::max(0.0, std::min(0.5, now - last));

    last = now;

    for (size_t i = 0; i < displays.size(); i++)
    {
        Display &d = *displays[i];
        const float w = d.width, h = d.height;
        const float v = (float)value(d.signal);

        // Not before: the optimizer of the scene removes what has nothing to draw yet.
        if (!d.geode->containsDrawable(d.sheet.get()))
            d.geode->addDrawable(d.sheet.get());
        d.sheet.clear();

        switch (d.type)
        {
        case Display::Text:
            if (d.background)
                d.sheet.rect(0.0f, 0.0f, w, 1.25f * h, d.background);
            d.write(0, text(d.signal));
            d.texts[0]->setColor(rgba(d.warn(v) ? Red : d.color));
            break;

        case Display::Lamp:
            if (d.background)
                d.sheet.rect(0.0f, 0.0f, 1.2f * w, 1.2f * h, d.background);
            {
                unsigned int c = lamp(d.signal, now, d.warning);

                if (c != Off && d.color != White)
                    c = d.color;
                d.sheet.rect(0.0f, 0.0f, w, h, c, 0.0004f, d.icon);
            }
            break;

        case Display::Bar:
        {
            const float share = d.max > d.min ? std::max(0.0f, std::min(1.0f, (v - d.min) / (d.max - d.min))) : 0.0f;
            const unsigned int c = d.warn(v) ? Red : d.color;

            d.sheet.rect(0.0f, 0.0f, w, h, d.background ? d.background : 0xffffff22);
            if (w >= h)
                d.sheet.rect(w * (share - 1.0f) / 2.0f, 0.0f, w * share, h, c, 0.0003f);
            else
                d.sheet.rect(0.0f, h * (share - 1.0f) / 2.0f, w, h * share, c, 0.0003f);
            break;
        }

        case Display::Gauge:
        {
            const float r = w / 2.0f;

            // A needle has some weight
            d.shown = d.shown < -1.0e8f ? v : d.shown + (v - d.shown) * (1.0f - expf(-dt / 0.12f));
            if (d.face)
            {
                d.sheet.rect(0.0f, 0.0f, w / 0.86f, w / 0.86f, 0x5a5f66ff, 0.0f, IcDisc);
                d.sheet.rect(0.0f, 0.0f, 0.95f * w / 0.86f, 0.95f * w / 0.86f, d.background, 0.0002f, IcDisc);
                for (int k = 0; k < d.count; k++)
                {
                    const float share = d.count > 1 ? (float)k / (d.count - 1) : 0.0f;
                    const float at = d.min + (d.max - d.min) * share;
                    const bool major = k % 2 == 0;

                    d.sheet.spoke(d.minAngle + (d.maxAngle - d.minAngle) * share, (major ? 0.72f : 0.79f) * r, 0.88f * r,
                                  0.05f * r, 0.05f * r, d.warn(at) ? Red : White, 0.0003f);
                }
                d.sheet.rect(0.0f, -0.60f * r, 0.42f * r, 0.42f * r, d.warn(v) ? Red : Grey, 0.0004f, d.icon);
            }
            d.sheet.spoke(d.angle(d.shown), -0.20f * r, 0.80f * r, 0.09f * r, 0.035f * r, d.color, 0.0012f);
            d.sheet.rect(0.0f, 0.0f, 0.26f * r, 0.26f * r, 0x202226ff, 0.0014f, IcDisc);
            break;
        }

        case Display::ShiftLights:
        {
            const float limit = std::max(1.0f, (float)car->_enginerpmRedLine);
            const float share = (car->_enginerpm / limit - d.min) / std::max(0.01f, d.max - d.min);
            const bool over = car->_enginerpm / limit >= d.max;
            const bool flash = fmod(fabs(now), 0.12) < 0.07;
            const float step = w / d.count;

            for (int k = 0; k < d.count; k++)
            {
                const float at = (k + 0.5f) / d.count;
                const unsigned int c = at < 0.5f ? Green : at < 0.8f ? Amber : Red;
                const bool on = over ? flash : share >= (float)k / d.count && share > 0.0f;

                d.sheet.rect((k + 0.5f) * step - w / 2.0f, 0.0f, 0.72f * step, h, on ? over ? Blue : c : 0xffffff18, 0.0003f);
            }
            break;
        }

        case Display::Screen:
            updateScreen(d);
            break;
        }

        d.sheet.done();
    }
}

} // namespace osggraph
