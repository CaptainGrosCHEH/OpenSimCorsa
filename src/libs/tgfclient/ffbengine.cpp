/***************************************************************************
    ffbengine.cpp -- Force feedback signal processing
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
#include "ffbengine.h"

static const float TwoPi = 6.2831853f;
static const float FadeInTime = 1.0f;  // s, no sudden force when (re)starting
static const float FullSwing = 0.008f; // s, fastest change from 0 to full force
static const float LockFreq = 28.0f;   // Hz
static const float StopTravel = 0.17f; // rad, about 10 degrees
static const float StopDamping = 0.05f; // s

static float clampf(float x, float lo, float hi)
{
    return x < lo ? lo : (x > hi ? hi : x);
}

static float smoothstep(float x)
{
    x = clampf(x, 0.0f, 1.0f);
    return x * x * (3.0f - 2.0f * x);
}

// First order low pass, stable for any time constant.
static void lowpass(float &state, float x, float dt, float tau)
{
    state += (x - state) * (tau > 0.0f ? 1.0f - std::exp(-dt / tau) : 1.0f);
}

// Linear up to 70 %, then progressive, so that details survive near the limit.
static float softclip(float x)
{
    const float knee = 0.70f, room = 1.0f - knee;
    const float a = std::fabs(x);

    if (a <= knee)
        return x;

    return std::copysign(knee + room * std::tanh((a - knee) / room), x);
}

static void advance(float &phase, float freq, float dt)
{
    phase = std::fmod(phase + TwoPi * freq * dt, TwoPi);
}

FfbSettings::FfbSettings() :
    gain(1.0f), pneumatic(1.0f), trail(0.020f), refTorque(300.0f),
    refLoad(6000.0f), understeer(0.5f), detail(0.3f), bumps(0.5f), lockup(0.5f), engine(0.5f), road(0.5f),

    damping(0.1f), parking(0.5f), stop(0.9f), smoothing(0.002f), minimum(0.0f),
    reverse(false)
{
}

FfbEngine::FfbEngine()
{
    reset();
}

void FfbEngine::reset()
{
    first = true;
    age = torqueBase = torqueSlow = loadSlow = prevSteer = rate1 = rate2 = 0.0f;
    prevBeyond = beyondRate = 0.0f;
    lockPhase = enginePhase = scrubPhase = absPhase = filtered = output = 0.0f;
    kickLeft = impactLeft = jitter = 0.0f;
    travelled = 0.0;
    seed = 1u;
}

// Pseudo random number in [-1, 1]
float FfbEngine::random()
{
    seed = seed * 1664525u + 1013904223u;
    return (int)seed / 2147483648.0f;
}

// Smooth profile of the ground, always the same at a given place.
static float profile(double x)
{
    const double cell = std::floor(x);
    const float t = smoothstep((float)(x - cell));
    float v[2];

    for (int i = 0; i < 2; i++)
    {
        unsigned h = (unsigned)(long long)(cell + i) * 2654435761u;

        h ^= h >> 15;
        h *= 2246822519u;
        h ^= h >> 13;
        v[i] = (int)h / 2147483648.0f;
    }

    return v[0] + (v[1] - v[0]) * t;
}

float FfbEngine::step(const FfbInput &in, const FfbSettings &set)
{
    const float dt = in.dt;

    if (!(dt > 0.0f))
        return output;

    // Tyre forces are not meaningful at walking pace: blend them in.
    const float rolling = smoothstep((in.speed - 1.0f) / 4.0f);

    // Tyre torque around the steering axis. The pneumatic part drops before
    // the tyre reaches its limit, which is how a driver feels understeer.
    // The mechanical part does not, so lighten both for a clear message.
    const float light = 1.0f - 0.6f * set.understeer * smoothstep((in.slip - 0.9f) / 1.1f);
    const float torque = light * rolling / set.refTorque
        * (in.alignTorque * set.pneumatic - in.lateral * set.trail);
    const float load = (in.loadRight - in.loadLeft) / set.refLoad;

    if (first)
    {
        torqueSlow = torqueBase = torque;
        loadSlow = load;
        prevSteer = in.steer;
        prevBeyond = in.beyond;
        first = false;
    }

    lowpass(torqueSlow, torque, dt, 0.030f);
    lowpass(torqueBase, torque, dt, 0.050f);
    float force = torque + set.detail * (torque - torqueSlow);

    // Bumps and kerbs: sudden load difference between left and right.
    lowpass(loadSlow, load, dt, 0.080f);
    force += 0.25f * set.bumps * rolling * clampf(load - loadSlow, -1.0f, 1.0f);

    // The steering command is refreshed once every few steps: filter twice.
    lowpass(rate1, (in.steer - prevSteer) / dt, dt, 0.020f);
    lowpass(rate2, rate1, dt, 0.020f);
    prevSteer = in.steer;

    force -= 0.25f * set.parking * (1.0f - rolling) * std::tanh(rate2 / 0.3f);
    force -= 0.25f * set.damping * clampf(rate2 / 4.0f, -1.0f, 1.0f);

    const float lock = clampf((in.lockSlip - 0.25f) / 0.35f, 0.0f, 1.0f);
    advance(lockPhase, LockFreq, dt);
    force += 0.12f * set.lockup * lock * rolling * std::sin(lockPhase);

    // Tyres at their limit let go and grip again: a dry judder, irregular.
    const float scrub = smoothstep((in.slip - 0.80f) / 0.5f);
    jitter += (random() - jitter) * 0.05f;
    advance(scrubPhase, 21.0f + 25.0f * jitter, dt);
    force += 0.075f * set.lockup * scrub * rolling * (1.0f - lock) * std::sin(scrubPhase);

    // Pulses of the ABS
    advance(absPhase, 15.0f, dt);
    force += 0.07f * set.lockup * clampf(in.abs, 0.0f, 1.0f) * rolling
        * (std::sin(absPhase) > 0.0f ? 1.0f : -1.0f);

    // Texture of the ground: long bumps and fine grain. What is too fast for
    // the wheel is left out.
    if (in.grain > 0.05f && in.speed > 0.0f)
    {
        travelled = std::fmod(travelled + in.speed * dt, 100000.0);

        const float coarse = profile(travelled / in.grain);
        const float fine = profile(travelled / (0.31 * in.grain) + 500000.0)
            * clampf(45.0f * in.grain / (in.speed + 1.0f), 0.0f, 1.0f);

        force += 0.20f * set.road * in.texture * smoothstep(in.speed / 12.0f)
            * (0.65f * coarse + 0.35f * fine) * (1.0f + 0.5f * scrub);
    }

    // Shocks: gear changes and collisions
    if (in.kick > 0.0f)
        kickLeft = in.kick;
    if (in.impact != 0.0f)
        impactLeft = clampf(in.impact, -1.0f, 1.0f);
    force += set.road * (0.16f * kickLeft + 0.9f * impactLeft);
    lowpass(kickLeft, 0.0f, dt, 0.025f);
    lowpass(impactLeft, 0.0f, dt, 0.060f);

    if (in.engineSpeed > 1.0f)
    {
        // Strongest at idle, hardly perceptible at high revs.
        const float freq = clampf(in.engineSpeed / TwoPi * 0.5f, 10.0f, 50.0f);
        advance(enginePhase, freq, dt);
        force += 0.03f * set.engine * clampf(100.0f / in.engineSpeed, 0.2f, 1.0f)
            * std::sin(enginePhase);
    }

    lowpass(filtered, force, dt, set.smoothing);

    // The torque of the tyres grows with the cornering: light on the straights, then more
    // and more up to the limit. What the road adds is left as it is, on top.
    const float base = torqueBase * set.gain;
    float target = std::copysign(1.15f * std::pow(std::fabs(base), 1.4f), base)
        + 1.15f * (filtered * set.gain - base);
    target = softclip(target);

    // Compensate for the friction of the motor. Ramped around zero, as a step
    // there would make the wheel rattle in a straight line.
    if (set.minimum > 0.0f)
    {
        const float a = std::fabs(target);
        target = std::copysign(set.minimum * clampf(a / 0.02f, 0.0f, 1.0f)
            + (1.0f - set.minimum) * a, target);
    }

    // End stop of the steering rack: a stiff damped spring, which takes over
    // from everything else within a few degrees.
    lowpass(beyondRate, (in.beyond - prevBeyond) / dt, dt, 0.010f);
    prevBeyond = in.beyond;

    if (in.beyond != 0.0f)
    {
        const float depth = clampf(std::fabs(in.beyond) / StopTravel, 0.0f, 1.0f);
        float push = depth + StopDamping * beyondRate * (in.beyond > 0.0f ? 1.0f : -1.0f);

        push = set.stop * clampf(push, 0.0f, 1.0f);
        target = (1.0f - depth) * target - std::copysign(push, in.beyond);
    }

    if (age < FadeInTime)
        age += dt;

    target *= smoothstep(age / FadeInTime);

    if (set.reverse)
        target = -target;

    // Never forward garbage to a motor.
    if (!std::isfinite(target))
    {
        reset();
        return 0.0f;
    }

    const float maxDelta = dt / FullSwing;
    output += clampf(target - output, -maxDelta, maxDelta);
    output = clampf(output, -1.0f, 1.0f);

    return output;
}
