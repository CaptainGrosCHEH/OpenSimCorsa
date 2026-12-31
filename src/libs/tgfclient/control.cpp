/***************************************************************************

    file        : control.cpp
    created     : Thu Mar  6 22:01:33 CET 2003
    copyright   : (C) 2003 by Eric Espie
    email       : eric.espie@torcs.org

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
    		Human control (joystick, mouse and keyboard).
    @author	<a href=mailto:eric.espie@torcs.org>Eric Espie</a>
    @ingroup	ctrl
*/

#include <portability.h>

#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <vector>

#include "tgfclient.h"
#include "SDL_haptic.h"


static const char *GfJoyBtn[] = {
"BTN1-0","BTN2-0","BTN3-0","BTN4-0","BTN5-0","BTN6-0","BTN7-0","BTN8-0","BTN9-0","BTN10-0","BTN11-0","BTN12-0","BTN13-0","BTN14-0","BTN15-0","BTN16-0",
"BTN17-0","BTN18-0","BTN19-0","BTN20-0","BTN21-0","BTN22-0","BTN23-0","BTN24-0","BTN25-0","BTN26-0","BTN27-0","BTN28-0","BTN29-0","BTN30-0","BTN31-0","BTN32-0",
"BTN1-1","BTN2-1","BTN3-1","BTN4-1","BTN5-1","BTN6-1","BTN7-1","BTN8-1","BTN9-1","BTN10-1","BTN11-1","BTN12-1","BTN13-1","BTN14-1","BTN15-1","BTN16-1",
"BTN17-1","BTN18-1","BTN19-1","BTN20-1","BTN21-1","BTN22-1","BTN23-1","BTN24-1","BTN25-1","BTN26-1","BTN27-1","BTN28-1","BTN29-1","BTN30-1","BTN31-1","BTN32-1",
"BTN1-2","BTN2-2","BTN3-2","BTN4-2","BTN5-2","BTN6-2","BTN7-2","BTN8-2","BTN9-2","BTN10-2","BTN11-2","BTN12-2","BTN13-2","BTN14-2","BTN15-2","BTN16-2",
"BTN17-2","BTN18-2","BTN19-2","BTN20-2","BTN21-2","BTN22-2","BTN23-2","BTN24-2","BTN25-2","BTN26-2","BTN27-2","BTN28-2","BTN29-2","BTN30-2","BTN31-2","BTN32-2",
"BTN1-3","BTN2-3","BTN3-3","BTN4-3","BTN5-3","BTN6-3","BTN7-3","BTN8-3","BTN9-3","BTN10-3","BTN11-3","BTN12-3","BTN13-3","BTN14-3","BTN15-3","BTN16-3",
"BTN17-3","BTN18-3","BTN19-3","BTN20-3","BTN21-3","BTN22-3","BTN23-3","BTN24-3","BTN25-3","BTN26-3","BTN27-3","BTN28-3","BTN29-3","BTN30-3","BTN31-3","BTN32-3",
"BTN1-4","BTN2-4","BTN3-4","BTN4-4","BTN5-4","BTN6-4","BTN7-4","BTN8-4","BTN9-4","BTN10-4","BTN11-4","BTN12-4","BTN13-4","BTN14-4","BTN15-4","BTN16-4",
"BTN17-4","BTN18-4","BTN19-4","BTN20-4","BTN21-4","BTN22-4","BTN23-4","BTN24-4","BTN25-4","BTN26-4","BTN27-4","BTN28-4","BTN29-4","BTN30-4","BTN31-4","BTN32-4",
"BTN1-5","BTN2-5","BTN3-5","BTN4-5","BTN5-5","BTN6-5","BTN7-5","BTN8-5","BTN9-5","BTN10-5","BTN11-5","BTN12-5","BTN13-5","BTN14-5","BTN15-5","BTN16-5",
"BTN17-5","BTN18-5","BTN19-5","BTN20-5","BTN21-5","BTN22-5","BTN23-5","BTN24-5","BTN25-5","BTN26-5","BTN27-5","BTN28-5","BTN29-5","BTN30-5","BTN31-5","BTN32-5",
"BTN1-6","BTN2-6","BTN3-6","BTN4-6","BTN5-6","BTN6-6","BTN7-6","BTN8-6","BTN9-6","BTN10-6","BTN11-6","BTN12-6","BTN13-6","BTN14-6","BTN15-6","BTN16-6",
"BTN17-6","BTN18-6","BTN19-6","BTN20-6","BTN21-6","BTN22-6","BTN23-6","BTN24-6","BTN25-6","BTN26-6","BTN27-6","BTN28-6","BTN29-6","BTN30-6","BTN31-6","BTN32-6",
"BTN1-7","BTN2-7","BTN3-7","BTN4-7","BTN5-7","BTN6-7","BTN7-7","BTN8-7","BTN9-7","BTN10-7","BTN11-7","BTN12-7","BTN13-7","BTN14-7","BTN15-7","BTN16-7",
"BTN17-7","BTN18-7","BTN19-7","BTN20-7","BTN21-7","BTN22-7","BTN23-7","BTN24-7","BTN25-7","BTN26-7","BTN27-7","BTN28-7","BTN29-7","BTN30-7","BTN31-7","BTN32-7"
};

static const char *GfJoyAxis[] = {
    "AXIS0-0", "AXIS1-0", "AXIS2-0", "AXIS3-0", "AXIS4-0", "AXIS5-0", "AXIS6-0", "AXIS7-0", "AXIS8-0", "AXIS9-0", "AXIS10-0", "AXIS11-0",
    "AXIS0-1", "AXIS1-1", "AXIS2-1", "AXIS3-1", "AXIS4-1", "AXIS5-1", "AXIS6-1", "AXIS7-1", "AXIS8-1", "AXIS9-1", "AXIS10-1", "AXIS11-1",
    "AXIS0-2", "AXIS1-2", "AXIS2-2", "AXIS3-2", "AXIS4-2", "AXIS5-2", "AXIS6-2", "AXIS7-2", "AXIS8-2", "AXIS9-2", "AXIS10-2", "AXIS11-2",
    "AXIS0-3", "AXIS1-3", "AXIS2-3", "AXIS3-3", "AXIS4-3", "AXIS5-3", "AXIS6-3", "AXIS7-3", "AXIS8-3", "AXIS9-3", "AXIS10-3", "AXIS11-3",
    "AXIS0-4", "AXIS1-4", "AXIS2-4", "AXIS3-4", "AXIS4-4", "AXIS5-4", "AXIS6-4", "AXIS7-4", "AXIS8-4", "AXIS9-4", "AXIS10-4", "AXIS11-4",
    "AXIS0-5", "AXIS1-5", "AXIS2-5", "AXIS3-5", "AXIS4-5", "AXIS5-5", "AXIS6-5", "AXIS7-5", "AXIS8-5", "AXIS9-5", "AXIS10-5", "AXIS11-5",
    "AXIS0-6", "AXIS1-6", "AXIS2-6", "AXIS3-6", "AXIS4-6", "AXIS5-6", "AXIS6-6", "AXIS7-6", "AXIS8-6", "AXIS9-6", "AXIS10-6", "AXIS11-6",
    "AXIS0-7", "AXIS1-7", "AXIS2-7", "AXIS3-7", "AXIS4-7", "AXIS5-7", "AXIS6-7", "AXIS7-7", "AXIS8-7", "AXIS9-7", "AXIS10-7", "AXIS11-7"
};

static const char *GfJoyAtob[] = {
    "ATOB0-0", "ATOB1-0", "ATOB2-0", "ATOB3-0", "ATOB4-0", "ATOB5-0", "ATOB6-0", "ATOB7-0", "ATOB8-0", "ATOB9-0", "ATOB10-0", "ATOB11-0",
    "ATOB0-1", "ATOB1-1", "ATOB2-1", "ATOB3-1", "ATOB4-1", "ATOB5-1", "ATOB6-1", "ATOB7-1", "ATOB8-1", "ATOB9-1", "ATOB10-1", "ATOB11-1",
    "ATOB0-2", "ATOB1-2", "ATOB2-2", "ATOB3-2", "ATOB4-2", "ATOB5-2", "ATOB6-2", "ATOB7-2", "ATOB8-2", "ATOB9-2", "ATOB10-2", "ATOB11-2",
    "ATOB0-3", "ATOB1-3", "ATOB2-3", "ATOB3-3", "ATOB4-3", "ATOB5-3", "ATOB6-3", "ATOB7-3", "ATOB8-3", "ATOB9-3", "ATOB10-3", "ATOB11-3",
    "ATOB0-4", "ATOB1-4", "ATOB2-4", "ATOB3-4", "ATOB4-4", "ATOB5-4", "ATOB6-4", "ATOB7-4", "ATOB8-4", "ATOB9-4", "ATOB10-4", "ATOB11-4",
    "ATOB0-5", "ATOB1-5", "ATOB2-5", "ATOB3-5", "ATOB4-5", "ATOB5-5", "ATOB6-5", "ATOB7-5", "ATOB8-5", "ATOB9-5", "ATOB10-5", "ATOB11-5",
    "ATOB0-6", "ATOB1-6", "ATOB2-6", "ATOB3-6", "ATOB4-6", "ATOB5-6", "ATOB6-6", "ATOB7-6", "ATOB8-6", "ATOB9-6", "ATOB10-6", "ATOB11-6",
    "ATOB0-7", "ATOB1-7", "ATOB2-7", "ATOB3-7", "ATOB4-7", "ATOB5-7", "ATOB6-7", "ATOB7-7", "ATOB8-7", "ATOB9-7", "ATOB10-7", "ATOB11-7"
};

static const char *GfMouseBtn[] = {"MOUSE_LEFT_BTN", "MOUSE_MIDDLE_BTN", "MOUSE_RIGHT_BTN", "MOUSE_X1", "MOUSE_X2"};

static const char *GfMouseAxis[] = {"MOUSE_LEFT", "MOUSE_RIGHT", "MOUSE_UP", "MOUSE_DOWN"};

typedef struct
{
    const char	*descr;
    int		val;
} tgfKeyBinding;

static tgfKeyBinding GfKey[] = {
    {"Backspace", GFUIK_BACKSPACE},
    {"Tab",		GFUIK_TAB},
    {"Enter",	GFUIK_RETURN},
    {"Escape",	GFUIK_ESCAPE},
    {"Space",	GFUIK_SPACE},
    {"F1",		GFUIK_F1},
    {"F2",		GFUIK_F2},
    {"F3",		GFUIK_F3},
    {"F4",		GFUIK_F4},
    {"F5",		GFUIK_F5},
    {"F6",		GFUIK_F6},
    {"F7",		GFUIK_F7},
    {"F8",		GFUIK_F8},
    {"F9",		GFUIK_F9},
    {"F10",		GFUIK_F10},
    {"F11",		GFUIK_F11},
    {"F12",		GFUIK_F12},
    {"Left Arrow",	GFUIK_LEFT},
    {"Up Arrow",	GFUIK_UP},
    {"Right Arrow",	GFUIK_RIGHT},
    {"Down Arrow",	GFUIK_DOWN},
    {"Page Up",		GFUIK_PAGEUP},
    {"Page Down",	GFUIK_PAGEDOWN},
    {"Home",		GFUIK_HOME},
    {"End",		GFUIK_END},
    {"Insert",		GFUIK_INSERT}
//    {"Delele",		GFUIK_DEL}
};

static int gfmaxJoyButton	= sizeof(GfJoyBtn)	/ sizeof(GfJoyBtn[0]);
static int gfmaxJoyAxis		= sizeof(GfJoyAxis)	/ sizeof(GfJoyAxis[0]);
static int gfmaxJoyAtob		= sizeof(GfJoyAtob)	/ sizeof(GfJoyAtob[0]);
static int gfmaxMouseButton	= sizeof(GfMouseBtn)	/ sizeof(GfMouseBtn[0]);
static int gfmaxMouseAxis	= sizeof(GfMouseAxis)	/ sizeof(GfMouseAxis[0]);
static int gfmaxKey		= sizeof(GfKey)		/ sizeof(GfKey[0]);

static int gfctrlJoyPresent = GFCTRL_JOY_UNTESTED;


static SDL_Joystick *Joysticks[GFCTRL_JOY_NUMBER] = {NULL};
static tCtrlJoyInfo *joyInfoCopy = NULL;
//static tCtrlJoyInfo joyInfo;
static SDL_Haptic *Haptics[GFCTRL_JOY_NUMBER] = {NULL};
static SDL_HapticEffect cfx[GFCTRL_JOY_NUMBER];
static std::string hapticErrors[GFCTRL_JOY_NUMBER]; // why force feedback is not available
static unsigned int 	rfx_timeout[GFCTRL_JOY_NUMBER];
static int id[GFCTRL_JOY_NUMBER];
static std::string names[GFCTRL_JOY_NUMBER];


/** Get a control reference by its name
    @ingroup	ctrl
    @param	name	name of the control
    @return	pointer on a static structure tCtrlRef
    @see	tCtrlRef
*/
tCtrlRef *
GfctrlGetRefByName(const char *name)
{
    static tCtrlRef	ref;
    int 		i;

    if (!name || !strlen(name)) {
	ref.index = -1;
	ref.type = GFCTRL_TYPE_NOT_AFFECTED;
	return &ref;
    }
    if (strcmp("---", name) == 0) {
	ref.index = -1;
	ref.type = GFCTRL_TYPE_NOT_AFFECTED;
	return &ref;
    }
    for (i = 0; i < gfmaxJoyButton; i++) {
	if (strcmp(name, GfJoyBtn[i]) == 0) {
	    ref.index = i;
	    ref.type = GFCTRL_TYPE_JOY_BUT;
	    return &ref;
	}
    }
    for (i = 0; i < gfmaxJoyAxis; i++) {
	if (strcmp(name, GfJoyAxis[i]) == 0) {
	    ref.index = i;
	    ref.type = GFCTRL_TYPE_JOY_AXIS;
	    return &ref;
	}
    }
    for (i = 0; i < gfmaxJoyAtob; i++) {
	if (strcmp(name, GfJoyAtob[i]) == 0) {
	    ref.index = i;
	    ref.type = GFCTRL_TYPE_JOY_ATOB;
	    return &ref;
	}
    }
    // The mouse does not drive. Settings which still name it, like the default ones, get
    // the arrows of the keyboard to steer, and nothing else.
    for (i = 0; i < gfmaxMouseButton; i++) {
	if (strcmp(name, GfMouseBtn[i]) == 0) {
	    ref.index = -1;
	    ref.type = GFCTRL_TYPE_NOT_AFFECTED;
	    return &ref;
	}
    }
    for (i = 0; i < gfmaxMouseAxis; i++) {
	if (strcmp(name, GfMouseAxis[i]) == 0) {
	    ref.index = i == 0 ? GFUIK_LEFT : i == 1 ? GFUIK_RIGHT : -1;
	    ref.type = i < 2 ? GFCTRL_TYPE_KEYBOARD : GFCTRL_TYPE_NOT_AFFECTED;
	    return &ref;
	}
    }
    for (i = 0; i < gfmaxKey; i++) {
	if (strcmp(name, GfKey[i].descr) == 0) {
	    ref.index = GfKey[i].val;
	    ref.type = GFCTRL_TYPE_KEYBOARD;
	    return &ref;
	}
    }
    ref.index = name[0];
    ref.type = GFCTRL_TYPE_KEYBOARD;
    return &ref;
}

/** Get a control name by its reference
    @ingroup	ctrl
    @param	type	type of control
    @param	index	reference index
    @return	pointer on a static structure tCtrlRef
*/
const char *
GfctrlGetNameByRef(int type, int index)
{
    static char buf[4];
    int i;

    switch (type) {
    case GFCTRL_TYPE_NOT_AFFECTED:
	return NULL;
    case GFCTRL_TYPE_JOY_BUT:
	if (index < gfmaxJoyButton) {
	    return GfJoyBtn[index];
	} else {
	    return NULL;
	}
	break;
    case GFCTRL_TYPE_JOY_AXIS:
	if (index < gfmaxJoyAxis) {
	    return GfJoyAxis[index];
	} else {
	    return NULL;
	}
	break;
    case GFCTRL_TYPE_JOY_ATOB:
	if (index < gfmaxJoyAtob) {
	    return GfJoyAtob[index];
	} else {
	    return NULL;
	}
	break;
    case GFCTRL_TYPE_MOUSE_BUT:
	if (index < gfmaxMouseButton) {
	    return GfMouseBtn[index];
	} else {
	    return NULL;
	}
	break;
    case GFCTRL_TYPE_MOUSE_AXIS:
	if (index < gfmaxMouseAxis) {
	    return GfMouseAxis[index];
	} else {
	    return NULL;
	}
	break;
    case GFCTRL_TYPE_KEYBOARD:
	for (i = 0; i < gfmaxKey; i++) {
	    if (index == GfKey[i].val) {
		return GfKey[i].descr;
	    }
	}
	if(index > 0 && index < 128 && isprint(index & 0x7F)) {
		snprintf(buf, sizeof(buf), "%c", index & 0x7F);
		return buf;
	}
	return NULL;
	break;
    default:
	break;
    }
    return NULL;
}

std::string &GfctrlJoyName(int joy)
{
    static std::string empty;

    if (joy < 0 || joy >= GFCTRL_JOY_NUMBER)
        return empty;

    return names[joy];
}

// Open the force feedback part of a joystick.
static SDL_Haptic *
gfctrlHapticOpen(int index)
{
    SDL_ClearError();

    SDL_Haptic *haptic = SDL_HapticOpenFromJoystick(Joysticks[index]);

    hapticErrors[index] = haptic ? "" : SDL_GetError();

    // Some drivers expose it as another device with the same name
    for (int i = 0; !haptic && i < SDL_NumHaptics(); i++)
    {
        const char *name = SDL_HapticName(i);

        if (name && names[index] == name && !SDL_HapticOpened(i))
            haptic = SDL_HapticOpen(i);
    }

    return haptic;
}

// The system may number the devices differently each time they are plugged in, or the
// computer started. Settings only know them by number (AXIS0-1 is axis 0 of device 1): so
// each device is given a number the first time it is seen, and keeps it.
static const char *const JoySlotsFile = "config/joysticks.xml";

static std::string
gfctrlDeviceId(int device)
{
    const char *name = SDL_JoystickNameForIndex(device);
    char id[256];

    snprintf(id, sizeof(id), "%04x:%04x %s", SDL_JoystickGetDeviceVendor(device),
             SDL_JoystickGetDeviceProduct(device), name ? name : "");

    // This goes to an XML file
    for (char *c = id; *c; c++)
        if ((unsigned char)*c < 32 || strchr("<>&\"'", *c))
            *c = ' ';

    return id;
}

// Fill 'devices' with the device of each number, -1 if it is not connected.
// Returns how many numbers are in use.
static int
gfctrlJoySlots(int nbDevices, int *devices)
{
    std::string known[GFCTRL_JOY_NUMBER];
    std::vector<int> remaining;
    char path[32];
    bool changed = false;
    int used = 0;

    void *params = GfParmReadFileLocal(JoySlotsFile, GFPARM_RMODE_REREAD | GFPARM_RMODE_CREAT);

    for (int i = 0; i < GFCTRL_JOY_NUMBER; i++)
    {
        devices[i] = -1;
        snprintf(path, sizeof(path), "Devices/%d", i + 1);
        if (params)
            known[i] = GfParmGetStr(params, path, "id", "");
    }

    // Same devices as before. Twins are told apart by their order only.
    for (int d = 0; d < nbDevices; d++)
    {
        const std::string id = gfctrlDeviceId(d);
        int slot = 0;

        while (slot < GFCTRL_JOY_NUMBER && (devices[slot] >= 0 || known[slot] != id))
            slot++;

        if (slot < GFCTRL_JOY_NUMBER)
            devices[slot] = d;
        else
            remaining.push_back(d);
    }

    // New ones: a number which was never used, else the one of an absent device
    for (size_t k = 0; k < remaining.size(); k++)
    {
        int slot = 0;

        while (slot < GFCTRL_JOY_NUMBER && !known[slot].empty())
            slot++;

        if (slot >= GFCTRL_JOY_NUMBER)
            for (slot = 0; slot < GFCTRL_JOY_NUMBER && devices[slot] >= 0; slot++) {}

        if (slot >= GFCTRL_JOY_NUMBER)
            break;

        devices[slot] = remaining[k];
        known[slot] = gfctrlDeviceId(remaining[k]);
        snprintf(path, sizeof(path), "Devices/%d", slot + 1);
        if (params)
            GfParmSetStr(params, path, "id", known[slot].c_str());
        changed = true;
    }

    if (params)
    {
        if (changed)
            GfParmWriteFile(NULL, params, "joysticks");
        GfParmReleaseHandle(params);
    }

    for (int i = 0; i < GFCTRL_JOY_NUMBER; i++)
        if (devices[i] >= 0)
            used = i + 1;

    return used;
}

// First time (lazy) initialization.
void
gfctrlJoyInit(void)
{
    memset(&cfx, 0, sizeof(cfx));

    for(int i = 0;i<GFCTRL_JOY_NUMBER;i++)
    {
        id[i] = -1;
        names[i].clear();
    }

    if (SDL_InitSubSystem(SDL_INIT_JOYSTICK | SDL_INIT_HAPTIC) < 0) {
        GfLogError("Couldn't initialize SDL: %s\n", SDL_GetError());
        gfctrlJoyPresent = GFCTRL_JOY_UNTESTED;
	    return;
    }
    // Ignore the joystick events, we will poll directly as it is faster
    SDL_JoystickEventState(SDL_IGNORE);
    gfctrlJoyPresent = SDL_NumJoysticks();

    int devices[GFCTRL_JOY_NUMBER];
    gfctrlJoyPresent = gfctrlJoySlots(gfctrlJoyPresent, devices);

    GfLogInfo("%d Joysticks found\n", gfctrlJoyPresent);
    for (int index = 0; index < gfctrlJoyPresent; index++) {
		// Known, but not connected
		if (devices[index] < 0)
			continue;

		if (!Joysticks[index]) {
			Joysticks[index] = SDL_JoystickOpen(devices[index]);
		}

        // Don't configure the joystick if it doesn't work
        if (Joysticks[index] == NULL) {
            GfLogError("Couldn't open joystick %d: %s\n", index, SDL_GetError());
            continue;
        }

        names[index] = SDL_JoystickName(Joysticks[index]);

        rfx_timeout[index] = 0;

        // Find which Haptic device relates to this joystick
        Haptics[index] = gfctrlHapticOpen(index);

        SDL_JoystickType type = SDL_JoystickGetType(Joysticks[index]);

        GfLogInfo("Joystick %d: %s\n", index + 1, names[index].c_str());
        GfLogInfo("  vendor:  %04x\n", SDL_JoystickGetVendor(Joysticks[index]));
        GfLogInfo("  product: %04x\n", SDL_JoystickGetProduct(Joysticks[index]));
        GfLogInfo("  type:    %s\n", type == SDL_JOYSTICK_TYPE_UNKNOWN ? "Unknown" :
                                     type == SDL_JOYSTICK_TYPE_GAMECONTROLLER ? "Game Controller" :
                                     type == SDL_JOYSTICK_TYPE_WHEEL ? "Wheel" :
                                     type == SDL_JOYSTICK_TYPE_ARCADE_STICK ? "Arcade Stick" :
                                     type == SDL_JOYSTICK_TYPE_FLIGHT_STICK ? "Flight Stick" :
                                     type == SDL_JOYSTICK_TYPE_DANCE_PAD ? "Dance Pad" :
                                     type == SDL_JOYSTICK_TYPE_GUITAR ? "Guitar" :
                                     type == SDL_JOYSTICK_TYPE_DRUM_KIT ? "Drum Kit" :
                                     type == SDL_JOYSTICK_TYPE_ARCADE_PAD ? "Arcade Pad" :
                                     type == SDL_JOYSTICK_TYPE_THROTTLE ? "Throttle" :
                                     "Unknown");
        GfLogInfo("  axes:    %d\n", SDL_JoystickNumAxes(Joysticks[index]));
        GfLogInfo("  buttons: %d\n", SDL_JoystickNumButtons(Joysticks[index]));
        GfLogInfo("  hats:    %d\n", SDL_JoystickNumHats(Joysticks[index]));
        GfLogInfo("  haptic:  %s\n", Haptics[index] ? "yes" : "no");

        if (!Haptics[index]) {
            continue;
        }

        // add an CF effect on startup
        gfctrlJoyConstantForce(index, 0, 0);

        // Check for Rumble capability. Useless for a wheel, and one effect less
        // to share its motor with.
        if ((SDL_HapticQuery(Haptics[index]) & SDL_HAPTIC_CONSTANT) == 0
            && SDL_HapticRumbleSupported(Haptics[index]) == SDL_TRUE) {
            if (SDL_HapticRumbleInit(Haptics[index]) != 0)
                GfLogError("Couldn't init rumble on joystick %d: %s\n", index, SDL_GetError());
            else
                gfctrlJoyRumble(index, 0.5);
        }
    }
}

// Force feedback output ------------------------------------------------------
//
// The physics engine computes several steps in a burst, once per displayed
// frame. Samples are therefore queued, then played back in real time by a
// dedicated thread. This also keeps slow USB transfers out of the game loop.

static const int FfbQueueSize = 256;         // samples
static const double FfbMaxLag = 0.080;       // s
static const Uint32 FfbStarvedDelay = 200;   // ms without samples: release the wheel

struct FfbStream
{
    float samples[FfbQueueSize];
    unsigned long written;  // total number of samples received
    double played;          // position of the player
    double minLag;          // smallest backlog over the current window
    double excess;          // backlog that can be caught up
    float sampleRate;       // Hz
    int period;             // ms between two updates of the device
    Uint32 lastPush, lastSend, windowStart, retryAt, lastCheck;
    int lastLevel;
    bool active;
};

static FfbStream ffbStreams[GFCTRL_JOY_NUMBER];
static SDL_mutex *ffbLock = NULL;    // protects ffbStreams
static SDL_mutex *hapticLock = NULL; // SDL haptic calls are not thread-safe
static SDL_Thread *ffbThread = NULL;
static SDL_atomic_t ffbQuit;

static bool
gfctrlJoySendForce(int index, int level)
{
    if (index < 0 || index >= GFCTRL_JOY_NUMBER || !Haptics[index])
        return false;

    if ((SDL_HapticQuery(Haptics[index]) & SDL_HAPTIC_CONSTANT) == 0)
        return false;

    level = level > 32767 ? 32767 : level < -32767 ? -32767 : level;
    cfx[index].constant.level = level;

    if (id[index] == -1)
    {
        cfx[index].type = SDL_HAPTIC_CONSTANT;
        cfx[index].constant.direction.type = SDL_HAPTIC_CARTESIAN;
        cfx[index].constant.direction.dir[0] = 1;
        // Endless: restarting a finite effect is perceptible on some wheels.
        cfx[index].constant.length = SDL_HAPTIC_INFINITY;
        cfx[index].constant.attack_length = 0;
        cfx[index].constant.fade_length = 0;
        id[index] = SDL_HapticNewEffect(Haptics[index], &cfx[index]);

        if (id[index] < 0)
        {
            id[index] = -1;
            hapticErrors[index] = SDL_GetError();
            GfLogError("Couldn't create force feedback effect on joystick %d: %s\n",
                       index, SDL_GetError());
            return false;
        }

        if (SDL_HapticRunEffect(Haptics[index], id[index], 1) != 0)
        {
            hapticErrors[index] = SDL_GetError();
            GfLogError("Couldn't start force feedback on joystick %d: %s\n",
                       index, SDL_GetError());
            SDL_HapticDestroyEffect(Haptics[index], id[index]);
            id[index] = -1;
            return false;
        }

        return true;
    }

    if (SDL_HapticUpdateEffect(Haptics[index], id[index], &cfx[index]) == 0)
        return true;

    // Start again with a new effect next time
    hapticErrors[index] = SDL_GetError();
    GfLogError("Couldn't update force feedback on joystick %d: %s\n", index, SDL_GetError());
    SDL_HapticDestroyEffect(Haptics[index], id[index]);
    id[index] = -1;
    return false;
}

// Windows stops the effects of a device whenever it is lost, be it for a moment
// (other program, USB hiccup). Updating them still works, but has no effect.
static void
gfctrlJoyKeepForce(int index)
{
    if (id[index] >= 0 && SDL_HapticGetEffectStatus(Haptics[index], id[index]) == 0)
        SDL_HapticRunEffect(Haptics[index], id[index], 1);
}

// Advance the player by 'elapsed' seconds and return the average of the samples
// that went by: averaging avoids aliasing when the device is slower than physics.
static float
gfctrlFfbPlay(FfbStream &st, double elapsed, Uint32 now)
{
    // Catch up smoothly on the delay left by a slow frame.
    const double speed = 1.0 + (st.excess > 2.0 ? 0.10 : 0.0);
    const double end = (double)st.written;
    const double from = st.played;
    double to = from + elapsed * st.sampleRate * speed;

    if (to > end)
        to = end;
    if (end - to > FfbMaxLag * st.sampleRate)
        to = end - FfbMaxLag * st.sampleRate;

    st.played = to;

    if (end - to < st.minLag)
        st.minLag = end - to;

    if (now - st.windowStart > 500)
    {
        st.excess = st.minLag;
        st.minLag = 1e9;
        st.windowStart = now;
    }

    const unsigned long last = to >= 1.0 ? (unsigned long)to - 1 : 0;
    unsigned long begin = (unsigned long)from;

    if (begin > last)
        begin = last;
    if (last - begin >= FfbQueueSize / 2)
        begin = last - FfbQueueSize / 2;

    float sum = 0.0f;

    for (unsigned long k = begin; k <= last; k++)
        sum += st.samples[k % FfbQueueSize];

    return sum / (last - begin + 1);
}

static int SDLCALL
gfctrlFfbRun(void * /* data */)
{
    SDL_SetThreadPriority(SDL_THREAD_PRIORITY_HIGH);

    const double freq = (double)SDL_GetPerformanceFrequency();
    Uint64 prev[GFCTRL_JOY_NUMBER];

    for (int i = 0; i < GFCTRL_JOY_NUMBER; i++)
        prev[i] = SDL_GetPerformanceCounter();

    while (!SDL_AtomicGet(&ffbQuit))
    {
        SDL_Delay(1);

        for (int i = 0; i < GFCTRL_JOY_NUMBER; i++)
        {
            SDL_LockMutex(ffbLock);

            FfbStream &st = ffbStreams[i];
            const Uint32 now = SDL_GetTicks();

            if (!st.active || now - st.lastSend < (Uint32)st.period)
            {
                if (!st.active)
                    prev[i] = SDL_GetPerformanceCounter();
                SDL_UnlockMutex(ffbLock);
                continue;
            }

            const Uint64 counter = SDL_GetPerformanceCounter();
            float force = gfctrlFfbPlay(st, (counter - prev[i]) / freq, now);

            prev[i] = counter;
            st.lastSend = now;

            // The game is stuck: do not leave the wheel pulling.
            // (now may be slightly older than lastPush, hence the signed test)
            const Sint32 starved = (Sint32)(now - st.lastPush) - (Sint32)FfbStarvedDelay;
            if (starved > 0)
                force *= starved < 100 ? 1.0f - starved / 100.0f : 0.0f;

            const int level = (int)(force * 32767.0f);
            const bool check = now - st.lastCheck > 500;
            const bool send = (check || level != st.lastLevel) && (Sint32)(now - st.retryAt) >= 0;

            if (send && check)
                st.lastCheck = now;

            // Taken before releasing ffbLock, so that gfctrlJoyForceStop()
            // cannot be overtaken by an older force.
            if (send)
                SDL_LockMutex(hapticLock);

            SDL_UnlockMutex(ffbLock);

            if (send)
            {
                const bool sent = gfctrlJoySendForce(i, level);

                if (sent && check)
                    gfctrlJoyKeepForce(i);

                SDL_UnlockMutex(hapticLock);
                SDL_LockMutex(ffbLock);
                if (sent)
                    ffbStreams[i].lastLevel = level;
                else
                    ffbStreams[i].retryAt = SDL_GetTicks() + 500;
                SDL_UnlockMutex(ffbLock);
            }
        }
    }

    return 0;
}

static bool
gfctrlFfbInitLocks()
{
    if (!ffbLock)
        ffbLock = SDL_CreateMutex();
    if (!hapticLock)
        hapticLock = SDL_CreateMutex();

    return ffbLock && hapticLock;
}

/** Queue a force feedback sample, to be played back in real time.
    @ingroup	ctrl
    @param	index	joystick
    @param	force	[-1, 1]
    @param	dt	simulated time since the previous sample (s)
    @param	rate	update rate of the device (Hz)
*/
void
gfctrlJoyForceSample(int index, float force, float dt, int rate)
{
    if (index < 0 || index >= GFCTRL_JOY_NUMBER || !Haptics[index]
        || !(dt > 0.0f) || !gfctrlFfbInitLocks())
        return;

    SDL_LockMutex(ffbLock);

    FfbStream &st = ffbStreams[index];
    const Uint32 now = SDL_GetTicks();

    if (!st.active)
    {
        memset(&st, 0, sizeof(st));
        st.minLag = 1e9;
        st.windowStart = st.retryAt = now;
        st.lastLevel = 1 << 20; // anything invalid, to force the first update
        st.active = true;
    }

    st.sampleRate = 1.0f / dt;
    st.period = rate > 0 ? 1000 / rate : 5;
    st.samples[st.written % FfbQueueSize] = force;
    st.written++;
    st.lastPush = now;

    SDL_UnlockMutex(ffbLock);

    if (!ffbThread)
    {
        SDL_AtomicSet(&ffbQuit, 0);
        ffbThread = SDL_CreateThread(gfctrlFfbRun, "forcefeedback", NULL);
        if (!ffbThread)
            GfLogError("Couldn't start force feedback thread: %s\n", SDL_GetError());
    }
}

/** Release the wheel immediately (pause, end of race...).
    @ingroup	ctrl
*/
void
gfctrlJoyForceStop(int index)
{
    if (index < 0 || index >= GFCTRL_JOY_NUMBER || !gfctrlFfbInitLocks())
        return;

    SDL_LockMutex(ffbLock);
    ffbStreams[index].active = false;
    SDL_LockMutex(hapticLock);
    SDL_UnlockMutex(ffbLock);
    gfctrlJoySendForce(index, 0);
    SDL_UnlockMutex(hapticLock);
}

/** Read the current position of an axis, without altering the state of the
    buttons kept by GfctrlJoyGetCurrentStates.
    @ingroup	ctrl
    @param	axis	index in tCtrlJoyInfo::ax
    @return	false if the axis does not exist (hats are not supported)
*/
bool
gfctrlJoyReadAxis(int axis, float *value)
{
    static double lastUpdate = 0.0;
    const int index = axis / GFCTRL_JOY_MAX_AXES;

    if (axis < 0 || index >= GFCTRL_JOY_NUMBER || !Joysticks[index]
        || axis % GFCTRL_JOY_MAX_AXES >= SDL_JoystickNumAxes(Joysticks[index]))
        return false;

    // Physics steps come in bursts: do not poll the devices for each of them.
    const double now = GfTimeClock();

    if (now - lastUpdate > 0.001 || now < lastUpdate)
    {
        SDL_JoystickUpdate();
        lastUpdate = now;
    }

    *value = SDL_JoystickGetAxis(Joysticks[index], axis % GFCTRL_JOY_MAX_AXES) / 32768.0f;
    return true;
}

/** Get the USB identifiers of a joystick.
    @ingroup	ctrl
*/
bool
gfctrlJoyGetUsbId(int index, int *vendor, int *product)
{
    if (index < 0 || index >= GFCTRL_JOY_NUMBER || !Joysticks[index])
        return false;

    *vendor = SDL_JoystickGetVendor(Joysticks[index]);
    *product = SDL_JoystickGetProduct(Joysticks[index]);
    return true;
}

// Whether a joystick is a steering wheel, as opposed to e.g. a gamepad, whose
// sticks have no rotation angle.
bool
gfctrlJoyIsWheel(int index)
{
    if (index < 0 || index >= GFCTRL_JOY_NUMBER || !Joysticks[index])
        return false;

    if (SDL_JoystickGetType(Joysticks[index]) == SDL_JOYSTICK_TYPE_WHEEL)
        return true;

    if (!Haptics[index])
        return false;

    SDL_LockMutex(hapticLock);
    const bool constant = (SDL_HapticQuery(Haptics[index]) & SDL_HAPTIC_CONSTANT) != 0;
    SDL_UnlockMutex(hapticLock);

    return constant && SDL_JoystickGetType(Joysticks[index]) != SDL_JOYSTICK_TYPE_GAMECONTROLLER;
}

void
gfctrlJoyConstantForce(int index, int level, int /* dir */)
{
    if (!gfctrlFfbInitLocks())
        return;

    SDL_LockMutex(hapticLock);
    gfctrlJoySendForce(index, level);
    SDL_UnlockMutex(hapticLock);
}

/** Shake every wheel gently, to check that force feedback works.
    @ingroup	ctrl
    @param	report	name of the devices, or reason of the failure
    @return	false if no wheel accepted the force
*/
bool
gfctrlJoyForceTest(std::string &report)
{
    static const int Levels[] = {9000, -9000, 9000, -9000, 0};
    bool success = false;

    report.clear();

    if (gfctrlJoyPresent == GFCTRL_JOY_UNTESTED || !gfctrlFfbInitLocks())
        return false;

    SDL_LockMutex(hapticLock);

    for (int i = 0; i < gfctrlJoyPresent; i++)
    {
        bool sent = Haptics[i] != NULL;

        for (unsigned k = 0; sent && k < sizeof(Levels) / sizeof(*Levels); k++)
        {
            sent = gfctrlJoySendForce(i, Levels[k]);
            gfctrlJoyKeepForce(i);
            SDL_Delay(k == 4 ? 0 : 180);
        }

        if (sent)
        {
            // Successes first, errors do not matter any more
            report = success ? report + ", " + names[i] : names[i];
            success = true;
        }
        else if (!success && Joysticks[i]
                 && (Haptics[i] || SDL_JoystickIsHaptic(Joysticks[i]) == SDL_TRUE))
            report += names[i] + " (" + hapticErrors[i] + ") ";
    }

    SDL_UnlockMutex(hapticLock);
    return success;
}

void
gfctrlJoyRumble(int index, float level)
{
	if (!Haptics[index]) return;

	if (SDL_HapticRumbleSupported(Haptics[index]) != SDL_TRUE) return;

	if (!gfctrlFfbInitLocks()) return;

	SDL_LockMutex(hapticLock);

	// we have to stop the rumble before updating
	if (rfx_timeout[index] > SDL_GetTicks()) {
		if (SDL_HapticRumbleStop(Haptics[index]) != 0)
			GfLogError("Failed to stop rumble: %s\n", SDL_GetError() );
	}

	if (SDL_HapticRumblePlay(Haptics[index], level, 100) != 0)
		GfLogError("Failed to play rumble: %s\n", SDL_GetError() );

	rfx_timeout[index] = SDL_GetTicks() + 100;

	SDL_UnlockMutex(hapticLock);
}

// Shutdown time.
void
gfctrlJoyShutdown(void)
{
   if (ffbThread)
   {
      SDL_AtomicSet(&ffbQuit, 1);
      SDL_WaitThread(ffbThread, NULL);
      ffbThread = NULL;
   }

   if (gfctrlJoyPresent != GFCTRL_JOY_UNTESTED)
   {
      for (int index = 0; index < gfctrlJoyPresent; index++)
      {
			ffbStreams[index].active = false;

			// Before the joystick it belongs to
			if (Haptics[index])
			{
				if (id[index] >= 0)
					SDL_HapticDestroyEffect(Haptics[index], id[index]);
				SDL_HapticClose(Haptics[index]);
				Haptics[index] = NULL;
			}
			id[index] = -1;

			if (Joysticks[index])
				SDL_JoystickClose(Joysticks[index]);
			Joysticks[index] = NULL;
		}

      gfctrlJoyPresent = GFCTRL_JOY_UNTESTED;
      SDL_QuitSubSystem(SDL_INIT_JOYSTICK | SDL_INIT_HAPTIC);
   }
}

/** Create the joystick control
    @ingroup	ctrl
    @return	pointer on a tCtrlJoyInfo structure
		<br>0 .. if no joystick present
    @note	call GfctrlJoyRelease to free the tCtrlJoyInfo structure
    @see	GfctrlJoyRelease
    @see	tCtrlJoyInfo
*/
tCtrlJoyInfo *
GfctrlJoyCreate(void)
{
    if (gfctrlJoyPresent == GFCTRL_JOY_UNTESTED)
       gfctrlJoyInit();

    tCtrlJoyInfo* joyInfo = (tCtrlJoyInfo *)calloc(1, sizeof(tCtrlJoyInfo));

    joyInfoCopy = joyInfo;

    return joyInfo;
}

/** Release the tCtrlJoyInfo structure
    @ingroup	ctrl
    @param	joyInfo	joystick structure
    @return	none
*/
void
GfctrlJoyRelease(tCtrlJoyInfo *joyInfo)
{
    freez(joyInfo);
}


/** Check if any joystick is present
    @ingroup	ctrl
    @return	GFCTRL_JOY_NONE	if no joystick
		<br>GFCTRL_JOY_PRESENT if a joystick is present
*/
int
GfctrlJoyIsAnyPresent(void)
{
   if (gfctrlJoyPresent == 0)
		gfctrlJoyInit();

    return gfctrlJoyPresent;
}

/** Get number of joysticks available
    @ingroup	ctrl
    @return	number of joysticks
*/
int
GfctrlJoyNumber(void)
{
    if (gfctrlJoyPresent <= 0)
        gfctrlJoyInit();

    return gfctrlJoyPresent;
}

static void
gfctrlGetHats(int ind, int hat, int &x, int &y)
{

    static const struct map
    {
        int state, x, y;
    } map[] =
    {
        {SDL_HAT_CENTERED, 0, 0},
        {SDL_HAT_UP, 0, -1},
        {SDL_HAT_RIGHT, 1, 0},
        {SDL_HAT_DOWN, 0, 1},
        {SDL_HAT_LEFT, -1, 0},
        {SDL_HAT_RIGHTUP, 1, -1},
        {SDL_HAT_RIGHTDOWN, 1, 1},
        {SDL_HAT_LEFTUP, -1, -1},
        {SDL_HAT_LEFTDOWN, -1, 1}
    };

    Uint8 state = SDL_JoystickGetHat(Joysticks[ind], hat);

    for (size_t j = 0; j < sizeof map / sizeof *map; j++)
    {
        const struct map &m = map[j];

        if (state != m.state)
            continue;

        x = m.x;
        y = m.y;
        break;
    }
}

/** Get the current state of the joysticks
    @ingroup	ctrl
    @param	joyInfo	Target joystick structure
    @return	<tt>0 ... </tt>Ok
        <br><tt>-1 .. </tt>Error
    @note	The tCtrlJoyInfo structure is updated with the new values
*/
int
GfctrlJoyGetCurrentStates(tCtrlJoyInfo *joyInfo)
{
   int			ind;
   int			i,j;
   unsigned int	b;
   unsigned int	mask;
   if (gfctrlJoyPresent != GFCTRL_JOY_UNTESTED)
   {
      // Update all the joysticks
      SDL_JoystickUpdate();
      for (ind = 0; ind < gfctrlJoyPresent; ind++)
      {
         if (Joysticks[ind])
         {
            int hats, axes;

            axes = SDL_JoystickNumAxes(Joysticks[ind]);
            if (axes > GFCTRL_JOY_MAX_AXES)
                axes = GFCTRL_JOY_MAX_AXES;

            for (i=0; i < axes;i++)
               joyInfo->ax[GFCTRL_JOY_MAX_AXES * ind + i] = ((float) SDL_JoystickGetAxis(Joysticks[ind],i)) / 32768;

            j = SDL_JoystickNumButtons(Joysticks[ind]);
            if (j > GFCTRL_JOY_MAX_BUTTONS)
                j = GFCTRL_JOY_MAX_BUTTONS;

            b = 0;
            for (i=0; i < j;i++)
            {
               mask = (unsigned int)SDL_JoystickGetButton(Joysticks[ind], i);
               b |= (mask << i);
            }

            hats = SDL_JoystickNumHats(Joysticks[ind]);

            if (hats < 0)
                GfLogError("SDL_JoystickNumHats failed: %s\n", SDL_GetError());
            // Try to add POV hats as axes.
            // Each hat has two axes (X and Y), plus two directions.
            else if ((hats * 4) + j < GFCTRL_JOY_MAX_BUTTONS)
            {
                for (int hat = 0, cnt = j; hat < hats; hat++, cnt += 4)
                {
                    int x, y;

                    gfctrlGetHats(ind, hat, x, y);

                    if (x >= 0)
                        b |= (x << cnt);
                    else
                        b |= (abs(x) << (cnt + 1));

                    if (y >= 0)
                        b |= (y << (cnt + 2));
                    else
                        b |= (abs(y) << (cnt + 3));
                }

                j += hats * 4;
            }
            // Otherwise, try to add POV hats as axes.
            // Each hat has two axes (X and Y).
            else if ((hats * 2) + axes < GFCTRL_JOY_MAX_AXES)
            {
                for (int hat = 0, cnt = j; hat < hats; hat++, cnt += 2)
                {
                    int x, y, idx = GFCTRL_JOY_MAX_AXES * ind + i;

                    gfctrlGetHats(ind, hat, x, y);

                    joyInfo->ax[idx] = x;
                    joyInfo->ax[idx + 1] = y;
                }
            }

            /* Joystick buttons */
            for (i = 0, mask = 1; i < j; i++, mask *= 2)
            {
               int index = i + GFCTRL_JOY_MAX_BUTTONS * ind;
               if (((b & mask) != 0) && ((joyInfo->oldb[ind] & mask) == 0)) {
                  joyInfo->edgeup[index] = 1;
               } else {
                  joyInfo->edgeup[index] = 0;
               }
               if (((b & mask) == 0) && ((joyInfo->oldb[ind] & mask) != 0)) {
                  joyInfo->edgedn[index] = 1;
               } else {
                  joyInfo->edgedn[index] = 0;
               }
               if ((b & mask) != 0) {
                  joyInfo->levelup[index] = 1;
               } else {
                  joyInfo->levelup[index] = 0;
               }
            }
            joyInfo->oldb[ind] = b;
         }
      }
   }
   else
   {
      return -1;
   }
   return 0;
}

void
GfctrlJoySetAxis(int joy, int axis, float value)
{
	if (joyInfoCopy == NULL) return;

	joyInfoCopy->ax[GFCTRL_JOY_MAX_AXES * joy + axis] = value;
	//GfLogInfo("SDL Joy %d Axis %d = Value %f\n", joy, axis, value);
}

void
GfctrlJoySetButton(int joy, int button, int value)
{
	if (joyInfoCopy == NULL) return;

	if ((value == SDL_PRESSED) && !joyInfoCopy->levelup[GFCTRL_JOY_MAX_BUTTONS * joy + button] ) {
	    joyInfoCopy->edgeup[GFCTRL_JOY_MAX_BUTTONS * joy + button] = 1;
	} else {
	    joyInfoCopy->edgeup[GFCTRL_JOY_MAX_BUTTONS * joy + button] = 0;
	}

	if ((value != SDL_PRESSED) && joyInfoCopy->levelup[GFCTRL_JOY_MAX_BUTTONS * joy + button] ) {
	    joyInfoCopy->edgedn[GFCTRL_JOY_MAX_BUTTONS * joy + button] = 1;
	} else {
	    joyInfoCopy->edgedn[GFCTRL_JOY_MAX_BUTTONS * joy + button] = 0;
	}

	if (value == SDL_PRESSED) {
	    joyInfoCopy->levelup[GFCTRL_JOY_MAX_BUTTONS * joy + button] = 1;
	} else {
	    joyInfoCopy->levelup[GFCTRL_JOY_MAX_BUTTONS * joy + button] = 0;
	}
}

/** Initialize the mouse control
    @ingroup	ctrl
    @return	pointer on a tCtrlMouseInfo structure
		<br>0 .. if no mouse present
    @note	call GfctrlMouseRelease to free the tCtrlMouseInfo structure
    @see	GfctrlMouseRelease
*/
tCtrlMouseInfo *
GfctrlMouseCreate(void)
{
    tCtrlMouseInfo* mouseInfo = (tCtrlMouseInfo *)calloc(1, sizeof(tCtrlMouseInfo));

    return mouseInfo;
}

/** Release the tCtrlMouseInfo structure
    @ingroup	ctrl
    @param	mouseInfo	mouse structure
    @return	none
*/
void
GfctrlMouseRelease(tCtrlMouseInfo *mouseInfo)
{
    free(mouseInfo);
}

static tMouseInfo refMouse;

/** Get the mouse current values
    @ingroup	ctrl
    @param	mouseInfo	mouse structure
    @return	<tt>0 ... </tt>Ok
		<br><tt>-1 .. </tt>Error
    @note	The tCtrlMouseInfo structure is updated with the new values
*/
int
GfctrlMouseGetCurrentState(tCtrlMouseInfo *mouseInfo)
{
    float	mouseMove;
    tMouseInfo	*mouse;
    int		i;

    mouse = GfuiMouseInfo();

    mouseMove = (float)(refMouse.X - mouse->X);

    if (mouseMove < 0) {
	mouseInfo->ax[1] = -mouseMove;
	mouseInfo->ax[0] = 0;
    } else {
	mouseInfo->ax[0] = mouseMove;
	mouseInfo->ax[1] = 0;
    }
    mouseMove = (float)(refMouse.Y - mouse->Y);
    if (mouseMove < 0) {
	mouseInfo->ax[2] = -mouseMove;
	mouseInfo->ax[3] = 0;
    } else {
	mouseInfo->ax[3] = mouseMove;
	mouseInfo->ax[2] = 0;
    }
    for (i = 0; i < GFCTRL_MOUSE_MAX_BUTTONS; i++) {
	if (mouseInfo->button[i] != mouse->button[i]) {
	    if (mouse->button[i]) {
		mouseInfo->edgedn[i] = 1;
		mouseInfo->edgeup[i] = 0;
	    } else {
		mouseInfo->edgeup[i] = 1;
		mouseInfo->edgedn[i] = 0;
	    }
	    mouseInfo->button[i] = mouse->button[i];
	} else {
	    mouseInfo->edgeup[i] = 0;
	    mouseInfo->edgedn[i] = 0;
	}
    }
    return 0;
}


/** Recentre the mouse on the screen.
    @ingroup	ctrl
    @return	none
*/
void
GfctrlMouseCenter(void)
{
    int sw, sh, vw, vh;

    GfScrGetSize(&sw, &sh, &vw, &vh);
    GfuiMouseSetPos(sw / 2, sh / 2);
}

/** Get the reference position.
    @ingroup	ctrl
    @return	none
*/
void
GfctrlMouseInitCenter(void)
{
    memcpy(&refMouse, GfuiMouseInfo(), sizeof(refMouse));
}
