#ifndef __forcefeedback_h__
#define __forcefeedback_h__
/***************************************************************************
                    forcefeedback.h -- Interface file for The Gaming Framework
                             -------------------
    created              : 06/03/2015
    copyright            : (C) 2015 by MadBad
    email                : madbad82@gmail.com
***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

/** @file
        The Gaming Framework API (client part).
    @author     <a href=mailto:madbad82@gmail.com>MadBad</a>
*/
/*to be checked*/
#include <map>
#include <vector>
#include <string>
#include <car.h> //tCarElt
#include <raceman.h> //tSituation
#include "ffbengine.h"

// DLL exported symbols declarator for Windows.
#ifdef _WIN32
# ifdef TGFCLIENT_DLL
#  define TGFCLIENT_API __declspec(dllexport)
# else
#  define TGFCLIENT_API __declspec(dllimport)
# endif
#else
# define TGFCLIENT_API
#endif


class TGFCLIENT_API ForceFeedbackManager {

	public:
		void readConfiguration(const std::string &carName);
		void saveConfiguration();
		// Must be called after every physics step. index is the joystick.
		// beyond is how far the wheel is turned beyond the lock of the car (rad).
		void physicsStep(tCarElt* car, float dt, int index, float beyond = 0.0f);
		// Rotation of the wheel from lock to lock, as set in its driver (rad).
		// 0 when the steering must not be matched to the one of the car.
		float wheelRotation() const;
		// Release the wheel. The force comes back progressively.
		void stop(tCarElt* car, int index);
		bool initialized;
		int force;
		int reversed;
		std::vector<std::string> effects;
		std::map< std::string, std::map<std::string, int> > effectsConfig;
		std::map< std::string, std::map<std::string, int> > effectsConfigDefault;
		std::string carName;

		//constructor
		ForceFeedbackManager();

		//destructor
		~ForceFeedbackManager();


	private:
		//std::vector<std::string> msglist;
		void readConfigurationFromFileSection(const std::string &configFileUrl, const std::string &effectsSectionPath);

		int getValue(const char *effect, const char *param, int defaultValue) const;
		float getLevel(const char *effect, const char *param, int defaultValue) const;
		void updateSettings(tCarElt* car, int index);

		struct CarState {
			FfbEngine engine;
			FfbSettings settings;
			int rate; // Hz
			int index;
			int gear, damage;
			bool configured;
			bool enabled;
			CarState() : rate(200), index(-1), gear(0), damage(1 << 30), configured(false), enabled(true) {}
		};

		// Keep last: other modules access the public members above.
		std::map<int, CarState> states;
};
#endif // __forcefeedback_h__
