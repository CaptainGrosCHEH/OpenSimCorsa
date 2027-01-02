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

// Loose grounds. There the gravel slides on the gravel, or the snow on the snow: the friction is the one of the ground,
// nearly the same for all road tyres, and the mu of the car does not count. Those are coefficients of friction.
// Measures, all with road tyres:
// - gravel 0.60 at most and 0.55 sliding, dry earth 0.68 and 0.65, wet earth 0.55 and 0.40 to 0.50, packed snow 0.20
//   and 0.15, ice 0.10 and 0.07 (J.Y. Wong, Theory of Ground Vehicles, 2nd edition, p. 26);
// - loose gravel: wheels locked 0.54 to 0.68 g, with ABS 0.38 to 0.52 g, hence the two parts, grip and ploughing
//   (MacNabb and others, ESV 98-S2-W-36; also NHTSA, SAE 1999-01-1287: 27 % longer with ABS);
// - snow: summer tyre 0.26 to 0.30, winter tyre 0.39, studded 0.45 to 0.51; smooth ice 0.08, studded 0.11 to 0.16
//   (Svendenius, Lund, measures of truck and car tyres); studs on ice 0.14 to 0.26 (Nordstrom and Samuelsson, VTI).
// - gravel tyre of a WRC car across the slide: 2000 N at most for 3000 N of load, at 12 degrees, then 1250 N near 30 degrees
//   (M. Croft-White, thesis, Cranfield 2006, 4.5). Rear axle, erratic commands, wheels driven or braked at the same time: a
//   part of this fall is force used along the wheel. Wong gives 8 % only, for a wheel locked straight on. Hence 24 % across
//   here, and a third with some drive. ESTIMATE between both.
// Estimates: tyres for gravel, 12 % above road ones on hard earth and 20 % on gravel; the studs of rally, longer than
// those of the road, 0.30 on ice; slicks a little under road tyres; deep snow.
enum { GND_EARTH, GND_GRAVEL, GND_MUD, GND_SNOW, GND_DEEP, GND_ICE, GND_GRASS, GND_TRAP, GND_NB };

static const tdble Ground[GND_NB][TYRE_NB] =
{
    //                -    soft   medium  hard  inter  rain   dirt   snow (studs)
    /* hard earth */ {0.62f, 0.60f, 0.62f, 0.60f, 0.66f, 0.66f, 0.76f, 0.62f},
    /* gravel     */ {0.46f, 0.44f, 0.46f, 0.46f, 0.49f, 0.49f, 0.56f, 0.50f},
    /* mud        */ {0.34f, 0.30f, 0.34f, 0.34f, 0.42f, 0.45f, 0.52f, 0.46f},
    /* snow       */ {0.26f, 0.22f, 0.26f, 0.22f, 0.30f, 0.30f, 0.36f, 0.48f},
    /* deep snow  */ {0.22f, 0.19f, 0.22f, 0.19f, 0.26f, 0.26f, 0.31f, 0.40f},
    /* ice        */ {0.08f, 0.08f, 0.08f, 0.08f, 0.09f, 0.09f, 0.10f, 0.30f},
    /* grass      */ {0.50f, 0.48f, 0.50f, 0.50f, 0.52f, 0.52f, 0.58f, 0.50f},
    /* trap       */ {0.42f, 0.40f, 0.42f, 0.42f, 0.45f, 0.45f, 0.50f, 0.46f}
};

static const tdble GravelFull = 0.03f;  // m: from that depth on, the tyre does not find the hard ground any more
static const tdble SnowDeep = 0.12f;    // m: the same for snow

static tTrack *Track = NULL;
static const tTrackSurface *Road = NULL;   // what most of the track is made of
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

// What the cars make of a loose ground: squares of 25 cm, seen from above, in tiles that only exist where wheels went.
struct Square { float loose, rut; };    // part of the depth that is left, < 0 if not known yet; depth of the rut (m)
static const int TileSquares = 64;
static const tdble SquareSize = 0.25f;
static std::vector<std::vector<Square> > Tiles;
static int TilesW = 0, TilesH = 0;
static float TilesX = 0.0f, TilesY = 0.0f;
static tdble CarsBefore = 0.0f;

static void startGround(tTrack *track)
{
    const float tile = TileSquares * SquareSize;

    TilesX = track->min.x - 20.0f;
    TilesY = track->min.y - 20.0f;
    TilesW = (int)ceilf((track->max.x + 20.0f - TilesX) / tile);
    TilesH = (int)ceilf((track->max.y + 20.0f - TilesY) / tile);
    Tiles.assign((size_t)MAX(1, TilesW) * MAX(1, TilesH), std::vector<Square>());
    CarsBefore = track->params ? MAX(0.0f, GfParmGetNum(track->params, TRK_SECT_STAGE, "cars before", NULL, 0.0f)) : 0.0f;
}

static Square *groundAt(int i, int j, bool make)
{
    if (i < 0 || j < 0 || i >= TilesW * TileSquares || j >= TilesH * TileSquares)
        return NULL;

    std::vector<Square> &tile = Tiles[(size_t)(j / TileSquares) * TilesW + i / TileSquares];

    if (tile.empty())
    {
        if (!make)
            return NULL;
        const Square fresh = {-1.0f, 0.0f};
        tile.assign(TileSquares * TileSquares, fresh);
    }
    return &tile[(j % TileSquares) * TileSquares + i % TileSquares];
}

// Each passage takes away 6 % of the gravel under the tyre, an estimate: the road is clean after some thirty cars, as
// when the first ones of a rally complain of sweeping it for the others.
static const float SweptByCar = 0.06f;

// The cars that went before the race left two lines, as wide apart as their wheels, and gravel between and beside them.
static float looseAtStart(tdble toMiddle)
{
    if (CarsBefore <= 0.0f)
        return 1.0f;

    const float line = ((float)fabs(toMiddle) - 0.78f) / 0.45f, side = ((float)fabs(toMiddle) - 1.75f) / 0.5f;
    const float swept = 1.0f - powf(1.0f - SweptByCar, (float)CarsBefore);

    return 1.0f - swept * expf(-line * line) + 0.5f * swept * expf(-side * side);
}

// The same uneven bumps at each passage and on each computer: they only depend on the place.
static float pick(int i, int j, unsigned k)
{
    unsigned h = (unsigned)i * 374761393u + (unsigned)j * 668265263u + k * 2246822519u;

    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    return (float)(h & 0xffffffu) / 8388607.5f - 1.0f;
}

// Waves of 10 m to 60 cm, each twice as short as the one before, the height going as the square root of the length: this is
// the slope of the spectrum of roads, ISO 8608. Shorter ones are swallowed by the tyre. Root mean square: 1.
static float unevenness(double x, double y)
{
    float sum = 0.0f;
    double size = 5.0;      // half a wave

    for (unsigned k = 0; k < 5; k++, size *= 0.5)
    {
        const double u = x / size, v = y / size;
        const int i = (int)floor(u), j = (int)floor(v);
        const float a = (float)(u - i), b = (float)(v - j);
        const float sa = a * a * (3.0f - 2.0f * a), sb = b * b * (3.0f - 2.0f * b);
        const float low = pick(i, j, k) * (1.0f - sa) + pick(i + 1, j, k) * sa;
        const float high = pick(i, j + 1, k) * (1.0f - sa) + pick(i + 1, j + 1, k) * sa;

        sum += (float)sqrt(size) * (low * (1.0f - sb) + high * sb);
    }
    return sum * 0.746f;
}

void SimSurfaceShutdown(void)
{
    if (Track)
        Track->local.drying = NULL;
    Track = NULL;
    Road = NULL;
    Drying.clear();
    DryingUsed = false;
    Tiles.clear();
}

tdble SimSurfaceRut(const tTrackSurface *surface, tdble x, tdble y)
{
    if (surface->relief <= 0.0f || Tiles.empty())
        return 0.0f;

    // From square to square without a step
    const float u = (x - TilesX) / SquareSize - 0.5f, v = (y - TilesY) / SquareSize - 0.5f;
    const int i = (int)floorf(u), j = (int)floorf(v);
    const float a = u - i, b = v - j;
    float rut = 0.0f;

    for (int n = 0; n < 4; n++)
        if (const Square *s = groundAt(i + (n & 1), j + (n >> 1), false))
            rut += s->rut * (n & 1 ? a : 1.0f - a) * (n >> 1 ? b : 1.0f - b);

    return rut;
}

tdble SimSurfaceRelief(const tTrackSurface *surface, tdble x, tdble y)
{
    if (surface->relief <= 0.0f || Tiles.empty())
        return 0.0f;

    return surface->relief * unevenness(x, y) - SimSurfaceRut(surface, x, y);
}

tdble SimSurfaceDepth(const tTrackSurface *surface, tdble x, tdble y, tdble toMiddle)
{
    if (surface->loose <= 0.0f || Tiles.empty())
        return MAX(0.0f, surface->loose);

    Square *s = groundAt((int)floorf((x - TilesX) / SquareSize), (int)floorf((y - TilesY) / SquareSize), true);

    if (!s)
        return surface->loose;
    if (s->loose < 0.0f)
        s->loose = looseAtStart(toMiddle);
    return surface->loose * s->loose;
}

void SimSurfaceSweep(const tTrackSurface *surface, tdble x, tdble y, tdble dx, tdble dy, tdble width, tdble load, tdble slide)
{
    const float distance = sqrtf(dx * dx + dy * dy);

    if (surface->relief <= 0.0f || surface->kind == TR_KIND_ICE || distance < 1e-5f || load < 100.0f || Tiles.empty())
        return;

    const bool snow = surface->kind == TR_KIND_SNOW;
    const float passage = MIN(1.0f, distance / SquareSize) * (1.0f + 2.0f * slide);
    const float side = 0.5f * width + 0.30f;
    const float weight = MIN(2.0f, load / 3500.0f);
    Square *s = groundAt((int)floorf((x - TilesX) / SquareSize), (int)floorf((y - TilesY) / SquareSize), true);

    if (!s)
        return;
    if (s->loose < 0.0f)
        s->loose = 1.0f;

    const float taken = s->loose * SweptByCar * (snow ? 1.5f : 1.0f) * passage * MIN(1.3f, weight);
    s->loose = MAX(0.0f, s->loose - taken);
    if (!snow)
        for (int k = -1; k <= 1; k += 2)
            if (Square *t = groundAt((int)floorf((x - dy / distance * side * k - TilesX) / SquareSize),
                                     (int)floorf((y + dx / distance * side * k - TilesY) / SquareSize), true))
                if (t->loose >= 0.0f)
                    t->loose = MIN(2.0f, t->loose + 0.35f * taken);

    // Ruts: a tenth of a millimetre at each passage on hard earth, half on gravel, 2 mm in mud, more in deep snow. Estimates.
    const float wet = surface->kind == TR_KIND_DIRT ? MIN(1.0f, SimWetness / 0.6f) : 0.0f;
    const float thick = MIN(1.0f, surface->loose * s->loose / (snow ? SnowDeep : GravelFull));
    const float soft = snow ? 0.0060f * thick : 0.0001f + 0.0004f * thick + 0.0020f * wet;
    const float most = snow ? 0.6f * surface->loose : 0.02f + 0.03f * thick + 0.04f * wet;

    if (s->rut < most)
        s->rut += soft * passage * weight * (1.0f - s->rut / most);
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
// On loose grounds the friction does not depend on the mu of the car, by which robots multiply it: see SimSurfaceAdvise.
static const tdble UsualMu = 1.05f;

static tdble forRobots(const tGroundGrip &g)
{
    return g.loose ? (g.grip + 0.5f * g.plough) / UsualMu : g.grip;
}

static void refreshFriction(void)
{
    const int best = SimSurfaceBestCompound();

    for (tTrackSurface *surf = Track->surfaces; surf; surf = surf->next)
        surf->kFriction = forRobots(SimSurfaceGrip(surf, best, 20.0f, false));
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
            surf->loose = 0.012f;
            surf->kRoughness = MAX(surf->kRoughness, 0.0035f);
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
            surf->kFrictionDry = 0.50f;
            surf->kRollRes = deep ? 0.030f : 0.025f;
        }
        // Snow fills the holes
        surf->kRoughness = MAX(surf->kRoughness * 0.5f, 0.0025f);
        surf->loose = state == TR_STATE_ICE && tarmac ? 0.0f : tarmac ? 0.02f : 0.15f;
        break;
    default:
        break;
    }
}

// The first segment may be of something else: a rally stage starts behind a wall of straw.
static const tTrackSurface *roadOf(const tTrack *track)
{
    const tTrackSurface *best = track->seg->surface;
    tdble longest = 0.0f;

    for (const tTrackSurface *surf = track->surfaces; surf; surf = surf->next)
    {
        const tTrackSeg *seg = track->seg;
        tdble length = 0.0f;

        do
        {
            if (seg->surface == surf)
                length += seg->length;
            seg = seg->next;
        }
        while (seg != track->seg);
        if (length > longest)
        {
            longest = length;
            best = surf;
        }
    }
    return best;
}

void SimSurfaceInit(tTrack *track)
{
    Track = track;
    Road = roadOf(track);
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
            surf->loose = surf->origLoose;
        }
        else
        {
            surf->covered = 1;
            surf->origMaterial = surf->material;
            surf->origFriction = surf->kFrictionDry;
            surf->origRollRes = surf->kRollRes;
            surf->origRoughness = surf->kRoughness;
            surf->origRoughWaveLen = surf->kRoughWaveLen;
            surf->origLoose = surf->loose;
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
                // Stones give way under the wheels
                surf->kRoughness = MIN(surf->kRoughness, 0.005f);
            }
        }
        // Most tracks say 0.001, ten times less than a tyre really loses
        if (surf->kind == TR_KIND_ASPHALT || surf->kind == TR_KIND_KERB)
            surf->kRollRes = MAX(surf->kRollRes, 0.010f);
        cover(surf, state);

        // Depth of what lies on the ground, if the track does not say it: 12 mm of gravel on a road of earth, 30 on one
        // of gravel, 2 cm of packed snow. Estimates.
        if (surf->loose < 0.0f)
            surf->loose = surf->kind == TR_KIND_DIRT ? (strstr(surf->material, "grav") ? 0.030f : 0.012f)
                : surf->kind == TR_KIND_SNOW ? 0.02f : 0.0f;

        // The "roughness" of the track file, in m, is the height of the bumps, root mean square. Gravel roads are measured at
        // an index of 5.5 to 7.3 m/km (MDPI Applied Sciences 11, 7582). Here 8 mm makes 230e-6 m3 at 0.1 cycle/m, class D of
        // ISO 8608, and, with IRI = 0.22 sqrt(Gd) (arXiv 2405.00019), 3.3 m/km: 13 mm for a worn gravel road.
        const bool tarmac = surf->kind == TR_KIND_ASPHALT || surf->kind == TR_KIND_KERB;

        surf->relief = tarmac ? 0.0f : MAX(0.002f, MIN(surf->kind == TR_KIND_GRASS ? 0.015f : 0.040f, 2.0f * surf->kRoughness));
    }

    startDrying(track);
    startGround(track);
    refreshFriction();
    track->local.wetness = SimWetness;
    GfLogInfo("Track state %d, road: gravel %.3f m, bumps %.3f m, %.0f cars before, grip %.2f; wetness %.2f, best tyre %d\n", state,
              Road->loose, Road->relief, CarsBefore, Road->kFriction, SimWetness,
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
    road.kFrictionDry = Road->kFrictionDry;
    road.kind = Road->kind;
    road.loose = Road->loose;

    const tdble start = Road->kFriction;
    const int best = SimSurfaceBestCompound();
    const tdble bestGrip = forRobots(SimSurfaceGrip(&road, best, 45.0f, false));

    for (int i = 0; i < s->_ncars; i++)
    {
        const tCar *car = &SimCarTable[s->cars[i]->index];
        const tGroundGrip own = SimSurfaceGrip(&road, car->wheel[0].tireSet, 45.0f, false);
        const tdble grip = forRobots(own);

        // Robots need some margin when the ground does not forgive.
        tdble margin = 1.0f - 0.08f * MIN(1.0f, 2.0f * SimWetness);
        if (road.kind == TR_KIND_SNOW || road.kind == TR_KIND_ICE)
            margin = 0.70f;
        else if (road.kind == TR_KIND_DIRT)
            margin *= 0.85f;

        // They take their speed from the mu of their car, that loose grounds do not know
        if (own.loose)
            margin *= UsualMu / MAX(0.3f, 0.5f * (car->wheel[0].mu + car->wheel[2].mu));
        s->cars[i]->_gripChange = (start > 0.0f ? grip / start : 1.0f) * margin;
        s->cars[i]->_tyreAdvice = bestGrip > 1.10f * grip ? best : 0;
    }
}

// The friction that the track gives, compared with the usual one of this kind of ground
static tdble given(const tTrackSurface *surface, tdble usual)
{
    return MAX(0.80f, MIN(1.20f, surface->kFrictionDry / usual));
}

tGroundGrip SimSurfaceGrip(const tTrackSurface *surface, int compound, tdble speed, bool ownDry, tdble wet, tdble depth)
{
    tGroundGrip g;

    if (wet < 0.0f)
        wet = SimWetness;

    if (compound < 0 || compound >= TYRE_NB)
        compound = 0;
    if (depth < 0.0f)
        depth = surface->loose;

    g.stiffness = SimCompounds[compound].stiffness;
    g.slide = 0.0f;
    g.loose = surface->kind != TR_KIND_ASPHALT && surface->kind != TR_KIND_KERB;
    g.plough = g.roll = g.drop = 0.0f;
    if (g.loose)
        g.stiffness = 1.0f;

    switch (surface->kind)
    {
    case TR_KIND_DIRT:
    {
        // From hard earth to gravel, then to mud when it rains: gravel lets the water go
        const tdble gravel = MIN(1.0f, depth / GravelFull), more = MIN(1.5f, depth / GravelFull);
        const tdble mud = MIN(1.0f, SimWetness / 0.6f) * (1.0f - 0.5f * gravel);
        const tdble dry = Ground[GND_EARTH][compound] + (Ground[GND_GRAVEL][compound] - Ground[GND_EARTH][compound]) * gravel;
        const tdble k = given(surface, 0.80f);

        g.grip = k * (dry + (Ground[GND_MUD][compound] - dry) * mud);
        g.plough = k * (0.14f * more * (1.0f - 0.5f * mud) + 0.06f * mud) * (compound == TYRE_DIRT ? 1.2f : 1.0f);
        g.stiffness = (0.85f - 0.20f * gravel) * (1.0f - 0.20f * mud);
        g.roll = 0.012f * more + 0.030f * mud;
        g.slide = 0.95f;
        g.drop = 0.20f;
        break;
    }
    case TR_KIND_GRAVEL:
        g.grip = given(surface, 0.64f) * Ground[GND_TRAP][compound];
        g.plough = 0.16f;
        g.stiffness = 0.55f;
        g.slide = 0.95f;
        break;
    case TR_KIND_GRASS:
        g.grip = given(surface, 0.45f) * Ground[GND_GRASS][compound] * (1.0f - 0.45f * SimWetness);
        g.plough = 0.03f;
        g.stiffness = 0.60f;
        g.slide = 0.88f;
        break;
    case TR_KIND_SNOW:
    {
        const tdble deep = MIN(1.0f, MAX(0.0f, depth - 0.02f) / (SnowDeep - 0.02f));

        g.grip = given(surface, 0.50f) * (Ground[GND_SNOW][compound] + (Ground[GND_DEEP][compound] - Ground[GND_SNOW][compound]) * deep);
        // The wedge of snow in front of a locked wheel
        g.plough = 0.04f + 0.14f * deep;
        g.roll = 0.10f * deep;
        g.stiffness = 0.90f - 0.25f * deep;
        g.slide = 0.92f;
        break;
    }
    case TR_KIND_ICE:
        g.grip = given(surface, 0.34f) * Ground[GND_ICE][compound];
        g.stiffness = 1.5f;
        g.slide = 0.85f;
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
    road.kind = Road ? Road->kind : TR_KIND_ASPHALT;
    road.loose = Road ? Road->loose : 0.0f;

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
