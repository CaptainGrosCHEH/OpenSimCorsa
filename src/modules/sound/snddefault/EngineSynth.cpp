/***************************************************************************
    EngineSynth.cpp -- engine sounds computed from a simulation of the engine
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#define FIRING_ORDER_NO_APP
// In a namespace of its own, as it defines names such as Engine. Its standard
// headers must then be included before.
#if defined(__SSE2__) || defined(_M_X64)
#include <xmmintrin.h>
#endif
#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

namespace fo {
#include "firing-order/firing-order.cpp"
#include "EngineFile.h"
}

#include <SDL.h>
#include <car.h>
#include <tgf.h>
#ifdef __APPLE__
#include <OpenAL/al.h>
#else
#include <AL/al.h>
#endif
#include "EngineSynth.h"

static const int Frames = 480;       // per buffer: 10 ms
static const int NbBuffers = 6;
static const double QuickShift = 0.1; // s, gearboxes that change faster cut the ignition
static const int QuickShiftCut = 6;  // buffers: 60 ms
static const float FadeTime = 0.12f; // s, when a voice changes

SynthInput::SynthInput() :
    rpm(0.0f), gas(0.0f), speed(0.0f), loose(0.0f), stones(0.0f), earthLevel(1.0f), stonesLevel(1.0f), windLevel(1.0f), pitch(1.0f), gain(0.0f), on(false),
    limiter(false), gearChanges(0), upShifts(0), place(Outside), facing(0.0f), muffled(false)
{
    pos[0] = pos[1] = pos[2] = 0.0f;
    wall[0] = wall[1] = wallSize[0] = wallSize[1] = 0.0f;
}

namespace {

struct Voice
{
    ALuint source;
    ALuint buffers[NbBuffers];
    std::vector<ALuint> available;
    std::unique_ptr<fo::Engine> engine;
    std::unique_ptr<fo::Studio> studio;
    int car;          // -1: none
    float fade;
    int gearChanges;
    int upShifts;
    int cut;          // buffers left without ignition, during a quick gear change
    bool stereo;
    double wind[4];
    double body[4];   // low pass of the cabin, for the other cars
    double muffle;    // [0, 1]
    double windGain;
    double hiss[4], earthGain, earthSlow, earth[6], floor[4];
    struct Stone { double y1, y2, a, b; float left; } stones[10];   // ringing under the floor
    int nextStone;
    double boost;     // extra level of an engine that coasts
    double crackle;   // of the engine, as its file says
    std::vector<float> past; // what was played, for the echo of the walls
    size_t now;
    double wallDelay[2], wallGain[2], wallTone[2];
    uint32_t seed;
    Uint32 heard;     // last time it was playing

    Voice() : source(0), car(-1), fade(0.0f), gearChanges(0), upShifts(0), cut(0), stereo(false),
        muffle(0.0), windGain(0.0), boost(0.0), crackle(0.0), seed(12345), heard(0)
    {
        std::fill(wind, wind + 4, 0.0);
        std::fill(hiss, hiss + 4, 0.0);
        std::fill(earth, earth + 6, 0.0);
        std::fill(floor, floor + 4, 0.0);
        earthGain = earthSlow = 0.0;
        nextStone = 0;
        for (Stone &s : stones)
            s.y1 = s.y2 = s.a = s.b = s.left = 0.0f;
        std::fill(body, body + 4, 0.0);
        std::fill(buffers, buffers + NbBuffers, 0);
        past.assign(8192, 0.0f);     // 0.17 s: a wall 29 m away
        now = 0;
        for (int i = 0; i < 2; i++)
            wallDelay[i] = wallGain[i] = wallTone[i] = 0.0;
    }

    // Take back all the buffers, queued or lost
    void recover()
    {
        alSourceStop(source);
        alSourcei(source, AL_BUFFER, 0);
        available.assign(buffers, buffers + NbBuffers);
        fade = 0.0f;
    }

    float noise()
    {
        seed = seed * 1664525u + 1013904223u;
        return (int32_t)seed / 2147483648.0f;
    }
};

struct Wanted
{
    int car;
    bool stereo;
    SynthInput in;

    Wanted() : car(-1), stereo(false) {}
};

} // namespace

struct EngineSynth::Private
{
    std::map<int, std::unique_ptr<fo::Engine> > models;
    std::map<int, double> ahead; // place of the engine of each car: 1 front, 0 middle, -1 rear
    std::map<std::string, std::unique_ptr<fo::Engine> > cache;
    Voice voices[NbVoices];
    Wanted wanted[NbVoices]; // protected by lock
    int order[NbVoices];     // car of each voice, for the caller's thread
    Uint32 lastUpdate;       // protected by lock
    bool muted;              // protected by lock
    bool ready;
    SDL_mutex *lock;
    SDL_Thread *thread;
    SDL_atomic_t quit;

    Private() : lastUpdate(0), muted(false), ready(false), lock(SDL_CreateMutex()), thread(NULL)
    {
        SDL_AtomicSet(&quit, 0);
        std::fill(order, order + NbVoices, -1);
    }

    static int SDLCALL run(void *data);
    bool fill(Voice &v, const Wanted &w, bool silent, ALuint buffer);
};

// Everything about the sound of a car is in the son.xml of its own folder, so that no change
// to a car, nor to the library, is heard in another one.
static bool readSpec(void *h, fo::EngineSpec &spec)
{
    static const char Sect[] = "Engine Sound";

    if (!GfParmExistsSection(h, Sect))
        return false;

    const auto choice = [h](const char *key, const char *const *names, int nb)
    {
        const std::string val = GfParmGetStr(h, Sect, key, names[0]);

        for (int i = 0; i < nb; i++)
            if (val == names[i])
                return i;
        GfLogError("son.xml: unknown %s '%s'\n", key, val.c_str());
        return 0;
    };

    spec = fo::EngineSpec();
    spec.name = GfParmGetStr(h, Sect, "name", "?");
    spec.kind = (fo::Kind)choice("kind", fo::KindNames, 3);
    spec.blown = (fo::Blown)choice("blown", fo::BlownNames, 3);
    spec.bov = (fo::Valve)choice("bov", fo::ValveNames, 3);
#define NUMBER(field) spec.field = GfParmGetNum(h, Sect, #field, NULL, (tdble)spec.field);
    ENGINE_NUMBERS(NUMBER)
#undef NUMBER
#define SWITCH(field) spec.field = !strcmp(GfParmGetStr(h, Sect, #field, spec.field ? "yes" : "no"), "yes");
    ENGINE_SWITCHES(SWITCH)
#undef SWITCH
    spec.crossAfter = (int)GfParmGetNum(h, Sect, "crossAfter", NULL, (tdble)spec.crossAfter);
    spec.gears = (int)GfParmGetNum(h, Sect, "gears", NULL, (tdble)spec.gears);
    spec.propBlades = (int)GfParmGetNum(h, Sect, "propBlades", NULL, (tdble)spec.propBlades);
    for (int i = 0; i < 3; i++)
        spec.block[i] = GfParmGetNum(h, Sect, ("block " + std::to_string(i + 1)).c_str(), NULL, (tdble)spec.block[i]);

    const std::string cylinders = std::string(Sect) + "/Cylinders", exhaust = std::string(Sect) + "/Exhaust";

    for (int i = 1; i <= GfParmGetEltNb(h, cylinders.c_str()); i++)
    {
        const std::string path = cylinders + "/" + std::to_string(i);
        fo::CylSpec c;

        c.fireDeg = GfParmGetNum(h, path.c_str(), "fireDeg", NULL, 0.0f);
        c.bank = std::max(0, (int)GfParmGetNum(h, path.c_str(), "bank", NULL, 0.0f));
        c.headerLen = GfParmGetNum(h, path.c_str(), "headerLen", NULL, 0.5f);
        c.header = (int)GfParmGetNum(h, path.c_str(), "header", NULL, -1.0f);
        spec.cyl.push_back(c);
    }
    for (int i = 1; i <= GfParmGetEltNb(h, exhaust.c_str()); i++)
    {
        const std::string path = exhaust + "/" + std::to_string(i);
        fo::PipeSpec e;

        e.len = GfParmGetNum(h, path.c_str(), "len", NULL, 1.0f);
        e.dia = GfParmGetNum(h, path.c_str(), "dia", NULL, 0.06f);
        e.lossHz = GfParmGetNum(h, path.c_str(), "lossHz", NULL, 11000.0f);
        e.gain = GfParmGetNum(h, path.c_str(), "gain", NULL, 0.98f);
        spec.exhaust.push_back(e);
    }
    if (spec.cyl.empty() || spec.exhaust.empty())
    {
        GfLogError("son.xml: cylinders or exhaust missing\n");
        return false;
    }

    return true;
}

// The silencer and its valves, for an engine of the library as well. Without the section,
// the exhaust stays as it is.
static void readMuffler(void *h, fo::EngineSpec &spec)
{
    static const char Sect[] = "Muffler";

    if (!h || !GfParmExistsSection(h, Sect))
        return;

    const std::string kind = GfParmGetStr(h, Sect, "kind", "none");
    int i = 0;

    while (i < 4 && kind != fo::MuffNames[i])
        i++;
    if (i == 4)
    {
        GfLogError("son.xml: unknown muffler '%s'\n", kind.c_str());
        return;
    }

    spec.muffler = (fo::Muff)i;
    spec.valves = i > 0 && !strcmp(GfParmGetStr(h, Sect, "valves", "no"), "yes");
    // Without a unit here, the file's rpm and % would come converted to rad/s and a share of 1
    spec.valvesOpen = GfParmGetNum(h, Sect, "valves open", "rpm", 4000.0f);
    spec.valvesFull = GfParmGetNum(h, Sect, "valves full", "rpm", 0.0f);
    spec.valvesThrottle = std::max(0.05f, std::min(0.95f, GfParmGetNum(h, Sect, "valves throttle", "%", 60.0f) / 100.0f));
}

// The notes at which the air of the cabin hums, and how much. Without the section: one, at 95 Hz.
// Then the frequency from which its walls stop the noise outside, by 6 dB per octave.
static void readCabin(void *h, fo::EngineSpec &spec)
{
    static const char Sect[] = "Cabin";

    if (!h || !GfParmExistsSection(h, Sect))
        return;
    spec.cabinHz[0] = std::max(30.0f, std::min(400.0f, GfParmGetNum(h, Sect, "resonance", NULL, 95.0f)));
    spec.cabinLevel[0] = std::max(0.0f, std::min(3.0f, GfParmGetNum(h, Sect, "level", NULL, 0.9f)));
    spec.cabinHz[1] = std::max(30.0f, std::min(400.0f, GfParmGetNum(h, Sect, "resonance 2", NULL, 130.0f)));
    spec.cabinLevel[1] = std::max(0.0f, std::min(3.0f, GfParmGetNum(h, Sect, "level 2", NULL, 0.0f)));
    spec.cabinWall = std::max(100.0f, std::min(3000.0f, GfParmGetNum(h, Sect, "wall", NULL, 400.0f)));
}

// Where the engine is: said by son.xml, else guessed from the weight on the front wheels.
static double engineAhead(void *handle, void *soundFile)
{
    const std::string place = soundFile ? GfParmGetStr(soundFile, "Muffler", "engine place", "") : "";

    if (place == "front")
        return 1.0;
    if (place == "middle")
        return 0.0;
    if (place == "rear")
        return -1.0;

    const float front = GfParmGetNum(handle, SECT_CAR, PRM_FRWEIGHTREP, NULL, 0.5f);

    return front > 0.47f ? 1.0 : front > 0.405f ? 0.0 : -1.0;
}

// The engine of the car: from its own file, else from the library, as its file or its
// category tell.
static fo::EngineSpec specOf(void *handle, void *soundFile)
{
    fo::EngineSpec own;
    const bool hasOwn = soundFile && readSpec(soundFile, own);

    const std::vector<fo::EngineSpec> engines = fo::makeEngines();
    std::string name = GfParmGetStr(handle, "Sound", "engine model", "");
    const float redline = GfParmGetNum(handle, SECT_ENGINE, PRM_REVSLIM, NULL, 800.0f) * 60.0f / (2.0f * (float)PI);
    const float idle = GfParmGetNum(handle, SECT_ENGINE, PRM_TICKOVER, NULL, 100.0f) * 60.0f / (2.0f * (float)PI);
    const std::string category = GfParmGetStr(handle, SECT_CAR, PRM_CATEGORY, "");
    const bool turbo = !strcmp(GfParmGetStr(handle, SECT_ENGINE, PRM_TURBO, "false"), "true");

    // A name of an engine that we do not have: choose as if there was none.
    if (!hasOwn && !name.empty()
        && std::none_of(engines.begin(), engines.end(), [&name](const fo::EngineSpec &e) { return e.name == name; }))
    {
        GfLogError("Unknown engine model '%s'\n", name.c_str());
        name.clear();
    }

    if (name.empty())
    {
        if (redline > 13000.0f)
            name = "Grand Prix V10";
        else if (category.find("36GP") != std::string::npos)
            name = "Supercharged V8";
        else if (redline > 9200.0f)
            name = "Cosworth GMA V12";
        else if (turbo)
            name = "Turbo Straight-six";
        else if (redline > 7600.0f)
            name = "Flat-plane V8";
        else
            name = "Muscle V8";
    }

    for (size_t i = 0; i < engines.size(); i++)
    {
        if (!hasOwn && engines[i].name != name)
            continue;

        fo::EngineSpec spec = hasOwn ? own : engines[i];

        // Levels are calibrated up to the redline: use the one of the car.
        if (redline > 2000.0f && redline < 25000.0f)
            spec.redline = redline;
        if (idle > 300.0f && idle < spec.redline * 0.5f)
            spec.idle = idle;
        readMuffler(soundFile, spec);
        return spec;
    }

    return engines[0];
}

EngineSynth::EngineSynth() : p(new Private)
{
    alGetError();

    for (int i = 0; i < NbVoices; i++)
    {
        Voice &v = p->voices[i];

        alGenSources(1, &v.source);
        alGenBuffers(NbBuffers, v.buffers);

        if (alGetError() != AL_NO_ERROR)
        {
            GfLogError("OpenAL: no source left for engine sounds\n");
            return;
        }

        v.available.assign(v.buffers, v.buffers + NbBuffers);
        alSourcei(v.source, AL_LOOPING, AL_FALSE);
        alSourcef(v.source, AL_REFERENCE_DISTANCE, 7.0f);
        alSourcef(v.source, AL_ROLLOFF_FACTOR, 0.8f);
    }

    p->ready = true;
}

EngineSynth::~EngineSynth()
{
    if (p->thread)
    {
        SDL_AtomicSet(&p->quit, 1);
        SDL_WaitThread(p->thread, NULL);
    }

    for (int i = 0; i < NbVoices; i++)
    {
        Voice &v = p->voices[i];

        if (!alIsSource(v.source))
            continue;

        alSourceStop(v.source);
        alSourcei(v.source, AL_BUFFER, 0);
        alDeleteSources(1, &v.source);
        alDeleteBuffers(NbBuffers, v.buffers);
    }

    SDL_DestroyMutex(p->lock);
    delete p;
}

void EngineSynth::addCar(int index, const char *carName, void *carHandle, void *soundFile)
{
    if (!p->ready || p->thread)
        return;

    fo::EngineSpec spec = specOf(carHandle, soundFile);

    readCabin(soundFile, spec);
    std::ostringstream key;

    key << carName << ": " << spec.name << ' ' << (int)spec.redline << ' ' << (int)spec.idle;

    // Calibration takes time: once per model of car. Two models never share an engine.
    std::unique_ptr<fo::Engine> &model = p->cache[key.str()];

    if (!model)
    {
        GfLogInfo("Engine sound of car %d, from %s: %s, muffler %s%s, engine place %.0f\n", index,
            soundFile ? "its own file" : "the library", key.str().c_str(), fo::MuffNames[(int)spec.muffler],
            spec.valves ? " with valves" : "", engineAhead(carHandle, soundFile));
        model.reset(new fo::Engine(spec));
        model->warmStart();
    }

    p->models[index].reset(new fo::Engine(*model));
    p->ahead[index] = engineAhead(carHandle, soundFile);
}

bool EngineSynth::cracks(int car) const
{
    const std::map<int, std::unique_ptr<fo::Engine> >::const_iterator it = p->models.find(car);

    return it != p->models.end() && it->second->spec.shiftTime < QuickShift && plays(car);
}

bool EngineSynth::plays(int car) const
{
    return std::find(p->order, p->order + NbVoices, car) != p->order + NbVoices;
}

void EngineSynth::mute(bool on)
{
    SDL_LockMutex(p->lock);
    p->muted = on;
    SDL_UnlockMutex(p->lock);
}

void EngineSynth::update(const std::vector<int> &cars, const std::vector<SynthInput> &inputs,
                         bool followed)
{
    if (!p->ready)
        return;

    // Keep each car on the voice that already plays it
    int order[NbVoices];
    const int nb = std::min((int)cars.size(), (int)NbVoices);

    std::fill(order, order + NbVoices, -1);

    for (int i = 0; i < nb; i++)
        for (int k = 0; k < NbVoices; k++)
            if (p->order[k] == cars[i])
                order[k] = cars[i];

    for (int i = 0; i < nb; i++)
    {
        if (std::find(order, order + NbVoices, cars[i]) != order + NbVoices)
            continue;

        *std::find(order, order + NbVoices, -1) = cars[i];
    }

    std::copy(order, order + NbVoices, p->order);
    SDL_LockMutex(p->lock);

    for (int k = 0; k < NbVoices; k++)
    {
        Wanted &w = p->wanted[k];

        w.car = order[k];
        w.stereo = followed && nb > 0 && order[k] == cars[0];

        if (w.car >= 0)
            w.in = inputs[w.car];
    }

    p->lastUpdate = SDL_GetTicks();
    SDL_UnlockMutex(p->lock);

    if (!p->thread)
        p->thread = SDL_CreateThread(Private::run, "enginesound", p);
}

// Compute 10 ms of sound. Returns false if there is nothing to play.
bool EngineSynth::Private::fill(Voice &v, const Wanted &w, bool silent, ALuint buffer)
{
    const bool change = v.car != w.car || v.stereo != w.stereo;

    if (v.fade <= 0.0f)
    {
        if (silent || w.car < 0)
            return false;

        if (change)
        {
            const std::map<int, std::unique_ptr<fo::Engine> >::iterator it = models.find(w.car);

            if (it == models.end())
                return false;

            if (v.car != w.car || !v.engine)
            {
                v.engine.reset(new fo::Engine(*it->second));
                v.crackle = v.engine->spec.crackle;
            }
            v.studio.reset(new fo::Studio);
            v.studio->cabin(v.engine->spec.cabinHz[0], v.engine->spec.cabinLevel[0], v.engine->spec.cabinHz[1], v.engine->spec.cabinLevel[1]);
            v.studio->walls(v.engine->spec.cabinWall);
            v.studio->ahead = ahead[w.car];
            v.studio->facing = w.in.facing;
            v.studio->face();
            v.car = w.car;
            v.stereo = w.stereo;
            v.gearChanges = w.in.gearChanges;
            v.upShifts = w.in.upShifts;
            v.cut = 0;
            v.muffle = w.in.muffled ? 1.0 : 0.0;
            std::fill(v.body, v.body + 4, 0.0);
            std::fill(v.past.begin(), v.past.end(), 0.0f);
            v.wallGain[0] = v.wallGain[1] = 0.0;
        }
    }

    const float from = v.fade;
    const float step = Frames / (float)fo::RATE / FadeTime;

    v.fade = silent || (change && from > 0.0f) || w.car < 0 ?
        std::max(0.0f, from - step) : std::min(1.0f, from + step);

    // While fading out, the input may be the one of another car
    if (v.car == w.car)
    {
        // An engine that idles is fed a little: with the throttle shut, it died away.
        const float idle = std::max(0.0f, std::min(1.0f, (1500.0f - w.in.rpm) / 400.0f)) * 0.08f;

        // A gearbox with paddles changes up with the throttle open: the ignition is cut for a
        // moment, and the unburnt mixture goes off in the hot exhaust. That is the crack heard.
        if (v.upShifts != w.in.upShifts)
        {
            v.upShifts = w.in.upShifts;
            if (v.engine->spec.shiftTime < QuickShift && w.in.rpm > 0.5 * v.engine->spec.redline)
                v.cut = QuickShiftCut;
        }

        const bool cut = v.cut > 0;

        // The physics of the exhaust says when it pops: the library had its own idea of it,
        // and both were heard. It only makes the crack of a quick gear change.
        v.engine->spec.crackle = cut ? v.crackle : 0.0;

        if (cut)
            v.cut--;
        // The turbo that is heard is the one that pushes: the library keeps the square root of the pressure
        v.engine->outerTurbo = w.in.boost < 0.0f ? -1.0 : sqrt(std::min(1.0f, w.in.boost));
        v.engine->hold(w.in.rpm, cut ? 1.0 : std::max(w.in.gas, idle), cut || w.in.limiter, w.in.on, 0.03);

        if (v.gearChanges != w.in.gearChanges)
        {
            v.gearChanges = w.in.gearChanges;
            v.engine->click();
        }

        v.studio->mic = !v.stereo || w.in.place == SynthInput::Outside ? 0 :
            w.in.place == SynthInput::Cabin ? 2 : 0;
        v.studio->facing = w.in.facing;
        // Less automatic level: full throttle must be louder than coasting
        v.studio->levelControl = 0.8;
        // The library makes an engine that coasts very quiet, and the tyres covered it.
        const double coasting = std::max(0.0, 1.0 - w.in.gas / 0.25) * std::max(0.0, std::min(1.0, (w.in.rpm - 2000.0) / 1500.0));

        v.boost += (coasting - v.boost) * 0.15;
        v.studio->volume = 1.15 * (1.0 + 0.6 * v.boost);
    }

    float out[2 * Frames];
    int16_t pcm[2 * Frames];

    v.studio->render(*v.engine, out, Frames, from, v.fade);

    // Glass and bodywork stop the high notes of the other cars, and most of their level.
    const double muffled = !v.stereo && (v.car == w.car ? w.in.muffled : v.muffle > 0.5) ? 1.0 : 0.0;

    if (muffled > 0.0 || v.muffle > 0.001)
        for (int i = 0; i < Frames; i++)
        {
            v.muffle += (muffled - v.muffle) * 0.0005;
            for (int c = 0; c < 2; c++)
            {
                v.body[c] += 0.085 * (out[2 * i + c] - v.body[c]); // about 600 Hz, twice
                v.body[c + 2] += 0.085 * (v.body[c] - v.body[c + 2]);
                out[2 * i + c] += (float)(v.muffle * (0.55 * v.body[c + 2] - out[2 * i + c]));
            }
        }

    // The walls send the sound back: there and back at 343 m/s, weaker with the way it went, and duller. The
    // microphone stands some 2.5 m from the engine or the tailpipe. Less comes in through the glass.
    if (v.stereo)
    {
        const bool cabin = w.in.place == SynthInput::Cabin;
        const double tone = cabin ? 0.15 : 0.37;     // low pass near 1200 or 3500 Hz
        double level[2], delay[2];

        for (int i = 0; i < 2; i++)
        {
            const double way = 2.0 * std::max(1.0f, std::min(28.0f, w.in.wall[i]));

            delay[i] = way / 343.0 * fo::RATE;
            level[i] = v.car == w.car ? w.in.wallSize[i] * 2.5 / sqrt(2.5 * 2.5 + way * way) * (cabin ? 0.5 : 0.9) : v.wallGain[i];
            if (v.wallGain[i] < 1e-4)
                v.wallDelay[i] = delay[i];
        }
        for (int i = 0; i < Frames; i++)
        {
            double back[2];

            v.past[v.now] = 0.5f * (out[2 * i] + out[2 * i + 1]);
            for (int j = 0; j < 2; j++)
            {
                v.wallGain[j] += (level[j] - v.wallGain[j]) * 0.0006;
                v.wallDelay[j] += (delay[j] - v.wallDelay[j]) * 0.0003;

                const int whole = (int)v.wallDelay[j];
                const double part = v.wallDelay[j] - whole;
                const size_t mask = v.past.size() - 1;
                const double x = v.past[(v.now - whole) & mask] * (1.0 - part) + v.past[(v.now - whole - 1) & mask] * part;

                v.wallTone[j] += tone * (x - v.wallTone[j]);
                back[j] = v.wallGain[j] * v.wallTone[j];
            }
            v.now = (v.now + 1) & (v.past.size() - 1);
            out[2 * i] += (float)(0.95 * back[0] + 0.4 * back[1]);
            out[2 * i + 1] += (float)(0.95 * back[1] + 0.4 * back[0]);
        }
    }

    if (v.stereo)
    {
        // Wind around the car: low rumble and a hiss which comes with speed
        const double x = v.car == w.car ? std::min(1.5f, w.in.speed / 60.0f) : 0.0;
        const bool cabin = w.in.place == SynthInput::Cabin;
        const double level = w.in.windLevel * x * x * (cabin ? 0.16 : 0.34);
        // Its high notes rise much faster than its rumble: the power of the noise of the wind grows with the fifth or
        // sixth power of the speed, that of tyres with the third or fourth (usual figures of road noise).
        const double sharp = 2.8 * x * (cabin ? 0.45 : 0.9);

        // Earth and gravel, behind the engine. In recordings made inside cars on gravel roads, the rolling noise peaks between
        // 500 and 900 Hz whatever the speed, with 20 to 35 little crunches per second, 4 to 9 dB above it, and 1.5 to 3 stones
        // per second that ring in the arches (analysis of recordings by github.com/sidlakkoju/phone-racer, 31). Its high notes
        // change by 1 dB only from 50 to 90 km/h (Chalmers, master thesis 183450). So it hardly gets sharper with speed.
        const double v30 = v.car == w.car ? std::min(1.5, w.in.speed / 30.0) : 0.0;
        const double crush = w.in.earthLevel * w.in.loose * v30 / (0.35 + 0.65 * v30) * (v30 < 1.0 ? v30 : 1.0 + 0.35 * (v30 - 1.0))
            * (0.75 + 0.35 * w.in.stones) * (cabin ? 0.60 : 0.80);
        // Stones: a few per second, dull through the floor, its mats and the sump guard. Levels are ESTIMATES.
        const double often = w.in.loose * (0.15 + 0.85 * w.in.stones) * 6.0 * std::min(1.2, v30) / fo::RATE;
        const double hit = w.in.stonesLevel * (cabin ? 0.32 : 0.35) * std::min(1.2, v30);
        const double dull = cabin ? 0.11 : 0.28; // 900 Hz in the cabin
        for (int i = 0; i < Frames; i++)
        {
            v.windGain += (level - v.windGain) * 0.0005;
            for (int c = 0; c < 2; c++)
            {
                v.wind[c] += 0.035 * (v.noise() - v.wind[c]);
                v.wind[c + 2] += 0.12 * (v.wind[c] - v.wind[c + 2]);
                out[2 * i + c] = 0.95f * out[2 * i + c] + (float)(v.windGain * v.wind[c + 2] * 2.2);
                // From 900 Hz up to 6 kHz
                v.hiss[c] += 0.55 * (v.noise() - v.hiss[c]);
                v.hiss[c + 2] += 0.12 * (v.hiss[c] - v.hiss[c + 2]);
                out[2 * i + c] += (float)(0.22 * sharp * v.windGain * (v.hiss[c] - v.hiss[c + 2]));
            }

            v.earthGain += (crush - v.earthGain) * 0.0008;
            if (v.earthGain > 1e-5)
            {
                // The crunches: it swells some thirty times per second
                v.earthSlow += 0.0040 * (v.noise() - v.earthSlow);

                const double swell = v.earthGain * std::max(0.45, std::min(2.2, 1.0 + 11.0 * v.earthSlow));

                for (int c = 0; c < 2; c++)
                {
                    v.earth[c] += 0.085 * (v.noise() - v.earth[c]);          // nothing much above 800 Hz
                    v.earth[c + 2] += 0.085 * (v.earth[c] - v.earth[c + 2]);
                    v.earth[c + 4] += 0.045 * (v.earth[c + 2] - v.earth[c + 4]); // nor below 350 Hz
                    out[2 * i + c] += (float)(swell * (v.earth[c + 2] - v.earth[c + 4]));
                }
            }
            if (0.5 + 0.5 * v.noise() < often)
            {
                Voice::Stone &s = v.stones[v.nextStone = (v.nextStone + 1) % 10];
                const double pick = 0.5 + 0.5 * v.noise(), hard = 0.5 + 0.5 * v.noise();
                const double f = 110.0 * pow(9.0, pick * pick);              // 110 to 1000 Hz, mostly low
                const double keep = exp(-1.0 / (fo::RATE * (0.006 + 0.012 * (1.0 - pick))));

                s.a = 2.0 * keep * cos(2.0 * PI * f / fo::RATE);
                s.b = -keep * keep;
                s.y2 = 0.0;
                s.y1 = hit * (0.10 + 0.90 * hard * hard * hard * hard) * sin(2.0 * PI * f / fo::RATE);
                s.left = 0.25f + 0.5f * (0.5f + 0.5f * v.noise());
            }

            double struck[2] = { 0.0, 0.0 };

            for (Voice::Stone &s : v.stones)
            {
                if (s.y1 * s.y1 + s.y2 * s.y2 < 1e-10)
                    continue;

                const double y = s.a * s.y1 + s.b * s.y2;

                s.y2 = s.y1;
                s.y1 = y;
                struck[0] += y * 1.6 * s.left;
                struck[1] += y * 1.6 * (1.0f - s.left);
            }
            for (int c = 0; c < 2; c++)
            {
                v.floor[c] += dull * (struck[c] - v.floor[c]);
                v.floor[c + 2] += dull * (v.floor[c] - v.floor[c + 2]);
                out[2 * i + c] += (float)v.floor[c + 2];
            }
        }
    }

    for (int i = 0; i < 2 * Frames; i++)
        pcm[i] = (int16_t)(32000.0f * std::max(-1.0f, std::min(1.0f, out[i])));

    if (v.stereo)
        alBufferData(buffer, AL_FORMAT_STEREO16, pcm, sizeof(pcm), fo::RATE);
    else
    {
        for (int i = 0; i < Frames; i++)
            pcm[i] = (int16_t)((pcm[2 * i] + pcm[2 * i + 1]) / 2);

        alBufferData(buffer, AL_FORMAT_MONO16, pcm, sizeof(pcm) / 2, fo::RATE);
    }

    // The source is only panned if it is not the car the camera is in
    alSourcei(v.source, AL_SOURCE_RELATIVE, v.stereo ? AL_TRUE : AL_FALSE);
    if (v.stereo)
        alSource3f(v.source, AL_POSITION, 0.0f, 0.0f, 0.0f);
    else if (v.car == w.car)
        alSourcefv(v.source, AL_POSITION, w.in.pos);
    if (v.car == w.car)
    {
        alSourcef(v.source, AL_PITCH, v.stereo ? 1.0f : std::max(0.5f, std::min(2.0f, w.in.pitch)));
        alSourcef(v.source, AL_GAIN, w.in.gain);
    }
    return true;
}

int SDLCALL EngineSynth::Private::run(void *data)
{
    Private &p = *static_cast<Private *>(data);

    fo::flushDenormals();
    SDL_SetThreadPriority(SDL_THREAD_PRIORITY_HIGH);

    // For the log: load of this thread, and times when a voice ran out of sound
    Uint32 reported = SDL_GetTicks();
    for (int i = 0; i < NbVoices; i++)
        p.voices[i].heard = reported;
    Uint64 busy = 0;
    int gaps = 0, reports = 0;

    while (!SDL_AtomicGet(&p.quit))
    {
        SDL_Delay(3);

        Wanted wanted[NbVoices];

        SDL_LockMutex(p.lock);
        std::copy(p.wanted, p.wanted + NbVoices, wanted);
        // Nothing new for a while: the race is stopped, or a menu is open
        const bool silent = p.muted || SDL_GetTicks() - p.lastUpdate > 400;
        SDL_UnlockMutex(p.lock);

        const Uint64 start = SDL_GetPerformanceCounter();

        for (int i = 0; i < NbVoices; i++)
        {
            Voice &v = p.voices[i];
            ALint done = 0, state = 0, queued = 0;

            alGetSourcei(v.source, AL_BUFFERS_PROCESSED, &done);

            while (done-- > 0)
            {
                ALuint buffer = 0;

                alSourceUnqueueBuffers(v.source, 1, &buffer);
                // Not alGetError(): the other thread may have raised the error, and the
                // buffer would be lost. Without buffers, the engine falls silent.
                if (!buffer)
                    break;
                v.available.push_back(buffer);
            }

            // What is queued on a stopped source counts as already played, and was taken
            // back at once: after a gap, the engine stayed silent for the whole race.
            alGetSourcei(v.source, AL_SOURCE_STATE, &state);
            if (state == AL_STOPPED)
                alSourceRewind(v.source);

            // Formats cannot be mixed in a queue: let it run dry first. A source that does
            // not play never gives its buffers back: the engine then waited for them for
            // ever, silent, when the camera changed at the wrong moment.
            if (v.fade <= 0.0f && v.stereo != wanted[i].stereo
                && (int)v.available.size() < NbBuffers)
            {
                alGetSourcei(v.source, AL_SOURCE_STATE, &state);
                if (state == AL_PLAYING)
                    continue;
                v.recover();
            }

            // A few at a time, so that no voice waits for the others
            for (int k = 0; k < 2 && !v.available.empty(); k++)
            {
                const ALuint buffer = v.available.back();

                // The other format waits for its turn, see above
                if (k > 0 && v.fade <= 0.0f && v.stereo != wanted[i].stereo)
                    break;
                if (!p.fill(v, wanted[i], silent, buffer))
                    break;

                v.available.pop_back();
                alSourceQueueBuffers(v.source, 1, &buffer);
            }

            alGetSourcei(v.source, AL_SOURCE_STATE, &state);
            alGetSourcei(v.source, AL_BUFFERS_QUEUED, &queued);

            // (Re)start with some advance, also after an underrun
            if (state != AL_PLAYING && (queued >= NbBuffers - 2 || (queued > 0 && v.fade <= 0.0f)))
            {
                if (v.fade > 0.5f)
                    gaps++;
                alSourcePlay(v.source);
            }

            // Whatever the reason, an engine that should be heard never stays silent: buffers
            // refused by the sound card were lost one by one.
            alGetSourcei(v.source, AL_SOURCE_STATE, &state);
            if (state == AL_PLAYING || silent || wanted[i].car < 0)
                v.heard = SDL_GetTicks();
            else if (SDL_GetTicks() - v.heard > 300)
            {
                GfLogInfo("Engine sounds: voice %d of car %d started again\n", i + 1, wanted[i].car);
                v.recover();
                v.heard = SDL_GetTicks();
            }

            alGetError();
        }

        busy += SDL_GetPerformanceCounter() - start;
        if (SDL_GetTicks() - reported > 10000)
        {
            if (++reports <= 6 || gaps > 0)
                GfLogInfo("Engine sounds: %.0f %% of a processor, %d gaps%s, voice 1: car %d, fade %.2f, gain %.2f\n",
                    100.0 * busy / SDL_GetPerformanceFrequency() / ((SDL_GetTicks() - reported) / 1000.0),
                    gaps, silent ? ", silent" : "", p.voices[0].car, p.voices[0].fade, wanted[0].in.gain);
            reported = SDL_GetTicks();
            busy = 0;
            gaps = 0;
        }
    }

    return 0;
}
