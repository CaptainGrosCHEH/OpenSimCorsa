/***************************************************************************

    file                 : wheel.h
    created              : Sun Mar 19 00:09:18 CET 2000
    copyright            : (C) 2000 by Eric Espie
    email                : torcs@free.fr
    version              : $Id: wheel.h 3087 2010-11-03 23:42:34Z kakukri $

 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef _WHEEL_H__
#define _WHEEL_H__

#include "differential.h"

typedef struct
{
    /* internal data */
    tSuspension  susp;		/* associated suspension */
    tBrake       brake;		/* associated brake disk */

    /* dynamic */
    t3Dd	forces;		/* forces acting on car */
    t3Dd	torques;	/* torques acting on car (gyroscopic forces) */
    tdble   torqueAlign;  /* torque for force feedback from magic formula */
    tdble	rollRes;	/* Rolling Resistance (summed over the car) */
    tdble	rideHeight;	/* height of the bottom of the car */
    tdble	zRoad;		/* z of the road */
    tdble	bodyFz;		/* what the suspension pushes the body with; forces.z is the load of the tyre on the ground */
    t3Dd   	pos;	   	/* world related */
    t3Dd	bodyVel;	/* world related */
    tdble  	driveTq;   	/* engine torque */
    tdble	vt;

    tdble  	spinTq;		/* spin torque feedback */
    tdble  	spinVel;   	/* spin velocity */
    tdble  	prespinVel;   	/* spin velocity */
    int     	state;     	/* wheel state */
    /* 1 and 2 are for suspension state */
#define SIM_WH_SPINNING 4	/* the wheel is spinning */
#define SIM_WH_LOCKED   8	/* the wheel is locked */
#define SIM_WH_INAIR   16   /* the wheel is in the air */
    tdble	axleFz;		/* force from axle (anti-roll bar) */
    tdble   axleFz3rd;  /* force from axle (3rd/heave spring) */
    tTrkLocPos	trkPos;		/* current track position */
    tPosd	relPos;		/* relative pos / GC */
    tdble	sa;		/* slip angle */
    tdble	sx;		/* longitudinal slip value */
    tdble	steer;

    /* static */
    tPosd	staticPos;	/* pos relative to the GC (z is suspension travel at rest) */
                /* and angles are camber (ax), caster (ay) and toe (az) */
    tdble   cosax, sinax;/*cosinus and sinus of relPos.ax*/

    tdble  	weight0;	/* initial weight on this wheel */
    tdble	tireSpringRate;
    tdble  	radius;
    tdble  	mu;
    tdble   muC[8];     /* mu for compounds */
	tdble  	muWet;		/* mu in wet weather */
	tdble   muWetC[8];  /* wet weather mu for compounds */
    tdble  	I;       	/* I = inertial moment of the wheel */
    tdble  	curI;       /* Current inertia for the wheel (including transmission) */
    tdble	mfC;		/* Magic Formula C coeff */
    tdble	mfB;		/* Magic Formula B coeff */
    tdble	mfE;		/* Magic Formula E coeff */
    tdble	lfMax;		/* Load factor */
    tdble	lfMin;		/* Load factor */
    tdble	lfK;		/* Load factor */
    tdble	opLoad;		/* Operating load */
    tdble   AlignTqFactor; /* aligning torque factor */
	tdble   LatMuFactor; /* lateral mu factor */
	tdble   LongMuFactor; /* longitudinal mu factor */
	tdble   looseMu;     /* grip on loose grounds, 1: usual for the compound */
    /* The wheel moves between the suspension and a tyre that gives way */
    tdble	tyreK;		/* N/m */
    tdble	tyreC;		/* N.s/m */
    tdble	tyreRoom;	/* m that the tyre can still be crushed from its static height before the rim touches */
    tdble	patch;		/* m, length of the contact with the ground */
    tdble	unsprung;	/* kg: wheel, hub, brake, part of the arms */
    tdble	hubZ, hubV;	/* height of the wheel in the world, less its loaded radius */
    tdble	crush, crushV;	/* m, beyond the static one */
    tdble	lastZ;		/* of the body above the wheel */
    bool	hubSet;
    int 	settling;	/* steps left: just put there, maybe too low, to be raised without a shock */
    tdble	tcsSlip;	/* slip seen by the traction control */
	tdble   studs;       /* of the tyres for snow, 1: rally */
	tdble   relief;      /* bumps and ruts under it, in zRoad (m) */
    tdble	mass;		/* total wheel mass (incl. brake) (unsprung mass) */
    tdble	camber;		/* camber, negative toward exterior on both sides */
    tdble	pressure;	/* tire pressure */

    tdble   Ttire;      /* tire temperature in K */
    tdble   Topt;       /* optimal temperature in K, where mu maximal */
    tdble   ToptC[8];   /* optimal temperature in k for compounds */
    tdble   Tinit;      /* initial tire temperature, right after pit or at start */
    tdble   TinitC[8];  /* initial tire temperature for compounds */
    tdble   treadDepth; /* tread depth, between 0 and 1 */

    // Additional parameters for the tire wear model
    tdble treadMass;				// Initial mass of the tread
    tdble baseMass;					// Mass of the tire minus the tread
    tdble treadThinkness;			// Thinkness of the initial tread (brand new tire)
    tdble tireGasMass;				// Mass of the gas in the tire (constant)
    tdble tireConvectionSurface;	// Surface area regarding the convection model
    tdble initialTemperature;		// Initial temperature of the tire (initial pressure, p0/T0=constant)
    tdble hysteresisFactor;			// Factor to adjust the hysteresis (model fitting), usually close to 1.0.
    tdble hysteresisFactorC[8];     // Factor to adjust the hysteresis for compounds
	tdble coolingFactor;			// Factor to adjust the cooling rate
	tdble coolingFactorC[8];		// Factor to adjust the cooling rate for compounds 
	tdble latHeatFactor;			// Factor to adjust lateral friction heating
	tdble latHeatFactorC[8];		// Factor to adjust lateral friction heating for compounds 
	tdble longHeatFactor;			// Factor to adjust longtudinal friction heating
	tdble longHeatFactorC[8];		// Factor to adjust longtudinal friction heating for compounds 
	tdble tireSpeedCoolFactor;		// Factor to adjust air speed cooling constant. Should be close to 1.0 for most cars.
	tdble tireSpeedCoolFactorC[8];	// Factor to adjust air speed cooling constant per compound.
	tdble tireTreadDrainFactor;		// Factor to adjust effective drain speed
	tdble tireTreadDrainFactorC[8];		// Factor to adjust effective drain speed per compound
    tdble wearFactor;				// Factor to adjust the wear (model fitting), usually close to 1.0.
    tdble wearFactorC[8];               // Factor to adjust the wear for compounds

    // Dynamic Tire properties (temp, wear, etc.)
    tdble currentPressure;			// current tire pressure considering temperature
    tdble currentTemperature;		// current temperature
    double currentWear;				// [0..1], 1 means totally worn (tread thickness 0)
    tdble currentGraining;			// [0..1], 1 means totally grained
    tdble currentGripFactor;		// [0..1], 1 means best grip

    tdble tireSlip;					// Slip of the tire from tire model calculation
    tdble tireZForce;				// Force on tire

    int   tireSet;

    /* axis damage */
    tdble rotational_damage_x;
    tdble rotational_damage_z;
    tdble bent_damage_x;
    tdble bent_damage_z;

    tDynAxis	in;
    tDynAxis	feedBack;

    tdble	preFn, preFt;
    tdble	slidePower;	/* W, friction between the tyre and the ground */
    tdble	slipOpt;	/* slip of maximum force in the current conditions */
    tdble	slipOptBase;	/* the same on dry asphalt, under the operating load */
    tdble	Tcore;		/* K, carcass, while Ttire is the one of the tread */
    bool	ownMu;		/* mu given for each compound in the file of the car */
    tdble	slipLat;	/* lateral slip, following the slip angle with the tyre's delay */
} tWheel;

#endif /* _WHEEL_H__ */
