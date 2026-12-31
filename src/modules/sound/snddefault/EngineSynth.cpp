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
static const float FadeTime = 0.12f; // s, when a voice changes

SynthInput::SynthInput() :
    rpm(0.0f), gas(0.0f), speed(0.0f), pitch(1.0f), gain(0.0f), on(false),
    limiter(false), gearChanges(0), place(Outside)
{
    pos[0] = pos[1] = pos[2] = 0.0f;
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
    bool stereo;
    double wind[4];
    double windGain;
    double boost;     // extra level of an engine that coasts
    uint32_t seed;

    Voice() : source(0), car(-1), fade(0.0f), gearChanges(0), stereo(false),
        windGain(0.0), boost(0.0), seed(12345)
    {
        std::fill(wind, wind + 4, 0.0);
        std::fill(buffers, buffers + NbBuffers, 0);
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

// The engine described in the file of the car, else the closest one.
static fo::EngineSpec specOf(void *handle)
{
    const std::vector<fo::EngineSpec> engines = fo::makeEngines();
    std::string name = GfParmGetStr(handle, "Sound", "engine model", "");
    const float redline = GfParmGetNum(handle, SECT_ENGINE, PRM_REVSLIM, NULL, 800.0f) * 60.0f / (2.0f * (float)PI);
    const float idle = GfParmGetNum(handle, SECT_ENGINE, PRM_TICKOVER, NULL, 100.0f) * 60.0f / (2.0f * (float)PI);
    const std::string category = GfParmGetStr(handle, SECT_CAR, PRM_CATEGORY, "");
    const bool turbo = !strcmp(GfParmGetStr(handle, SECT_ENGINE, PRM_TURBO, "false"), "true");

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
        if (engines[i].name != name)
            continue;

        fo::EngineSpec spec = engines[i];

        // Levels are calibrated up to the redline: use the one of the car.
        if (redline > 2000.0f && redline < 25000.0f)
            spec.redline = redline;
        if (idle > 300.0f && idle < spec.redline * 0.5f)
            spec.idle = idle;
        return spec;
    }

    GfLogError("Unknown engine model '%s'\n", name.c_str());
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

void EngineSynth::addCar(int index, void *carHandle)
{
    if (!p->ready || p->thread)
        return;

    const fo::EngineSpec spec = specOf(carHandle);
    std::ostringstream key;

    key << spec.name << ' ' << (int)spec.redline << ' ' << (int)spec.idle;

    // Calibration takes time: once per kind of engine
    std::unique_ptr<fo::Engine> &model = p->cache[key.str()];

    if (!model)
    {
        GfLogInfo("Engine sound of car %d: %s\n", index, key.str().c_str());
        model.reset(new fo::Engine(spec));
        model->warmStart();
    }

    p->models[index].reset(new fo::Engine(*model));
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
                v.engine.reset(new fo::Engine(*it->second));
            v.studio.reset(new fo::Studio);
            v.car = w.car;
            v.stereo = w.stereo;
            v.gearChanges = w.in.gearChanges;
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

        v.engine->hold(w.in.rpm, std::max(w.in.gas, idle), w.in.limiter, w.in.on, 0.03);

        if (v.gearChanges != w.in.gearChanges)
        {
            v.gearChanges = w.in.gearChanges;
            v.engine->click();
        }

        v.studio->mic = !v.stereo || w.in.place == SynthInput::Outside ? 0 :
            w.in.place == SynthInput::Cabin ? 2 : 0;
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

    if (v.stereo)
    {
        // Wind around the car: low rumble and a hiss which comes with speed
        const double x = v.car == w.car ? std::min(1.5f, w.in.speed / 60.0f) : 0.0;
        const double level = x * x * (w.in.place == SynthInput::Cabin ? 0.16 : 0.34);

        for (int i = 0; i < Frames; i++)
        {
            v.windGain += (level - v.windGain) * 0.0005;
            for (int c = 0; c < 2; c++)
            {
                v.wind[c] += 0.035 * (v.noise() - v.wind[c]);
                v.wind[c + 2] += 0.12 * (v.wind[c] - v.wind[c + 2]);
                out[2 * i + c] = 0.95f * out[2 * i + c] + (float)(v.windGain * v.wind[c + 2] * 2.2);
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

            // Formats cannot be mixed in a queue: let it run dry first
            if (v.fade <= 0.0f && v.stereo != wanted[i].stereo
                && (int)v.available.size() < NbBuffers)
                continue;

            // A few at a time, so that no voice waits for the others
            for (int k = 0; k < 2 && !v.available.empty(); k++)
            {
                const ALuint buffer = v.available.back();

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
