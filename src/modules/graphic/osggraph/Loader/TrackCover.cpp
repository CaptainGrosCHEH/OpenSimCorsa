/***************************************************************************
    TrackCover.cpp -- repaint the ground of a track as snow, dirt or wet tarmac
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <tgf.h>
#include "TrackCover.h"

int TrackCover::state = TR_STATE_AUTO;
float TrackCover::wetness = 0.0f;

std::vector<TrackCover::Ground> TrackCover::grounds;
size_t TrackCover::toPaint = 0;
float TrackCover::painted = 0.0f;
double TrackCover::lastPaint = 0.0;

void TrackCover::begin(const tTrack *track)
{
    // Same levels as in the physics engine, see SimSurfaceInit()
    static const float Rain[] = {0.0f, 0.35f, 0.6f, 0.95f};

    state = track->local.state;

    switch (state)
    {
    case TR_STATE_DRY:     wetness = 0.0f;  break;
    case TR_STATE_DAMP:    wetness = 0.25f; break;
    case TR_STATE_WET:     wetness = 0.55f; break;
    case TR_STATE_FLOODED: wetness = 1.0f;  break;
    default: wetness = Rain[std::max(0, std::min(3, track->local.water))]; break;
    }

    // Images kept from a former race
    for (size_t i = 0; i < grounds.size() && state < TR_STATE_DIRT; i++)
        paint(grounds[i], wetness);
    painted = wetness;
    toPaint = (size_t)-1;
}

// How dark wet ground is
static float darkness(bool road, float wetness)
{
    return 1.0f - (road ? 0.45f : 0.22f) * std::min(1.0f, 1.6f * wetness);
}

void TrackCover::paint(const Ground &g, float wet)
{
    const float dark = darkness(g.road, wet);
    unsigned char lut[256];

    for (int i = 0; i < 256; i++)
        lut[i] = (unsigned char)(i * dark);

    const int w = g.image->s(), h = g.image->t();
    size_t from = 0;

    for (int y = 0; y < h; y++)
    {
        unsigned char *p = g.image->data(0, y);

        for (int x = 0; x < w; x++, p += g.channels, from += 3)
            for (int c = 0; c < 3; c++)
                p[c] = lut[g.dry[from + c]];
    }

    g.image->dirty();

    // The textures forget their image once it is in the graphics card.
    for (size_t i = 0; i < g.textures.size(); i++)
    {
        osg::ref_ptr<osg::Texture2D> texture;
        if (g.textures[i].lock(texture))
            texture->setImage(g.image.get());
    }
}

void TrackCover::use(const osg::Image *image, osg::Texture2D *texture)
{
    for (size_t i = 0; i < grounds.size(); i++)
        if (grounds[i].image.get() == image)
            grounds[i].textures.push_back(texture);
}

void TrackCover::update(float now)
{
    if (grounds.empty())
        return;

    // The images are redone one after the other, twice a second, so that it is not noticed.
    const double t = GfTimeClock();

    if (toPaint >= grounds.size())
    {
        if (std::fabs(now - painted) < 0.03f)
            return;
        painted = now;
        toPaint = 0;
    }

    if (std::fabs(t - lastPaint) < 0.5)
        return;

    lastPaint = t;
    paint(grounds[toPaint++], painted);
}

void TrackCover::end()
{
    state = TR_STATE_AUTO;
    wetness = 0.0f;
}

std::string TrackCover::suffix()
{
    if (state < TR_STATE_DIRT)
        return "|wet"; // the same images all along, see update()

    char buf[32];
    snprintf(buf, sizeof(buf), "|%d|%.2f", state, wetness);
    return buf;
}

static bool has(const std::string &name, const char *part)
{
    return name.find(part) != std::string::npos;
}

// Noise which repeats itself every 'period' cells, as textures are tiled.
static float cellNoise(int x, int y, int period)
{
    x = ((x % period) + period) % period;
    y = ((y % period) + period) % period;
    unsigned h = (unsigned)x * 374761393u + (unsigned)y * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return ((h ^ (h >> 16)) & 0xffff) / 65535.0f;
}

static float noise(float u, float v, int period)
{
    const float x = u * period, y = v * period;
    const int ix = (int)std::floor(x), iy = (int)std::floor(y);
    float fx = x - ix, fy = y - iy;

    fx = fx * fx * (3.0f - 2.0f * fx);
    fy = fy * fy * (3.0f - 2.0f * fy);

    const float a = cellNoise(ix, iy, period), b = cellNoise(ix + 1, iy, period);
    const float c = cellNoise(ix, iy + 1, period), d = cellNoise(ix + 1, iy + 1, period);

    return (a + (b - a) * fx) * (1.0f - fy) + (c + (d - c) * fx) * fy;
}

void TrackCover::apply(osg::Image *image, const std::string &fileName)
{
    if (!image || image->getDataType() != GL_UNSIGNED_BYTE)
        return;

    std::string name = fileName;
    const std::string::size_type slash = name.find_last_of("/\\");

    if (slash != std::string::npos)
        name = name.substr(slash + 1);
    std::transform(name.begin(), name.end(), name.begin(), ::tolower);

    const bool built = has(name, "wall") || has(name, "barrier") || has(name, "fence") || has(name, "logo");
    const bool road = !built && (has(name, "asphalt") || has(name, "road") || has(name, "tarmac")
        || has(name, "curb") || has(name, "concrete-pit"));
    const bool ground = !built && !road && (has(name, "grass") || has(name, "gravel")
        || has(name, "sand") || has(name, "dirt") || has(name, "ground") || has(name, "terrain"));
    const bool tree = !built && (has(name, "tree") || has(name, "bush") || has(name, "forest"));

    if (!road && !ground && !tree)
        return;

    int channels, r = 0, b = 2;

    switch (image->getPixelFormat())
    {
    case GL_BGR:  channels = 3; r = 2; b = 0; break;
    case GL_BGRA: channels = 4; r = 2; b = 0; break;
    case GL_RGB:  channels = 3; break;
    case GL_RGBA: channels = 4; break;
    default: return; // compressed or grey
    }

    // Colour the ground is covered with, and how much of it still shows
    float cover[3] = {0.0f, 0.0f, 0.0f}, amount = 0.0f, relief = 0.0f;

    if (state == TR_STATE_SNOW || (state == TR_STATE_ICE && !road))
    {
        cover[0] = 226.0f; cover[1] = 232.0f; cover[2] = 242.0f;
        amount = tree ? 0.45f : road ? 0.86f : 0.94f;
        relief = 26.0f;
    }
    else if (state == TR_STATE_ICE)
    {
        cover[0] = 168.0f; cover[1] = 190.0f; cover[2] = 206.0f;
        amount = 0.72f;
        relief = 30.0f;
    }
    else if (state == TR_STATE_DIRT)
    {
        if (!road)
            return;
        cover[0] = 138.0f; cover[1] = 104.0f; cover[2] = 70.0f;
        amount = 0.88f;
        relief = 46.0f;
    }
    else if (road || ground)
    {
        // May change during the race
        Ground g;
        g.image = image;
        g.road = road;
        g.channels = channels;
        g.dry.reserve((size_t)image->s() * image->t() * 3);
        for (int y = 0; y < image->t(); y++)
        {
            const unsigned char *p = image->data(0, y);
            for (int x = 0; x < image->s(); x++, p += channels)
                g.dry.insert(g.dry.end(), p, p + 3);
        }
        grounds.push_back(g);
        paint(grounds.back(), wetness);
        return;
    }
    else
        return;

    const int w = image->s(), h = image->t();

    for (int y = 0; y < h; y++)
    {
        unsigned char *p = image->data(0, y);
        const float v = (float)y / h;

        for (int x = 0; x < w; x++, p += channels)
        {
            const float light = (0.30f * p[r] + 0.59f * p[1] + 0.11f * p[b]) / 128.0f - 1.0f;
            float grain = 0.0f;

            if (relief > 0.0f)
            {
                const float u = (float)x / w;
                grain = relief * (0.5f * noise(u, v, 8) + 0.3f * noise(u, v, 32)
                    + 0.35f * noise(u, v, 128) - 0.57f) + 14.0f * light;
            }

            const int index[3] = {r, 1, b};

            for (int c = 0; c < 3; c++)
            {
                const float old = p[index[c]];
                const float now = old + (cover[c] + grain - old) * amount;

                p[index[c]] = (unsigned char)std::max(0.0f, std::min(255.0f, now));
            }
        }
    }

    image->dirty();
}
