/***************************************************************************

    file                 : wheel.cpp
    created              : Sun Mar 19 00:09:06 CET 2000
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

#include <tgf.h>
#include "sim.h"
#include "surface.h"
#include "tumble.h"

static const char *WheelSect[4] = {SECT_FRNTRGTWHEEL, SECT_FRNTLFTWHEEL, SECT_REARRGTWHEEL, SECT_REARLFTWHEEL};
static const char *SuspSect[4] = {SECT_FRNTRGTSUSP, SECT_FRNTLFTSUSP, SECT_REARRGTSUSP, SECT_REARLFTSUSP};
static const char *BrkSect[4] = {SECT_FRNTRGTBRAKE, SECT_FRNTLFTBRAKE, SECT_REARRGTBRAKE, SECT_REARLFTBRAKE};

static bool tyredeg_enabled(const tCar *car)
{
    return car->options->tyre_temperature && car->features & FEAT_TIRETEMPDEG;
}

// How much the tyre gives way under a load. T. B. Rhyne, Development of a Vertical Stiffness Relationship for Belted Radial
// Tires, Tire Science and Technology 33 (2005): in kg/mm, from the pressure (kPa), the width and the rim (mm) and the height
// of the sides (% of the width). Within a few % of the measures he gives.
static void SimWheelTyreSpring(tCar *car, int index, tdble width)
{
    void *hdle = car->params;
    tWheel *wheel = &(car->wheel[index]);
    const tdble rim = GfParmGetNum(hdle, WheelSect[index], PRM_RIMDIAM, (char*)NULL, 0.33f) * 1000.0f;
    const tdble side = MAX(0.02f, wheel->radius - rim / 2000.0f);
    const tdble sn = width * 1000.0f, ar = MAX(20.0f, MIN(90.0f, 100.0f * side / width));
    const tdble k = 0.00028f * (wheel->pressure / 1000.0f) * sqrt((1.03f - 0.004f * ar) * sn * (sn * ar / 50.0f + rim)) + 3.45f;

    wheel->tyreK = MAX(60000.0f, GfParmGetNum(hdle, WheelSect[index], "tyre stiffness", (char*)NULL, k * 9807.0f));
    // A few % of critical: rubber damps little. Usual order in quarter car models, an estimate for these tyres.
    wheel->tyreC = MAX(0.0f, GfParmGetNum(hdle, WheelSect[index], "tyre damping", (char*)NULL,
                                          2.0f * 0.05f * sqrt(wheel->tyreK * wheel->unsprung)));

    const tdble still = wheel->weight0 / wheel->tyreK;

    wheel->tyreRoom = MAX(0.01f, 0.70f * side - still);
    // The belt is stiff: the contact is shorter than the chord of a circle crushed as much. 0.7: estimate.
    wheel->patch = 0.7f * 2.0f * sqrt(2.0f * wheel->radius * still);
    GfLogInfo("%s: wheel %d, tyre %.0f kN/m, %.0f N.s/m, unsprung mass %.0f kg, contact %.0f mm\n", car->carElt->_carName, index,
              wheel->tyreK / 1000.0f, wheel->tyreC, wheel->unsprung, wheel->patch * 1000.0f);
}

// Load of the tyre on the ground, from how much it is crushed beyond the static one
static tdble tyreLoad(const tWheel *wheel, tdble crush, tdble speed)
{
    const tdble spring = wheel->weight0 + wheel->tyreK * crush;

    if (spring <= 0.0f)
        return 0.0f;

    // The rim through the tyre: a knock, that gives little back
    const tdble rim = crush > wheel->tyreRoom ? 1.0e6f * (crush - wheel->tyreRoom) * (speed > 0.0f ? 1.0f : 0.15f) : 0.0f;

    return MAX(0.0f, spring + wheel->tyreC * speed + rim);
}

// Bumps under the whole contact, and not at a point: the tyre swallows the shortest
static tdble reliefUnder(const tCar *car, const tWheel *wheel, tdble width)
{
    const tTrackSurface *surface = wheel->trkPos.seg->surface;

    if (surface->relief <= 0.0f)
        return 0.0f;

    static const tdble Along[3] = {-0.3873f, 0.0f, 0.3873f}, Weight[3] = {5.0f / 18.0f, 8.0f / 18.0f, 5.0f / 18.0f};
    const tdble a = car->DynGCg.pos.az + wheel->steer, c = cos(a), s = sin(a);
    tdble sum = 0.0f;

    for (int i = 0; i < 3; i++)
        for (int j = -1; j <= 1; j += 2)
        {
            const tdble x = Along[i] * wheel->patch, y = 0.2887f * j * width;

            sum += 0.5f * Weight[i] * SimSurfaceRelief(surface, wheel->pos.x + x * c - y * s, wheel->pos.y + x * s + y * c);
        }
    return sum;
}

void SimWheelConfig(tCar *car, int index)
{
    void *hdle = car->params;
    char		path[256];
    tCarElt *carElt = car->carElt;
    tWheel *wheel = &(car->wheel[index]);
    tdble rimdiam, tirewidth, tireratio, tireheight, patchLen;
    tdble Ca, RFactor, EFactor;
    tCarSetupItem *setupToe = &(car->carElt->setup.toe[index]);
    tCarSetupItem *setupCamber = &(car->carElt->setup.camber[index]);
    tCarSetupItem *setupPressure = &(car->carElt->setup.tirePressure[index]);
    tCarSetupItem *setupOpLoad = &(car->carElt->setup.tireOpLoad[index]);
    tCarSetupItem *setupCompound = &(car->carElt->setup.tireCompound);

    /* Note: ride height is already read in SimAxleConfig() */

    setupToe->desired_value = setupToe->min = setupToe->max = 0.0f;
    GfParmGetNumWithLimits(hdle, WheelSect[index], PRM_TOE, (char*)NULL, &(setupToe->desired_value), &(setupToe->min), &(setupToe->max));
    setupToe->changed = true;
    setupToe->stepsize = (tdble) DEG2RAD(0.1);

    setupCamber->desired_value = setupCamber->min = setupCamber->max = 0.0f;
    GfParmGetNumWithLimits(hdle, WheelSect[index], PRM_CAMBER, (char*)NULL, &(setupCamber->desired_value), &(setupCamber->min), &(setupCamber->max));
    setupCamber->changed = true;
    setupCamber->stepsize = (tdble) DEG2RAD(0.1);

    setupPressure->desired_value = setupPressure->min = setupPressure->max = 138000;
    GfParmGetNumWithLimits(hdle, WheelSect[index], PRM_PRESSURE, (char*)NULL, &(setupPressure->desired_value), &(setupPressure->min), &(setupPressure->max));
    setupPressure->changed = true;
    setupPressure->stepsize = 10000;
    GfLogInfo(" # Car pressure tire simu = %.2f\n", setupPressure->desired_value);

    setupOpLoad->desired_value = setupOpLoad->min = setupOpLoad->max = wheel->weight0 * 1.2f;
    GfParmGetNumWithLimits(hdle, WheelSect[index], PRM_OPLOAD, (char*)NULL, &(setupOpLoad->desired_value), &(setupOpLoad->min), &(setupOpLoad->max));
    setupOpLoad->changed = true;
    setupOpLoad->stepsize = 100;

    // By default, the best tyre for the current conditions. Robots get it if they
    // did not think of a suitable one themselves.
    const int best = SimSurfaceBestCompound();
    setupCompound->desired_value = 0;
    GfParmGetNumWithLimits(hdle, SECT_TIRESET, PRM_COMPOUNDS_SET, (char*)NULL, &(setupCompound->desired_value), &(setupCompound->min), &(setupCompound->max));
    setupCompound->min = TYRE_SOFT;
    setupCompound->max = TYRE_NB - 1;
    if (setupCompound->desired_value < 1 || setupCompound->desired_value > setupCompound->max
        || (carElt->_driverType != RM_DRV_HUMAN && best >= TYRE_INTER))
        setupCompound->desired_value = best;
    setupCompound->changed = true;
    setupCompound->stepsize = 1;

    // Additional parameters for the tire wear model
    wheel->treadThinkness	= GfParmGetNum(hdle, WheelSect[index], PRM_TREADTHICKNESS, (char*)NULL, 0.005f);		// default 5 [mm]
    tdble rimmass = GfParmGetNum(hdle, WheelSect[index], PRM_RIMMASS, (char*)NULL, 7.0f);							// default 7 [kg]
    wheel->hysteresisFactor = GfParmGetNum(hdle, WheelSect[index], PRM_HYSTERESIS, (char*)NULL, 1.0f);				// default 1.0 [-]
	wheel->coolingFactor = GfParmGetNum(hdle, WheelSect[index], PRM_TIRECOOLING, (char*)NULL, 0.0f);				// default 0.0 [-] maintain compatibility with older cars
	wheel->latHeatFactor = GfParmGetNum(hdle, WheelSect[index], PRM_LATMUHEATING, (char*)NULL, 0.0f);				// default 0.0 [-]
	wheel->longHeatFactor = GfParmGetNum(hdle, WheelSect[index], PRM_LONGMUHEATING, (char*)NULL, 0.0f);				// default 0.0 [-]
	wheel->tireSpeedCoolFactor = GfParmGetNum(hdle, WheelSect[index], PRM_TIRESPDCOOLING, (char*)NULL, 0.0f);		// default 0.0 [-] but recommend 0.5-1.25 for most cars
	wheel->tireTreadDrainFactor = GfParmGetNum(hdle, WheelSect[index], PRM_TREADDRAINSPD, (char*)NULL, 0.0);		// default 0
    wheel->wearFactor = GfParmGetNum(hdle, WheelSect[index], PRM_WEAR, (char*)NULL, 1.0f);

	if (car->features & FEAT_COMPOUNDS)
	{
		sprintf(path, "%s/%s/%s", WheelSect[index], SECT_COMPOUNDS, SECT_SOFT);
		wheel->hysteresisFactorC[1] = GfParmGetNum(hdle, path, PRM_HYSTERESIS, (char*)NULL, wheel->hysteresisFactor);
		wheel->coolingFactorC[1] = GfParmGetNum(hdle, path, PRM_TIRECOOLING, (char*)NULL, wheel->coolingFactor);
		wheel->latHeatFactorC[1] = GfParmGetNum(hdle, path, PRM_LATMUHEATING, (char*)NULL, wheel->latHeatFactor);
		wheel->longHeatFactorC[1] = GfParmGetNum(hdle, path, PRM_LONGMUHEATING, (char*)NULL, wheel->longHeatFactor);
		wheel->tireSpeedCoolFactorC[1] = GfParmGetNum(hdle, path, PRM_TIRESPDCOOLING, (char*)NULL, wheel->tireSpeedCoolFactor);
		wheel->tireTreadDrainFactorC[1] = GfParmGetNum(hdle, path, PRM_TREADDRAINSPD, (char*)NULL, wheel->tireTreadDrainFactor);
		wheel->wearFactorC[1] = GfParmGetNum(hdle, path, PRM_WEAR, (char*)NULL, wheel->wearFactor);

		sprintf(path, "%s/%s/%s", WheelSect[index], SECT_COMPOUNDS, SECT_MEDIUM);
		wheel->hysteresisFactorC[2] = GfParmGetNum(hdle, path, PRM_HYSTERESIS, (char*)NULL, wheel->hysteresisFactor);
		wheel->coolingFactorC[2] = GfParmGetNum(hdle, path, PRM_TIRECOOLING, (char*)NULL, wheel->coolingFactor);
		wheel->latHeatFactorC[2] = GfParmGetNum(hdle, path, PRM_LATMUHEATING, (char*)NULL, wheel->latHeatFactor);
		wheel->longHeatFactorC[2] = GfParmGetNum(hdle, path, PRM_LONGMUHEATING, (char*)NULL, wheel->longHeatFactor);
		wheel->tireSpeedCoolFactorC[2] = GfParmGetNum(hdle, path, PRM_TIRESPDCOOLING, (char*)NULL, wheel->tireSpeedCoolFactor);
		wheel->tireTreadDrainFactorC[2] = GfParmGetNum(hdle, path, PRM_TREADDRAINSPD, (char*)NULL, wheel->tireTreadDrainFactor);
		wheel->wearFactorC[2] = GfParmGetNum(hdle, path, PRM_WEAR, (char*)NULL, wheel->wearFactor);

		sprintf(path, "%s/%s/%s", WheelSect[index], SECT_COMPOUNDS, SECT_HARD);
		wheel->hysteresisFactorC[3] = GfParmGetNum(hdle, path, PRM_HYSTERESIS, (char*)NULL, wheel->hysteresisFactor);
		wheel->coolingFactorC[3] = GfParmGetNum(hdle, path, PRM_TIRECOOLING, (char*)NULL, wheel->coolingFactor);
		wheel->latHeatFactorC[3] = GfParmGetNum(hdle, path, PRM_LATMUHEATING, (char*)NULL, wheel->latHeatFactor);
		wheel->longHeatFactorC[3] = GfParmGetNum(hdle, path, PRM_LONGMUHEATING, (char*)NULL, wheel->longHeatFactor);
		wheel->tireSpeedCoolFactorC[3] = GfParmGetNum(hdle, path, PRM_TIRESPDCOOLING, (char*)NULL, wheel->tireSpeedCoolFactor);
		wheel->tireTreadDrainFactorC[3] = GfParmGetNum(hdle, path, PRM_TREADDRAINSPD, (char*)NULL, wheel->tireTreadDrainFactor);
		wheel->wearFactorC[3] = GfParmGetNum(hdle, path, PRM_WEAR, (char*)NULL, wheel->wearFactor);

		sprintf(path, "%s/%s/%s", WheelSect[index], SECT_COMPOUNDS, SECT_WET);
		wheel->hysteresisFactorC[4] = GfParmGetNum(hdle, path, PRM_HYSTERESIS, (char*)NULL, wheel->hysteresisFactor);
		wheel->coolingFactorC[4] = GfParmGetNum(hdle, path, PRM_TIRECOOLING, (char*)NULL, wheel->coolingFactor);
		wheel->latHeatFactorC[4] = GfParmGetNum(hdle, path, PRM_LATMUHEATING, (char*)NULL, wheel->latHeatFactor);
		wheel->longHeatFactorC[4] = GfParmGetNum(hdle, path, PRM_LONGMUHEATING, (char*)NULL, wheel->longHeatFactor);
		wheel->tireSpeedCoolFactorC[4] = GfParmGetNum(hdle, path, PRM_TIRESPDCOOLING, (char*)NULL, wheel->tireSpeedCoolFactor);
		wheel->tireTreadDrainFactorC[4] = GfParmGetNum(hdle, path, PRM_TREADDRAINSPD, (char*)NULL, 1.5f);
		wheel->wearFactorC[4] = GfParmGetNum(hdle, path, PRM_WEAR, (char*)NULL, wheel->wearFactor);

		sprintf(path, "%s/%s/%s", WheelSect[index], SECT_COMPOUNDS, SECT_EXTREM_WET);
		wheel->hysteresisFactorC[5] = GfParmGetNum(hdle, path, PRM_HYSTERESIS, (char*)NULL, wheel->hysteresisFactor);
		wheel->coolingFactorC[5] = GfParmGetNum(hdle, path, PRM_TIRECOOLING, (char*)NULL, wheel->coolingFactor);
		wheel->latHeatFactorC[5] = GfParmGetNum(hdle, path, PRM_LATMUHEATING, (char*)NULL, wheel->latHeatFactor);
		wheel->longHeatFactorC[5] = GfParmGetNum(hdle, path, PRM_LONGMUHEATING, (char*)NULL, wheel->longHeatFactor);
		wheel->tireSpeedCoolFactorC[5] = GfParmGetNum(hdle, path, PRM_TIRESPDCOOLING, (char*)NULL, wheel->tireSpeedCoolFactor);
		wheel->tireTreadDrainFactorC[5] = GfParmGetNum(hdle, path, PRM_TREADDRAINSPD, (char*)NULL, 3.0f);
		wheel->wearFactorC[5] = GfParmGetNum(hdle, path, PRM_WEAR, (char*)NULL, wheel->wearFactor);

		for (int k = 6; k < TYRE_NB; k++)
		{
			wheel->hysteresisFactorC[k] = wheel->hysteresisFactor;
			wheel->coolingFactorC[k] = wheel->coolingFactor;
			wheel->latHeatFactorC[k] = wheel->latHeatFactor;
			wheel->longHeatFactorC[k] = wheel->longHeatFactor;
			wheel->tireSpeedCoolFactorC[k] = wheel->tireSpeedCoolFactor;
			wheel->tireTreadDrainFactorC[k] = wheel->tireTreadDrainFactor;
			wheel->wearFactorC[k] = wheel->wearFactor;
		}

		/*if (SimRain < 1)
		{
			wheel->hysteresisFactorC[4] *= 1.5;
			wheel->hysteresisFactorC[5] *= 2.0;
			wheel->wearFactorC[4] *= 3.5;
			wheel->wearFactorC[5] *= 3.5;
			GfLogInfo("# Simu wear factor compound with no rain wet = %.4f - extreme wet = %.4f\n",
								  wheel->wearFactorC[4], wheel->wearFactorC[5]);
		}*/
	}

    rimdiam               = GfParmGetNum(hdle, WheelSect[index], PRM_RIMDIAM, (char*)NULL, 0.33f);
    tirewidth             = GfParmGetNum(hdle, WheelSect[index], PRM_TIREWIDTH, (char*)NULL, 0.145f);
    tireheight            = GfParmGetNum(hdle, WheelSect[index], PRM_TIREHEIGHT, (char*)NULL, -1.0f);
    tireratio             = GfParmGetNum(hdle, WheelSect[index], PRM_TIRERATIO, (char*)NULL, 0.75f);
    wheel->mu             = GfParmGetNum(hdle, WheelSect[index], PRM_MU, (char*)NULL, 1.0f);
	wheel->muWet = GfParmGetNum(hdle, WheelSect[index], PRM_MUWET, (char*)NULL, 1.0f);

	if (car->features & FEAT_COMPOUNDS && car->options->compounds)
	{
		sprintf(path, "%s/%s/%s", WheelSect[index], SECT_COMPOUNDS, SECT_SOFT);
		wheel->muC[1] = GfParmGetNum(hdle, path, PRM_MU, (char*)NULL, wheel->mu);
		wheel->muWetC[1] = GfParmGetNum(hdle, path, PRM_MUWET, (char*)NULL, wheel->muC[1]);

		sprintf(path, "%s/%s/%s", WheelSect[index], SECT_COMPOUNDS, SECT_MEDIUM);
		wheel->muC[2] = GfParmGetNum(hdle, path, PRM_MU, (char*)NULL, wheel->mu);
		wheel->muWetC[2] = GfParmGetNum(hdle, path, PRM_MUWET, (char*)NULL, wheel->muC[2]);

		sprintf(path, "%s/%s/%s", WheelSect[index], SECT_COMPOUNDS, SECT_HARD);
		wheel->muC[3] = GfParmGetNum(hdle, path, PRM_MU, (char*)NULL, wheel->mu);
		wheel->muWetC[3] = GfParmGetNum(hdle, path, PRM_MUWET, (char*)NULL, wheel->muC[3]);

		sprintf(path, "%s/%s/%s", WheelSect[index], SECT_COMPOUNDS, SECT_WET);
		wheel->muC[4] = GfParmGetNum(hdle, path, PRM_MU, (char*)NULL, wheel->mu);
		wheel->muWetC[4] = GfParmGetNum(hdle, path, PRM_MUWET, (char*)NULL, wheel->muC[4] * 1.05);

		sprintf(path, "%s/%s/%s", WheelSect[index], SECT_COMPOUNDS, SECT_EXTREM_WET);
		wheel->muC[5] = GfParmGetNum(hdle, path, PRM_MU, (char*)NULL, wheel->mu);
		wheel->muWetC[5] = GfParmGetNum(hdle, path, PRM_MUWET, (char*)NULL, wheel->muC[5] * 1.05);
		GfLogInfo("# Simu MU compound soft = %.3f - medium = %.3f - hard = %.3f - wet = %.3f - extreme wet = %.3f\n",
			wheel->muC[1], wheel->muC[2], wheel->muC[3], wheel->muC[4], wheel->muC[5]);
		GfLogInfo("# Simu MU WET compound soft = %.3f - medium = %.3f - hard = %.3f - wet = %.3f - extreme wet = %.3f\n",
			wheel->muWetC[1], wheel->muWetC[2], wheel->muWetC[3], wheel->muWetC[4], wheel->muWetC[5]);

		wheel->muC[6] = wheel->muC[7] = wheel->muWetC[6] = wheel->muWetC[7] = wheel->mu;
		wheel->ownMu = wheel->muC[1] != wheel->mu || wheel->muC[2] != wheel->mu
			|| wheel->muC[3] != wheel->mu || wheel->muC[4] != wheel->mu;

		/*if(SimRain < 1)
		{
			wheel->muC[4] -= 0.2;
			wheel->muC[5] -= 0.3;
			GfLogInfo("# Simu MU compound with no rain wet = %.3f - extreme wet = %.3f\n",
					  wheel->muC[4], wheel->muC[5]);
		}*/
	}

    wheel->I              = GfParmGetNum(hdle, WheelSect[index], PRM_INERTIA, (char*)NULL, 1.5f);
    //BUG: the next line should go after SimBrakeConfig to have an effect
    wheel->I += wheel->brake.I; // add brake inertia
    wheel->staticPos.y    = GfParmGetNum(hdle, WheelSect[index], PRM_YPOS, (char*)NULL, 0.0f);
    Ca                    = GfParmGetNum(hdle, WheelSect[index], PRM_CA, (char*)NULL, 30.0f);
    RFactor               = GfParmGetNum(hdle, WheelSect[index], PRM_RFACTOR, (char*)NULL, 0.8f);
    EFactor               = GfParmGetNum(hdle, WheelSect[index], PRM_EFACTOR, (char*)NULL, 0.7f);
    wheel->lfMax          = GfParmGetNum(hdle, WheelSect[index], PRM_LOADFMAX, (char*)NULL, 1.6f);
    wheel->lfMin          = GfParmGetNum(hdle, WheelSect[index], PRM_LOADFMIN, (char*)NULL, 0.8f);
    wheel->AlignTqFactor  = GfParmGetNum(hdle, WheelSect[index], PRM_ALIGNTQFACTOR, (char*)NULL, 0.6f);
	wheel->LatMuFactor    = GfParmGetNum(hdle, WheelSect[index], PRM_LATMUFACTOR, (char*)NULL, 1.0f);
	wheel->LongMuFactor   = GfParmGetNum(hdle, WheelSect[index], PRM_LONGMUFACTOR, (char*)NULL, 1.0f);
    wheel->mass           = GfParmGetNum(hdle, WheelSect[index], PRM_MASS, (char*)NULL, 20.0f);
    // Tyres of the car on loose grounds, against the usual ones of their kind; studs of the snow ones, against those of rally
    wheel->looseMu        = GfParmGetNum(hdle, WheelSect[index], "loose mu factor", (char*)NULL, 1.0f);
    wheel->studs          = GfParmGetNum(hdle, WheelSect[index], "studs factor", (char*)NULL, 1.0f);
    wheel->relief         = 0.0f;
    wheel->tcsSlip        = 0.0f;
    wheel->hubSet         = false;
    wheel->settling       = 0;
    wheel->crush = wheel->crushV = 0.0f;
    // What hangs under the suspension besides the wheel: hub, caliper, half of the arms and of the shaft. 15 kg is an estimate.
    wheel->unsprung       = MAX(8.0f, GfParmGetNum(hdle, WheelSect[index], "unsprung mass", (char*)NULL, wheel->mass + 15.0f));

    wheel->lfMin = MIN(0.9f, wheel->lfMin);
    wheel->lfMax = MAX(1.1f, wheel->lfMax);

    if (wheel->AlignTqFactor < 0.1f )
    {
        wheel->AlignTqFactor = 0.1f;
    }

    // Absolute pressure of cold tire.
    wheel->pressure = MIN(setupPressure->max, MAX(setupPressure->min, setupPressure->desired_value));
    wheel->currentPressure	= wheel->pressure; //MIN(setupPressure->max, MAX(setupPressure->min, setupPressure->desired_value));

    if (car->features & FEAT_COMPOUNDS && car->options->compounds)
    {
        wheel->tireSet = MIN(setupCompound->max, MAX(setupCompound->min, setupCompound->desired_value));
        wheel->mu = wheel->muC[wheel->tireSet];
        wheel->hysteresisFactor = wheel->hysteresisFactorC[wheel->tireSet];
        wheel->wearFactor = wheel->wearFactorC[wheel->tireSet];
    }

    RFactor = MIN(1.0f, RFactor);
    RFactor = MAX(0.1f, RFactor);
    EFactor = MIN(1.0f, EFactor);

    if (tireheight > 0.0)
        wheel->radius = rimdiam / 2.0f + tireheight;
    else
        wheel->radius = rimdiam / 2.0f + tirewidth * tireratio;

    patchLen = wheel->weight0 / (tirewidth * wheel->pressure);
    wheel->tireSpringRate = wheel->weight0 / (wheel->radius * (1.0f - cos(asin(patchLen / (2.0f * wheel->radius)))));
    wheel->relPos.x = wheel->staticPos.x = car->axle[index/2].xpos;
    wheel->relPos.y = wheel->staticPos.y;
    /* BUG? susp.spring.x0 is still 0 here, maybe move after SimSuspReConfig in SimWheelReConfig? */
    wheel->relPos.z = wheel->radius - wheel->susp.spring.x0;
    wheel->relPos.ay = wheel->relPos.az = 0.0f;
    wheel->steer = 0.0f;

    /* temperature and degradation */
    wheel->Tinit = GfParmGetNum(hdle, WheelSect[index], PRM_INITTEMP, (char*)NULL, Tair);
    wheel->treadDepth = 1.0;
    wheel->Topt = GfParmGetNum(hdle, WheelSect[index], PRM_OPTTEMP, (char*)NULL, 350.0f);

    if ((car->features & FEAT_COMPOUNDS) && car->options->compounds)
    {
        sprintf(path, "%s/%s/%s", WheelSect[index], SECT_COMPOUNDS, SECT_SOFT);
        wheel->TinitC[1] = GfParmGetNum(hdle, path, PRM_INITTEMP, (char*)NULL, wheel->Tinit);
        wheel->ToptC[1] = GfParmGetNum(hdle, path, PRM_OPTTEMP, (char*)NULL, wheel->Topt);

        sprintf(path, "%s/%s/%s", WheelSect[index], SECT_COMPOUNDS, SECT_MEDIUM);
        wheel->TinitC[2] = GfParmGetNum(hdle, path, PRM_INITTEMP, (char*)NULL, wheel->Tinit);
        wheel->ToptC[2] = GfParmGetNum(hdle, path, PRM_OPTTEMP, (char*)NULL, wheel->Topt);

        sprintf(path, "%s/%s/%s", WheelSect[index], SECT_COMPOUNDS, SECT_HARD);
        wheel->TinitC[3] = GfParmGetNum(hdle, path, PRM_INITTEMP, (char*)NULL, wheel->Tinit);
        wheel->ToptC[3] = GfParmGetNum(hdle, path, PRM_OPTTEMP, (char*)NULL, wheel->Topt);

        sprintf(path, "%s/%s/%s", WheelSect[index], SECT_COMPOUNDS, SECT_WET);
        wheel->TinitC[4] = GfParmGetNum(hdle, path, PRM_INITTEMP, (char*)NULL, wheel->Tinit);
        wheel->ToptC[4] = GfParmGetNum(hdle, path, PRM_OPTTEMP, (char*)NULL, wheel->Topt);

        sprintf(path, "%s/%s/%s", WheelSect[index], SECT_COMPOUNDS, SECT_EXTREM_WET);
        wheel->TinitC[5] = GfParmGetNum(hdle, path, PRM_INITTEMP, (char*)NULL, wheel->Tinit);
        wheel->ToptC[5] = GfParmGetNum(hdle, path, PRM_OPTTEMP, (char*)NULL, wheel->Topt);

        for (int k = 1; k < TYRE_NB; k++)
        {
            // Not given by the car: from the table
            if (k > 5 || wheel->ToptC[k] == wheel->Topt)
                wheel->ToptC[k] = SimCompounds[k].Topt;
            if (k > 5)
                wheel->TinitC[k] = wheel->Tinit;
            // Tyre warmers are for slicks
            if (k >= TYRE_INTER)
                wheel->TinitC[k] = MIN(wheel->TinitC[k], MAX(Tair, 293.15f));
        }

        GfLogInfo("# Simu Optimal temperature compound soft = %.3f - medium = %.3f - hard = %.3f - wet = %.3f - extreme wet = %.3f\n",
                  wheel->ToptC[1] -273.15, wheel->ToptC[2] - 273.15, wheel->ToptC[3] - 273.15, wheel->ToptC[4] - 273.15, wheel->ToptC[5] - 273.15);

        wheel->Tinit = wheel->TinitC[wheel->tireSet];
        wheel->Topt = wheel->ToptC[wheel->tireSet];
    }

    if (tyredeg_enabled(car))
    {
        wheel->Ttire = wheel->Tinit;
    }
    else
    {
        wheel->Ttire = wheel->Topt;
    }

    //wheel->heatingm -=SimRain;
    const tdble rubberDensity = 930.0f;	// Density of Rubber (NR) in [kg/m^3].
    wheel->treadMass = (2.0f*wheel->radius - wheel->treadThinkness)*PI*tirewidth*wheel->treadThinkness*rubberDensity;
    wheel->baseMass = wheel->mass - wheel->treadMass - rimmass;

    if (wheel->baseMass < 0.0f)
    {
        wheel->baseMass = 3.0f;
        GfError("Wheel mass minus tire tread mass minus rim mass is smaller than 0.0kg, setting it to 3.0 kg");
    }

    // Surface area for convection model
    tdble innerRadius = rimdiam / 2.0f;
    tdble tireSideArea = PI*(wheel->radius*wheel->radius - innerRadius*innerRadius);
    wheel->tireConvectionSurface = 2.0f*(PI*tirewidth*wheel->radius + tireSideArea);

    // Mass of gas in the tire m=P*V/(R*T)
    tdble temperature = Tair;		// Kelvin
    tdble volume = tireSideArea*tirewidth;		// meter*meter*meter
    tdble nitrogenR = 296.8f;					// Joule/(kg*Kelvin), N2

    wheel->tireGasMass = (wheel->pressure * volume) / (nitrogenR * temperature);	// kg

    /* components */
    SimSuspConfig(car, hdle, SuspSect[index], &(wheel->susp), index);
    SimBrakeConfig(hdle, BrkSect[index], &(wheel->brake));

    carElt->_rimRadius(index) = rimdiam / 2.0f;

    if (tireheight > 0.0)
        carElt->_tireHeight(index) = tireheight;
    else
        carElt->_tireHeight(index) = tirewidth * tireratio;

    carElt->_tireWidth(index) = tirewidth;
    carElt->_brakeDiskRadius(index) = wheel->brake.radius;
    carElt->_wheelRadius(index) = wheel->radius;

    /* initialize carElt values even if tire temperature and wear feature is not enabled */
    carElt->_tyreT_opt(index) = wheel->Topt;
    carElt->_tyreT_in(index) = wheel->Ttire;
    carElt->_tyreT_mid(index) = wheel->Ttire;
    carElt->_tyreT_out(index) = wheel->Ttire;
    carElt->_tyreCondition(index) = 1.0;
    carElt->_tyreTreadDepth(index) = wheel->treadDepth;
    carElt->_tyreCurrentPressure(index) = wheel->pressure;
    carElt->_tyreCompound(index) = wheel->tireSet;

    wheel->mfC = (tdble)(2.0 - asin(RFactor) * 2.0 / PI);
    wheel->mfE = EFactor;

	// increase stiffness factor when temperature and pressure increases
	// but only if temperature feature is enabled.
	if (car->features & FEAT_TIRETEMPDEG)
	{
		//wheel->mfB = ((Ca*0.50) + (wheel->currentPressure * 0.0001)) / wheel->mfC;

		wheel->mfB = Ca / wheel->mfC;
	}
	else
	{
		wheel->mfB = Ca / wheel->mfC;
	}

    wheel->lfK = log((1.0f - wheel->lfMin) / (wheel->lfMax - wheel->lfMin));

    wheel->feedBack.I += wheel->I;
    wheel->feedBack.spinVel = 0.0f;
    wheel->feedBack.Tq = 0.0f;
    wheel->feedBack.brkTq = 0.0f;
    wheel->torques.x = wheel->torques.y = wheel->torques.z = 0.0f;

    /* calculate optimal slip value */
    tdble s, Bx, low, high;
    int i;
    //wheel->mfC * atan(Bx * (1.0f - wheel->mfE) + wheel->mfE * atan(Bx)) == PI/2
    low = 0.0;
    high = wheel->mfB;

    if (wheel->mfC * atan(high * (1.0f - wheel->mfE) + wheel->mfE * atan(high)) < PI_2)
    {
        /* tire parameters are unphysical*/
        s = 1.0;
        GfLogWarning("Tire magic curve parameters are unphysical!");
    }
    else
    {
        for (i = 0; i < 32; i++)
        {
            Bx = (tdble)(0.5 * (low + high));
            if (wheel->mfC * atan(Bx * (1.0f - wheel->mfE) + wheel->mfE * atan(Bx)) < PI_2)
            {
                low = Bx;
            }
            else
            {
                high = Bx;
            }
        }

        s = (tdble)(0.5 * (low + high) / wheel->mfB);
    }

    wheel->slipOpt = wheel->slipOptBase = s;
    wheel->Tcore = wheel->Ttire;

    car->carElt->_wheelSlipOpt(index) = s;
    GfLogInfo("SimuV4 MU = %.3f - Topt = %.2f - Tinit = %.2f - wear = %.2f\n",
              wheel->mu, wheel->Topt - 273.15, wheel->Tinit -273.15, wheel->wearFactor);
}

void SimWheelReConfig(tCar *car, int index)
{/* called by SimCarReConfig in car.cpp */
    tCarElt *carElt = car->carElt;
    tWheel *wheel = &(car->wheel[index]);
    tdble x0;

    tCarSetupItem *setupRideHeight = &(car->carElt->setup.rideHeight[index]);
    tCarSetupItem *setupToe = &(car->carElt->setup.toe[index]);
    tCarSetupItem *setupCamber = &(car->carElt->setup.camber[index]);
    tCarSetupItem *setupPressure = &(car->carElt->setup.tirePressure[index]);
    tCarSetupItem *setupOpLoad = &(car->carElt->setup.tireOpLoad[index]);
    tCarSetupItem *setupCompound = &(car->carElt->setup.tireCompound);
    tdble patchLen;

    if (setupToe->changed)
    {
        wheel->staticPos.az = MIN(setupToe->max, MAX(setupToe->min, setupToe->desired_value));
        setupToe->value = wheel->staticPos.az;
        setupToe->changed = false;
    }

    if (setupCamber->changed)
    {
        wheel->staticPos.ax = MIN(setupCamber->max, MAX(setupCamber->min, setupCamber->desired_value));
        if (index % 2)
        {
            wheel->relPos.ax = -wheel->staticPos.ax;
        }
        else
        {
            wheel->relPos.ax = wheel->staticPos.ax;
        }

        wheel->cosax = cos(wheel->relPos.ax);
        wheel->sinax = sin(wheel->relPos.ax);
        setupCamber->value = wheel->staticPos.ax;
        setupCamber -> changed = false;
    }

    if ( setupPressure->changed ||car->carElt->setup.FRWeightRep.changed )
    {
        wheel->pressure = MIN(setupPressure->max, MAX(setupPressure->min, setupPressure->desired_value));
        patchLen = wheel->weight0 / (carElt->_tireWidth(index) * wheel->pressure);
        wheel->tireSpringRate = wheel->weight0 / (wheel->radius * (1.0f - cos(asin(patchLen / (2.0f * wheel->radius)))));
        setupPressure->value = wheel->pressure;
        setupPressure->changed = false;
        GfLogInfo(" # Car simu setup Pressure simuReWheelReConfig = %.2f\n", wheel->pressure);
    }

    if (setupOpLoad->changed)
    {
        wheel->opLoad = MIN(setupOpLoad->max, MAX(setupOpLoad->min, setupOpLoad->desired_value));
        setupOpLoad->value = wheel->opLoad;
        setupOpLoad->changed = false;
    }

    if (car->features & FEAT_COMPOUNDS && car->options->compounds)
    {
        wheel->tireSet = MIN(setupCompound->max, MAX(setupCompound->min, setupCompound->desired_value));
        GfLogInfo("# Tireset value = %d\n", wheel->tireSet);
        setupCompound->value = wheel->tireSet;
        setupCompound->changed = false;
        wheel->mu = wheel->muC[wheel->tireSet];
		wheel->muWet = wheel->muWetC[wheel->tireSet];
		wheel->Tinit = wheel->TinitC[wheel->tireSet];
		wheel->Topt = wheel->ToptC[wheel->tireSet];
		wheel->hysteresisFactor = wheel->hysteresisFactorC[wheel->tireSet];
		wheel->coolingFactor = wheel->coolingFactorC[wheel->tireSet];
		wheel->latHeatFactor = wheel->latHeatFactorC[wheel->tireSet];
		wheel->longHeatFactor = wheel->longHeatFactorC[wheel->tireSet];
		wheel->tireSpeedCoolFactor = wheel->tireSpeedCoolFactorC[wheel->tireSet];
		wheel->tireTreadDrainFactor = wheel->tireTreadDrainFactorC[wheel->tireSet];
        wheel->wearFactor = wheel->wearFactorC[wheel->tireSet];
        GfLogInfo("# SimuV4 tire compound changed mu = %.3f - hysteresis = %.2f - wear factor = %.7f\n", wheel->mu, wheel->hysteresisFactor,
                  wheel->wearFactor);
    }

    SimWheelTyreSpring(car, index, carElt->_tireWidth(index));

    x0 = setupRideHeight->value;
    SimSuspReConfig(car, &(wheel->susp), index, wheel->weight0, x0);
    GfLogInfo("SimuV4 MU = %.3f - Topt = %.2f - Tinit = %.2f - wear = %.2f\n",
              wheel->mu, wheel->Topt - 273.15, wheel->Tinit - 273.15, wheel->wearFactor);
}

void SimWheelDamage(tWheel* wheel, tdble dmg)
{
	// total wheel damage
	tdble wheelDamage = 0.0;
	double impactDamage = 0;

	impactDamage = (dmg * 0.025 * SimDeltaTime);

	if (wheelDamage < 1.0)
	{
		wheelDamage += impactDamage;
		//wheel->bent_damage_x -= impactDamage;
		//wheel->bent_damage_z -= impactDamage;
		wheel->rotational_damage_x -= wheelDamage;
		wheel->rotational_damage_z -= impactDamage;
	}
	else
	{
		wheelDamage = 1.0;
	}
	//printf ("Bent: %f -> %f\n", exp(dmg), impactDamage);
}

double GetWheelDamage(tWheel* wheel)
{
	return wheel->rotational_damage_x;
}

void SimWheelUpdateRide(tCar *car, int index)
{
    tWheel *wheel = &(car->wheel[index]);
    tdble Zroad;

    // compute suspension travel
    RtTrackGlobal2Local(car->trkPos.seg, wheel->pos.x, wheel->pos.y, &(wheel->trkPos), TR_LPOS_SEGMENT);
    Zroad = RtTrackHeightL(&(wheel->trkPos));
    // On a kerb laid along a side: its surface, not the one of the side
    if (wheel->trkPos.seg->kerb)
        wheel->trkPos.seg = RtTrackGetSeg(&(wheel->trkPos));
    {
        const tdble relief = reliefUnder(car, wheel, car->carElt->_tireWidth(index));

        Zroad += relief;
        // What shakes the wheel, for the sound
        car->carElt->priv.wheel[index].bump = (relief - wheel->relief) / SimDeltaTime;
        wheel->relief = relief;
    }
    wheel->zRoad = Zroad;

    // On its side or on its roof, a car does not stand on its wheels
    const bool stands = SimTumbleUp(car) >= 0.5f;
    const tdble bodyZ = wheel->pos.z;
    const tdble height = bodyZ - Zroad;
    const tdble most = wheel->susp.spring.xMax, least = wheel->susp.spring.packers;

    wheel->rideHeight = stands ? height : 10.0f;
    if (wheel->settling > 0)
        wheel->settling--;
    if (!wheel->hubSet || wheel->settling > 0 || fabs(bodyZ - wheel->lastZ) > 0.3f || fabs(bodyZ - wheel->hubZ) > most + 0.5f)
    {
        // First time, or the car has been moved
        if (wheel->settling <= 0)
            wheel->settling = 4;
        wheel->hubSet = true;
        wheel->hubZ = bodyZ - MAX(least, MIN(most, height));
        wheel->hubV = 0.0f;
        wheel->crush = Zroad - wheel->hubZ;
        wheel->lastZ = bodyZ;
    }

    // The wheel moves first, as the body and the road under it have: comparing it with them a step late would take the load
    // away on a climb.
    const tdble bodyV = (bodyZ - wheel->lastZ) / SimDeltaTime;
    tdble new_susp_x = bodyZ - (wheel->hubZ + wheel->hubV * SimDeltaTime);

    wheel->lastZ = bodyZ;
    wheel->susp.state = 0;
    if (new_susp_x <= least || new_susp_x >= most)
    {
        // At the end of its travel, the wheel goes with the body
        if (new_susp_x <= least)
            wheel->susp.state |= SIM_SUSP_COMP;
        new_susp_x = MAX(least, MIN(most, new_susp_x));
        wheel->hubV = bodyV;
    }
    wheel->hubZ = bodyZ - new_susp_x;
    wheel->crushV = (Zroad - wheel->hubZ - wheel->crush) / SimDeltaTime;
    wheel->crush = Zroad - wheel->hubZ;
    wheel->forces.z = stands ? tyreLoad(wheel, wheel->crush, wheel->crushV) : 0.0f;
    if (wheel->settling > 0)
        wheel->forces.z = MIN(wheel->forces.z, wheel->weight0);
    if (wheel->forces.z <= 0.0f)
        wheel->susp.state |= SIM_WH_INAIR;

    // Then its speed, from the suspension above and the tyre below. The dampers are so strong for its small mass that their
    // change over the step has to be counted (linearly implicit), or the wheel would shake by itself at 500 Hz.
    tdble slope;
    const tdble pull = SimSuspForceAt(&(wheel->susp), new_susp_x, wheel->hubV - bodyV, &slope) + wheel->axleFz + wheel->axleFz3rd;

    wheel->hubV += SimDeltaTime * (wheel->forces.z - pull) / (wheel->unsprung + SimDeltaTime * (slope + wheel->tyreC));

    tdble prex = wheel->susp.x;
    tdble prev = wheel->susp.v;
    wheel->susp.x = new_susp_x;

    if (car->options->alignment_damage && wheel->rotational_damage_x > 0.0)
    {
		/*if (index % 2)
		{
			wheel->staticPos.az = sin(wheel->staticPos.az - GetWheelDamage(wheel));
		}
		else
		{
			wheel->staticPos.az = sin(wheel->staticPos.az - GetWheelDamage(wheel));
		}

		if (wheel->rotational_damage_x >= 1.0)
		{
			wheel->rotational_damage_x = 1.0;
		}*/
    }

    // verify the suspension travel, beware, wheel->susp.x will be scaled by SimSuspCheckIn
    SimSuspCheckIn(&(wheel->susp));
    wheel->susp.v = (prex - wheel->susp.x) / SimDeltaTime;
    wheel->susp.a = (prev - wheel->susp.v) / SimDeltaTime;

    // update wheel brake
    SimBrakeUpdate(car, wheel, &(wheel->brake));

    // Option TCL ...
    if (car->features & FEAT_TCLINSIMU)
    {
        if (index == 3)
        {	// After using the values for the last wheel
            tEngine	*engine = &(car->engine);
            engine->TCL = 1.0;			// Reset the TCL accel command
        }
    }
    // ... Option TCL
}

// ABS: regulate the brake torque of each wheel around the slip of maximum grip.
// In a corner, part of the slip is used by the side force, and the wheel is
// braked less, so that the car can still be steered.
static bool driven(const tCar *car, int index)
{
    const int type = car->transmission.type;

    return type == TRANS_4WD || (type == TRANS_RWD ? index >= 2 : index < 2);
}

// Traction control of the player: it holds the driven wheels around the slip that
// gives the most grip, and leaves less of it when they already hold the car sideways.
static void SimWheelUpdateTcs(tCar *car, int index, tdble sx, tdble sy)
{
    static const tdble ReleaseTime = 0.05f; // s, for a slip twice the target
    static const tdble ApplyTime = 0.25f;   // s

    if (car->ctrl->tcs <= 0)
    {
        car->tcsFactor = 1.0f;
        car->tcsExcess = -1.0f;
        return;
    }

    tWheel *wheel = &(car->wheel[index]);

    if ((driven(car, index) || SimHybridDrives(car, index)) && wheel->forces.z > 0.0f)
    {
        const int kind = wheel->trkPos.seg->surface->kind;
        // Wheels dig their way through loose ground.
        const tdble loose = kind == TR_KIND_ASPHALT || kind == TR_KIND_KERB || kind == TR_KIND_ICE ? 1.0f : 2.5f;
        const tdble side = MIN(0.95f, (tdble)fabs(sy) / (wheel->slipOpt * loose));
        const tdble target = 0.80f * loose * wheel->slipOpt / 1.25f * MAX(0.35f, (tdble)sqrt(1.0f - side * side));

        // sx is relative to the speed of the car: without this, no start is possible.
        const tdble v = fabs(wheel->bodyVel.x);
        const tdble slip = (car->transmission.gearbox.gear < 0 ? sx : -sx) * MIN(1.0f, v / 4.0f);

        // At low speed the sensor of the wheel gives few pulses, and needs time to tell a speed. Seen at once, the small
        // shakes of a stiff transmission passed for wheelspin, and cars with four driven wheels could not start.
        const tdble blur = 0.06f * MAX(0.0f, MIN(1.0f, (9.0f - v) / 5.0f));

        wheel->tcsSlip += (slip - wheel->tcsSlip) * SimDeltaTime / MAX(SimDeltaTime, blur);

        car->tcsExcess = MAX(car->tcsExcess, (wheel->tcsSlip - target) / target);
    }

    if (index == 3)
    {
        if (car->tcsExcess > 0.0f)
            car->tcsFactor -= MIN(3.0f, car->tcsExcess) * SimDeltaTime / ReleaseTime;
        else
            car->tcsFactor += MIN(1.0f, -2.0f * car->tcsExcess) * SimDeltaTime / ApplyTime;
        car->tcsFactor = MAX(0.08f, MIN(1.0f, car->tcsFactor));
        car->tcsExcess = -1.0f;
    }
}

static void SimWheelUpdateAbs(tCar *car, int index, tdble sx, tdble sy, tdble v)
{
    static const tdble ReleaseTime = 0.015f; // s, for a slip twice the target
    static const tdble ApplyTime = 0.12f;    // s
    static const tdble MinSpeed = 1.5f;      // m/s, wheels may lock below
    tBrake *brake = &(car->wheel[index].brake);

    if ((car->ctrl->absOff && !car->ctrl->brakeHelp) || brake->pressure <= 0.0f || v < MinSpeed)
    {
        brake->ABS = 1.0f;
        return;
    }

    const tdble optimum = car->wheel[index].slipOpt / 1.25f; // along the wheel
    const tdble side = MIN(0.95f, (tdble)fabs(sy) / car->wheel[index].slipOpt);
    const tdble target = 0.75f * optimum * MAX(0.25f, (tdble)sqrt(1.0f - side * side));
    const tdble excess = (sx - target) / target;

    if (excess > 0.0f)
        brake->ABS -= MIN(3.0f, excess) * SimDeltaTime / ReleaseTime;
    else
        brake->ABS += MIN(1.0f, -2.0f * excess) * SimDeltaTime / ApplyTime;

    // At walking pace the wheels of an axle rock against each other, and the slip no longer tells anything: the help, which
    // came with no tuning for the car, lets go little by little between 16 and 5 km/h.
    const tdble least = car->ctrl->brakeHelp ? MAX(0.05f, MIN(1.0f, (4.5f - v) / (4.5f - MinSpeed))) : 0.05f;

    brake->ABS = MAX(least, MIN(1.0f, brake->ABS));
}

void SimWheelUpdateForce(tCar *car, int index)
{
    tWheel *wheel = &(car->wheel[index]);
    tdble axleFz = wheel->axleFz;
    tdble vt, v, v2, wrl; // wheel related velocity
    tdble Fn, Ft;
    tdble waz;
    tdble CosA, SinA;
    tdble s, sa, sx, sy; // slip vector
    tdble stmp, F, Bx;
    tdble mu;
    tdble MaxTorqueSlipAngle;
    tdble tireCond = 1.0;
    tdble reaction_force = 0.0f;
    wheel->state = 0;

    // VERTICAL STUFF CONSIDERING SMALL PITCH AND ROLL ANGLES
    // update suspension force
    SimSuspUpdate(&(wheel->susp));
    // check suspension state
    wheel->state |= wheel->susp.state;

    // forces.z, the load of the tyre, comes from SimWheelUpdateRide. The body feels the suspension, and at the end of the travel
    // of the wheel, the ground.
    wheel->bodyFz = axleFz + wheel->susp.force + wheel->axleFz3rd;
    if (wheel->state & SIM_SUSP_EXT)
        wheel->bodyFz = wheel->forces.z;
    else if (wheel->state & SIM_SUSP_COMP)
        // Through the bump stop, a rubber that gives back half of what it takes (estimate)
        wheel->bodyFz = MAX(wheel->bodyFz, wheel->forces.z * (wheel->crushV > 0.0f ? 1.0f : 0.5f));

    reaction_force = wheel->forces.z;

    // update wheel coord, center relative to GC
    wheel->relPos.z = - wheel->susp.x / wheel->susp.spring.bellcrank + wheel->radius;

    // HORIZONTAL FORCES
    waz = wheel->steer + wheel->staticPos.az;
    CosA = cos(waz);
    SinA = sin(waz);

    // tangent velocity.
    vt = wheel->bodyVel.x * CosA + wheel->bodyVel.y * SinA;
    v2 = wheel->bodyVel.x * wheel->bodyVel.x + wheel->bodyVel.y * wheel->bodyVel.y;
    v = sqrt(v2);

    // slip angle ? from [0 =  means the tire is going straight ahead (no slip)]
    //              to   [3-6 = there is slip]
    if (v < 0.000001f)
    {
        sa = 0.0f;
    }
    else
    {
        sa = atan2(wheel->bodyVel.y, wheel->bodyVel.x) - waz;
    }

    FLOAT_NORM_PI_PI(sa);

    // slip ratio = the spin velocity divided by its actual world velocity. A slip ratio of -1 means full braking lock; a ratio of 0 means the tire is spinning at the exact same rate as the road is disappearing below it. A slip ratio of 1 means it's spinning.
    wrl = wheel->spinVel * wheel->radius;

    if ((wheel->state & SIM_SUSP_EXT) != 0 && wheel->forces.z <= 0.0f)
    {
        sx = sy = 0.0f;
    }
    else if (v < 0.000001f)
    {
        if (car->features & FEAT_SLOWGRIP)
        {
            sx = -wrl;
        }
        else
        {
            sx = wrl;
        }

        sy = 0.0f;
    }
    else
    {
        if (car->features & FEAT_SLOWGRIP)
        {
            sx = (vt - wrl) / MAX(fabs(vt), 1.0f); //avoid divergence
            sy = sin(sa);
        }
        else
        {
            sx = (vt - wrl) / fabs(vt);
            sy = sin(sa);
        }
    }

    // A tyre has to roll some distance before its carcass is deflected enough
    // to give the side force of a new slip angle. The more it is loaded, the
    // longer that distance.
    if ((wheel->state & SIM_SUSP_EXT) != 0 && wheel->forces.z <= 0.0f)
    {
        wheel->slipLat = 0.0f;
    }
    else
    {
        tdble load = MIN(2.0f, wheel->forces.z / wheel->opLoad);
        tdble relaxLength = wheel->radius * (0.4f + 0.6f * load);
        wheel->slipLat += (sy - wheel->slipLat) * MIN(1.0f, MAX(v, 3.0f) * SimDeltaTime / relaxLength);
        sy = wheel->slipLat;

        // Keep the aligning torque in step with the side force
        if (fabs(sa) < PI_2)
            sa = asin(MAX(-1.0f, MIN(1.0f, sy)));
    }

    Ft = 0.0f;
    Fn = 0.0f;
    s = sqrt(sx*sx+sy*sy);

    {
        // calculate _skid and _reaction for sound.
        if (v < 2.0f)
        {
            car->carElt->_skid[index] = 0.0f;
        }
        else
        {
            car->carElt->_skid[index] =  MIN(1.0f, (s*reaction_force*0.0002f));
        }

        car->carElt->_reaction[index] = reaction_force;
    }

    tdble casterCamber = sin(wheel->staticPos.ay) * wheel->steer;
    tdble camberDelta;

    if (index % 2)
    {
        wheel->relPos.ax = -wheel->staticPos.ax - casterCamber;
        camberDelta = -casterCamber;
    }
    else
    {
        wheel->relPos.ax = wheel->staticPos.ax - casterCamber;
        camberDelta = casterCamber;
    }

    stmp = MIN(s, 150.0f);

    // The water of this very place: there may be a dry line
    const tdble wetHere = SimSurfaceWetAt(wheel->pos.x, wheel->pos.y);
    car->carElt->priv.wheel[index].wet = wetHere;
    const tTrackSurface *const surface = wheel->trkPos.seg->surface;
    const tdble depth = surface->relief > 0.0f
        ? SimSurfaceDepth(surface, wheel->pos.x, wheel->pos.y, car->trkPos.toMiddle + wheel->staticPos.y) : 0.0f;
    car->carElt->priv.wheel[index].loose = depth;
    car->carElt->priv.wheel[index].rut = surface->relief > 0.0f ? SimSurfaceRut(surface, wheel->pos.x, wheel->pos.y) : 0.0f;
    const tGroundGrip ground = SimSurfaceGrip(surface, wheel->tireSet, v, wheel->ownMu, wetHere, depth);

    if (wheel->forces.z > 100.0f)
    {
        SimSurfaceRoll(wheel->pos.x, wheel->pos.y, v * SimDeltaTime);
        if (surface->relief > 0.0f)
        {
            const tdble dx = (wheel->bodyVel.x * car->Cosz - wheel->bodyVel.y * car->Sinz) * SimDeltaTime;
            const tdble dy = (wheel->bodyVel.x * car->Sinz + wheel->bodyVel.y * car->Cosz) * SimDeltaTime;

            SimSurfaceSweep(surface, wheel->pos.x, wheel->pos.y, dx, dy, car->carElt->_tireWidth(index), wheel->forces.z,
                            MIN(1.0f, s));
        }
    }

    // The slip of maximum force grows with the load, and on loose grounds. It is
    // reached sooner along the wheel than across it.
    const tdble loadRatio = MAX(0.3f, MIN(2.5f, wheel->forces.z / wheel->opLoad));
    const tdble slipScale = (0.80f + 0.20f * loadRatio) / ground.stiffness;
    const tdble longScale = 1.25f;
    const tdble nx = sx * longScale;
    s = sqrt(nx * nx + sy * sy);
    wheel->slipOpt = wheel->slipOptBase * slipScale;
    car->carElt->_wheelSlipOpt(index) = wheel->slipOpt;

    // MAGIC FORMULA
    Bx = wheel->mfB * MIN(s, 150.0f) / slipScale;
    F = sin(wheel->mfC * atan(Bx * (1.0f - wheel->mfE) + wheel->mfE * atan(Bx)));

    if (s > wheel->slipOpt)
    {
        // Rubber looses grip when it slides fast, but digs into loose grounds
        const tdble slideSpeed = (s - wheel->slipOpt) * v;

        F *= 1.0f - 0.12f * MIN(1.0f, slideSpeed / 25.0f);
        F = MAX(F, ground.slide);
    }

    // The tyre pushes gravel or snow in front of it, the more so as it slides or is turned: a locked wheel stops the
    // car better than one that rolls, and the force still grows at large angles.
    if (ground.plough > 0.0f && s > wheel->slipOpt)
    {
        const tdble q = MIN(1.0f, (s - wheel->slipOpt) / 0.60f);

        // Across, the tread skims over the stones that it has loosened instead of piling them up in front
        const tdble across = sy * sy / (s * s);

        F += ground.plough / ground.grip * q * (2.0f - q) * (ground.drop > 0.0f ? 1.0f - across : 1.0f);

        const tdble beyond = MIN(1.0f, (s - wheel->slipOpt) / MAX(0.05f, 0.5f - wheel->slipOpt));

        F *= 1.0f - ground.drop * across * beyond * beyond * (3.0f - 2.0f * beyond);
    }

    // load sensitivity
    mu = wheel->mu * (wheel->lfMin + (wheel->lfMax - wheel->lfMin) * exp(wheel->lfK * wheel->forces.z / wheel->opLoad));

    //temperature and degradation
    if (tyredeg_enabled(car))
    {
        tireCond = wheel->currentGripFactor;
        mu *= tireCond;
    }
    if (ground.loose)
    {
        // The ground gives way before the rubber: the mu of the tyre and its heat hardly count. The load does, as on tarmac.
        const tdble load = mu / MAX(0.01f, wheel->mu * tireCond);

        mu = load * wheel->looseMu * (1.0f - 0.25f * (1.0f - tireCond));
        if (wheel->tireSet == TYRE_SNOW && (surface->kind == TR_KIND_SNOW || surface->kind == TR_KIND_ICE))
            mu *= wheel->studs;
    }

    // The tyre leans with the body, the suspension making up for a part of it.
    const tdble lean = 0.4f * car->DynGC.pos.ax;
    const tdble leaning = MAX(0.90f, 1.0f - 2.0f * lean * lean - 0.25f * fabs(lean));

    F *= wheel->forces.z * mu * ground.grip * leaning
        * (1.0f + 0.05f * sin((-wheel->staticPos.ax + camberDelta) * 18.0f));	/* coeff */

    // Heat
    {
        const tdble slide = sqrt((vt - wrl) * (vt - wrl) + sy * sy * v2);

        wheel->slidePower = (s > 0.000001f) ? fabs(F) * slide : 0.0f;
    }

    /* aligning torque for force feedback */
    // The side force is applied behind the centre of the wheel. That distance
    // shrinks as the tyre comes to its limit, then the torque vanishes: this is
    // how the limit is felt in the steering wheel.
    if ( (s > 0.000001f) && (v>1.5f) )
    {
        const tdble ratio = s / wheel->slipOpt;
        const tdble trail = 0.036f * sqrt(loadRatio) * MAX(-0.06f, 1.0f - 0.95f * ratio);

        wheel->torqueAlign = F * (sy / s) * trail;
    }
    else
        wheel->torqueAlign = 0.0f;

    // For debugging weather simultation on some tracks
#ifdef SD_DEBUG
    //GfLogDebug("Simu v2.1 kFriction : %f   ", wheel->trkPos.seg->surface->kFriction);
#endif

    wheel->rollRes = wheel->forces.z * (wheel->trkPos.seg->surface->kRollRes + ground.roll);
    // Wheels plough through a gravel trap: the faster, the more stones they push away.
    // Slowly, the car can still get out by itself.
    if (wheel->trkPos.seg->surface->kind == TR_KIND_GRAVEL)
    {
        const tdble deep = MIN(1.0f, v / 14.0f);

        wheel->rollRes = wheel->forces.z * (0.07f + 0.34f * deep * sqrt(deep));
    }
    car->carElt->priv.wheel[index].rollRes = wheel->rollRes;

    if (s > 0.000001f)
    {
        // wheel axis based
		// MuFactor modifies grip based on axis - sx for longitudinal, sy for lateral
		Ft -= F * (nx * (ground.loose ? 1.0f : wheel->LongMuFactor)) / s;
		Fn -= F * (sy * (ground.loose ? 1.0f : wheel->LatMuFactor)) / s;
    }
    else
    {
        Ft -=F;
    }

    if ( !(car->features & FEAT_SLOWGRIP) )
    {
        FLOAT_RELAXATION2(Fn, wheel->preFn, 50.0f);
        FLOAT_RELAXATION2(Ft, wheel->preFt, 50.0f);
    }

    wheel->relPos.az = waz;

    wheel->forces.x = Ft * CosA - Fn * SinA;
    wheel->forces.y = Ft * SinA + Fn * CosA;
    wheel->spinTq = Ft * wheel->radius;
    wheel->sa = sa;
    wheel->sx = sx;
    wheel->tireSlip = stmp;

    wheel->feedBack.spinVel = wheel->spinVel;
    wheel->feedBack.Tq = wheel->spinTq;
    wheel->feedBack.brkTq = wheel->brake.Tq;

    car->carElt->_wheelFx(index) = wheel->forces.x;
    car->carElt->_wheelFy(index) = wheel->forces.y;
    car->carElt->_wheelFz(index) = wheel->forces.z;
    car->carElt->_wheelSlipNorm(index) = MIN(s, 150.0f);
    car->carElt->_wheelSlipSide(index) = sy*v;
    car->carElt->_wheelSlipAccel(index) = sx*v;
    car->carElt->_reaction[index] = reaction_force;
    car->carElt->_tyreEffMu(index) = mu;

    //tdble Work = 0.0;

    /* update tire temperature and degradation */
    if (tyredeg_enabled(car))
    {
        SimWheelUpdateTire(car, index);
    }

    SimWheelUpdateTcs(car, index, sx, sy);

    // Option TCL ...
    if ((car->features & FEAT_TCLINSIMU) && car->ctrl->tcs == 0)
    {
        //tdble TCL_SlipScale = 1.00f;	// Make it be a parameter later
        //tdble TCL_AccelScale = 0.9f;	// Make it be a parameter later

        tEngine	*engine = &(car->engine); // Get engine

        if (sx < -car->TCL_SlipScale)          // Slip is over our limit
        {	// Store the TCL_Brake command for this wheel
            wheel->brake.TCL = -sx;
            // Store the minimum TCL_Accel command for the engine
            engine->TCL = (tdble) MIN(car->TCL_AccelScale * wheel->brake.TCL,engine->TCL);
            // fprintf(stderr,"sx: %.1f TCL: %.3f %%\n",sx,wheel->brake.TCL);
        };
    }
    // ... Option TCL

    // Option ABS ...
    if (SimBrakeHasAbs(car, &wheel->brake))
        SimWheelUpdateAbs(car, index, sx, sy, v);
    // ... Option ABS
}

void SimWheelUpdateRotation(tCar *car)
{
    int i;
    tWheel *wheel;
    tdble deltan;
    tdble cosaz, sinaz;

    tdble maxslip = 0.0;

    for (i = 0; i < 4; i++)
    {
        wheel = &(car->wheel[i]);
        /*calculate gyroscopic forces*/
        cosaz = cos(wheel->relPos.az);
        sinaz = sin(wheel->relPos.az);

        if( (i == 0) || (i == 1) )
        {
            wheel->torques.y = wheel->torques.x * sinaz;
            wheel->torques.x = wheel->torques.x * cosaz;
        }
        else
        {
            wheel->torques.x = wheel->torques.y =0.0;
        }

        deltan = -(wheel->in.spinVel - wheel->prespinVel) * wheel->I / SimDeltaTime;
        wheel->torques.x -= deltan * wheel->cosax *sinaz;
        wheel->torques.y += deltan * wheel->cosax *cosaz;
        wheel->torques.z = deltan * wheel->sinax;
        /*update rotation*/
        wheel->spinVel = wheel->in.spinVel;

        // This cancels the slip of the wheel, hence any force: not for the wheels that
        // the engine holds back, or it does not slow the car down at all.
        const bool held = driven(car, i) && car->transmission.gearbox.gear != 0
            && car->transmission.clutch.transferValue > 0.05f && fabs(wheel->bodyVel.x) > 2.0f;

        if ( (car->features & FEAT_SLOWGRIP) && (wheel->brake.Tq <= 1.0) && (car->ctrl->accelCmd * car->transmission.clutch.transferValue < 0.05) && !held )
        {
            /* prevent wheelspin value oscillating around wheel tangential velocity */
            tdble waz = wheel->steer + wheel->staticPos.az;
            tdble vt = wheel->bodyVel.x * cos(waz) + wheel->bodyVel.y * sin(waz);
            tdble wrl = wheel->spinVel * wheel->radius;
            tdble oldwrl = wheel->prespinVel * wheel->radius;
            if( (vt-wrl)*(vt-oldwrl) < 0.0 ) {
                wheel->spinVel = vt / wheel->radius;
            }

            wheel->prespinVel = wheel->spinVel;
        }
        else
        {
            FLOAT_RELAXATION2(wheel->spinVel, wheel->prespinVel, 50.0f);
        }

        wheel->relPos.ay += wheel->spinVel * SimDeltaTime;
        FLOAT_NORM_PI_PI(wheel->relPos.ay);
        car->carElt->_wheelSpinVel(i) = wheel->spinVel;

        // Option TCL ...
        if (car->features & FEAT_TCLINSIMU)
        {
            if (maxslip < wheel->brake.TCL)
                maxslip = wheel->brake.TCL;
        }
        // ... Option TCL
    }

    // Option TCL ...
    if (maxslip > 0.0)
    {
        for (i = 0; i < 4; i++)
        {
            wheel = &(car->wheel[i]);
            if (wheel->brake.TCL != maxslip)
                wheel->brake.TCL = 0.0;
        }
    }
    // ... Option TCL
}

void SimUpdateFreeWheels(tCar *car, int axlenb)
{
    int i;
    tWheel *wheel;
    tdble BrTq;		// brake torque
    tdble ndot;		// rotation acceleration
    tdble I;

    for (i = axlenb * 2; i < axlenb * 2 + 2; i++)
    {
        wheel = &(car->wheel[i]);

        I = wheel->I + car->axle[axlenb].I / 2.0f;

        ndot = SimDeltaTime * wheel->feedBack.Tq / I; // with what a hybrid motor gives
        wheel->spinVel -= ndot;

        BrTq = (tdble)(- SIGN(wheel->spinVel) * wheel->brake.Tq);
        ndot = SimDeltaTime * BrTq / I;

        if (fabs(ndot) > fabs(wheel->spinVel))
        {
            ndot = -wheel->spinVel;
        }

        wheel->spinVel += ndot;
        wheel->in.spinVel = wheel->spinVel;
    }
}

// Temperature of the tread and of the carcass, wear, and their effect on grip.
void SimWheelUpdateTire(tCar *car, int index)
{
    tWheel *wheel = &(car->wheel[index]);
    const tCompound &compound = SimCompounds[MAX(0, MIN(TYRE_NB - 1, wheel->tireSet))];
    const int kind = wheel->trkPos.seg->surface->kind;
    const bool tarmac = kind == TR_KIND_ASPHALT || kind == TR_KIND_KERB;
    const tdble wheelSpeed = fabs(wheel->spinVel * wheel->radius);
    const tdble dt = SimDeltaTime;

    static const tdble SpecificHeat = 1900.0f; // J/(kg.K), rubber
    static const tdble TreadMass = 1.6f;       // kg, the outer layer
    const tdble treadCapacity = TreadMass * SpecificHeat;
    const tdble coreCapacity = MAX(3.0f, wheel->baseMass * 0.6f) * SpecificHeat;

    // Friction heats both the tyre and the ground. Loose ones carry most away.
    const tdble friction = (tarmac ? 0.60f : 0.20f) * wheel->slidePower * wheel->hysteresisFactor;
    // The tyre is bent at each turn, the more so as it is loaded.
    const tdble bending = 0.014f * wheel->forces.z * wheelSpeed * wheel->hysteresisFactor;

    // Air, ground and water
    const tdble Tground = kind == TR_KIND_SNOW || kind == TR_KIND_ICE ? MIN(Tair, 270.0f) : Tair + 4.0f;
    const tdble air = (5.9f + 3.7f * wheelSpeed) * wheel->tireConvectionSurface * 0.20f;
    const tdble contact = wheel->forces.z > 0.0f ? 14.0f + 0.25f * wheelSpeed : 0.0f;
    const tdble water = (tarmac ? 9.0f * SimWetness : 3.0f) * wheelSpeed;
    const tdble exchange = 130.0f * (wheel->Ttire - wheel->Tcore);

    wheel->Ttire += dt / treadCapacity * (friction - exchange
        - air * (wheel->Ttire - Tair) - (contact + water) * (wheel->Ttire - Tground));
    wheel->Tcore += dt / coreCapacity * (bending + exchange - 0.35f * air * (wheel->Tcore - Tair));
    wheel->Ttire = MAX(200.0f, MIN(520.0f, wheel->Ttire));
    wheel->Tcore = MAX(200.0f, MIN(480.0f, wheel->Tcore));
    wheel->currentPressure = wheel->pressure * wheel->Tcore / wheel->Tinit;

    // Wear: energy spent sliding. Overheated rubber wears faster, tyres for the
    // rain do not stand dry asphalt.
    const tdble hot = MAX(0.0f, wheel->Ttire - wheel->Topt - 15.0f) / 20.0f;
    tdble wear = 3.2e-8f * compound.wear * wheel->wearFactor * (1.0f + hot);

    if (!tarmac)
        wear *= 0.25f;
    else
        wear *= 1.0f - 0.6f * MIN(1.0f, 2.0f * SimWetness);

    wheel->currentWear = MIN(1.0f, wheel->currentWear + wear * wheel->slidePower * dt);

    // Grip: a plateau around the optimal temperature
    const tdble x = 0.65f * wheel->Ttire + 0.35f * wheel->Tcore - wheel->Topt;
    tdble grip = 1.0f;

    if (x < -12.0f)
    {
        const tdble cold = MIN(1.0f, (-12.0f - x) / 60.0f);
        grip = 1.0f - 0.16f * cold * (2.0f - cold);
    }
    else if (x > 12.0f)
    {
        const tdble over = MIN(1.0f, (x - 12.0f) / 70.0f);
        grip = 1.0f - 0.30f * over;
    }

    // Slow loss, then the canvas shows
    grip *= 1.0f - 0.07f * wheel->currentWear;
    if (wheel->currentWear > 0.85f)
        grip *= 1.0f - 2.2f * (wheel->currentWear - 0.85f);

    wheel->currentGripFactor = grip;
    wheel->treadDepth = 1.0f - wheel->currentWear;

    tCarElt *carElt = car->carElt;

    carElt->_tyreCondition(index) = grip;
    // Leaning tyres are hotter on one side
    const tdble lean = 40.0f * (wheel->staticPos.ax + (index % 2 ? 1.0f : -1.0f) * 0.4f * car->DynGC.pos.ax);
    carElt->_tyreT_in(index) = wheel->Ttire - lean;
    carElt->_tyreT_mid(index) = wheel->Tcore;
    carElt->_tyreT_out(index) = wheel->Ttire + lean;
    carElt->_tyreT_opt(index) = wheel->Topt;
    carElt->_tyreTreadDepth(index) = 1.0f - wheel->currentWear;
    carElt->priv.wheel[index].currentWear = wheel->currentWear;
    carElt->_tyreCurrentPressure(index) = wheel->currentPressure;
    carElt->_tyreCompound(index) = wheel->tireSet;
}
