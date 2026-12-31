/***************************************************************************

    file                 : snddefault.cpp
    created              : Thu Aug 17 23:19:19 CEST 2000
    copyright            : (C) 2000 by Eric Espie
    email                : torcs@free.fr

 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include "snddefault.h"
#include "grsound.h"

// The SndDefault singleton.
SndDefault* SndDefault::_pSelf = 0;

int openGfModule(const char* pszShLibName, void* hShLibHandle)
{
	// Instanciate the (only) module instance.
	SndDefault::_pSelf = new SndDefault(pszShLibName, hShLibHandle);

	// Register it to the GfModule module manager if OK.
	if (SndDefault::_pSelf)
		GfModule::register_(SndDefault::_pSelf);

	// Report about success or error.
	return SndDefault::_pSelf ? 0 : 1;
}

int closeGfModule()
{
	// Unregister it from the GfModule module manager.
	if (SndDefault::_pSelf)
		SndDefault::unregister(SndDefault::_pSelf);

	// Delete the (only) module instance.
	delete SndDefault::_pSelf;
	SndDefault::_pSelf = 0;

	// Report about success or error.
	return 0;
}

SndDefault& SndDefault::self()
{
	// Pre-condition : 1 successfull openGfModule call.
	return *_pSelf;
}

SndDefault::SndDefault(const std::string& strShLibName, void* hShLibHandle)
: GfModule(strShLibName, hShLibHandle)
{
}

SndDefault::~SndDefault()
{
	// Terminate the PLib SSG layer.
	//delete _pDefaultSSGLoaderOptions;
}

// Implementation of ISoundEngine ****************************************

void SndDefault::init(Situation* s){
    grInitSound(s,s->_ncars);
}
void SndDefault::shutdown(){
    grShutdownSound();
}
void SndDefault::refresh(Situation *s, Camera	*camera){
    grRefreshSound(s, camera);
}

void SndDefault::mute(bool bOn)
{
	::grMuteSound(bOn);
}
float SndDefault::getVolume() const
{
	return grGetVolume();
}
float SndDefault::getLevel() const
{
	return grGetLevel();
}
void SndDefault::setVolume(float vol)
{
	::grSetVolume(vol);
}

// Windows keeps a volume for each program (volume mixer), apart from the main one.
#ifdef _WIN32
#include <windows.h>
#include <initguid.h>
#include <mmdeviceapi.h>
#include <audiopolicy.h>

// value < 0: only read. Returns the volume, 0 if muted, or -1.
static float mixerVolume(float value)
{
	const HRESULT init = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
	IMMDeviceEnumerator *devices = NULL;
	IMMDevice *device = NULL;
	IAudioSessionManager *manager = NULL;
	ISimpleAudioVolume *volume = NULL;
	float result = -1.0f;

	if (SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), NULL, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), (void **)&devices))
		&& SUCCEEDED(devices->GetDefaultAudioEndpoint(eRender, eConsole, &device))
		&& SUCCEEDED(device->Activate(__uuidof(IAudioSessionManager), CLSCTX_ALL, NULL, (void **)&manager))
		&& SUCCEEDED(manager->GetSimpleAudioVolume(NULL, FALSE, &volume)))
	{
		BOOL mute = FALSE;

		if (value >= 0.0f)
		{
			volume->SetMasterVolume(value > 1.0f ? 1.0f : value, NULL);
			volume->SetMute(FALSE, NULL);
		}
		if (FAILED(volume->GetMasterVolume(&result)))
			result = -1.0f;
		else if (SUCCEEDED(volume->GetMute(&mute)) && mute)
			result = 0.0f;
	}

	if (volume)
		volume->Release();
	if (manager)
		manager->Release();
	if (device)
		device->Release();
	if (devices)
		devices->Release();
	if (SUCCEEDED(init))
		CoUninitialize();

	return result;
}
#else
static float mixerVolume(float)
{
	return -1.0f;
}
#endif

float SndDefault::getSystemVolume() const
{
	return mixerVolume(-1.0f);
}

void SndDefault::setSystemVolume(float vol)
{
	mixerVolume(vol < 0.0f ? 0.0f : vol);
}
