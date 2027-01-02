/***************************************************************************

    file                 : PlibSoundInterface.cpp
    created              : Thu Apr 7 04:21 CEST 2005
    copyright            : (C) 2005 Christos Dimitrakakis, Bernhard Wymann
    email                : dimitrak@idiap.ch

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
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <map>
#include <sstream>
#include <string>

#include <SDL2/SDL.h>
#include <AL/alext.h>

#include <sound.h>
#include <tgf.h>

#include "CarSoundData.h"
#include "EngineSynth.h"

#include "OpenalSound.h"
#include "OpenalSoundInterface.h"


/// Define this to use the OpenAL Doppler.
#undef USE_OPENAL_DOPPLER

const int OpenalSoundInterface::OSI_MIN_DYNAMIC_SOURCES = 4;

int sortSndPriority(const void* a, const void* b) 
{
	SoundPri* A = (SoundPri*) a;
	SoundPri* B = (SoundPri*) b;
	if (A->a > B->a) {
		return -1;
	} else {
		return 1;
	}
}

// OpenAL only computes the sound, and SDL plays it in stereo as it does for the
// music. When OpenAL drives the sound card by itself, it follows the layout of
// the speakers declared in the system, and a car heard in front goes to the
// centre one: with a headset said to be 7.1, or in a video recorded in stereo,
// it is nearly silent.
static LPALCRENDERSAMPLESSOFT renderSamples = NULL;
static std::atomic<float> outputLevel(-1.0f);

static void SDLCALL play(void *device, Uint8 *stream, int len)
{
	const int n = len / (int)sizeof(float);
	float *samples = (float *)stream;

	renderSamples((ALCdevice *)device, samples, n / 2);

	double sum = 0.0;

	for (int i = 0; i < n; i++)
	{
		// Loud moments are rounded off, instead of crackling
		const float x = fabsf(samples[i]);

		if (x > 0.7f)
			samples[i] = copysignf(0.7f + 0.3f * tanhf((x - 0.7f) / 0.3f), samples[i]);
		sum += samples[i] * samples[i];
	}

	// Average over 0.3 s or so
	const float level = outputLevel, now = (float)(sum / std::max(1, n));
	const float k = std::min(1.0f, n / 2 / 48000.0f / 0.3f);

	outputLevel = level < 0.0f ? sqrtf(now) : sqrtf(level * level + (now - level * level) * k);
}

bool OpenalSoundInterface::openLoopback()
{
	if (!alcIsExtensionPresent(NULL, "ALC_SOFT_loopback"))
		return false;

	const LPALCLOOPBACKOPENDEVICESOFT openDevice =
		(LPALCLOOPBACKOPENDEVICESOFT)alcGetProcAddress(NULL, "alcLoopbackOpenDeviceSOFT");
	const LPALCISRENDERFORMATSUPPORTEDSOFT supported =
		(LPALCISRENDERFORMATSUPPORTEDSOFT)alcGetProcAddress(NULL, "alcIsRenderFormatSupportedSOFT");

	renderSamples = (LPALCRENDERSAMPLESSOFT)alcGetProcAddress(NULL, "alcRenderSamplesSOFT");
	if (!openDevice || !supported || !renderSamples)
		return false;

	dev = openDevice(NULL);
	if (!dev)
		return false;

	const ALCint attributes[] = { ALC_FORMAT_CHANNELS_SOFT, ALC_STEREO_SOFT, ALC_FORMAT_TYPE_SOFT, ALC_FLOAT_SOFT,
		ALC_FREQUENCY, 48000, ALC_HRTF_SOFT, ALC_FALSE, 0 };

	if (supported(dev, 48000, ALC_STEREO_SOFT, ALC_FLOAT_SOFT))
		cc = alcCreateContext(dev, attributes);
	else
		cc = NULL;

	if (cc)
	{
		SDL_AudioSpec want;

		memset(&want, 0, sizeof(want));
		want.freq = 48000;
		want.format = AUDIO_F32SYS;
		want.channels = 2;
		want.samples = 1024;
		want.callback = play;
		want.userdata = dev;

		if (SDL_WasInit(SDL_INIT_AUDIO) || SDL_InitSubSystem(SDL_INIT_AUDIO) == 0)
			output = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0);
		if (output)
			return true;
		GfLogError("OpenAL: SDL cannot play the sound (%s)\n", SDL_GetError());
		alcDestroyContext(cc);
		cc = NULL;
	}

	alcCloseDevice(dev);
	dev = NULL;

	return false;
}

float OpenalSoundInterface::getLevel() const
{
	return output ? (float)outputLevel : -1.0f;
}

OpenalSoundInterface::OpenalSoundInterface(float sampling_rate, int n_channels)
: SoundInterface(sampling_rate, n_channels)
{
	int error;
	car_src = NULL;
	sourcepool = NULL;
	output = 0;
	outputLevel = -1.0f;
	voice = 0;

	ALfloat far_away[] = { 0.0f, 0.0f,  1000.0f };
	ALfloat zeroes[] = { 0.0f, 0.0f,  0.0f };
	ALfloat front[]  = { 0.0f, 0.0f,  1.0f, 0.0f, 1.0f, 0.0f };

	originalcontext = alcGetCurrentContext();
	if(originalcontext == NULL){
	if (!openLoopback()) {
	dev = alcOpenDevice( NULL );
	if( dev == NULL ) {
		GfLogError("OpenAL: Could not open device (alcOpenDevice failed)\n");
		throw ("Could not open device");
	}
	
	// Last zero is termination of the array, I think the current official beat SDK ignores that.
	// ALCint attr[] = { ALC_MONO_SOURCES, 1024, ALC_STEREO_SOURCES, 0, 0};
	cc = alcCreateContext( dev, NULL);
	if(cc == NULL) {
		alcCloseDevice( dev );
		GfLogError("OpenAL: Could not create context (alcCreateContext failed)\n");
		throw ("Could not create context.");
	}
	}

	alcMakeContextCurrent( cc );
	alcGetError(dev);
	}

	alGetError();

	// Figure out the number of possible sources, watch out for an API update, perhaps
	// one can get that easier later with al(c)GetInteger (I'm sure that there is no way to
	// query this now) or even request a number with the context.
	const int MAX_SOURCES = 1024;
	int sources;
	ALuint sourcelist[MAX_SOURCES];
	for (sources = 0; sources < MAX_SOURCES; sources++) {
		alGenSources(1, &sourcelist[sources]);
		if (alGetError() != AL_NO_ERROR) {
			break;
		}
	}

	int clear;
	for (clear = 0; clear < sources; clear++) {
		if (alIsSource(sourcelist[clear])) {
			alDeleteSources(1, &sourcelist[clear]);
			error = alGetError();
			if (error != AL_NO_ERROR) {
				GfLogError("OpenAL: Failed to delete source #%d while probing sources"
						   " (Error %d from alDeleteSources).\n", clear, error);
			}
		} else {
			GfLogError("OpenAL: Unusable source #%d while probing sources"
					   " (alGenSources silently failed).\n", clear);
		}
	}

	OSI_MAX_SOURCES = sources;

	synth = NULL;
	void *paramHandle = GfParmReadFileLocal(SND_PARAM_FILE, GFPARM_RMODE_REREAD | GFPARM_RMODE_CREAT);
	if (!strcmp(GfParmGetStr(paramHandle, SND_SCT_SOUND, SND_ATT_ENGINE_SYNTH, "yes"), "yes")
		&& OSI_MAX_SOURCES > OSI_MIN_DYNAMIC_SOURCES + 30) {
		synth = new EngineSynth;
		OSI_MAX_SOURCES -= EngineSynth::NbVoices;
	}
	GfParmReleaseHandle(paramHandle);

	// Reserve three sources for music
    //OSI_MAX_SOURCES -= 3;

	OSI_MAX_STATIC_SOURCES = MAX(0, OSI_MAX_SOURCES - OSI_MIN_DYNAMIC_SOURCES);

	// Figure out the number of buffers.
	int buffers;
	ALuint bufferlist[MAX_SOURCES];
	for (buffers = 0; buffers < MAX_SOURCES; buffers++) {
		alGenBuffers(1, &bufferlist[buffers]);
		if (alGetError() != AL_NO_ERROR) {
			break;
		}
	}

	for (clear = 0; clear < buffers; clear++) {
		if (alIsBuffer(bufferlist[clear])) {
			alDeleteBuffers(1, &bufferlist[clear]);
			error = alGetError();
			if (error != AL_NO_ERROR) {
				GfLogError("OpenAL: Failed to delete buffer #%d while probing buffers"
						   " (Error %d from alDeleteBuffers).\n", clear, error);
			}
		} else {
			GfLogError("OpenAL: Unusable buffer #%d while probing buffers"
					   " (alGenBuffers silently failed).\n", clear);
		}
	}

	OSI_MAX_BUFFERS = buffers;

	if (output) {
		SDL_PauseAudioDevice(output, 0);
		GfLogInfo("OpenAL: stereo output through SDL (%s)\n", SDL_GetCurrentAudioDriver());
	} else
		GfLogInfo("OpenAL: drives the sound card by itself\n");
	GfLogInfo("OpenAL backend info:\n");
	GfLogInfo("  Vendor: %s\n", alGetString(AL_VENDOR));
	GfLogInfo("  Renderer: %s\n", alGetString(AL_RENDERER));
	GfLogInfo("  Version: %s\n", alGetString(AL_VERSION));
	GfLogInfo("  Available sources: %d%s\n", OSI_MAX_SOURCES, (sources >= MAX_SOURCES) ? " or more" : "");
	GfLogInfo("  Available buffers: %d%s\n", OSI_MAX_BUFFERS, (buffers >= MAX_SOURCES) ? " or more" : "");
	
	alDistanceModel ( AL_INVERSE_DISTANCE );
	error = alGetError();
	if (error != AL_NO_ERROR) {
		GfLogError("OpenAL: Error %d from alDistanceModel\n", error);
	}

	alDopplerFactor (1.0f);
	//alSpeedOfSound (SPEED_OF_SOUND); // not defined in linux yet.
	alDopplerVelocity (SPEED_OF_SOUND);
	error = alGetError();
	if (error != AL_NO_ERROR) {
		GfLogError("OpenAL: Error %d from alDopplerX\n", error);
	}


	alListenerfv(AL_POSITION, far_away );
	alListenerfv(AL_VELOCITY, zeroes );
	alListenerfv(AL_ORIENTATION, front );
	error = alGetError();
	if (error != AL_NO_ERROR) {
		GfLogError("OpenAL : Error %d from alListenerfv\n", error);
	}
	
	engpri = NULL;
	
	// initialise mappings
	grass.schar = &CarSoundData::grass;
	curb.schar = &CarSoundData::curb;
	dirt.schar = &CarSoundData::dirt;
	dirt_skid.schar = &CarSoundData::dirt_skid;
	snow.schar = &CarSoundData::snow;
	water.schar = &CarSoundData::water;
	waterIn.schar = &CarSoundData::waterIn;
	roof.schar = &CarSoundData::roof;
	road.schar = &CarSoundData::road;
	metal_skid.schar = &CarSoundData::drag_collision;
	backfire_loop.schar = &CarSoundData::engine_backfire;
	turbo.schar = &CarSoundData::turbo;
	electric.schar = &CarSoundData::electric;
	axle.schar = &CarSoundData::axle;

	n_static_sources_in_use = 0;
}

OpenalSoundInterface::~OpenalSoundInterface()
{
	delete synth;
	if (voice) {
		alSourceStop(voice);
		alSourcei(voice, AL_BUFFER, 0);
		alDeleteSources(1, &voice);
	}
	for (std::map<std::string, ALuint>::iterator it = spoken.begin(); it != spoken.end(); ++it) {
		if (it->second) {
			alDeleteBuffers(1, &it->second);
		}
	}
	delete sourcepool;
	for (unsigned int i=0; i<sound_list.size(); i++) {
		delete sound_list[i];
	}
	delete [] engpri;

if(originalcontext == NULL){
	// First: it calls OpenAL from its own thread.
	if (output)
		SDL_CloseAudioDevice(output);
	alcMakeContextCurrent(0);
	alcDestroyContext(cc);

	if (!alcCloseDevice(dev))
		GfLogError("Failed to close OpenAL device: %s\n", alcGetString(dev, alcGetError(dev)));
	}

	if (car_src) {
		delete [] car_src;
	}
}

void OpenalSoundInterface::setNCars(int n_cars)
{
	engpri = new SoundPri[n_cars];
	car_src = new SoundSource[n_cars];
}

Sound* OpenalSoundInterface::addSample (const char* filename, unsigned int flags, bool loop, bool static_pool)
{
	Sound* sound = new OpenalSound(filename, this, flags, loop, static_pool);
    sound->setVolume(1.0f); // Will be automatically scaled down by the global gain.
	sound_list.push_back(sound);
	return sound;
}
	
void OpenalSoundInterface::update(CarSoundData** car_sound_data, int n_cars, sgVec3 p_obs, sgVec3 u_obs, sgVec3 c_obs, sgVec3 a_obs)
{
	if(silent){
		return;
	}

	ALfloat listener_pos[3];
#ifdef USE_OPENAL_DOPPLER
	ALfloat listener_speed[3];
#endif
	ALfloat listener_orientation[6];
    static const ALfloat zeros[] = {0.0f, 0.0f, 0.0f};
	
	for (int i = 0; i<3; i++) {
		listener_pos[i] = p_obs[i];
#ifdef USE_OPENAL_DOPPLER
		listener_speed[i] = 0;// u_obs[i]; // TODO: Try restoring this, needed !
#endif
		listener_orientation[i] = c_obs[i];
		listener_orientation[i+3] = a_obs[i];
	}
	
	alListenerfv(AL_POSITION, listener_pos );
#ifdef USE_OPENAL_DOPPLER
	alListenerfv(AL_VELOCITY, listener_speed );
#else 
    alListenerfv(AL_VELOCITY, zeros);
#endif
	alListenerfv(AL_ORIENTATION, listener_orientation );
	alListenerf(AL_GAIN, getGlobalGain()); // Multiplier applied to the gain of each source

	for (int i = 0; i<n_cars; i++) {
		car_sound_data[i]->copyEngPri(engpri[i]);
		const int id = engpri[i].id;
		sgVec3 p;
		sgVec3 u;
		car_sound_data[id]->getCarPosition(p);
		car_sound_data[id]->getCarSpeed(u);
		car_src[id].setSource (p, u);
		car_src[id].setListener (p_obs, u_obs);
		car_src[id].update();
		engpri[id].a = car_src[id].a;
	}

	qsort((void*) engpri, n_cars, sizeof(SoundPri), &sortSndPriority);

	const int nsrc = MIN(sourcepool->getNbSources(), n_engine_sounds);

	updateSynth(car_sound_data, n_cars);

	// Reverse order is important to gain free sources from stopped engine sounds
	// before attempting to start new ones.
	for (int i = n_cars - 1; i >= 0; i--) {
		const int id = engpri[i].id;
		sgVec3 p;
		sgVec3 u;
		CarSoundData* sound_data = car_sound_data[id];
		sound_data->getCarPosition(p);
		sound_data->getCarSpeed(u);
		Sound* engine = sound_data->getEngineSound();
		engine->setSource(p, u);
#ifdef USE_OPENAL_DOPPLER
		engine->setPitch(sound_data->engine.f);
#else
		engine->setPitch(car_src[id].f*sound_data->engine.f);
#endif
		// For the moment, simulate LP filter by tweaking the volume (can't wait EXT_EFX !)
		//engine->setLPFilter(sound_data->engine.lp);
		engine->setVolume((tdble)(sound_data->throughBody() * sound_data->engine.a * exp(1.3*sound_data->engine.lp-1.3)));

		engine->update();
		if (i < nsrc && !(synth && synth->plays(id))) {
			engine->start();
		} else {
			engine->stop();
		}
	}
	
	float max_skid_vol[4] = {0.0f, 0.0f, 0.0f, 0.0f};
	int max_skid_id[4] = {0,0,0,0};
	for (int id = 0; id<n_cars; id++) {
		CarSoundData* sound_data = car_sound_data[id];
		for (int j=0; j<4; j++) {
			float skvol=sound_data->attenuation*sound_data->wheel[j].skid.a;
			if (skvol > max_skid_vol[j]) {
				max_skid_vol[j] = skvol;
				max_skid_id[j] = id;
			}
		}
	}

	for (int i = 0; i<4; i++) {
		int id = max_skid_id[i];
		WheelSoundData* sound_data = car_sound_data[id]->wheel;
		skid_sound[i]->setSource(sound_data[i].p, sound_data[i].u);
		skid_sound[i]->setVolume(car_sound_data[id]->throughBody() * sound_data[i].skid.a);
#ifdef USE_OPENAL_DOPPLER
        /// \note Why MIN() here?
		skid_sound[i]->setPitch (MIN(sound_data[i].skid.f, 1.0f));
#else
		float mod_f = car_src[id].f;
		skid_sound[i]->setPitch(sound_data[i].skid.f * mod_f);
#endif
		skid_sound[i]->update();
		if (sound_data[i].skid.a > VOLUME_CUTOFF) {
			skid_sound[i]->start();
		} else {
			skid_sound[i]->stop();
		}
	}

	float max_scrub_vol[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
	int max_scrub_id[4] = { 0,0,0,0 };
	for (int id = 0; id < n_cars; id++) {
		CarSoundData* sound_data = car_sound_data[id];
		for (int j = 0; j < 4; j++) {
			float skvol = sound_data->attenuation*sound_data->wheel[j].scrub.a;
			if (skvol > max_scrub_vol[j]) {
				max_scrub_vol[j] = skvol;
				max_scrub_id[j] = id;
			}
		}
	}

	for (int i = 0; i < 4; i++) {
		int id = max_scrub_id[i];
		WheelSoundData* sound_data = car_sound_data[id]->wheel;
		scrub_sound[i]->setSource(sound_data[i].p, sound_data[i].u);
		scrub_sound[i]->setVolume(car_sound_data[id]->throughBody() * sound_data[i].scrub.a);
#ifdef USE_OPENAL_DOPPLER
		/// \note Why MIN() here?
		scrub_sound[i]->setPitch(MIN(sound_data[i].scrub.f, 1.0f));
#else
		float mod_f = car_src[id].f;
		scrub_sound[i]->setPitch(sound_data[i].scrub.f * mod_f);
#endif
		scrub_sound[i]->update();
		if (sound_data[i].scrub.a > VOLUME_CUTOFF) {
			scrub_sound[i]->start();
		}
		else {
			scrub_sound[i]->stop();
		}
	}

	// other looping sounds
	road.snd = road_ride_sound;
	sortSingleQueue (car_sound_data, &road, n_cars);
	setMaxSoundCar (car_sound_data, &road);

	grass.snd = grass_ride_sound;
	sortSingleQueue (car_sound_data, &grass, n_cars);
	setMaxSoundCar (car_sound_data, &grass);

	curb.snd = curb_ride_sound;
	sortSingleQueue (car_sound_data, &curb, n_cars);
	setMaxSoundCar (car_sound_data, &curb);

	dirt.snd = dirt_ride_sound;
	sortSingleQueue(car_sound_data, &dirt, n_cars);
	setMaxSoundCar(car_sound_data, &dirt);

	dirt_skid.snd = dirt_skid_sound;
	sortSingleQueue(car_sound_data, &dirt_skid, n_cars);
	setMaxSoundCar(car_sound_data, &dirt_skid);

	snow.snd = snow_ride_sound;
	sortSingleQueue(car_sound_data, &snow, n_cars);
	setMaxSoundCar(car_sound_data, &snow);

	water.snd = water_sound;
	sortSingleQueue(car_sound_data, &water, n_cars);
	setMaxSoundCar(car_sound_data, &water);

	waterIn.snd = water_in_sound;
	sortSingleQueue(car_sound_data, &waterIn, n_cars);
	setMaxSoundCar(car_sound_data, &waterIn);

	roof.snd = roof_sound;
	sortSingleQueue(car_sound_data, &roof, n_cars);
	setMaxSoundCar(car_sound_data, &roof);

	metal_skid.snd = metal_skid_sound;
	sortSingleQueue (car_sound_data, &metal_skid, n_cars);
	setMaxSoundCar (car_sound_data, &metal_skid);

	backfire_loop.snd = backfire_loop_sound;
	sortSingleQueue (car_sound_data, &backfire_loop, n_cars);
	setMaxSoundCar (car_sound_data, &backfire_loop);

	turbo.snd = turbo_sound;
	sortSingleQueue (car_sound_data, &turbo, n_cars);
	setMaxSoundCar (car_sound_data, &turbo);

	electric.snd = electric_sound;
	sortSingleQueue (car_sound_data, &electric, n_cars);
	setMaxSoundCar (car_sound_data, &electric);

	axle.snd = axle_sound;
	sortSingleQueue (car_sound_data, &axle, n_cars);
	setMaxSoundCar (car_sound_data, &axle);

	// On-off sounds
	sgVec3 p, u;
	for (int id = 0; id<n_cars; id++) {
		const CarSoundData* sound_data = car_sound_data[id];
		if (sound_data->crash) {
			if (++curCrashSnd>=NB_CRASH_SOUND) {
				curCrashSnd = 0;
			}
			sound_data->getCarPosition(p);
			sound_data->getCarSpeed(u);
			crash_sound[curCrashSnd]->setSource (p, u);
			crash_sound[curCrashSnd]->setVolume (sound_data->throughBody()); // Will be automatically scaled down by the global gain.
			crash_sound[curCrashSnd]->setPitch (1.0f);
			crash_sound[curCrashSnd]->update();
			crash_sound[curCrashSnd]->start();
		}

		// Puddles: of the car that the camera follows, or of one that passes by
		for (int side = 0; side < 2; side++) {
			if (sound_data->splash[side] > 0.0f && (id == sound_data->listener_car || sound_data->attenuation > 0.05f)) {
				sound_data->getCarPosition(p);
				sound_data->getCarSpeed(u);
				splash_sound[side]->setSource (p, u);
				splash_sound[side]->setVolume (sound_data->throughBody() * 0.45f * sound_data->splash[side]);
				splash_sound[side]->setPitch (0.80f + 0.35f * (rand() % 100) / 100.0f);
				splash_sound[side]->update();
				splash_sound[side]->start();
			}
		}

		if (sound_data->bang) {
			sound_data->getCarPosition(p);
			sound_data->getCarSpeed(u);
			bang_sound->setSource (p, u);
			bang_sound->setVolume (sound_data->throughBody()); // Will be automatically scaled down by the global gain.
			bang_sound->setPitch (1.0f);
			bang_sound->update();
			bang_sound->start();
		}

		if (sound_data->bottom_crash) {
			sound_data->getCarPosition(p);
			sound_data->getCarSpeed(u);
			bottom_crash_sound->setSource (p, u);
			bottom_crash_sound->setVolume (sound_data->throughBody()); // Will be automatically scaled down by the global gain.
			bottom_crash_sound->setPitch (1.0f);
			bottom_crash_sound->update();
			bottom_crash_sound->start();
		}

		// The engine computes the noise of a quick gear change by itself: once is enough.
		Sound* pop = sound_data->own_backfire ? sound_data->own_backfire : backfire_sound;
		if (sound_data->backfire_pop > 0.0f && pop && !(sound_data->gear_changing && synth && synth->cracks(id))) {
			sound_data->getCarPosition(p);
			sound_data->getCarSpeed(u);
			pop->setSource (p, u);
			pop->setVolume (sound_data->throughBody() * sound_data->backfire_volume * (0.08f + 0.92f * sound_data->backfire_pop));
			// Never twice the same, and lower when it is stronger
			pop->setPitch (1.15f - 0.45f * sound_data->backfire_pop + 0.1f * (rand() % 100) / 100.0f);
			pop->update();
			pop->start();
		}

		Sound* change = sound_data->own_gear_change ? sound_data->own_gear_change : gear_change_sound;
		if (sound_data->gear_changing && (sound_data->own_gear_change || !(synth && synth->plays(id)))) {
			sound_data->getCarPosition(p);
			sound_data->getCarSpeed(u);
			change->setSource (p, u);
			change->setReferenceDistance (1.0f);
			change->setVolume (sound_data->throughBody() * sound_data->gear_change_volume); // Will be automatically scaled down by the global gain.
			change->setPitch (1.0f);
			change->update();
			change->start();
		}
	}
}

void OpenalSoundInterface::addEngine(int car, const char *carName, void *carHandle, void *soundFile)
{
	if (synth) {
		synth->addCar(car, carName, carHandle, soundFile);
	}
}

/// Choose the cars whose engine is simulated: the closest ones.
void OpenalSoundInterface::updateSynth(CarSoundData** car_sound_data, int n_cars)
{
	if (!synth) {
		return;
	}

	std::vector<std::pair<float, int> > closest;
	std::vector<SynthInput> inputs(n_cars);
	const int followedCar = n_cars > 0 ? car_sound_data[0]->listener_car : -1;
	bool followed = false;

	for (int id = 0; id < n_cars; id++) {
		SynthInput &in = inputs[id];
		const CarSoundData* data = car_sound_data[id];

		in = data->synth;
		in.pitch = car_src[id].f;
		in.gain = 0.9f; // leaves room for the tyres and the other cars

		// The car the camera follows always comes first, even if another one is closer to the
		// camera: that one took its place, and the engine of the player was not heard any more.
		if (in.on && id == followedCar && data->cameraDistance < 15.0f) {
			closest.push_back(std::make_pair(-1.0f, id));
			followed = true;
		} else if (in.on && data->cameraDistance < 250.0f) {
			// Favour those already heard, not to swap them all the time
			closest.push_back(std::make_pair(data->cameraDistance * (synth->plays(id) ? 0.8f : 1.0f), id));
		}
	}

	std::sort(closest.begin(), closest.end());

	std::vector<int> cars;
	for (size_t i = 0; i < closest.size() && i < (size_t)EngineSynth::NbVoices; i++) {
		cars.push_back(closest[i].second);
	}

	// Cameras which follow a car stay within a few metres of it
	if (followedCar < 0) {
		followed = !cars.empty() && car_sound_data[cars[0]]->cameraDistance < 9.0f;
	}
	synth->update(cars, inputs, followed);
}

void OpenalSoundInterface::initSharedSourcePool(void)
{
	const int nbdynsources = OSI_MAX_SOURCES - n_static_sources_in_use;
	sourcepool = new SharedSourcePool(nbdynsources);
	GfLogInfo("  Static sources : %d\n", n_static_sources_in_use);
	GfLogInfo("  Dynamic sources: %d\n", sourcepool->getNbSources());
}

bool OpenalSoundInterface::getStaticSource(ALuint *source)
{
	// Do we have a source left for static assigned sources?
	if (n_static_sources_in_use < OSI_MAX_STATIC_SOURCES - 1) {
		alGenSources (1, source);
		int error = alGetError();
		if (error != AL_NO_ERROR) {
			return false;
		} else {
			n_static_sources_in_use++;
			return true;
		}
	} else {
		return false;
	}
}

void OpenalSoundInterface::setMaxSoundCar(CarSoundData** car_sound_data, QueueSoundMap* smap)
{
	int id = smap->id;
	float max_vol = smap->max_vol;
	QSoundChar CarSoundData::*p2schar = smap->schar;
	QSoundChar* schar = &(car_sound_data[id]->*p2schar);
	Sound* snd = smap->snd;

	sgVec3 p;
	sgVec3 u = {0.0f, 0.0f, 0.0f};

	car_sound_data[id]->getCarPosition(p);
#ifdef USE_OPENAL_DOPPLER
	car_sound_data[id]->getCarSpeed(u);
#endif
	snd->setSource (p, u);
	snd->setVolume (car_sound_data[id]->throughBody() * schar->a);
#ifdef USE_OPENAL_DOPPLER
	snd->setPitch (schar->f);
#else
	snd->setPitch (schar->f * car_src[id].f);
#endif
	snd->update();
	if (max_vol > VOLUME_CUTOFF) {
		snd->start();
	} else {
		snd->stop();
	}
}

SharedSourcePool* OpenalSoundInterface::getSourcePool(void)
{
	return sourcepool;
}

/// The co-driver, heard in the helmet: in the middle, whatever the view.
void OpenalSoundInterface::say(const char *names, float volume)
{
	if (silent || volume <= 0.0f) {
		return;
	}
	if (!voice) {
		// Made when the race is loaded, or at the first word
		alGenSources(1, &voice);
		if (alGetError() != AL_NO_ERROR || !voice) {
			voice = 0;
			return;
		}
		alSourcei(voice, AL_SOURCE_RELATIVE, AL_TRUE);
		alSource3f(voice, AL_POSITION, 0.0f, 0.0f, 0.0f);
		alSourcef(voice, AL_ROLLOFF_FACTOR, 0.0f);
	}

	ALint done = 0, state = 0;

	alGetSourcei(voice, AL_BUFFERS_PROCESSED, &done);
	while (done-- > 0) {
		ALuint old = 0;
		alSourceUnqueueBuffers(voice, 1, &old);
	}

	std::istringstream list(names);
	std::string name;

	while (list >> name) {
		std::map<std::string, ALuint>::iterator it = spoken.find(name);

		if (it == spoken.end()) {
			SDL_AudioSpec spec;
			Uint8 *data = NULL;
			Uint32 size = 0;
			ALuint buffer = 0;
			const std::string path = std::string(GfDataDir()) + "data/sound/copilote/" + name + ".wav";

			if (SDL_LoadWAV(path.c_str(), &spec, &data, &size)) {
				if (spec.format == AUDIO_S16LSB && spec.channels == 1) {
					alGenBuffers(1, &buffer);
					alBufferData(buffer, AL_FORMAT_MONO16, data, size, spec.freq);
				}
				SDL_FreeWAV(data);
			}
			if (!buffer) {
				GfLogError("No voice: %s\n", path.c_str());
			}
			it = spoken.insert(std::make_pair(name, buffer)).first;
		}
		if (it->second) {
			alSourceQueueBuffers(voice, 1, &it->second);
		}
	}
	alSourcef(voice, AL_GAIN, MIN(1.0f, 0.85f * volume));
	alGetSourcei(voice, AL_SOURCE_STATE, &state);
	if (state != AL_PLAYING) {
		alSourcePlay(voice);
	}
	alGetError();
}

bool OpenalSoundInterface::speaking() const
{
	ALint state = 0;

	if (voice) {
		alGetSourcei(voice, AL_SOURCE_STATE, &state);
	}
	return state == AL_PLAYING;
}

void OpenalSoundInterface::mute(bool bOn)
{
	SoundInterface::mute(bOn);

	if (bOn && voice) {
		alSourceStop(voice);
	}

	if (synth) {
		synth->mute(bOn);
	}

	if(bOn){
		for (unsigned int i=0; i<sound_list.size(); i++) {
			sound_list[i]->pause();
		}
	}
	else{

		for (unsigned int i=0; i<sound_list.size(); i++) {
			sound_list[i]->resume();
		}
	}
}
