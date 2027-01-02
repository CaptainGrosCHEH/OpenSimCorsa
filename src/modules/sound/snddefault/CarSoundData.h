// -*- Mode: c++ -*-
/***************************************************************************
    file                 : CarSoundData.h
    created              : Tue Apr 5 19:57:35 CEST 2005
    copyright            : (C) 2005 Christos Dimitrakakis
    email                : dimitrak@idiap.ch

 ***************************************************************************/

#ifndef CAR_SOUND_DATA_H
#define CAR_SOUND_DATA_H

#include <raceman.h>

#include "QSoundChar.h"
#include "SoundInterface.h"

#include "camera.h"

class Sound;


typedef struct WheelSoundData_
{
	sgVec3 p; ///< position
	sgVec3 u; ///< speed
	QSoundChar skid;
	QSoundChar scrub;
} WheelSoundData;

/// Manages the source sound of each individual car.
#include "EngineSynth.h"

class CarSoundData
{
protected:

	sgVec3 listener_position;
	sgVec3 position;
	sgVec3 speed;
	Sound* engine_sound;
	SoundInterface* sound_interface;
	void calculateAttenuation (tCarElt* car);
	void calculateEngineSound (tCarElt* car);
	void calculateSynthInput (tCarElt* car);
	void calculateBackfireSound (tCarElt* car);
	void calculateTyreSound (tCarElt* car);
	void calculateGearChangeSound (tCarElt* car);
	void calculateCollisionSound (tCarElt* car);

public:

	SoundPri eng_pri;
	WheelSoundData wheel[4];
	float attenuation; ///< global distance attenuation
	float base_frequency; ///< engine base frequency for ~ 6000 rpm
	float smooth_accel; ///< smoothed acceleration input
	float pre_axle; ///< axle related
	bool turbo_on; ///< use turbo sound
	float turbo_rpm; ///< when turbo comes in
	float turbo_ilag; ///< how fast turbo catches up with engine
	QSoundChar engine;
	QSoundChar drag_collision;
	QSoundChar turbo;
	QSoundChar electric;	///< motor of hybrid cars
	QSoundChar axle;
	QSoundChar engine_backfire;
	QSoundChar curb;
	QSoundChar grass;
	QSoundChar dirt_skid;
	QSoundChar dirt;
	QSoundChar snow;
	QSoundChar water;	///< tyres on a wet road, heard from outside
	QSoundChar waterIn;	///< the same through the floor of a cabin
	static float speedVolume;	///< of the ground and the wind, chosen by the player, 1: as it should be
	static float waterVolume;	///< chosen by the player, 1: as it should be
	float splash[2];	///< left, right: a tyre has just met deeper water, 0 to 1
	float nextSplash[2], usualWater[2], travelled;
	static float roofVolume;	///< chosen by the player, 0 to 1
	QSoundChar roof;	///< rain on the car, heard from inside
	QSoundChar road;
	QSoundChar road_scrub;
	QSoundChar skid_metal;
	int prev_gear;
	int synthGear;
	float synthFoot;     ///< throttle, held for a moment

	int backfires;       ///< flames already heard
	float backfire_pop;  ///< strength of the flame to be heard now, or 0
	Sound* own_backfire;    ///< sounds of this car only, see son.xml, or NULL
	Sound* own_gear_change;
	float backfire_volume;
	float gear_change_volume;
	bool gear_changing;
	bool bottom_crash;
	bool bang;
	bool crash;
	bool backfire;
	bool gear;
	SynthInput synth; ///< for engines which are not a recorded sample
	float cameraDistance;
	Camera::Place listener_place;
	int listener_car;     ///< the one the camera follows, -1: not known

public:

	CarSoundData (int id, SoundInterface* sound_interface);
	void setEngineSound (Sound* engine_sound, float rpm_scale);
	void setTurboParameters (bool turbo_on, float turbo_rpm, float turbo_lag);
	Sound* getEngineSound () const;
	void copyEngPri (SoundPri& epri) const;
	void setCarPosition (sgVec3 p);
	void setCarSpeed (sgVec3 u);
	void getCarPosition (sgVec3 p) const;
	void getCarSpeed (sgVec3 u) const;
	void setListenerPosition (sgVec3 p, Camera::Place place = Camera::Unknown, int car = -1);
	/// Level of what comes from this car: lower for the others, from inside a cabin.
	float throughBody () const { return synth.muffled ? 0.35f : 1.0f; }
	void update (tCarElt* car);
};

#endif /* CAR_SOUND_DATA_H */
