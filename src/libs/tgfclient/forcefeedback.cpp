/***************************************************************************
                    forcefeedback.cpp -- Force feedback configuration and update
                             -------------------
    created              : 04/11/2015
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

#include <algorithm>
#include <cmath>
#include <playerpref.h>
#include <tgf.h>
#include "tgfclient.h"
#include "forcefeedback.h"

// Wheel families. Gears need a minimum force and do not render fast
// variations; direct drive needs none of it but is much stronger.
struct WheelProfile
{
    const char *name;
    int gain, minimum, damping; // %
    float smoothing;            // s
    int rate;                   // Hz
};

static const WheelProfile Profiles[] =
{
    {"auto",         0, 0,  0, 0.0f,   0},
    {"gear driven", 100, 6,  5, 0.004f, 125},
    {"belt driven", 100, 3, 10, 0.002f, 200},
    {"direct drive", 60, 0, 20, 0.001f, 333}
};

static const int NbProfiles = sizeof(Profiles) / sizeof(*Profiles);

static int
detectProfile(int index)
{
    int vendor = 0, product = 0;

    if (gfctrlJoyGetUsbId(index, &vendor, &product))
    {
        // Logitech: gears, but for the G PRO.
        if (vendor == 0x046d && product != 0xc268 && product != 0xc272)
            return 1;

        // Thrustmaster
        if (vendor == 0x044f)
            return 2;
    }

    // Moza, Simucube, Simagic, Fanatec... or unknown: could be a powerful
    // motor, hence the profile with a reduced strength.
    return 3;
}

static float
clampf(float x, float lo, float hi)
{
    return std::min(hi, std::max(lo, x));
}

ForceFeedbackManager::ForceFeedbackManager(){

    this->initialized = false;
    this->force = 0;
    this->reversed = 0;
}
ForceFeedbackManager::~ForceFeedbackManager(){
    // iterate on the first map
    typedef std::map<std::string, std::map<std::string, int> >::iterator it_type;
    for(it_type iterator = this->effectsConfig.begin(); iterator != this->effectsConfig.end(); ++iterator) {
        // iterator->first = key (effect type name)
        // iterator->second = value (second map)

        //clear the sub-map
        iterator->second.clear();
    }

    //clear the map
    effectsConfig.clear();

}
void ForceFeedbackManager::readConfiguration(const std::string &carName){
    //use the user specified configuration for the specified car
    //or use the user specified global configuration
    //or use the default configuration for the car
    //or use the default global configuration
    this->carName = carName;

    std::string configFileUrl = GfLocalDir();
    configFileUrl.append(HM_PREF_FILE);

    std::string effectsSectionPathDefault = "forceFeedback/default/effectsConfig";

    std::string effectsSectionPathSpecific = "forceFeedback/";
    effectsSectionPathSpecific.append(carName);
    effectsSectionPathSpecific.append("/effectsConfig");

    //remove the previous stored configuration (if any)
    this->effectsConfig.clear();

    //settings that may be missing from the preferences file
    std::map<std::string, int> &advanced = this->effectsConfig["advanced"];
    advanced["profile"] = 0;          // 0: auto, see Profiles
    advanced["mechanicalTrail"] = 20; // mm
    advanced["understeer"] = 50;      // %
    advanced["detail"] = 30;          // %
    advanced["bumps"] = 50;           // %
    advanced["lockup"] = 50;          // %
    advanced["parking"] = 50;         // %
    advanced["damping"] = -1;         // %, -1: from the profile
    advanced["rate"] = -1;            // Hz, -1: from the profile

    //read the default configuration (this should always exist)
    this->readConfigurationFromFileSection(configFileUrl, effectsSectionPathDefault);

    //keep a copy of the default config
    this->effectsConfigDefault = this->effectsConfig;

    //merge the current configuration with the read car specific configuration
    //if there is one
    void *paramHandle = GfParmReadFile(configFileUrl, GFPARM_RMODE_STD);
    if(GfParmExistsSection(paramHandle, effectsSectionPathSpecific.c_str())){
        this->readConfigurationFromFileSection(configFileUrl, effectsSectionPathSpecific);
    }
    GfParmReleaseHandle(paramHandle);

    //apply the new configuration on next update
    this->states.clear();

    //now we are correctly initialized
    this->initialized = true;
}
void ForceFeedbackManager::readConfigurationFromFileSection(const std::string &configFileUrl, const std::string &effectsSectionPath){

    std::vector<std::string> effectSectionsPath;
    std::string subSectionPath;
    std::string subSectionName;
    int paramValue = 0;

    //open the file
    void *paramHandle = GfParmReadFile(configFileUrl, GFPARM_RMODE_STD);

    //for each section on the effectConfig section
    if (GfParmListSeekFirst(paramHandle, effectsSectionPath.c_str()) == 0) {
        do {
            subSectionName = GfParmListGetCurEltName(paramHandle, effectsSectionPath.c_str());
            subSectionPath = effectsSectionPath + "/" + subSectionName;

            //get a list of the params in this section
             std::vector<std::string> paramsInSection = GfParmListGetParamsNamesList(paramHandle, subSectionPath.c_str());

            GfLogInfo ("=== (%s) ===\n", subSectionPath.c_str());

            //for each param
            for (unsigned int i = 0; i < paramsInSection.size(); i++)
            {
                paramValue = (int)GfParmGetNum(paramHandle, subSectionPath.c_str(), paramsInSection[i].c_str(), "null", 0);
                GfLogInfo ("(%s): (%i)\n", paramsInSection[i].c_str(), paramValue);
                this->effectsConfig[subSectionName.c_str()][paramsInSection[i]] = paramValue;
             }

        } while (GfParmListSeekNext(paramHandle, effectsSectionPath.c_str()) == 0);
    }
    GfParmReleaseHandle(paramHandle);


}
void ForceFeedbackManager::saveConfiguration(){
    std::string effectsSectionPathSpecific = "/forceFeedback/";
    effectsSectionPathSpecific.append(carName);

    //open the file
    void *paramHandle = GfParmReadFileLocal(HM_PREF_FILE, GFPARM_RMODE_STD);

    //delette the current car specific section if it exist
    if(GfParmExistsSection(paramHandle, effectsSectionPathSpecific.c_str())){
        //delette the section
        //GfParmListRemoveElt (void *handle, const char *path, const char *key)
        GfParmListClean(paramHandle, effectsSectionPathSpecific.c_str());
    }

    effectsSectionPathSpecific.append("/effectsConfig");
    //now recreate the whole car section

    // iterate on the first map
    typedef std::map<std::string, std::map<std::string, int> >::iterator it_type;
    for(it_type iterator = this->effectsConfig.begin(); iterator != this->effectsConfig.end(); ++iterator) {
        // iterator->first = key (effect type name)
        // iterator->second = value (second map)

        // now iterate on the second map
        typedef std::map<std::string, int>::iterator it_type2;
        for(it_type2 iterator2 = iterator->second.begin(); iterator2 != iterator->second.end(); ++iterator2) {
            // iterator2->first = key (effect parameter name)
            // iterator2->second = value (effect value)

            std::string effectPath;

            //if the param name start with a "_" it is an internal one and so should not be saved on the pref file
            if ( iterator2->first.compare(0,1,"_") == 0){
                continue;
            }

            //are we saving car specific settings o global ones?
            if ( iterator->first == "globalEffect"){
                //global settings
                //save global setting in the default section
                effectPath.append("/forceFeedback/default/effectsConfig/");
                effectPath.append(iterator->first);
            }else{
                //car specific settings

                //is the value the same as the global default config?
                //if yes do not save in the car specific (it is already stored in the gloabl config)
                //so if in the future we change the global value the change will be used by all cars that has no (different) specific value
                if(	this->effectsConfigDefault[iterator->first][iterator2->first] == iterator2->second){
                    continue;
                }

                //save other settings in car specific section
                effectPath.append(effectsSectionPathSpecific);
                effectPath.append("/");
                effectPath.append(iterator->first);
            }


            //remove the first slash
            effectPath.erase(0,1);

            GfParmSetNum(paramHandle, effectPath.c_str(), iterator2->first.c_str(), "", iterator2->second);

        }
    }

    //write changes
    GfParmWriteFile(NULL,paramHandle,"preferences");
    GfParmReleaseHandle(paramHandle);

}
int ForceFeedbackManager::getValue(const char *effect, const char *param, int defaultValue) const
{
    const std::map<std::string, std::map<std::string, int> >::const_iterator it =
        this->effectsConfig.find(effect);

    if (it == this->effectsConfig.end())
        return defaultValue;

    const std::map<std::string, int>::const_iterator value = it->second.find(param);

    return value == it->second.end() ? defaultValue : value->second;
}

// Some settings predate this implementation and have arbitrary units. What still
// makes sense is how much the user changed them compared to the default ones.
float ForceFeedbackManager::getRatio(const char *effect, const char *param) const
{
    const std::map<std::string, std::map<std::string, int> >::const_iterator it =
        this->effectsConfigDefault.find(effect);

    if (it == this->effectsConfigDefault.end())
        return 1.0f;

    const std::map<std::string, int>::const_iterator value = it->second.find(param);

    if (value == it->second.end() || value->second == 0)
        return 1.0f;

    return clampf((float)getValue(effect, param, value->second) / value->second, 0.0f, 4.0f);
}

void ForceFeedbackManager::updateSettings(tCarElt *car, int index)
{
    CarState &state = this->states[car->index];
    FfbSettings &set = state.settings;

    if (state.index != index)
    {
        state.configured = false;
        state.index = index;
    }

    int profile = getValue("advanced", "profile", 0);

    if (profile <= 0 || profile >= NbProfiles)
        profile = detectProfile(index);

    const WheelProfile &wheel = Profiles[profile];

    set.gain = clampf(getValue("globalEffect", "multiplier", 100) / 100.0f, 0.0f, 2.0f)
        * wheel.gain / 100.0f;
    set.reverse = getValue("globalEffect", "reverse", 0) == 1;
    set.minimum = clampf(std::max(getValue("globalEffect", "minimum", 0), wheel.minimum)
        / 100.0f, 0.0f, 0.3f);

    const float align = getValue("autocenterEffect", "enabled", 1) ?
        getRatio("autocenterEffect", "frontwheelsmultiplier") : 0.0f;

    set.pneumatic = align;
    set.trail = align * clampf(getValue("advanced", "mechanicalTrail", 20) / 1000.0f, 0.0f, 0.1f);
    set.smoothing = wheel.smoothing * getRatio("autocenterEffect", "smoothing");
    set.understeer = clampf(getValue("advanced", "understeer", 50) / 100.0f, 0.0f, 1.0f);
    set.detail = clampf(getValue("advanced", "detail", 30) / 100.0f, 0.0f, 2.0f);
    set.bumps = clampf(getValue("advanced", "bumps", 50) / 100.0f, 0.0f, 2.0f);
    set.lockup = clampf(getValue("advanced", "lockup", 50) / 100.0f, 0.0f, 2.0f);
    set.engine = getValue("engineRevvingEffect", "enabled", 0) ?
        0.5f * getRatio("engineRevvingEffect", "multiplier") : 0.0f;
    set.parking = getValue("lowSpeedConstantForceEffect", "enabled", 1) ?
        clampf(getValue("advanced", "parking", 50) / 100.0f, 0.0f, 2.0f)
            * getRatio("lowSpeedConstantForceEffect", "maxForce") : 0.0f;

    const int damping = getValue("advanced", "damping", -1);
    set.damping = clampf((damping < 0 ? wheel.damping : damping) / 100.0f, 0.0f, 1.0f);

    const int rate = getValue("advanced", "rate", -1);
    state.rate = rate <= 0 ? wheel.rate : std::min(500, std::max(50, rate));

    if (state.configured)
        return;

    // Reference: tyre torque of this car at the limit in a flat corner. Weight
    // transfer, kerbs and downforce go beyond and are compressed progressively.
    float mass = 0.0f, front = 0.0f, mu = 0.0f;

    if (car->_carHandle)
    {
        mass = GfParmGetNum(car->_carHandle, SECT_CAR, PRM_MASS, NULL, 0.0f);
        front = GfParmGetNum(car->_carHandle, SECT_CAR, PRM_FRWEIGHTREP, NULL, 0.0f);
        mu = GfParmGetNum(car->_carHandle, SECT_FRNTRGTWHEEL, PRM_MU, NULL, 0.0f);
    }

    if (!(mass > 100.0f && mass < 20000.0f))
        mass = 1200.0f;
    if (!(front > 0.1f && front < 0.9f))
        front = 0.5f;
    if (!(mu > 0.2f && mu < 5.0f))
        mu = 1.0f;

    set.refLoad = mass * front * 9.81f;
    // 0.025 m: pneumatic trail used by the physics engine. The nominal caster
    // trail is used, otherwise changing it would be compensated here.
    set.refTorque = 1.2f * set.refLoad * mu * (0.025f + 0.020f);
    state.configured = true;

    GfLogInfo("Force feedback: %s profile, %d Hz, gain %.2f, reference %.0f N.m\n",
              wheel.name, state.rate, set.gain, set.refTorque);
}

void ForceFeedbackManager::physicsStep(tCarElt *car, float dt, int index)
{
    if (!this->initialized)
        return;

    // Cheap enough, but not worth 500 times per second: refreshed when the
    // configuration is read, and when the wheel is released (pause menu).
    CarState &state = this->states[car->index];

    if (!state.configured || state.index != index)
        updateSettings(car, index);

    FfbInput in;

    in.dt = dt;
    in.speed = std::fabs(car->_speed_x);
    in.alignTorque = car->_steerTqAlign;
    in.lateral = 0.0f;
    in.lockSlip = 0.0f;
    in.slip = 0.0f;

    for (int i = FRNT_RGT; i <= FRNT_LFT; i++)
    {
        // Forces are expressed in the frame of the car.
        const float angle = car->priv.wheel[i].relPos.az;

        in.lateral += car->_wheelFy(i) * std::cos(angle) - car->_wheelFx(i) * std::sin(angle);

        // Average of both wheels, weighted by load: the unloaded one says little.
        const float optimum = car->_wheelSlipOpt(i);
        const float load = car->_wheelFz(FRNT_RGT) + car->_wheelFz(FRNT_LFT);

        if (optimum > 0.0f && load > 1.0f)
            in.slip += car->_wheelSlipNorm(i) / optimum * car->_wheelFz(i) / load;

        const float surface = car->_wheelSpinVel(i) * car->_wheelRadius(i);

        if (car->_brakeCmd > 0.0f && in.speed > 1.0f && car->_wheelFz(i) > 0.0f)
            in.lockSlip = std::max(in.lockSlip, 1.0f - std::fabs(surface) / in.speed);
    }

    in.loadRight = car->_wheelFz(FRNT_RGT);
    in.loadLeft = car->_wheelFz(FRNT_LFT);
    in.steer = car->_steerCmd;
    in.engineSpeed = car->_enginerpm;

    const float result = state.engine.step(in, state.settings);

    this->force = (int)(result * 32767.0f);
    gfctrlJoyForceSample(index, result, dt, state.rate);
}

void ForceFeedbackManager::stop(tCarElt *car, int index)
{
    gfctrlJoyForceStop(index);

    const std::map<int, CarState>::iterator it = this->states.find(car->index);

    if (it != this->states.end())
    {
        it->second.engine.reset();
        it->second.configured = false;
    }

    this->force = 0;
}

//initialize the force feedback
TGFCLIENT_API ForceFeedbackManager forceFeedback;
