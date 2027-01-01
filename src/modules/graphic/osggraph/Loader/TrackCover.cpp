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
#include <ctime>
#include <random>
#include <tgf.h>
#include "TrackCover.h"

int TrackCover::state = TR_STATE_AUTO;
int TrackCover::season = TR_SEASON_SUMMER;
bool TrackCover::ownSeason = false;
float TrackCover::wetness = 0.0f;
bool TrackCover::steady = false;

std::vector<TrackCover::Ground> TrackCover::grounds;
size_t TrackCover::toPaint = 0;
float TrackCover::painted = 0.0f;
double TrackCover::lastPaint = 0.0;

void TrackCover::begin(const tTrack *track)
{
    // Same levels as in the physics engine, see SimSurfaceInit()
    static const float Rain[] = {0.0f, 0.35f, 0.6f, 0.95f};

    state = track->local.state;
    season = track->local.season;
    if (season < TR_SEASON_SPRING || season > TR_SEASON_WINTER)
    {
        // "Now": the one of today, in the northern hemisphere
        const time_t now = time(NULL);
        const int month = localtime(&now)->tm_mon;

        season = month < 2 || month == 11 ? TR_SEASON_WINTER : month < 5 ? TR_SEASON_SPRING : month < 8 ? TR_SEASON_SUMMER : TR_SEASON_AUTUMN;
    }

    switch (state)
    {
    case TR_STATE_DRY:     wetness = 0.0f;  break;
    case TR_STATE_DAMP:    wetness = 0.25f; break;
    case TR_STATE_WET:     wetness = 0.55f; break;
    case TR_STATE_FLOODED: wetness = 1.0f;  break;
    default: wetness = Rain[std::max(0, std::min(3, track->local.water))]; break;
    }

    steady = wetness <= 0.0f && track->local.rain == 0 && !track->local.changing;
    std::vector<Ground>().swap(grounds);    // of a former race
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

void TrackCover::forget()
{
    if (steady)
        std::vector<Ground>().swap(grounds);
}

void TrackCover::end()
{
    state = TR_STATE_AUTO;
    season = TR_SEASON_SUMMER;
    wetness = 0.0f;
}

std::string TrackCover::suffix()
{
    if (state < TR_STATE_DIRT)
        return "|wet" + std::to_string(season); // the same images all along, see update()

    char buf[48];
    snprintf(buf, sizeof(buf), "|%d|%.2f|%d", state, wetness, season);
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

std::string TrackCover::file(const std::string &name)
{
    static const char *const Names[] = { "-printemps", "", "-automne", "-hiver" };
    const std::string::size_type dot = name.find_last_of('.');

    ownSeason = false;
    if (season == TR_SEASON_SUMMER || dot == std::string::npos)
        return name;

    const std::string other = name.substr(0, dot) + Names[season] + name.substr(dot);

    ownSeason = GfFileExists(other.c_str());
    return ownSeason ? other : name;
}

namespace
{

// A tree without its leaves, drawn within the outline of the one of the image
class Bare
{
public:
    Bare(osg::Image *i, int c, int r, int b) : image(i), channels(c), red(r), blue(b), w(i->s()), h(i->t()), dice(w * 7 + h)
    {
        shape.resize((size_t)w * h);
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++)
                shape[(size_t)y * w + x] = channels == 4 && image->data(x, y)[3] > 100;
    }

    // Pines and dark conifers keep theirs: known by a bare trunk under a wide crown, or by their colour
    bool evergreen() const
    {
        int widest = 0, low = 0;
        double light = 0;
        size_t n = 0;

        for (int y = 0; y < h; y++)
        {
            const int width = span(y).second;

            widest = std::max(widest, width);
            if (y == h * 3 / 10)
                low = width;
            for (int x = 0; x < w; x++)
                if (shape[(size_t)y * w + x])
                {
                    const unsigned char *p = image->data(x, y);

                    light += 0.30 * p[red] + 0.59 * p[1] + 0.11 * p[blue];
                    n++;
                }
        }
        return !n || light / n < 52 || low < 0.35f * widest;
    }

    void draw()
    {
        int foot = 0;

        while (foot < h - 1 && span(foot).second == 0)
            foot++;

        for (int y = 0; y < h; y++)
            rows.push_back(span(y));
        twigs = 0;

        const std::pair<int, int> base = span(foot + 2);
        const float x = base.first + base.second / 2.0f;

        // The colour stays under what is transparent, so that the edges are not green
        for (int y = 0; y < h; y++)
            for (int k = 0; k < w; k++)
                set(k, y, 78, 70, 62, 0);
        branch(x, (float)foot, 1.5708f, 0.17f * h, 0.028f * w, 0);
        image->dirty();
    }

private:
    std::pair<int, int> span(int y) const   // first point, and width
    {
        int from = w, to = -1;

        for (int x = 0; x < w; x++)
            if (shape[(size_t)y * w + x])
            {
                from = std::min(from, x);
                to = x;
            }
        return std::make_pair(from, to < 0 ? 0 : to - from + 1);
    }

    float roll(float a, float b) { return std::uniform_real_distribution<float>(a, b)(dice); }

    bool inside(float x, float y) const
    {
        // There may be holes between the leaves
        return y >= 0 && y < h && x >= rows[(int)y].first && x < rows[(int)y].first + rows[(int)y].second;
    }

    void set(int x, int y, int r, int g, int b, int a)
    {
        unsigned char *p = image->data(x, y);

        p[red] = (unsigned char)r;
        p[1] = (unsigned char)g;
        p[blue] = (unsigned char)b;
        p[3] = (unsigned char)std::max((int)(a ? p[3] : 0), a);
    }

    void dot(float x, float y, float radius, float shade)
    {
        const int from = (int)std::floor(x - radius - 1), to = (int)std::ceil(x + radius + 1);

        for (int j = (int)std::floor(y - radius - 1); j <= (int)std::ceil(y + radius + 1); j++)
            for (int i = from; i <= to; i++)
                if (i >= 0 && j >= 0 && i < w && j < h)
                {
                    const float d = radius + 0.5f - std::sqrt((i - x) * (i - x) + (j - y) * (j - y));

                    if (d > 0)
                    {
                        // Light comes from one side
                        const float l = shade * (1.0f + 0.35f * (i - x) / (radius + 1));

                        set(i, j, (int)(96 * l), (int)(86 * l), (int)(75 * l), (int)(255 * std::min(1.0f, d)));
                    }
                }
    }

    void branch(float x, float y, float angle, float length, float width, int depth)
    {
        const int steps = std::max(2, (int)length);
        float bend = roll(-0.25f, 0.25f) / steps;
        const float shade = roll(0.75f, 1.15f);

        for (int i = 0; i < steps; i++)
        {
            dot(x, y, std::max(0.0022f * w, width * (1 - 0.35f * i / steps) / 2), shade);
            x += std::cos(angle);
            y += std::sin(angle);
            angle += bend;
            if (!inside(x, y) && depth > 1)
                return;
            // Small ones all along
            if (depth > 1 && depth < 8 && i % std::max(6, w / 45) == 3 && twigs < 6000)
            {
                twigs++;
                branch(x, y, angle + (i % 2 ? 1 : -1) * roll(0.5f, 0.95f), 0.045f * h * roll(0.5f, 1.3f), 0.004f * w, 8);
            }
        }
        if (depth >= 9 || length < 4)
            return;

        const int n = depth < 2 ? 3 : 2;

        for (int i = 0; i < n; i++)
        {
            const float side = n == 3 ? i - 1.0f : i ? 1.0f : -1.0f;

            branch(x, y, angle + side * roll(0.28f, 0.62f) + roll(-0.1f, 0.1f), length * roll(0.72f, 0.92f), width * roll(0.58f, 0.72f), depth + 1);
        }
    }

    osg::Image *image;
    int channels, red, blue, w, h;
    std::vector<char> shape;
    std::vector<std::pair<int, int> > rows;     // what it covers of each one
    size_t twigs;
    std::minstd_rand dice;
};

// Grass and leaves of another season than summer
void fade(osg::Image *image, int channels, int r, int b, bool tree, int season)
{
    for (int y = 0; y < image->t(); y++)
    {
        unsigned char *p = image->data(0, y);

        for (int x = 0; x < image->s(); x++, p += channels)
        {
            const float light = 0.30f * p[r] + 0.59f * p[1] + 0.11f * p[b];
            // Only what is green: neither trunks nor stones
            const float green = std::max(0.0f, std::min(1.0f, (p[1] - 0.5f * (p[r] + p[b])) / (0.10f * light + 4.0f)));
            float to[3] = { light, light, light }, amount = 0.0f;

            if (season == TR_SEASON_WINTER)     // straw and earth
            {
                to[0] = 1.10f * light; to[1] = 1.00f * light; to[2] = 0.74f * light;
                amount = tree ? 0.35f : 0.72f;
            }
            else if (season == TR_SEASON_AUTUMN)
            {
                if (tree)
                {
                    // From yellow to rust, by patches
                    const float patch = 0.5f + 0.5f * sinf(x * 0.045f + 2.0f * sinf(y * 0.031f));

                    to[0] = (1.45f + 0.15f * patch) * light; to[1] = (0.72f + 0.38f * patch) * light; to[2] = 0.28f * light;
                    amount = 0.80f;
                }
                else
                {
                    to[0] = 1.15f * light; to[1] = 1.03f * light; to[2] = 0.62f * light;
                    amount = 0.40f;
                }
            }
            else                                // spring: fresh green
            {
                to[0] = 0.88f * light; to[1] = 1.28f * light; to[2] = 0.50f * light;
                amount = 0.35f;
            }
            amount *= tree ? green : 0.35f + 0.65f * green;

            unsigned char *q[3] = { p + r, p + 1, p + b };

            for (int c = 0; c < 3; c++)
                *q[c] = (unsigned char)std::max(0.0f, std::min(255.0f, *q[c] + (to[c] - *q[c]) * amount));
        }
    }
    image->dirty();
}

} // namespace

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
    const bool ground = !built && !road && (has(name, "grass") || has(name, "herbe") || has(name, "gravel")
        || has(name, "sand") || has(name, "dirt") || has(name, "ground") || has(name, "terrain"));
    // Jarama calls its public "treeUGLIES"
    const bool tree = !built && !has(name, "uglies") && (has(name, "tree") || has(name, "arbre") || has(name, "bush") || has(name, "forest"));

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

    const bool grass = ground && (has(name, "grass") || has(name, "herbe")) && !has(name, "snd");

    if (season != TR_SEASON_SUMMER && !ownSeason && (tree || grass) && state != TR_STATE_DIRT)
    {
        Bare bare(image, channels, r, b);

        if (tree && channels == 4 && season == TR_SEASON_WINTER && !bare.evergreen())
            bare.draw();
        else if (!(tree && channels == 4 && bare.evergreen()))
            fade(image, channels, r, b, tree, season);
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
