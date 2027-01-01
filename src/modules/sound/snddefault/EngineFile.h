/***************************************************************************
    EngineFile.h -- the sound of a car, in a file of its own (son.xml)
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

// To be included after firing-order.cpp, in the namespace fo. Also used by
// outils/son-voiture.cpp, which writes such a file from an engine of the library.

#define ENGINE_NUMBERS(X) \
    X(startLoud) X(startClatter) X(starterGear) X(starterDull) X(starterDecay) X(caseLevel) \
    X(coldTurns) X(startOpen) X(startBypass) X(bypassRev) X(bypassHold) X(bypassClose) \
    X(startHiss) X(hissBack) X(startFast) X(startFlare) \
    X(litres) X(boreStroke) X(compression) X(rodRatio) X(idle) X(redline) X(inertia) \
    X(breath) X(evo) X(evc) X(ivo) X(ivc) X(walls) X(friction) X(burnVar) X(topVar) X(burnDur) \
    X(headerDia) X(crossMix) X(steep) X(topRasp) X(exNoise) X(idleHiss) X(intakeHiss) \
    X(turboHiss) X(idleEdge) X(airHz) X(stackSpacing) X(deep) X(puffs) X(chatter) \
    X(runnerLen) X(plenum) X(ductLen) X(runnerLoss) X(boostBar) X(spool) X(whistle) \
    X(bare) X(crackle) X(brakeCrackle) X(catalyst) X(exLevel) X(inLevel) X(mechLevel) \
    X(gearWhine) X(dryClutch) X(mass) X(vmax) X(spread) X(shiftTime) X(grip) X(squeal) \
    X(pedalTime) X(propGear) X(propLevel)

#define ENGINE_SWITCHES(X) \
    X(diesel) X(reductionStart) X(fadeCrank) X(spragStart) X(pumpInjector) X(flap) X(plain) X(propeller)

static const char *const KindNames[] = { "four-stroke", "two-stroke", "rotary" };
static const char *const BlownNames[] = { "none", "turbo", "roots" };
static const char *const MuffNames[] = { "none", "street", "sport", "race" };
static const char *const ValveNames[] = { "none", "blow-off", "flutter" };
