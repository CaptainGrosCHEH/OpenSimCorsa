/***************************************************************************
    EngineSynth.h -- engine sounds computed from a simulation of the engine

    Drives firing-order (https://github.com/Meenic/firing-order, MIT license)
    from the revs and throttle of the cars, on a thread of its own.
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef ENGINE_SYNTH_H
#define ENGINE_SYNTH_H

#include <vector>

// State of the engine of a car, and how it is heard.
struct SynthInput
{
    enum Place { Outside, Bonnet, Cabin };

    float rpm;
    float gas;       // [0, 1]
    float speed;     // m/s, for the wind
    float loose;     // [0, 1]: part of the wheels that roll on earth or gravel
    float stones;    // [0, 1]: how much gravel lies there
    float around;    // level of the ground and the wind, chosen by the player, 1: as it should be
    float pitch;     // Doppler effect
    float gain;
    float pos[3];
    float boost;     // [0, 1]: part of the boost that the physics gives, < 0 if it has none
    bool on;         // false: engine off, or car out of the race
    bool limiter;    // ignition cut by the rev limiter
    int gearChanges; // counter
    int upShifts;     // gears changed up with the throttle open
    Place place;
    float facing;    // 1: heard from ahead of the car, -1: from behind, 0: beside it or aboard
    float wall[2];   // m to the walls beside the car, left and right
    float wallSize[2]; // [0, 1]: how much of the sound they send back, 0 none
    bool muffled;    // another car, heard from inside a closed cabin

    SynthInput();
};

class EngineSynth
{
public:
    static const int NbVoices = 3; // OpenAL sources used

    EngineSynth();
    ~EngineSynth();

    // Prepare the engine of a car. Slow (a fraction of a second).
    void addCar(int index, const char *carName, void *carHandle, void *soundFile);
    bool cracks(int car) const; ///< the engine itself makes the noise of a quick gear change

    // Cars to be heard, most important first. The first one is the one the
    // camera follows if followed is true: it is then heard in stereo.
    void update(const std::vector<int> &cars, const std::vector<SynthInput> &inputs,
                bool followed);

    // Whether this car is played here instead of with a recorded sample.
    bool plays(int car) const;

    void mute(bool on);

private:
    EngineSynth(const EngineSynth &);
    EngineSynth &operator=(const EngineSynth &);

    struct Private;
    Private *p;
};

#endif // ENGINE_SYNTH_H
