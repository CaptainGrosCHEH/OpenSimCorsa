/***************************************************************************
    ffbengine.h -- Force feedback signal processing

    Turns front axle forces coming from the physics engine into a normalised
    steering wheel force. Has no dependency on the rest of the game, so that
    it can be tested on its own.
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef __FFBENGINE_H__
#define __FFBENGINE_H__

// State of the car for one physics step. Positive steer is to the left.
struct FfbInput
{
    float dt;          // s
    float speed;       // m/s
    float alignTorque; // N.m, pneumatic trail torque, both front wheels
    float lateral;     // N, lateral force along the front wheel axles
    float loadRight;   // N, vertical load
    float loadLeft;    // N
    float slip;        // front tyre slip, 1 being the slip of maximum grip
    float lockSlip;    // worst front braking slip: 0 rolling, 1 locked
    float lockNear;    // the same, 1 being the slip of maximum braking; 0 if an ABS takes care of it
    float steer;       // [-1, 1]
    float beyond;      // rad, how far the wheel is turned beyond the lock of the car
    float engineSpeed; // rad/s
    float texture;     // size of the asperities of the ground, 1 for gravel
    float grain;       // m, distance between them
    float abs;         // [0, 1], activity of the ABS
    float loose;       // [0, 1], earth, gravel, snow or ice under the front wheels
    float groundMu;    // usual friction of that ground, for loose > 0
    float depth;       // [0, 1], gravel lying there: 0 swept down to the hard ground, 1 three centimetres or more
    float rut;         // [0, 1], 1 for a rut of five centimetres
    float soft;        // [0, 1], grass under the front wheels
    float rearSlip;    // rear tyre slip across, 1 being the slip of maximum grip
    float wheelAngle;  // rad, angle of the steering wheel of the car, positive to the left
    float shiftUp;     // [0, 1], gear changed up just now
    float shiftDown;   // [0, 1], gear changed down just now
    float impact;      // [-1, 1], collision just now
};

// All levels are fractions: 1.0 means 100 %.
struct FfbSettings
{
    float gain;         // overall strength
    float pneumatic;    // pneumatic trail level
    float trail;        // m, mechanical (caster) trail
    float refTorque;    // N.m giving full force at gain 1
    float refLoad;      // N, static load on the front axle
    float refMu;        // friction of the tyres of the car, used for refTorque
    float understeer;   // how much the wheel lightens beyond maximum grip
    float detail;       // boost of fast variations
    float bumps;        // kerbs and bumps hitting one wheel
    float lockup;       // vibration when front wheels lock
    float engine;       // engine vibration
    float road;         // texture of the ground and shocks
    float drag;         // resistance of loose ground to the turning of the wheels
    float suspension;   // slow movements of the suspension on loose ground
    float fine;         // small variations of the tyres and of the ground
    float shiftUp;      // jolt when changing up
    float shiftDown;    // jolt when changing down
    float damping;      // resistance to steering speed
    float parking;      // tyre scrub when (almost) stopped
    float stop;         // strength of the end stops of the steering
    float smoothing;    // s, low pass time constant
    float minimum;      // smallest force the wheel can render
    bool reverse;

    FfbSettings();
};

class FfbEngine
{
public:
    FfbEngine();
    void reset();

    // Returns the force in [-1, 1]. Must be called once per physics step.
    float step(const FfbInput &in, const FfbSettings &set);

    // What made the last force: weight, resistance of the ground, suspension, grain
    const float *parts() const { return part; }

private:
    bool first;
    float age;          // s since reset, for the fade-in
    float torqueSlow;
    float torqueBase;
    float loadSlow;
    float prevSteer;
    float rate1, rate2; // filtered steering speed
    float prevBeyond, beyondRate;
    float nearPhase, nearNow;
    float lockPhase, enginePhase, scrubPhase, absPhase;
    double travelled;   // m
    float impactLeft;
    float upAge, downAge;   // s since the gear change
    float upSize, downSize;
    float loadFast[2], torqueFast;
    float jitter, grit[2];
    float looseNow, scaleNow;   // the ground, followed without a jolt
    float shakePower, weightNow;
    float anchor, angleNow;     // rad, where the friction of the ground holds the steering wheel
    float dragNow, dragSize;
    float slowLoad[3], slowTorque[2];
    float part[4];
    unsigned seed;

    float random();
    float filtered;
    float output;
};

#endif // __FFBENGINE_H__
