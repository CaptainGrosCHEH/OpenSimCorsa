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
    //those depending on the wheel are common to all cars
    std::map<std::string, int> &global = this->effectsConfig["globalEffect"];
    global["enabled"] = 1;
    global["reverse"] = 0;
    global["multiplier"] = 100;       // %
    global["profile"] = 0;            // 0: auto, see Profiles
    global["minimumForce"] = -1;      // %, -1: from the profile
    global["damping"] = -1;           // %, -1: from the profile
    global["rotation"] = 900;         // degrees, 0: use the calibrated range
    global["rate"] = -1;              // Hz, -1: from the profile

    //levels are in %, 100 being the force computed from the tyres
    std::map<std::string, int> &advanced = this->effectsConfig["advanced"];
    advanced["align"] = 100;
    advanced["mechanicalTrail"] = 20; // mm
    advanced["understeer"] = 50;
    advanced["detail"] = 60;
    advanced["bumps"] = 100;
    advanced["lockup"] = 100;
    advanced["parking"] = 50;
    advanced["engine"] = 20;
    advanced["road"] = 100;
    advanced["fine"] = 100;
    advanced["groundDrag"] = 100;
    advanced["suspension"] = 100;
    advanced["shiftUp"] = 100;
    advanced["shiftDown"] = 100;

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

float ForceFeedbackManager::getLevel(const char *effect, const char *param, int defaultValue) const
{
    return clampf(getValue(effect, param, defaultValue) / 100.0f, 0.0f, 2.0f);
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

    int profile = getValue("globalEffect", "profile", 0);

    if (profile <= 0 || profile >= NbProfiles)
        profile = detectProfile(index);

    const WheelProfile &wheel = Profiles[profile];
    const int minimum = getValue("globalEffect", "minimumForce", -1);
    const int damping = getValue("globalEffect", "damping", -1);
    const int rate = getValue("globalEffect", "rate", -1);

    state.enabled = getValue("globalEffect", "enabled", 1) != 0;
    state.rate = rate <= 0 ? wheel.rate : std::min(500, std::max(50, rate));
    set.gain = getLevel("globalEffect", "multiplier", 100) * wheel.gain / 100.0f;
    set.reverse = getValue("globalEffect", "reverse", 0) == 1;
    set.minimum = clampf((minimum < 0 ? wheel.minimum : minimum) / 100.0f, 0.0f, 0.3f);
    set.damping = clampf((damping < 0 ? wheel.damping : damping) / 100.0f, 0.0f, 1.0f);
    set.smoothing = wheel.smoothing;
    // Does not follow the user's strength: an end stop has to be felt.
    set.stop = 0.9f * wheel.gain / 100.0f;

    set.pneumatic = getLevel("advanced", "align", 100);
    // The caster of the car: trail on the ground, 20 mm when its file says nothing. The setting is made for these 20 mm.
    const float carTrail = car->_carHandle ? GfParmGetNum(car->_carHandle, SECT_STEER, "mechanical trail", "m", 0.020f) : 0.020f;
    set.trail = set.pneumatic * clampf(getValue("advanced", "mechanicalTrail", 20) / 20.0f * carTrail, 0.0f, 0.1f);
    set.drag = getLevel("advanced", "groundDrag", 100);
    set.suspension = getLevel("advanced", "suspension", 100);
    set.understeer = std::min(1.0f, getLevel("advanced", "understeer", 50));
    set.detail = getLevel("advanced", "detail", 60);
    set.bumps = getLevel("advanced", "bumps", 100);
    set.lockup = getLevel("advanced", "lockup", 100);
    set.road = getLevel("advanced", "road", 100);
    set.parking = getLevel("advanced", "parking", 50);
    set.engine = getLevel("advanced", "engine", 20);
    set.fine = getLevel("advanced", "fine", 100);
    set.shiftUp = getLevel("advanced", "shiftUp", 100);
    set.shiftDown = getLevel("advanced", "shiftDown", 100);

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
    // 1.2 is the friction of asphalt in tracks. The other factor is the lever
    // arm when the torque is at its highest, somewhat before the limit, for the
    // tyres of the physics engine and the nominal caster trail: otherwise
    // changing it would be compensated here.
    set.refMu = mu;
    // Some room is left: at full force all the time, the limit cannot be felt.
    set.refTorque = 1.45f * set.refLoad * mu * 0.036f;
    state.configured = true;

    GfLogInfo("Force feedback: %s profile, %d Hz, gain %.2f, reference %.0f N.m, trail %.0f mm\n",
              wheel.name, state.rate, set.gain, set.refTorque, set.trail * 1000.0f);

    // All the settings, as the player has them: -1 stands for the one of the wheel
    std::string all;
    static const char *const Groups[] = {"globalEffect", "advanced"};

    for (const char *group : Groups)
        for (const auto &value : this->effectsConfig[group])
            all += (all.empty() ? "" : ", ") + value.first + " " + std::to_string(value.second);
    GfLogInfo("Force feedback settings: %s\n", all.c_str());
}

// That of the car, or the one that the player asked for
static bool absWorks(const tCarElt *car)
{
    return car->priv.aids & RM_AID_ABS_NONE ? car->ctrl.brakeHelp != 0 : !car->ctrl.absOff;
}

void ForceFeedbackManager::physicsStep(tCarElt *car, float dt, int index, float beyond)
{
    if (!this->initialized)
        return;

    // Cheap enough, but not worth 500 times per second: refreshed when the
    // configuration is read, and when the wheel is released (pause menu).
    CarState &state = this->states[car->index];

    if (!state.configured || state.index != index)
        updateSettings(car, index);

    if (!state.enabled)
    {
        this->force = 0;
        return;
    }

    FfbInput in;

    in.dt = dt;
    in.speed = std::fabs(car->_speed_x);
    in.alignTorque = car->_steerTqAlign;
    in.lateral = 0.0f;
    in.lockSlip = in.lockNear = 0.0f;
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
        {
            const float locking = 1.0f - std::fabs(surface) / in.speed;

            in.lockSlip = std::max(in.lockSlip, locking);
            // Along the wheel, the best braking comes sooner than the best cornering: see wheel.cpp of the physics
            if (optimum > 0.0f && !absWorks(car))
                in.lockNear = std::max(in.lockNear, 1.25f * locking / optimum);
        }
    }

    in.loadRight = car->_wheelFz(FRNT_RGT);
    in.loadLeft = car->_wheelFz(FRNT_LFT);
    in.steer = car->_steerCmd;
    in.beyond = beyond;
    in.engineSpeed = car->_enginerpm;

    // Ground under the front wheels
    static const struct { float texture, grain; } Grounds[] =
    {
        {0.10f, 0.45f}, // asphalt
        {0.35f, 0.40f}, // kerb, on top of its actual shape
        {0.60f, 0.90f}, // grass
        {1.00f, 0.70f}, // dirt, gravel
        {0.45f, 1.60f}, // snow
        {0.12f, 0.80f}, // ice
        {1.00f, 0.55f}  // gravel trap
    };

    in.texture = in.grain = 0.0f;
    // Friction of the usual tyres there, see surface.cpp of the physics
    static const struct { float loose, mu; } Loose[] = {{0, 1}, {0, 1}, {1, 0.50f}, {1, 0.70f}, {1, 0.45f}, {1, 0.25f}, {1, 0.50f}};
    in.loose = in.groundMu = in.depth = in.rut = in.soft = in.rearSlip = 0.0f;

    for (int i = FRNT_RGT; i <= FRNT_LFT; i++)
    {
        const tTrackSeg *seg = car->_wheelSeg(i);
        const int kind = seg && seg->surface ? seg->surface->kind : 0;
        const int k = kind >= 0 && kind < 7 ? kind : 0;

        if (car->_wheelFz(i) > 0.0f)
            // Less of it where the cars have swept the gravel away
            in.texture += 0.5f * Grounds[k].texture * (kind == TR_KIND_DIRT
                ? 0.55f + 0.45f * std::min(1.0f, (float)car->priv.wheel[i].loose / 0.02f) : 1.0f);
        in.grain += 0.5f * Grounds[k].grain;
        in.loose += 0.5f * Loose[k].loose;
        in.groundMu += 0.5f * Loose[k].mu;
        in.soft += kind == TR_KIND_GRASS ? 0.5f : 0.0f;
        in.depth += 0.5f * (kind == TR_KIND_GRAVEL ? 1.0f : std::min(1.0f, (float)car->priv.wheel[i].loose / 0.03f));
        in.rut += 0.5f * std::min(1.0f, (float)car->priv.wheel[i].rut / 0.05f);
    }

    for (int i = REAR_RGT; i <= REAR_LFT; i++)
    {
        const float load = car->_wheelFz(REAR_RGT) + car->_wheelFz(REAR_LFT);

        if (load > 1.0f && car->_wheelSlipOpt(i) > 0.0f)
            in.rearSlip += std::fabs(car->_wheelSlipSide(i)) / std::max(3.0f, in.speed) / car->_wheelSlipOpt(i) * car->_wheelFz(i) / load;
    }

    // Some cars have a made up rotation: see rthumandriver
    const float lock = std::max(0.05f, (float)car->_steerLock), ratio = car->_steerWheelRot / 2.0f / lock;
    in.wheelAngle = in.steer * (ratio >= 7.0f && ratio <= 25.0f ? car->_steerWheelRot / 2.0f : std::min(14.0f * lock, 7.85f));

    in.abs = !absWorks(car) || car->_brakeCmd <= 0.0f ? 0.0f
        : clampf((in.lockSlip - 0.06f) / 0.05f, 0.0f, 1.0f);
    // Some gearboxes go through neutral: compare with the last gear engaged
    in.shiftUp = in.shiftDown = 0.0f;
    if (car->_gear > 0 && car->_gear != state.gear)
    {
        const float revs = car->_enginerpmRedLine > 0.0f
            ? clampf(car->_enginerpm / car->_enginerpmRedLine, 0.0f, 1.0f) : 0.5f;

        if (state.gear > 0 && car->_gear > state.gear)
            in.shiftUp = 0.35f + 0.65f * car->_accelCmd * revs;
        else if (state.gear > 0)
            in.shiftDown = 0.35f + 0.65f * revs;
        state.gear = car->_gear;
    }
    else if (car->_gear < 0)
        state.gear = 0;
    in.impact = 0.0f;

    if (car->_dammage > state.damage)
        // Towards the side the car is pushed to
        in.impact = std::copysign(clampf((car->_dammage - state.damage) / 150.0f, 0.15f, 1.0f),
                                  car->_accel_y);
    state.damage = car->_dammage;

    const float result = state.engine.step(in, state.settings);

    this->force = (int)(result * 32767.0f);
    car->priv.steerForce = result;
    for (int i = 0; i < 4; i++)
        car->priv.steerPart[i] = state.engine.parts()[i] * (state.settings.reverse ? -1.0f : 1.0f);
    gfctrlJoyForceSample(index, result, dt, state.rate);
}

float ForceFeedbackManager::wheelRotation() const
{
    const int degrees = getValue("globalEffect", "rotation", 900);

    return degrees <= 0 ? 0.0f : clampf((float)degrees, 90.0f, 2520.0f) * (float)(PI / 180.0);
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
