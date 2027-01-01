/***************************************************************************

    file                 : engine.cpp
    created              : Sun Mar 19 00:06:55 CET 2000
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

#include <string>

#include "sim.h"

static void SimEngineBackfireConfig(tCar *car);

// Turbocharger. The torque curve of the file is the one of full boost: what is done here only takes torque away while
// the pressure is not there yet, and never adds any.
static void
SimEngineTurboConfig(tCar *car)
{
    void *hdle = car->params;
    tEngine *engine = &(car->engine);

    engine->boostMax = GfParmGetNum(hdle, SECT_ENGINE, "turbo pressure", (char*)NULL, 0.0f);
    engine->turbo = engine->boostMax > 1.05f && strcmp(GfParmGetStr(hdle, SECT_ENGINE, PRM_TURBO, "true"), "false") != 0;
    engine->boost = 1.0f;
    car->carElt->priv.boost = car->carElt->priv.boostMax = 0.0f;
    if (!engine->turbo)
        return;

    engine->boostRads = MAX(50.0f, GfParmGetNum(hdle, SECT_ENGINE, PRM_TURBO_RPM, (char*)NULL, 300.0f));
    // The charge that the engine burns goes as the absolute pressure: without boost, 1 / pressure is left
    engine->boostShare = MAX(0.0f, MIN(0.9f, GfParmGetNum(hdle, SECT_ENGINE, PRM_TURBO_FACTOR, (char*)NULL,
                                                          1.0f - 1.0f / engine->boostMax)));
    engine->boostLag = MAX(0.02f, GfParmGetNum(hdle, SECT_ENGINE, PRM_TURBO_LAG, (char*)NULL, 0.8f));
    engine->antiLag = MAX(0.0f, MIN(1.0f, GfParmGetNum(hdle, SECT_ENGINE, "anti-lag", (char*)NULL, 0.0f)));

    // Restrictor: the air cannot go faster than sound through it. 0.0404 p A / sqrt(T) for air, at 1013 hPa and 15 deg C, and
    // 3 % lost at the edges: 33 mm let 0.2 kg/s through. The engine takes its volume every two turns, of a charge at
    // 50 deg C, filled at 95 %, an estimate.
    const tdble restrictor = GfParmGetNum(hdle, SECT_ENGINE, "turbo restrictor", (char*)NULL, 0.0f);
    const tdble litres = GfParmGetNum(hdle, SECT_ENGINE, PRM_CAPACITY, (char*)NULL, 0.0f);

    engine->boostFlow = 0.0f;
    if (restrictor > 0.0f && litres > 0.0f)
    {
        const double flow = 0.97 * 0.0404 * 101325.0 * PI * restrictor * restrictor / 4.0e6 / sqrt(288.0);

        engine->boostFlow = (tdble)(flow / (0.95 * litres * 0.001 / (4.0 * PI) * 1.0e5 / (287.0 * 323.0)));
    }
    else if (restrictor > 0.0f)
        GfLogWarning("%s: \"turbo restrictor\" needs \"capacity\", in litres\n", car->carElt->_carName);
    car->carElt->priv.boostMax = engine->boostMax;
    car->carElt->priv.boost = engine->boost;
    GfLogInfo("%s: turbo, %.2f bar from %.0f rpm, %.0f %% of the torque, %.2f s, restrictor from %.0f rpm, anti-lag %.0f %%\n",
              car->carElt->_carName, engine->boostMax, RADS2RPM(engine->boostRads), 100.0f * engine->boostShare, engine->boostLag,
              RADS2RPM(engine->boostFlow / engine->boostMax), 100.0f * engine->antiLag);
}

// The pressure at which the engine gives the torque of its curve, at this speed
static tdble
fullBoost(const tEngine *engine)
{
    const tdble x = engine->rads / engine->boostRads;
    tdble full = x >= 1.0f ? engine->boostMax : 1.0f + (engine->boostMax - 1.0f) * x * x * x;

    if (engine->boostFlow > 0.0f)
        full = MIN(full, MAX(1.0f, engine->boostFlow / engine->rads));
    return full;
}

// Pressure wanted by the throttle, and the time it takes. Returns the most that the throttle can have now, 0 to 1.
// Honda, Technical Review 21-2, fig. 3: a 2 litre petrol engine gets its boost in about 0.5 s at 3000 rpm, 1 s near 2000
// and 2.5 s near 1200. The time goes as the square of the speed, as the gas that turns the turbine.
static tdble
SimEngineTurbo(tCar *car, tdble alpha)
{
    tEngine *engine = &(car->engine);
    const tdble full = fullBoost(engine), x = engine->rads / engine->boostRads;
    // The anti-lag burns fuel in the exhaust once the engine is up
    const bool running = engine->antiLag > 0.0f && x > 0.6f && !(car->carElt->_state & RM_CAR_STATE_FINISH);
    // A little more than needed: the computer of the engine keeps some in reserve
    const tdble wanted = MAX(1.10f * alpha * full, running ? 1.0f + engine->antiLag * (full - 1.0f) : 1.0f);
    const tdble target = MAX(1.0f, MIN(full, wanted));
    const tdble slow = MAX(0.35f, MIN(6.0f, 1.0f / MAX(0.1f, x * x)));
    // Going down, the turbine keeps turning for a while. Estimate.
    const tdble tau = engine->boostLag / 2.3f * (target > engine->boost ? slow : 2.5f);

    engine->boost += (target - engine->boost) * MIN(1.0f, SimDeltaTime / tau);
    if (engine->boost > full)
        engine->boost = full;
    car->carElt->priv.boost = engine->boost;

    if (running && alpha < 0.3f && !SimFormation)
        car->fuel -= (tdble)(0.12f * engine->curve.maxTq * engine->antiLag * engine->rads * engine->fuelcons * 0.0000001f * SimDeltaTime);

    if (full < 1.01f)
        return 1.0f;

    const tdble share = engine->boostShare * (1.0f - 1.0f / full) / (1.0f - 1.0f / engine->boostMax);

    return 1.0f - share * (1.0f - (engine->boost - 1.0f) / (full - 1.0f));
}

float enginePressure;
double engineCoefficient;

void
SimEngineConfig(tCar *car)
{
    void	*hdle = car->params;
    int		i;
    tdble	maxTq;
    tdble	rpmMaxTq = 0;
    char	idx[64];
    tEngineCurveElem *data;
    tCarSetupItem *setupRevLimit = &(car->carElt->setup.revsLimiter);
    struct tEdesc
    {
        tdble rpm;
        tdble tq;
    } *edesc;

    setupRevLimit->desired_value = setupRevLimit->min = setupRevLimit->max = 800;
    GfParmGetNumWithLimits(hdle, SECT_ENGINE, PRM_REVSLIM, (char*)NULL, &(setupRevLimit->desired_value), &(setupRevLimit->min), &(setupRevLimit->max));
    setupRevLimit->changed = true;
    setupRevLimit->stepsize = (tdble) RPM2RADS(100.0);
    car->engine.revsLimiter = setupRevLimit->desired_value;
    car->carElt->_enginerpmRedLine = car->engine.revsLimiter;
    car->engine.revsMax     = GfParmGetNum(hdle, SECT_ENGINE, PRM_REVSMAX, (char*)NULL, 1000);
    car->carElt->_enginerpmMax = car->engine.revsMax;
    car->engine.tickover    = GfParmGetNum(hdle, SECT_ENGINE, PRM_TICKOVER, (char*)NULL, 150);
    car->engine.I           = GfParmGetNum(hdle, SECT_ENGINE, PRM_INERTIA, (char*)NULL, 0.2423f);
    car->engine.fuelcons    = GfParmGetNum(hdle, SECT_ENGINE, PRM_FUELCONS, (char*)NULL, 0.0622f);
    car->engine.brakeCoeff  = GfParmGetNum(hdle, SECT_ENGINE, PRM_ENGBRKCOEFF, (char*)NULL, 0.03f);
    car->engine.brakeLinCoeff= GfParmGetNum(hdle, SECT_ENGINE, PRM_ENGBRKLINCOEFF, (char*)NULL, 0.03f);
    car->engine.exhaust_pressure = 0.0f;
    SimEngineBackfireConfig(car);
    SimEngineTurboConfig(car);
    car->engine.exhaust_refract = 0.1f;
    car->engine.Tq_response = 0.0f;
    car->engine.I_joint = car->engine.I;
    car->engine.timeInLimiter = 0.0f;
    car->engine.max_temp_water = GfParmGetNum(hdle, SECT_ENGINE, PRM_ENGINEMAXTEMPWATER, (char*)NULL, 95.0f);
    engineCoefficient = GfParmGetNum(hdle, SECT_ENGINE, PRM_ENGINETEMPCOEFF, (char*)NULL, 0.0000047f);
    car->carElt->_engineMaxTempWater = car->engine.max_temp_water;

    if(car->options->engine_temperature)
        car->engine.temp_water = 50.0f;
    else
        car->engine.temp_water = car->engine.max_temp_water - 5.0f;

    enginePressure = SimAirPressure / 100000;
    GfLogInfo("Engine air Pressure = %.8f\n", enginePressure);

    // Option TCL ...
    if (car->features & FEAT_TCLINSIMU)
    {
        car->engine.TCL        = 1.0f;
        car->engine.EnableTCL  = GfParmGetNum(hdle, SECT_ENGINE, PRM_TCLINSIMU, (char*)NULL, 0.0f) > 0;
        /*
        if (car->engine.EnableTCL)
            fprintf(stderr,"TCL: Enabled\n");
        else
            fprintf(stderr,"TCL: Disabled\n");
*/
    }
    // ... Option TCL

    sprintf(idx, "%s/%s", SECT_ENGINE, ARR_DATAPTS);
    car->engine.curve.nbPts = GfParmGetEltNb(hdle, idx);
    edesc = (struct tEdesc*)malloc((car->engine.curve.nbPts + 1) * sizeof(struct tEdesc));

    for (i = 0; i < car->engine.curve.nbPts; i++)
    {
        sprintf(idx, "%s/%s/%d", SECT_ENGINE, ARR_DATAPTS, i+1);
        edesc[i].rpm = GfParmGetNum(hdle, idx, PRM_RPM, (char*)NULL, car->engine.revsMax);
        edesc[i].tq  = GfParmGetNum(hdle, idx, PRM_TQ, (char*)NULL, 0);
    }

    if (i > 0)
    {
        edesc[i].rpm = edesc[i - 1].rpm;
        edesc[i].tq  = edesc[i - 1].tq;
    }

    maxTq = 0;
    car->engine.curve.maxPw = 0;
    car->engine.curve.data = (tEngineCurveElem *)malloc(car->engine.curve.nbPts * sizeof(tEngineCurveElem));

    for(i = 0; i < car->engine.curve.nbPts; i++)
    {
        data = &(car->engine.curve.data[i]);

        data->rads = edesc[i+1].rpm;

        if ((data->rads>=car->engine.tickover)
                && (edesc[i+1].tq > maxTq)
                && (data->rads < car->engine.revsLimiter))
        {
            maxTq = edesc[i+1].tq;
            rpmMaxTq = data->rads;
        }

        if ((data->rads>=car->engine.tickover)
                && (data->rads * edesc[i+1].tq > car->engine.curve.maxPw)
                && (data->rads < car->engine.revsLimiter))
        {
            car->engine.curve.TqAtMaxPw = edesc[i+1].tq;
            car->engine.curve.maxPw = data->rads * edesc[i+1].tq;
            car->engine.curve.rpmMaxPw = data->rads;
        }

        data->a = (edesc[i+1].tq - edesc[i].tq) / (edesc[i+1].rpm - edesc[i].rpm);
        data->b = edesc[i].tq - data->a * edesc[i].rpm;
    }

    car->engine.curve.maxTq = maxTq;
    car->carElt->_engineMaxTq = maxTq;
    car->carElt->_enginerpmMaxTq = rpmMaxTq;
    car->carElt->_engineMaxPw = car->engine.curve.maxPw;
    car->carElt->_enginerpmMaxPw = car->engine.curve.rpmMaxPw;

    car->engine.rads = car->engine.tickover;

    free(edesc);

    /* check engine brake */
    if ( car->engine.brakeCoeff < 0.0 )
    {
        car->engine.brakeCoeff = 0.0;
    }
    car->engine.brakeCoeff *= maxTq;
    /*sanity check of rev limits*/
    if (car->engine.curve.nbPts > 0 && car->engine.revsMax > car->engine.curve.data[car->engine.curve.nbPts-1].rads)
    {
        car->engine.revsMax = car->engine.curve.data[car->engine.curve.nbPts-1].rads;
        GfLogWarning("Revs maxi bigger than the maximum RPM in the curve data.\nIt is set to %g.\n",car->engine.revsMax);
    }

    if (car->engine.revsLimiter > car->engine.revsMax)
    {
        car->engine.revsLimiter = car->engine.revsMax;
        GfLogWarning("Revs limiter is bigger than revs maxi.\nIt is set to %g.\n",car->engine.revsLimiter);
    }

    if (setupRevLimit->max > car->engine.revsMax)
    {
        setupRevLimit->max = car->engine.revsMax;
        if (setupRevLimit->min > setupRevLimit->max)
        {
            setupRevLimit->min = setupRevLimit->max;
        }
    }
}

void
SimEngineReConfig(tCar *car)
{/* called by SimCarReConfig in car.cpp */
    tCarSetupItem *setupRevLimit = &(car->carElt->setup.revsLimiter);

    if (setupRevLimit->changed)
    {
        car->engine.revsLimiter = MIN(setupRevLimit->max, MAX(setupRevLimit->min, setupRevLimit->desired_value));
        car->carElt->_enginerpmRedLine = car->engine.revsLimiter;
        setupRevLimit->value = car->engine.revsLimiter;
        setupRevLimit->changed = FALSE;
        car->carElt->_engineTempWater = car->engine.temp_water;
    }
}

/* Update torque output with engine rpm and accelerator command */
void
SimEngineUpdateTq(tCar *car)
{
    int i;
    tEngine	*engine = &(car->engine);
    tEngineCurve *curve = &(engine->curve);
    tTransmission	*trans = &(car->transmission);
    tClutch		*clutch = &(trans->clutch);

    if ((car->fuel <= 0.0f) || (car->carElt->_state & (RM_CAR_STATE_BROKEN | RM_CAR_STATE_ELIMINATED)))
    {
        engine->rads = 0;
        engine->Tq = 0;
        return;
    }

    // Electric drive in the pit lane
    if (car->hybrid.engineOff)
    {
        engine->Tq = 0.0f;
        return;
    }

    // set clutch on when engine revs too low
    if (engine->rads < engine->tickover)
    {
        clutch->state = CLUTCH_APPLIED;
        clutch->transferValue = 0.0f;
        //		engine->rads = engine->tickover;
    }

    engine->rads = MIN(engine->rads, engine->revsMax);
    tdble EngBrkK = engine->brakeLinCoeff * engine->rads;

    if ( (engine->rads < engine->tickover) ||
         ( (engine->rads == engine->tickover) && (car->ctrl->accelCmd <= 1e-6) ) )
    {
        engine->Tq = 0.0f;
        engine->rads = engine->tickover;
    }
    else
    {
        tdble Tq_max = 0.0;
        for (i = 0; i < car->engine.curve.nbPts; i++)
        {
            if (engine->rads < curve->data[i].rads)
            {
                Tq_max = engine->rads * curve->data[i].a + curve->data[i].b;
                break;
            }
        }

        tdble alpha = car->ctrl->accelCmd;

        if (car->ctrl->tcs > 0)
            alpha *= car->tcsFactor;

        if (engine->rads > engine->revsLimiter)
        {
            alpha = 0.0;
            if (car->features & FEAT_REVLIMIT)
            {
                engine->timeInLimiter = 0.1f;
            }
        }

        // Option TCL ...
        if (car->features & FEAT_TCLINSIMU)
        {
            if (engine->EnableTCL)
                Tq_max *= (tdble) MAX(0.0,MIN(1.0, engine->TCL));
            /*
        if (engine->EnableTCL)
            fprintf(stderr,"TCL: %.1f %%\n", engine->TCL * 100);
*/
        }
        // ... Option TCL

        if ( (car->features & FEAT_REVLIMIT) && (engine->timeInLimiter > 0.0f) )
        {
            alpha = 0.0;
            engine->timeInLimiter -= SimDeltaTime;
        }

        // The pedal asks for a torque: as long as it is less than what the pressure allows, nothing is felt
        if (engine->turbo)
            alpha = MIN(alpha, SimEngineTurbo(car, alpha));

        // A limit for the whole car: the engine leaves its place to the electric motor
        const tdble allowed = SimHybridEnginePower(car);

        if (allowed >= 0.0f)
            alpha = MIN(alpha, MAX(0.0f, allowed / engine->rads / car->transmission.gearEff[car->transmission.gearbox.gear + 1] + EngBrkK)
                        / MAX(1.0f, Tq_max + EngBrkK));

        tdble Tq_cur = (Tq_max + EngBrkK) * alpha;
        engine->Tq = Tq_cur;
        engine->Tq -= EngBrkK;

        // Closed throttle. Not a test against exactly 0, that no real pedal gives.
        if (alpha < 0.1f)
        {
            engine->Tq -= engine->brakeCoeff * (1.0f - 10.0f * alpha);
        }

        tdble cons = Tq_cur * 0.75f;
        if (cons > 0)
        {
            // The teams put in what the formation lap takes
            if (!SimFormation)
                car->fuel -= (tdble) (cons * engine->rads * engine->fuelcons * 0.0000001 * SimDeltaTime);
        }

        car->fuel = (tdble) MAX(car->fuel, 0.0);
    }
}

/*
 * Function
 *	SimEngineUpdateRpm
 *
 * Description
 *	update engine RPM with wheels RPM
 *
 * Parameters
 *	car and axle RPM
 *
 * Return
 *	axle rpm for wheel update
 *	0 if no wheel update
 */
// What the exhaust does, by default and in the son.xml of the car, section Afterfire
enum { POP_STREET, POP_SPORT, POP_RACE };

static void
SimEngineBackfireConfig(tCar *car)
{
    const std::string file = std::string("cars/models/") + car->carElt->_carName + "/son.xml";
    std::string kind = "sport";

    if (GfFileExists((GfLocalDir() + file).c_str()) || GfFileExists((GfDataDir() + file).c_str()))
        if (void *h = GfParmReadFileBoth(file, GFPARM_RMODE_STD))
        {
            kind = GfParmGetStr(h, "Afterfire", "kind", "sport");
            GfParmReleaseHandle(h);
        }

    car->popKind = kind == "street" ? POP_STREET : kind == "race" ? POP_RACE : POP_SPORT;
    car->popLeft = car->popGear = 0;
    car->popWait = car->popAge = car->popRads = car->inLimiter = car->fullLoad = car->liftLoad = 0.0f;
    car->sinceShift = 1.0f;
    car->carElt->priv.exhaustTemp = 250.0f;
}

static void
pop(tCar *car, tdble power)
{
    tPrivCar *priv = &(car->carElt->priv);

    priv->backfirePower = MIN(1.0f, power);
    // A flame needs a big one, that burns up to the end of a very hot pipe
    priv->backfireFlame = power > 0.5f && priv->exhaustTemp > (car->popKind == POP_RACE ? 640.0f : 720.0f);
    priv->backfires++;
}

// Pops need unburnt fuel, air and a very hot exhaust, all at once. Hence nothing after
// a gentle drive, a short press on the throttle or a small lift: only when an engine that
// worked hard is cut at high speed, when the ignition is cut for a gear change, or by the
// limiter, which lets the fuel through.
static void
SimEngineBackfire(tCar *car)
{
    static const tdble Limiter[] = { 0.0f, 0.55f, 0.85f };
    const tEngine *engine = &(car->engine);
    const tdble speed = engine->rads / engine->revsLimiter;
    const tdble accel = car->ctrl->accelCmd;
    const int gear = car->transmission.gearbox.gear;
    const int kind = car->popKind;
    tdble &temp = car->carElt->priv.exhaustTemp;

    // Heat follows the power, slowly down: the pipes keep it.
    const tdble power = engine->Tq > 0.0f ? MIN(1.0f, engine->Tq * engine->rads / MAX(1000.0f, car->carElt->_engineMaxPw)) : 0.0f;
    tdble target = 250.0f + 620.0f * sqrt(power);

    // Fuel that burns in the exhaust, to keep the turbine going: this pops as well
    const bool antiLag = engine->turbo && engine->antiLag > 0.3f && accel < 0.1f && gear > 0
        && engine->rads > 0.6f * engine->boostRads && car->DynGC.vel.xy > 3.0f;

    if (antiLag)
        target = MAX(target, 800.0f);

    temp += (target - temp) * SimDeltaTime / (target > temp ? 1.6f : 4.5f);
    const tdble hot = MAX(0.0f, MIN(1.0f, (temp - 560.0f) / 220.0f));

    car->popWait -= SimDeltaTime;
    car->sinceShift += SimDeltaTime;
    car->popRads = MAX(engine->rads, car->popRads - 0.3f * engine->revsLimiter * SimDeltaTime);

    // A gear change under load
    if (gear > 0 && gear != car->popGear)
    {
        const tdble before = car->popRads / engine->revsLimiter;

        if (car->popGear > 0 && gear > car->popGear && car->fullLoad > 0.6f && before > 0.88f && hot > 0.3f
            && urandom() < (kind == POP_RACE ? 0.95f : kind == POP_SPORT ? 0.55f : 0.0f))
            pop(car, (kind == POP_RACE ? 0.70f : 0.40f) + 0.30f * urandom() * hot);
        else if (car->popGear > 0 && gear < car->popGear && hot > 0.75f && speed > 0.75f
                 && urandom() < (kind == POP_RACE ? 0.45f : kind == POP_SPORT ? 0.20f : 0.0f))
            pop(car, 0.30f + 0.30f * urandom());
        car->popGear = gear;
        car->sinceShift = 0.0f;
        car->popLeft = 0;
    }

    // The throttle is released. An automatic clutch also does it for a moment at each
    // gear change: wait to know.
    if (accel > 0.12f)
    {
        car->popAge = 0.0f;
        car->popLeft = 0;
        car->liftLoad = car->fullLoad;
    }
    else
    {
        car->popAge += SimDeltaTime;
        if (car->popAge >= 0.12f && car->popAge < 0.60f && car->sinceShift > 0.40f && gear > 0
            && car->liftLoad > 0.55f && speed > 0.70f)
        {
            const tdble most = kind == POP_RACE ? 5.0f : kind == POP_SPORT ? 3.2f : 0.7f;

            car->popLeft = (int)(most * hot * car->liftLoad * (0.6f + 0.4f * urandom()) + 0.5f * urandom());
            car->popWait = 0.02f + 0.06f * urandom();
            car->liftLoad = 0.0f; // once
        }
    }

    if (car->popLeft > 0 && car->popWait <= 0.0f)
    {
        // Weaker and further apart: the fuel left runs out
        const tdble fade = MAX(0.35f, 1.0f - car->popAge);

        if (speed < 0.45f || car->popAge > 1.0f)
            car->popLeft = 0;
        else
        {
            pop(car, ((kind == POP_RACE ? 0.40f : 0.18f) + (kind == POP_RACE ? 0.50f : 0.38f) * urandom()) * fade);
            car->popLeft--;
            car->popWait = 0.07f + 0.16f * urandom() + 0.10f * car->popAge;
        }
    }

    if (antiLag && car->popLeft <= 0 && car->popWait <= 0.0f && hot > 0.3f && kind != POP_STREET)
    {
        pop(car, (0.25f + 0.40f * urandom()) * (kind == POP_RACE ? 1.0f : 0.6f));
        car->popWait = (0.07f + 0.22f * urandom()) / engine->antiLag;
    }

    // Held on the limiter
    car->inLimiter = speed > 0.99f && accel > 0.5f ? car->inLimiter + SimDeltaTime
        : MAX(0.0f, car->inLimiter - 2.0f * SimDeltaTime);
    car->inLimiter = MIN(0.6f, car->inLimiter);
    if (car->inLimiter > 0.25f && car->popWait <= 0.0f && hot > 0.3f && Limiter[kind] > 0.0f)
    {
        pop(car, Limiter[kind] * (0.75f + 0.35f * urandom()));
        car->popWait = 0.11f + 0.12f * urandom();
    }

    // Fuel wets the ports after a while at full throttle only
    if (accel > 0.85f && speed > 0.45f)
        car->fullLoad = MIN(1.0f, car->fullLoad + SimDeltaTime / 1.3f);
    else if (car->sinceShift > 0.40f || car->popAge > 0.25f)
        car->fullLoad = MAX(0.0f, car->fullLoad - SimDeltaTime / 0.5f);
}

tdble
SimEngineUpdateRpm(tCar *car, tdble axleRpm)
{
    tTransmission *trans = &(car->transmission);
    tClutch *clutch = &(trans->clutch);
    tEngine *engine = &(car->engine);
    float freerads;
    float transfer;

    // Stopped for the electric drive of a hybrid car, then started again
    if (car->hybrid.engineOff && car->fuel > 0.0f)
    {
        const bool starting = car->hybrid.starting < 0.30f;

        engine->rads = starting ? MIN(engine->tickover, engine->rads + engine->tickover * SimDeltaTime / 0.30f)
            : MAX(0.0f, engine->rads - 0.9f * engine->tickover * SimDeltaTime / 0.30f);
        clutch->transferValue = 0.0f;
        return 0.0f;
    }

    if(car->options->engine_temperature)
        SimEngineUpdateWater(car);

    if (car->fuel <= 0.0)
    {
        engine->rads = 0;
        clutch->state = CLUTCH_APPLIED;
        clutch->transferValue = 0.0;
        return 0.0;
    }

    SimEngineBackfire(car);

    freerads = engine->rads;
    freerads += engine->Tq / engine->I * SimDeltaTime;
    {
        tdble dp = engine->pressure;
        engine->pressure = engine->pressure*0.9f + 0.1f*engine->Tq;
        dp = (0.001f*fabs(engine->pressure - dp));
        dp = fabs(dp);
        tdble rth = urandom();

        if (dp > rth)
        {
            engine->exhaust_pressure += rth;
        }

        engine->exhaust_pressure *= 0.9f;
        car->carElt->priv.smoke += 5.0f*engine->exhaust_pressure;
        car->carElt->priv.smoke *= 0.99f;
    }

    // This is a method for the joint torque that the engine experiences
    // to be changed smoothly and not instantaneously.
    // The closest alpha is to 1, the faster the transition is.
    transfer = 0.0;
    float ttq = 0.0;
    float I_response = trans->differential[0].feedBack.I + trans->differential[1].feedBack.I;
    engine->Tq_response = 0.0;
    tdble dI = fabs(trans->curI - engine->I_joint);
    tdble sdI = dI;

    // limit the difference to avoid model instability
    if (sdI>1.0)
    {
        sdI = 1.0;
    }

    float alpha = 0.1f; // transition coefficient
    engine->I_joint = (tdble) (engine->I_joint*(1.0-alpha) +  alpha*trans->curI);

    // only use these values when the clutch is engaged or the gear
    // has changed.
    if ((clutch->transferValue > 0.01) && (trans->gearbox.gear))
    {
        transfer = clutch->transferValue * clutch->transferValue * clutch->transferValue * clutch->transferValue;

        ttq = (float) (dI* tanh(0.01*(axleRpm * trans->curOverallRatio * transfer + freerads * (1.0-transfer) -engine->rads))*100.0);
        engine->rads = (tdble) ((1.0-sdI) * (axleRpm * trans->curOverallRatio * transfer + freerads * (1.0-transfer)) + sdI *(engine->rads + ((ttq)*SimDeltaTime)/(engine->I)));
        if (engine->rads < 0.0)
        {
            engine->rads = 0;
            engine->Tq = 0.0;
        }
    }
    else
    {
        engine->rads = freerads;
    }

    if (engine->rads < engine->tickover)
    {
        engine->rads = engine->tickover;
        engine->Tq = 0.0;
    }
    else if (engine->rads > engine->revsMax)
    {
        engine->rads = engine->revsMax;
        if ( (clutch->transferValue > 0.01) &&
             ((trans->curOverallRatio > 0.01) || (trans->curOverallRatio < -0.01)) )
            return engine->revsMax / trans->curOverallRatio;
        else
        {
            return 0.0;
        }
    }

    if ((trans->curOverallRatio!=0.0) && (I_response > 0))
    {
        return axleRpm - sdI * ttq * trans->curOverallRatio   * SimDeltaTime / ( I_response);
    }
    else
    {
        return 0.0;
    }
}

tdble SimEngineUpdateWater(tCar *car)
{
    tEngine *engine = &(car->engine);
    tdble water = engine->temp_water;
    tdble gain, loss, damage;
    tdble air = 101400.0 / SimAirPressure;
    tdble temp2 = 35.0;

    if (Tair <= 0.0)
        temp2 = 0.0;
    else
        temp2 = Tair;

    tdble temp = 32.0 / K2C(temp2);

    if (water < engine->max_temp_water - 20.0f)
        water = engine->temp_water + (1.0f / (engine->rads * Tair * SimDeltaTime));
    else
    {
        if (engine->rads < (engine->revsLimiter * 0.78f))
        {
            gain = (engine->rads * air * SimDeltaTime) * 0.0000047f;
            GfLogDebug("Engine RPM 1 = %.2f - Reverse Limiter = %.2f - air speed = %.5f - Air Pressure = %.5f - Pressure = %.5f - gain = %.8f\n", engine->rads, engine->revsLimiter,
                      car->airSpeed2, SimAirPressure, air,gain);
        }
        else
        {
            gain = (engine->rads * air * SimDeltaTime) * 0.0000081f;
            GfLogDebug("Engine RPM 2 = %.2f - Reverse Limiter = %.2f - air speed = %.5f - Air Pressure = %.5f - Pressure = %.5f - gain = %.8f\n", engine->rads, engine->revsLimiter,
                      car->airSpeed2, SimAirPressure, air,gain);
        }

        if(car->options->engine_damage)
            damage = tdble(car->dammage) / 10000.0;
        else
            damage = 0.0;

        if (car->airSpeed2 < 1200)
        {
            loss = (car->airSpeed2 * temp * (1.0 - damage) * SimDeltaTime) * 0.00000188f;
            GfLogDebug("Loss 1 = %.8f - air temperature = %.2f - Damage = %.5f\n", loss, temp, damage);
        }
        else
        {
            loss = (car->airSpeed2 * temp * (1.0 - damage) * SimDeltaTime) * 0.00000074f;
            GfLogDebug("Loss 2 = %.8f - temperature = %.2f - Damage = %.5f\n", loss, temp, damage);
        }

        GfLogDebug(" Gain = %.8f - Loss = %.8f - Added = %.8f - car dammage = %i - damage = %.8f\n", gain, loss, gain - loss, car->dammage, damage);
        water = engine->temp_water + (gain - loss);
        GfLogDebug("Engine water Temp = %0.8f\n", water);
    }

    engine->temp_water = water;

    if(engine->temp_water > engine->max_temp_water + 6.0f)
        car->carElt->_state |= RM_CAR_STATE_BROKEN;

    return 0.0;
}

void
SimEngineShutdown(tCar *car)
{
    free(car->engine.curve.data);
}
