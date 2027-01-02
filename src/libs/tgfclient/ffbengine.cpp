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
static float softclip(float x, float knee = 0.70f, float top = 1.0f)
{
    const float room = top - knee;
    const float a = std::fabs(x);

    if (a <= knee)
        return x;

    return std::copysign(knee + room * std::tanh((a - knee) / room), x);
}

// Raises small variations much more than big ones, which are strong enough: 'knee' is the
// size left as it is. This is what tells one bit of road from the next.
static float expand(float x, float knee)
{
    const float a = std::fabs(x) / knee;

    // Straight through zero: no amplified rounding errors
    return a >= 1.0f ? x : x * (1.0f + 1.6f * (1.0f - a) * (1.0f - a));
}

static void advance(float &phase, float freq, float dt)
{
    phase = std::fmod(phase + TwoPi * freq * dt, TwoPi);
}

FfbSettings::FfbSettings() :
    gain(1.0f), pneumatic(1.0f), trail(0.020f), refTorque(300.0f),
    refLoad(6000.0f), refMu(1.0f), understeer(0.5f), detail(0.3f), bumps(0.5f), lockup(0.5f), engine(0.5f), road(0.5f),
    drag(1.0f), suspension(1.0f), fine(1.0f), shiftUp(1.0f), shiftDown(1.0f),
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
    nearPhase = nearNow = 0.0f;
    impactLeft = jitter = torqueFast = 0.0f;
    looseNow = shakePower = weightNow = 0.0f;
    scaleNow = 1.0f;
    anchor = angleNow = dragNow = dragSize = 0.0f;
    slowLoad[0] = slowLoad[1] = slowLoad[2] = slowTorque[0] = slowTorque[1] = 0.0f;
    part[0] = part[1] = part[2] = part[3] = 0.0f;
    upAge = downAge = 10.0f;
    upSize = downSize = 0.0f;
    loadFast[0] = loadFast[1] = grit[0] = grit[1] = 0.0f;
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

    // Earth, gravel, snow: the tyres give less force than on tarmac. The steering of a rally car is lighter there, but on the
    // scale of tarmac nothing would be left of it. A part of the difference is made up for: 30 % lighter, not 50 %.
    const float ground = clampf(in.loose, 0.0f, 1.0f);

    if (first)
        looseNow = ground;
    lowpass(looseNow, ground, dt, 0.40f);
    const float scale = ground > 0.0f ? clampf(std::pow(clampf(in.groundMu / set.refMu, 0.05f, 1.0f), 0.60f), 0.45f, 1.0f) : 1.0f;
    lowpass(scaleNow, scale, dt, 0.40f);
    const float loose = looseNow < 0.001f ? 0.0f : looseNow;
    const float reference = set.refTorque * (loose > 0.0f ? scaleNow : 1.0f);

    // Tyre torque around the steering axis. The pneumatic part drops before
    // the tyre reaches its limit, which is how a driver feels understeer.
    // The mechanical part does not, so lighten both for a clear message.
    const float light = 1.0f - 0.6f * set.understeer * smoothstep((in.slip - 0.9f) / 1.1f);
    // On loose ground, the caster is all that is left near the limit. When the rear slides more than the front, the wheels go by
    // themselves towards where the car is heading, and pull the hands to the opposite lock: it stays whole. When the front
    // slides more, the wheel lightens at once, from 2 degrees before the best angle to 3 after it: a slow fade went unnoticed, and the
    // player kept turning. Both must not be taken for one another.
    // The pull to the opposite lock is raised: an exaggeration, as the seat does not tell that the rear leaves.
    const float rear = smoothstep((in.rearSlip - 0.80f * in.slip) / (0.50f * in.slip + 0.1f));
    const float plough = smoothstep((in.slip - 0.85f) / 0.40f) * (1.0f - rear);
    const float caster = light + (1.0f - std::min(0.90f, 1.40f * set.understeer) * plough + 0.90f * rear * smoothstep((in.rearSlip - 1.0f) / 0.5f) - light) * loose;
    const float torque = loose > 0.0f
        ? rolling / reference * (light * in.alignTorque * set.pneumatic - caster * in.lateral * set.trail)
        : light * rolling / set.refTorque * (in.alignTorque * set.pneumatic - in.lateral * set.trail);
    const float load = (in.loadRight - in.loadLeft) / set.refLoad;

    if (first)
    {
        torqueSlow = torqueBase = torque;
        loadSlow = load;
        loadFast[0] = in.loadRight;
        loadFast[1] = in.loadLeft;
        torqueFast = torque;
        slowTorque[0] = slowTorque[1] = torque;
        slowLoad[0] = slowLoad[1] = slowLoad[2] = load;
        anchor = angleNow = in.wheelAngle;
        prevSteer = in.steer;
        prevBeyond = in.beyond;
        first = false;
    }

    lowpass(torqueSlow, torque, dt, 0.030f);
    lowpass(torqueBase, torque, dt, 0.050f + 0.070f * loose);

    // On loose ground all of this is replaced, further down
    const float once = 1.0f - loose;
    float force = torque + set.detail * (torque - torqueSlow);

    // Bumps and kerbs: sudden load difference between left and right.
    lowpass(loadSlow, load, dt, 0.080f);
    force += 0.25f * set.bumps * rolling * clampf(load - loadSlow, -1.0f, 1.0f);

    // Fine grain of the tyres and suspensions: what changes within a few hundredths of a
    // second, on each wheel, and which the weight of the steering used to cover.
    const float right = clampf((in.loadRight - loadFast[0]) / set.refLoad, -0.5f, 0.5f);
    const float left = clampf((in.loadLeft - loadFast[1]) / set.refLoad, -0.5f, 0.5f);

    lowpass(loadFast[0], in.loadRight, dt, 0.018f);
    lowpass(loadFast[1], in.loadLeft, dt, 0.018f);
    lowpass(torqueFast, torque, dt, 0.018f);
    force += set.fine * rolling * (0.40f * expand(right - left, 0.12f)
        + 0.60f * expand(clampf(torque - torqueFast, -0.4f, 0.4f), 0.08f));

    // A tyre that works slides a little all the time, by tiny steps: a rustle that comes
    // well before the limit, and grows with it.
    const float work = smoothstep((in.slip - 0.30f) / 0.65f);

    lowpass(grit[0], random(), dt, 0.0035f);
    lowpass(grit[1], grit[0], dt, 0.0200f);
    force += 0.13f * set.fine * work * rolling * (grit[0] - grit[1]);

    // Texture of the ground: long bumps and fine grain. What is too fast for
    // the wheel is left out.
    const float scrub = smoothstep((in.slip - 0.80f) / 0.5f);

    if (loose > 0.0f && in.grain <= 0.05f)
        travelled = std::fmod(travelled + in.speed * dt, 100000.0);
    if (in.grain > 0.05f && in.speed > 0.0f)
    {
        travelled = std::fmod(travelled + in.speed * dt, 100000.0);

        const float coarse = profile(travelled / in.grain);
        const float fine = profile(travelled / (0.31 * in.grain) + 500000.0)
            * clampf(45.0f * in.grain / (in.speed + 1.0f), 0.0f, 1.0f);

        force += 0.20f * set.road * in.texture * smoothstep(in.speed / 12.0f)
            * (0.65f * coarse + 0.35f * fine) * (1.0f + 0.5f * scrub);

        // Patches and joints of the tarmac, a few metres apart, and its stones: two more
        // sizes. A tyre pressed on the road by the cornering feels them better.
        const float patches = profile(travelled / (5.3 * in.grain) + 900000.0);
        const float stones = profile(travelled / (0.13 * in.grain) + 300000.0)
            * clampf(18.0f * in.grain / (in.speed + 1.0f), 0.0f, 1.0f);

        force += 0.13f * set.fine * set.road * std::min(0.35f, in.texture)
            * smoothstep(in.speed / 8.0f) * (0.7f + 1.3f * work)
            * (0.7f * patches * std::fabs(patches) + 0.5f * stones + 0.4f * coarse);
    }

    // The steering command is refreshed once every few steps
    lowpass(angleNow, in.wheelAngle, dt, 0.015f);

    float drag = 0.0f, suspension = 0.0f, grain = 0.0f;

    // Loose ground: four messages, each one counted once.
    if (loose > 0.0f)
    {
        const float press = clampf((in.loadRight + in.loadLeft) / set.refLoad, 0.0f, 1.8f);

        // 1. The weight of the tyres is torqueBase.

        // 2. To turn, the wheels must push the gravel aside: a friction, which holds the steering wheel where it is. The more
        // gravel, load and angle, the more of it, and more in a rut or when stopped. It is a spring that slips beyond a few
        // degrees: nothing to shake the hands when the wheel does not move, and it only takes energy away.
        // The size is an estimate: a berm of gravel, 0.1 of the load, 4 cm from the axis, is a tenth of the full force.
        const float size = set.drag * loose * press * (1.0f - 0.45f * in.soft)
            * (0.080f + 0.060f * in.depth + 0.070f * in.rut) * (0.80f + 0.70f * std::fabs(in.steer)) * (0.35f + 2.0f * (1.0f - rolling));
        const float reach = 0.070f; // rad, 4 degrees

        lowpass(dragSize, size, dt, 0.10f);
        anchor = clampf(anchor, angleNow - reach, angleNow + reach);
        // As it rolls, the tyre makes its new track: once the wheel is held still, nothing is left after some metres
        lowpass(anchor, angleNow, dt, in.speed > 0.5f ? 8.0f / in.speed : 1000.0f);
        drag = -dragSize * (angleNow - anchor) / reach;

        // 3. The suspension: what is slow enough to be told from a vibration, from 1 to about 8 times per second. One side that
        // is pressed, comes down or hits its stop pulls on the wheel; all the front that is pressed makes it heavier.
        lowpass(slowLoad[0], load, dt, 0.019f);
        lowpass(slowLoad[1], slowLoad[0], dt, 0.019f);
        lowpass(slowLoad[2], load, dt, 0.250f);
        lowpass(slowTorque[0], torque, dt, 0.019f);
        lowpass(slowTorque[1], slowTorque[0], dt, 0.019f);
        suspension = set.suspension * loose * (0.80f * set.bumps * rolling * (slowLoad[1] - slowLoad[2]) + (slowTorque[1] - torqueBase));

        // 4. The grain: what is faster, and the texture of each ground. Light, and never more than a part of the weight.
        float shake = 0.50f * (torque - slowTorque[1]) + 0.13f * set.fine * work * rolling * (grit[0] - grit[1]);
        const float roll = smoothstep(in.speed / 15.0f);

        // Hard earth: a fine and regular rustle
        shake += 0.050f * set.road * (1.0f - in.soft) * (1.0f - 0.6f * in.depth) * roll
            * profile(travelled / 0.33 + 700000.0);
        // Gravel: stones, one by one
        const float stone = profile(travelled / 0.47 + 200000.0);
        shake += 0.16f * set.road * (1.0f - in.soft) * in.depth * roll * stone * stone * stone;
        // Grass: soft and long
        shake += 0.050f * set.road * in.soft * roll * profile(travelled / 1.9 + 400000.0);

        lowpass(shakePower, shake * shake, dt, 0.25f);
        lowpass(weightNow, std::fabs(torqueBase), dt, 0.20f);

        const float allowed = 0.035f + 0.11f * weightNow;
        const float power = std::sqrt(shakePower);

        shake *= power > allowed ? allowed / power : 1.0f;
        grain = loose * softclip(shake, 1.5f * allowed, 3.0f * allowed);
        suspension = softclip(suspension, 0.10f + 0.20f * weightNow, 0.25f + 0.40f * weightNow);
        force = torqueBase + (force - torqueBase) * once;
    }
    else
        anchor = angleNow;

    // The steering command is refreshed once every few steps: filter twice.
    lowpass(rate1, (in.steer - prevSteer) / dt, dt, 0.020f);
    lowpass(rate2, rate1, dt, 0.020f);
    prevSteer = in.steer;

    force -= 0.25f * set.parking * (1.0f - rolling) * once * std::tanh(rate2 / 0.3f);
    // Three times more at speed on loose ground, or the wheel swings for long once released. It follows the setting of the player.
    force -= 0.25f * set.damping * (1.0f + 2.0f * loose * std::min(1.0f, in.speed / 30.0f)) * clampf(rate2 / 4.0f, -1.0f, 1.0f);

    const float lock = clampf((in.lockSlip - 0.25f) / 0.35f, 0.0f, 1.0f);
    advance(lockPhase, LockFreq, dt);
    force += 0.12f * set.lockup * lock * rolling * std::sin(lockPhase);

    // Before that: the front tyres close to their best braking begin to rumble, the more so as they come near it. This
    // is the moment to stop pressing. Once they are past it, it gives way to the judder of the locked wheels.
    lowpass(nearNow, clampf((in.lockNear - 0.38f) / 0.50f, 0.0f, 1.0f), dt, 0.020f);
    advance(nearPhase, 16.0f + 5.0f * nearNow, dt);
    force += 0.12f * set.lockup * nearNow * rolling * (1.0f - lock) * std::sin(nearPhase);

    // Tyres at their limit let go and grip again: a dry judder, irregular.
    jitter += (random() - jitter) * 0.05f;
    advance(scrubPhase, 21.0f + 25.0f * jitter, dt);
    force += 0.075f * (1.0f - 0.70f * loose) * set.lockup * scrub * rolling * (1.0f - lock) * std::sin(scrubPhase);

    // Pulses of the ABS
    advance(absPhase, 15.0f, dt);
    force += 0.07f * set.lockup * clampf(in.abs, 0.0f, 1.0f) * rolling
        * (std::sin(absPhase) > 0.0f ? 1.0f : -1.0f);

    // Gear changes. Up: one dry knock, as the drive comes back at once. Down: softer and
    // longer, the car leans on its engine, then the clutch bites. They swing both ways, so
    // that the wheel is shaken and not turned.
    if (in.shiftUp > 0.0f)
    {
        upSize = in.shiftUp;
        upAge = 0.0f;
    }
    if (in.shiftDown > 0.0f)
    {
        downSize = in.shiftDown;
        downAge = 0.0f;
    }
    if (upAge < 0.25f)
    {
        force += 0.34f * set.shiftUp * upSize * std::exp(-upAge / 0.030f)
            * std::sin(TwoPi * 24.0f * upAge);
        upAge += dt;
    }
    if (downAge < 0.40f)
    {
        const float bite = downAge - 0.070f;

        force += 0.22f * set.shiftDown * downSize * std::exp(-downAge / 0.055f)
            * std::sin(TwoPi * 13.0f * downAge);
        if (bite > 0.0f)
            force -= 0.20f * set.shiftDown * downSize * std::exp(-bite / 0.035f)
                * std::sin(TwoPi * 18.0f * bite);
        downAge += dt;
    }

    // Collisions
    if (in.impact != 0.0f)
        impactLeft = clampf(in.impact, -1.0f, 1.0f);
    force += set.road * 0.9f * impactLeft;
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
    // Only this weight is compressed near full force, and stops a little before it: otherwise
    // the details vanished in the fast corners, where they tell the most.
    const float weight = softclip(std::copysign(1.15f * (1.0f - 0.33f * loose) * std::pow(std::fabs(base), 1.4f - 0.35f * loose), base), 0.70f, 0.93f);
    float target = weight + 1.15f * (filtered * set.gain - base);

    if (loose > 0.0f)
        target += set.gain * (drag + suspension + grain);

    part[0] = weight;
    part[1] = set.gain * drag;
    part[2] = set.gain * suspension;
    part[3] = target - part[0] - part[1] - part[2];
    target = softclip(target, 0.92f);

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
