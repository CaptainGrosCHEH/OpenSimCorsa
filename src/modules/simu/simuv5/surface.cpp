/***************************************************************************
    surface.cpp -- grip of the tyres on the different grounds, dry or wet
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include <cmath>
#include <cstring>
#include <vector>
#include "sim.h"
#include "surface.h"

tdble SimWetness = 0.0f;

// Friction of dry asphalt in track files, for which the mu of tyres is meant.
static const tdble Asphalt = 1.2f;

//                                       wear   Topt           hydro  stiffness
const tCompound SimCompounds[TYRE_NB] =
{
    {1.0f, 273.15f + 80.0f, 24.0f, 1.00f},
    {2.2f, 273.15f + 75.0f, 23.0f, 1.03f}, // soft
    {1.0f, 273.15f + 82.0f, 24.0f, 1.00f}, // medium
    {0.5f, 273.15f + 95.0f, 24.0f, 1.00f}, // hard
    {1.8f, 273.15f + 60.0f, 40.0f, 0.90f}, // intermediate
    {3.0f, 273.15f + 50.0f, 62.0f, 0.80f}, // rain
    {2.5f, 273.15f + 50.0f, 45.0f, 0.75f}, // dirt
    {4.0f, 273.15f + 15.0f, 42.0f, 0.70f}  // snow
};

// Grip on asphalt when dry, wet and flooded, at 50 km/h. Aquaplaning comes on top.
// Rain tyres on a wet track against slicks on a dry one: about three quarters. Rubber loses 20 to 30 %
// of its friction on wet asphalt (Persson et al., "Sealing is at the origin of rubber slipping on
// wet roads"), and the GT3 cars at the Nurburgring in 2024 lapped 13 s slower, 11 %, in the
// heavy rain: with lap times going as the square root of the grip, 20 %. Slicks in the wet, and the
// split between the compounds, are estimates.
static const tdble Tarmac[TYRE_NB][3] =
{
    {1.00f, 0.60f, 0.42f},
    {1.06f, 0.56f, 0.35f},
    {1.00f, 0.58f, 0.38f},
    {0.95f, 0.56f, 0.37f},
    {0.90f, 0.75f, 0.57f},
    {0.80f, 0.77f, 0.67f},
    {0.80f, 0.64f, 0.53f},
    {0.76f, 0.60f, 0.49f}
};

// On the other grounds, relative to the friction given by the track.
static const tdble Loose[TYRE_NB][4] =
{
    // dirt, gravel | grass | snow | ice
    {0.85f, 1.00f, 0.50f, 0.50f},
    {0.83f, 0.98f, 0.45f, 0.50f},
    {0.85f, 1.00f, 0.50f, 0.50f},
    {0.85f, 1.00f, 0.45f, 0.45f},
    {0.92f, 1.10f, 0.65f, 0.55f},
    {0.95f, 1.15f, 0.65f, 0.50f},
    {1.15f, 1.40f, 0.80f, 0.55f},
    {0.98f, 1.25f, 1.05f, 1.20f}
};

static tTrack *Track = NULL;
static double SinceRefresh = 0.0;

// The dry line: how much of the water is left on each square of the ground, seen from above.
static std::vector<float> Drying;
static size_t DryingNext = 0;   // squares are filled again little by little, a part of them at each step
static bool DryingUsed = false;

static void startDrying(tTrack *track)
{
    tTrackLocalInfo *local = &track->local;
    const float w = MAX(50.0f, track->max.x - track->min.x + 20.0f), h = MAX(50.0f, track->max.y - track->min.y + 20.0f);

    local->dryingCell = MAX(0.75f, MAX(w, h) / 2048.0f);
    local->dryingW = (int)ceilf(w / local->dryingCell);
    local->dryingH = (int)ceilf(h / local->dryingCell);
    local->dryingX = track->min.x - 10.0f;
    local->dryingY = track->min.y - 10.0f;
    Drying.assign((size_t)local->dryingW * local->dryingH, 1.0f);
    local->drying = &Drying[0];
    DryingNext = 0;
    DryingUsed = false;
}

static int square(tdble x, tdble y)
{
    const tTrackLocalInfo *local = &Track->local;
    const int i = (int)((x - local->dryingX) / local->dryingCell), j = (int)((y - local->dryingY) / local->dryingCell);

    return i < 1 || j < 1 || i >= local->dryingW - 1 || j >= local->dryingH - 1 ? -1 : j * local->dryingW + i;
}

tdble SimSurfaceWetAt(tdble x, tdble y)
{
    if (!DryingUsed || SimWetness <= 0.0f)
        return SimWetness;

    const int i = square(x, y);

    return i < 0 ? SimWetness : SimWetness * Drying[i];
}

// Each tyre throws away or wipes off about 2 % of the water it rolls on, an estimate: a dry line shows
// after some fifty passages, as when a field of cars laps for ten minutes.
void SimSurfaceRoll(tdble x, tdble y, tdble distance)
{
    if (SimWetness < 0.02f)
        return;

    const int i = square(x, y);

    if (i < 0)
        return;

    const float part = 0.018f * MIN(1.0f, distance / Track->local.dryingCell);

    DryingUsed = true;
    for (int dy = -1; dy <= 1; dy++)
        for (int dx = -1; dx <= 1; dx++)
            Drying[i + dy * Track->local.dryingW + dx] *= 1.0f - part * (dx || dy ? 0.4f : 1.0f);
}

// Rain falls on the line as elsewhere, and water runs back to it.
static void wetAgain(double dt)
{
    if (!DryingUsed || Drying.empty())
        return;

    const size_t nb = MIN(Drying.size(), Drying.size() / 500 + 1);
    const float back = (float)MIN(1.0, dt * ((double)Drying.size() / nb)
        * (SimWetness < 0.02f ? 1.0 : 0.0006 + 0.020 * Track->local.rainLevel));

    for (size_t n = 0; n < nb; n++)
    {
        Drying[DryingNext] += (1.0f - Drying[DryingNext]) * back;
        if (++DryingNext >= Drying.size())
            DryingNext = 0;
    }
}

void SimSurfaceShutdown(void)
{
    if (Track)
        Track->local.drying = NULL;
    Track = NULL;
    Drying.clear();
    DryingUsed = false;
}

static int kindOf(const char *material)
{
    if (!material)
        return TR_KIND_ASPHALT;
    if (strstr(material, "ice"))
        return TR_KIND_ICE;
    if (strstr(material, "snow"))
        return TR_KIND_SNOW;
    if (strstr(material, "curb"))
        return TR_KIND_KERB;
    // "asphalt-grass" and the like: tarmac with grass painted on its border,
    // of which the friction of the track file already takes account.
    if (strstr(material, "asphalt") || strstr(material, "road") || strstr(material, "concrete"))
        return TR_KIND_ASPHALT;
    // Gravel traps, "grasssnd" on some tracks: the sand comes first. They are deep.
    if (strstr(material, "gravel") || strstr(material, "sand") || strstr(material, "snd"))
        return TR_KIND_GRAVEL;
    if (strstr(material, "grass"))
        return TR_KIND_GRASS;
    if (strstr(material, "dirt") || strstr(material, "mud"))
        return TR_KIND_DIRT;
    return TR_KIND_ASPHALT;
}

static tdble interpolate(const tdble v[3], tdble wet)
{
    return wet < 0.5f ? v[0] + (v[1] - v[0]) * wet * 2.0f
        : v[1] + (v[2] - v[1]) * (wet - 0.5f) * 2.0f;
}

static tdble rainWetness(tdble rain)
{
    static const tdble Levels[] = {0.0f, 0.35f, 0.6f, 0.95f};
    const tdble level = MAX(0.0f, MIN(3.0f, rain));
    const int i = MIN(2, (int)level);

    return Levels[i] + (Levels[i + 1] - Levels[i]) * (level - i);
}

// Robots plan their speed with the friction of the surface: give them the one
// of the compound they are fitted with.
static void refreshFriction(void)
{
    const int best = SimSurfaceBestCompound();

    for (tTrackSurface *surf = Track->surfaces; surf; surf = surf->next)
        surf->kFriction = SimSurfaceGrip(surf, best, 20.0f, false).grip;
}

static void cover(tTrackSurface *surf, int state)
{
    const bool tarmac = surf->kind == TR_KIND_ASPHALT || surf->kind == TR_KIND_KERB;

    switch (state)
    {
    case TR_STATE_DIRT:
        if (tarmac)
        {
            surf->kind = TR_KIND_DIRT;
            surf->material = "dirt";
            surf->kFrictionDry = 0.80f;
            surf->kRollRes = 0.030f;
            surf->kRoughness = MAX(surf->kRoughness, 0.008f);
            if (surf->kRoughWaveLen > 6.0f || surf->kRoughWaveLen <= 0.0f || surf->kRoughness <= 0.008f)
                surf->kRoughWaveLen = 3.0f;
        }
        break;
    case TR_STATE_SNOW:
    case TR_STATE_ICE:
        if (tarmac && state == TR_STATE_ICE)
        {
            surf->kind = TR_KIND_ICE;
            surf->material = "ice-snow"; // the sound is the one of snow
            surf->kFrictionDry = 0.34f;
            surf->kRollRes = 0.012f;
        }
        else
        {
            const bool deep = !tarmac;

            surf->kind = TR_KIND_SNOW;
            surf->material = "snow";
            surf->kFrictionDry = deep ? 0.42f : 0.50f;
            surf->kRollRes = deep ? 0.10f : 0.030f;
        }
        surf->kRoughness = MAX(surf->kRoughness * 0.5f, 0.005f);
        if (surf->kRoughWaveLen <= 0.0f || surf->kRoughness <= 0.005f)
            surf->kRoughWaveLen = 2.5f;
        break;
    default:
        break;
    }
}

void SimSurfaceInit(tTrack *track)
{
    Track = track;
    SinceRefresh = 0.0;

    const int state = track->local.state;

    switch (state)
    {
    case TR_STATE_DRY:     SimWetness = 0.0f;  break;
    case TR_STATE_DAMP:    SimWetness = 0.25f; break;
    case TR_STATE_WET:     SimWetness = 0.55f; break;
    case TR_STATE_FLOODED: SimWetness = 1.0f;  break;
    default:               SimWetness = rainWetness((tdble)track->local.water); break;
    }

    for (tTrackSurface *surf = track->surfaces; surf; surf = surf->next)
    {
        // The track may be kept from one race to the next
        if (surf->covered)
        {
            surf->material = surf->origMaterial;
            surf->kFrictionDry = surf->origFriction;
            surf->kRollRes = surf->origRollRes;
            surf->kRoughness = surf->origRoughness;
            surf->kRoughWaveLen = surf->origRoughWaveLen;
        }
        else
        {
            surf->covered = 1;
            surf->origMaterial = surf->material;
            surf->origFriction = surf->kFrictionDry;
            surf->origRollRes = surf->kRollRes;
            surf->origRoughness = surf->kRoughness;
            surf->origRoughWaveLen = surf->kRoughWaveLen;
        }

        surf->kind = kindOf(surf->material);
        if (surf->kind == TR_KIND_GRAVEL)
        {
            // The road itself may be of sand or gravel: it is packed then.
            const tTrackSeg *seg = track->seg;

            do
            {
                if (seg->surface == surf)
                    surf->kind = TR_KIND_DIRT;
                seg = seg->next;
            }
            while (seg != track->seg);
            if (surf->kind == TR_KIND_GRAVEL)
            {
                surf->kFrictionDry = MAX(surf->kFrictionDry, 0.64f);
                // Stones give way under the wheels. Bumps of 5 cm every 80 cm, as some
                // tracks have, made the car hop at walking pace.
                surf->kRoughness = MIN(surf->kRoughness, 0.010f);
                surf->kRoughWaveLen = MAX(surf->kRoughWaveLen, 2.5f);
            }
        }
        // Most tracks say 0.001, ten times less than a tyre really loses
        if (surf->kind == TR_KIND_ASPHALT || surf->kind == TR_KIND_KERB)
            surf->kRollRes = MAX(surf->kRollRes, 0.010f);
        cover(surf, state);
    }

    startDrying(track);
    refreshFriction();
    track->local.wetness = SimWetness;
    GfLogInfo("Track state %d, wetness %.2f, best tyre %d\n", state, SimWetness,
              SimSurfaceBestCompound());
}

void SimSurfaceUpdate(double dt)
{
    // Rain wets the track in a couple of minutes. Without cars it takes the best part of an hour to
    // dry, standing water running off sooner: they make a dry line long before, see SimSurfaceRoll.
    SimRain = Track->local.rainLevel;
    const tdble target = rainWetness(SimRain);
    const tdble tau = target > SimWetness ? 120.0f : SimWetness > 0.6f ? 700.0f : 2400.0f;

    if (Track->local.state != TR_STATE_FLOODED || target > 0.0f || SimWetness > 0.0f)
        SimWetness += (target - SimWetness) * (tdble)(dt / tau);

    // The friction of the surfaces, which the robots planned their lines and speeds with,
    // is left alone : see SimSurfaceAdvise.
    Track->local.wetness = SimWetness;
    wetAgain(dt);
}

void SimSurfaceAdvise(tSituation *s)
{
    if ((SinceRefresh += SimDeltaTime) < 1.0)
        return;
    SinceRefresh = 0.0;

    tTrackSurface road;
    memset(&road, 0, sizeof(road));
    road.kFrictionDry = Track->seg->surface->kFrictionDry;
    road.kind = Track->seg->surface->kind;

    const tdble start = Track->seg->surface->kFriction;
    const int best = SimSurfaceBestCompound();
    const tdble bestGrip = SimSurfaceGrip(&road, best, 45.0f, false).grip;

    for (int i = 0; i < s->_ncars; i++)
    {
        const tCar *car = &SimCarTable[s->cars[i]->index];
        const tdble grip = SimSurfaceGrip(&road, car->wheel[0].tireSet, 45.0f, false).grip;

        // Robots need some margin when the ground does not forgive.
        tdble margin = 1.0f - 0.08f * MIN(1.0f, 2.0f * SimWetness);
        if (road.kind == TR_KIND_SNOW || road.kind == TR_KIND_ICE)
            margin = 0.70f;
        else if (road.kind == TR_KIND_DIRT)
            margin *= 0.85f;

        s->cars[i]->_gripChange = (start > 0.0f ? grip / start : 1.0f) * margin;
        s->cars[i]->_tyreAdvice = bestGrip > 1.10f * grip ? best : 0;
    }
}

tGroundGrip SimSurfaceGrip(const tTrackSurface *surface, int compound, tdble speed, bool ownDry, tdble wet)
{
    tGroundGrip g;

    if (wet < 0.0f)
        wet = SimWetness;

    if (compound < 0 || compound >= TYRE_NB)
        compound = 0;

    g.stiffness = SimCompounds[compound].stiffness;
    g.slide = 0.0f;

    switch (surface->kind)
    {
    case TR_KIND_DIRT:
    case TR_KIND_GRAVEL:
        // Mud when it rains
        g.grip = surface->kFrictionDry * Loose[compound][0] * (1.0f - 0.30f * SimWetness);
        g.stiffness *= 0.55f;
        g.slide = 0.98f;
        break;
    case TR_KIND_GRASS:
        g.grip = surface->kFrictionDry * Loose[compound][1] * (1.0f - 0.40f * SimWetness);
        g.stiffness *= 0.55f;
        g.slide = 0.92f;
        break;
    case TR_KIND_SNOW:
        g.grip = surface->kFrictionDry * Loose[compound][2];
        g.stiffness *= 0.60f;
        g.slide = 0.95f;
        break;
    case TR_KIND_ICE:
        g.grip = surface->kFrictionDry * Loose[compound][3];
        g.stiffness *= 0.95f;
        break;
    default:
        g.grip = surface->kFrictionDry * interpolate(Tarmac[compound], wet);
        if (ownDry)
            g.grip /= Tarmac[compound][0];
        // Painted kerbs are slippery as soon as they are damp
        if (surface->kind == TR_KIND_KERB)
            g.grip *= 1.0f - 0.30f * MIN(1.0f, 3.0f * wet);
        g.stiffness *= 1.0f - 0.12f * wet;

        // The less time the tread has to drive the water away, the less it grips: nothing below
        // 50 km/h, a lot near 100 (measures of Gallaway and others). Fewer grooves, more loss.
        g.grip *= 1.0f - MIN(1.0f, 1.5f * wet) * MIN(0.30f, 0.14f * MAX(0.0f, speed - 14.0f) / SimCompounds[compound].hydro);

        // Aquaplaning: standing water lifts the tyre, the more so as it is fast
        if (wet > 0.4f)
        {
            const tdble depth = (wet - 0.4f) / 0.6f;
            const tdble excess = (speed - SimCompounds[compound].hydro * (1.3f - 0.3f * depth)) / 18.0f;

            g.grip *= 1.0f - 0.65f * depth * MAX(0.0f, MIN(1.0f, excess));
        }
        break;
    }

    return g;
}

int SimSurfaceBestCompound(void)
{
    tTrackSurface road;

    memset(&road, 0, sizeof(road));
    road.kFrictionDry = Asphalt;
    road.kind = Track && Track->seg ? Track->seg->surface->kind : TR_KIND_ASPHALT;

    // Dry: soft tyres are the fastest, but do not last. Medium by default.
    int best = TYRE_MEDIUM;
    tdble grip = SimSurfaceGrip(&road, best, 45.0f, false).grip * 1.07f;

    for (int i = 1; i < TYRE_NB; i++)
    {
        const tdble g = SimSurfaceGrip(&road, i, 45.0f, false).grip;

        if (g > grip)
        {
            grip = g;
            best = i;
        }
    }

    return best;
}
