/**************************************************************************

    file        : rtutil.cpp
    copyright   : (C) 2007 by Mart Kelder
    web         : http://speed-dreams.sourceforge.net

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
    		Robot tools utilities
    @ingroup	robottools
*/

#include <portability.h>
#include <tgf.h>

#include "robottools.h"

#define BUFFERSIZE 256

void RtGetCarindexString( int index, const char *bot_dname, char extended, char *result, int resultLength )
{
	char buffer[ BUFFERSIZE ];
	void *carnames_xml;

	if( !extended )
	{
		snprintf( result, resultLength, "%d", index );
	}
	else
	{
		carnames_xml = GfParmReadFileLocal("drivers/curcarnames.xml", GFPARM_RMODE_STD );
		if( carnames_xml )
		{
			snprintf( buffer, resultLength, "drivers/%s/%d", bot_dname, index );
			result = strncpy( result, GfParmGetStr( carnames_xml, buffer, "car name", "" ), resultLength );
			GfParmReleaseHandle( carnames_xml );
		}
		else
		{
			result[ 0 ] = '\0';
		}
	}

	result[ resultLength - 1 ] = '\0';
}

double RtDriverPace(const char *module, int index)
{
    static const char global[] = "config/raceman/extra/skill.xml";
    void *h = GfParmReadFileLocal(global, GFPARM_RMODE_REREAD);
    double pace = 1.0;

    if (!h)
        h = GfParmReadFile(global, GFPARM_RMODE_REREAD);

    if (h)
    {
        const double level = GfParmGetNum(h, "skill", "level", NULL, 0.0f);

        pace = 1.0 - MIN(30.0, MAX(0.0, level)) / 100.0;
        GfParmReleaseHandle(h);
    }

    char path[256];
    snprintf(path, sizeof(path), "drivers/%s/%d/skill.xml", module, index);

    if ((h = GfParmReadFileLocal(path, GFPARM_RMODE_REREAD)))
    {
        const double own = GfParmGetNum(h, "skill", "pace", NULL, 1.0f);

        pace *= MIN(1.0, MAX(0.5, own));
        GfParmReleaseHandle(h);
    }

    GfLogInfo("AI pace of %s #%d : %.3f\n", module, index, pace);

    return pace;
}

double RtWeatherPace(const tCarElt *car)
{
    // The speed in a corner goes with the square root of the grip.
    return sqrt(MIN(1.15f, MAX(0.25f, car->_gripChange)));
}

bool RtWantsTyres(const tCarElt *car)
{
    return car->_tyreAdvice > 0 && car->_lapsLeft - car->_lapsBehindLeader > 2;
}
