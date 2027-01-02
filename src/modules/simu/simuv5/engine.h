/***************************************************************************

    file                 : engine.h
    created              : Sun Mar 19 00:07:07 CET 2000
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

#ifndef _ENGINE_H_
#define _ENGINE_H_

#include "tgf.h"

typedef struct
{
    tdble rads;
    tdble a;
    tdble b;
} tEngineCurveElem;

typedef struct
{
    tdble		maxTq;
	tdble       maxPw;
	tdble       rpmMaxPw;
	tdble       TqAtMaxPw;
	tdble       rpmMaxTq;
    int			nbPts;
    tEngineCurveElem	*data;
} tEngineCurve;

typedef struct
{
    tEngineCurve	curve;
    tdble		revsLimiter;
    tdble		revsMax;
    tdble		tickover;
    tdble		I;
    tdble		rads; /* revs in rad/s ... */
    tdble		Tq; /* output torque */
    tdble		Tq_response; /* response Tq due to mismatch */
    tdble		I_joint; /* joint inertia */
    tdble		fuelcons;
    tdble		brakeCoeff; /* coefficient for constant engine brake */
    tdble		brakeLinCoeff; /* coefficient for RPM dependent engine brake */
    tdble		pressure;
    tdble       max_temp_water;
    tdble       temp_water;
    tdble		exhaust_pressure;
    tdble		exhaust_refract;
    tdble		timeInLimiter; /* time to still spend with fuel cut, in secundum */

    // Turbocharger: only if the file of the car gives "turbo pressure"
    bool		turbo;
    tdble		boostMax;	// bar, absolute
    tdble		boostRads;	// speed from which it can be had
    tdble		boostShare;	// part of the torque that comes from it, 0 to 1
    tdble		boostLag;	// s, from no boost to 90 % at boostRads
    tdble		boostFlow;	// bar x rad/s that the restrictor lets through, 0: no restrictor
    tdble		antiLag;	// part of the boost kept with the throttle closed
    tdble		boost;		// bar, absolute

	tdble		TCL;		// Optional TCL
	bool		EnableTCL;	// Enable optional TCL
} tEngine;

#endif /* _ENGINE_H_ */
