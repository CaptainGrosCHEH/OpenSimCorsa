/***************************************************************************
    copilot.cpp -- the co-driver: pace notes computed from the track

    The notes are not written by hand: they come from the centre line of the road, its width and its heights, once per
    race. Scale from 1, the slowest, to 6, nearly flat out, as most crews use. There is no official table: the one used
    here goes by the radius of the line that a car can take within the width of the road, and is an estimate.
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
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include <SDL2/SDL_opengl.h>

#include <tgf.h>
#include <tgfclient.h>
#include <isoundengine.h>
#include <robottools.h>
#include <track.h>

#include "legacymenu.h"
#include "copilot.h"

static const char *ConfigFile = "config/codriver.xml";
static const float Step = 2.0f;      // m between two points of the road
static const float CarWidth = 1.9f;  // m, mirrors apart

namespace {

struct Note
{
    enum Kind { Corner, Hairpin, Crest, Jump, Finish };

    Kind kind;
    float from, to;     // m from the start line of the track
    int side;           // 1: left, -1: right, 0: none
    int level;          // 1 to 6
    bool tightens, opens, lengthy, overCrest;
    float angle;        // degrees
    float room;         // m to the next note, < 0 if it is the last one

    Note() : kind(Corner), from(0), to(0), side(0), level(0), tightens(false), opens(false), lengthy(false), overCrest(false), angle(0), room(-1) {}
};

struct Point { float turn, width, z; }; // turn: 1/m, positive to the left

}

static std::vector<Note> notes;
static const tTrack *known = NULL;
static size_t said = 0;          // first note not said yet
static float place = 0.0f, before = 0.0f;
static double lastTime = -1e9;
static bool pictures = true, active = false;
static float voice = 1.0f, early = 4.5f;

static float clampf(float x, float lo, float hi)
{
    return std::max(lo, std::min(hi, x));
}

// ---------------------------------------------------------------- notes

static std::vector<Point> readRoad(const tTrack *track, float from, float to)
{
    std::vector<Point> road;
    const tTrackSeg *seg = track->seg->next;

    for (float x = from; x < to; x += Step)
    {
        int guard = track->nseg + 1;

        while (guard-- && (x < seg->lgfromstart || x >= seg->lgfromstart + seg->length))
            seg = seg->next;

        const float along = clampf(x - seg->lgfromstart, 0.0f, seg->length);
        tTrkLocPos at;
        Point p;

        at.seg = const_cast<tTrackSeg *>(seg);
        at.type = TR_LPOS_MAIN;
        at.toStart = seg->type == TR_STR ? along : along / seg->radius;
        p.width = seg->startWidth + (seg->endWidth - seg->startWidth) * along / std::max(0.1f, (float)seg->length);
        at.toRight = at.toLeft = 0.5f * p.width;
        at.toMiddle = 0.0f;
        p.turn = seg->type == TR_STR ? 0.0f : (seg->type == TR_LFT ? 1.0f : -1.0f) / seg->radius;
        p.z = RtTrackHeightL(&at);
        road.push_back(p);
    }

    return road;
}

// Mean over the neighbours, up to n on each side
static std::vector<float> smooth(const std::vector<float> &v, int n)
{
    std::vector<float> out(v.size());

    for (int i = 0; i < (int)v.size(); i++)
    {
        float sum = 0.0f;
        int nb = 0;

        for (int k = std::max(0, i - n); k <= std::min((int)v.size() - 1, i + n); k++, nb++)
            sum += v[k];
        out[i] = sum / nb;
    }

    return out;
}

static int levelOf(float radius)
{
    static const float Radius[5] = { 20.0f, 35.0f, 60.0f, 100.0f, 170.0f };
    int level = 1;

    while (level < 6 && radius > Radius[level - 1])
        level++;

    return level;
}

static void computeNotes(const tTrack *track, float from, float to)
{
    notes.clear();

    const std::vector<Point> road = readRoad(track, from, to);
    const int n = (int)road.size();

    if (n < 50)
        return;

    std::vector<float> turn(n), height(n);

    for (int i = 0; i < n; i++)
    {
        turn[i] = road[i].turn;
        height[i] = road[i].z;
    }
    turn = smooth(turn, 3);
    height = smooth(height, 2);

    // Corners: the road keeps turning to the same side
    static const float Least = 1.0f / 320.0f;
    std::vector<Note> corners;

    for (int i = 0; i < n; i++)
    {
        if (fabsf(turn[i]) < Least)
            continue;

        const float side = turn[i] > 0.0f ? 1.0f : -1.0f;
        int last = i;

        for (int k = i; k < n && k - last <= 5; k++) // ten metres that hardly turn do not end it
        {
            if (turn[k] * side > Least)
                last = k;
            else if (turn[k] * side < -Least)
                break;
        }

        float angle = 0.0f, width = 0.0f, tight = 0.0f;
        const int size = last - i + 1;
        float part[2] = { 0.0f, 0.0f };

        for (int k = i; k <= last; k++)
        {
            angle += turn[k] * side * Step;
            width += road[k].width / size;
            part[2 * (k - i) < size ? 0 : 1] += std::max(0.0f, turn[k] * side);

            // The tightest 16 metres
            float mean = 0.0f;
            int nb = 0;

            for (int j = std::max(i, k - 4); j <= std::min(last, k + 4); j++, nb++)
                mean += turn[j] * side;
            tight = std::max(tight, mean / nb);
        }

        // A short corner is straightened: the line goes from one side of the road to the other
        const float half = clampf(0.5f * angle, 0.03f, 1.5f);
        const float line = 1.0f / std::max(1e-4f, tight) + 0.8f * std::max(0.0f, width - CarWidth) / (1.0f - cosf(half));

        if (angle > 0.105f && line < 330.0f) // 6 degrees
        {
            Note c;

            c.from = from + i * Step;
            c.to = from + last * Step;
            c.side = (int)side;
            c.angle = angle * 57.29578f;
            c.level = levelOf(line);
            if (c.angle > 130.0f && 1.0f / tight < 28.0f)
                c.kind = Note::Hairpin;
            else if (size >= 10 && c.angle > 25.0f)
            {
                c.tightens = part[1] > 1.5f * part[0];
                c.opens = part[0] > 1.7f * part[1];
            }
            c.lengthy = c.kind == Note::Corner && c.to - c.from > (c.level <= 3 ? 60.0f : 110.0f);
            corners.push_back(c);
        }
        i = last;
    }

    // Crests: where the road falls away faster than the car at a likely speed would like
    std::vector<Note> crests;

    for (int i = 10; i < n - 10; i++)
    {
        const auto bend = [&](int k) { return (height[k - 8] + height[k + 8] - 2.0f * height[k]) / (64.0f * Step * Step); };

        if (i < 12 || i > n - 13 || bend(i) > -1.0f / 400.0f || bend(i) > bend(i - 1) || bend(i) > bend(i + 1))
            continue;

        float line = 330.0f;
        for (const Note &c : corners)
            if (from + i * Step > c.from - 60.0f && from + i * Step < c.to)
                line = std::min(line, c.level >= 6 ? 250.0f : c.level * 28.0f);

        const float speed = std::min(42.0f, sqrtf(0.65f * 9.81f * line)); // m/s
        const float lift = -bend(i) * speed * speed / 9.81f; // 1: the wheels leave the ground

        if (lift < 0.45f)
            continue;

        Note c;

        c.kind = lift > 1.05f ? Note::Jump : Note::Crest;
        c.from = from + i * Step;
        c.to = c.from + 6.0f;
        if (!crests.empty() && c.from - crests.back().from < 25.0f)
        {
            if (c.kind == Note::Jump)
                crests.back().kind = Note::Jump;
            continue;
        }
        crests.push_back(c);
    }

    // A crest near a corner is a word of that corner
    for (const Note &c : crests)
    {
        bool told = false;

        for (Note &k : corners)
            if (!told && c.from > k.from - 20.0f && c.from < k.to)
                told = k.overCrest = true;
        if (!told)
            notes.push_back(c);
    }
    notes.insert(notes.end(), corners.begin(), corners.end());

    Note end;
    end.kind = Note::Finish;
    end.from = end.to = to;
    notes.push_back(end);
    std::sort(notes.begin(), notes.end(), [](const Note &a, const Note &b) { return a.from < b.from; });
    for (size_t i = 0; i + 1 < notes.size(); i++)
        notes[i].room = std::max(0.0f, notes[i + 1].from - notes[i].to);

    GfLogInfo("Co-driver: %d notes from %.0f m to %.0f m\n", (int)notes.size(), from, to);
    for (const Note &c : notes)
        GfLogInfo("  %6.0f m %4.0f m long, %s%s %d, %3.0f deg%s%s%s%s, then %.0f m\n", c.from, c.to - c.from,
                  c.kind == Note::Finish ? "finish" : c.kind == Note::Jump ? "jump" : c.kind == Note::Crest ? "crest" : c.side > 0 ? "left" : "right",
                  c.kind == Note::Hairpin ? " hairpin" : "", c.level, c.angle, c.lengthy ? ", long" : "", c.tightens ? ", tightens" : "",
                  c.opens ? ", opens" : "", c.overCrest ? ", over crest" : "", c.room);
}

// ---------------------------------------------------------------- race

static const char *distanceWord(float room)
{
    static const struct { float m; const char *word; } Words[] =
    {
        { 30, "d30" }, { 40, "d40" }, { 50, "d50" }, { 60, "d60" }, { 80, "d80" }, { 100, "d100" }, { 120, "d120" }, { 150, "d150" },
        { 200, "d200" }, { 250, "d250" }, { 300, "d300" }, { 400, "d400" }, { 500, "d500" }
    };
    const char *word = NULL;
    float best = 1e9f;

    for (const auto &w : Words)
        if (fabsf(w.m - room) < best)
        {
            best = fabsf(w.m - room);
            word = w.word;
        }

    return word;
}

static std::string words(const Note &c, bool hurry)
{
    std::string text;
    char buf[32];

    switch (c.kind)
    {
    case Note::Finish: return "arrivee";
    case Note::Crest: text = "bosse"; break;
    case Note::Jump: text = "saut"; break;
    case Note::Hairpin: text = c.side > 0 ? "epingle-gauche" : "epingle-droite"; break;
    default:
        snprintf(buf, sizeof(buf), "%s-%d", c.side > 0 ? "gauche" : "droite", c.level);
        text = buf;
    }
    if (c.overCrest)
        text += " sur-bosse";
    if (c.lengthy && !hurry)
        text += " long";
    if (c.tightens)
        text += " se-referme";
    else if (c.opens && !hurry)
        text += " s-ouvre";
    if (c.room >= 0.0f && c.room < 25.0f)
        text += " et";
    else if (c.room > 600.0f)
        text += " ligne-droite";
    else if (c.room >= 25.0f && !hurry)
        text += std::string(" ") + distanceWord(c.room);

    return text;
}

static void start(const tSituation *, const tTrack *track)
{
    known = track;
    notes.clear();
    said = 0;
    active = false;

    void *h = GfParmReadFileLocal(ConfigFile, GFPARM_RMODE_REREAD | GFPARM_RMODE_CREAT);
    std::string when = "stage";

    if (h)
    {
        when = GfParmGetStr(h, "Co-driver", "when", "stage");
        pictures = strcmp(GfParmGetStr(h, "Co-driver", "pictures", "yes"), "no") != 0;
        voice = clampf(GfParmGetNum(h, "Co-driver", "voice", "%", 100.0f) / 100.0f, 0.0f, 1.2f);
        early = clampf(GfParmGetNum(h, "Co-driver", "early", "s", 4.5f), 2.0f, 8.0f);
        GfParmReleaseHandle(h);
    }

    const bool stage = track->local.stageStart >= 0.0f;

    if (when == "never" || (when != "always" && !stage) || (!pictures && voice <= 0.0f))
        return;
    if (stage)
        computeNotes(track, track->local.stageStart, std::min((float)track->length - 1.0f, (float)track->local.stageFinish));
    else
        computeNotes(track, 0.0f, track->length - 1.0f);
    active = !notes.empty();
}

void RmCopilotUpdate(const tSituation *s, const tCarElt *car)
{
    const tTrack *track = LmRaceEngine().outData()->track;

    if (!track || !car)
        return;
    if (track != known || s->currentTime < lastTime - 1.0)
    {
        start(s, track);
        place = before = RtGetDistFromStart(const_cast<tCarElt *>(car));
    }
    lastTime = s->currentTime;
    if (!active)
        return;

    place = RtGetDistFromStart(const_cast<tCarElt *>(car));
    if (fabsf(place - before) > 60.0f)
    {
        // A new lap, or the car was put back on the road
        for (said = 0; said < notes.size() && notes[said].from < place; said++)
            ;
    }
    before = place;

    ISoundEngine *sound = LegacyMenu::self().soundEngine();

    // Too late: what comes after is more useful
    while (said < notes.size() && notes[said].from < place + 0.5f * car->_speed_x)
        said++;
    if (said >= notes.size() || !sound || voice <= 0.0f || s->currentTime < -4.0 || car->_state & RM_CAR_STATE_NO_SIMU)
        return;

    const Note &c = notes[said];
    const float speed = std::max(8.0f, (float)car->_speed_x);
    const float away = c.from - place;

    // A note takes a second or two to say: those that follow one another closely are said earlier
    if (away > std::max(35.0f, speed * early) || sound->speaking())
        return;
    const std::string text = words(c, away < 1.6f * speed);

    GfLogInfo("Co-driver: %.0f m before, at %.0f km/h: %s\n", away, car->_speed_x * 3.6f, text.c_str());
    sound->say(text.c_str(), voice);
    said++;
}

void RmCopilotStop()
{
    known = NULL;
    active = false;
    notes.clear();
    lastTime = -1e9;
}

bool RmCopilotShown()
{
    return active && pictures;
}

// ---------------------------------------------------------------- pictures

static void line(const std::vector<std::pair<float, float> > &p, float w, const float *c)
{
    glColor4f(c[0], c[1], c[2], 1.0f);
    for (size_t i = 0; i + 1 < p.size(); i++)
    {
        const float dx = p[i + 1].first - p[i].first, dy = p[i + 1].second - p[i].second;
        const float l = std::max(0.001f, sqrtf(dx * dx + dy * dy)), nx = -dy / l * w / 2, ny = dx / l * w / 2;

        glBegin(GL_QUADS);
        glVertex2f(p[i].first + nx, p[i].second + ny);
        glVertex2f(p[i].first - nx, p[i].second - ny);
        glVertex2f(p[i + 1].first - nx, p[i + 1].second - ny);
        glVertex2f(p[i + 1].first + nx, p[i + 1].second + ny);
        glEnd();
        // Round joints
        glBegin(GL_TRIANGLE_FAN);
        for (int k = 0; k < 12; k++)
            glVertex2f(p[i + 1].first + cosf(k * 0.5236f) * w / 2, p[i + 1].second + sinf(k * 0.5236f) * w / 2);
        glEnd();
    }
}

// The road ahead as an arrow, in a square of side a
static void arrow(const Note &c, float x, float y, float a, const float *color)
{
    // How far it bends: the slower, the more
    static const float Bend[7] = { 0.0f, 125.0f, 100.0f, 78.0f, 56.0f, 36.0f, 20.0f };
    const float turn = (c.kind == Note::Hairpin ? 180.0f : Bend[c.level]) / 57.29578f, w = 0.13f * a;
    std::vector<std::pair<float, float> > p;
    float px = 0.0f, py = 0.0f, h = 0.0f;
    const int steps = 16;
    const float piece = 0.56f * a / steps;

    p.push_back(std::make_pair(px, py));
    py = 0.26f * a;
    p.push_back(std::make_pair(px, py));
    for (int i = 0; i < steps; i++)
    {
        h += turn / steps;
        px -= c.side * sinf(h) * piece;
        py += cosf(h) * piece;
        p.push_back(std::make_pair(px, py));
    }

    // In the middle of the square, head included
    const float hx = -c.side * sinf(h), hy = cosf(h), head = 0.22f * a;
    float lo[2] = { 1e9f, 1e9f }, hi[2] = { -1e9f, -1e9f };

    p.push_back(std::make_pair(px + hx * head, py + hy * head));
    for (const auto &q : p)
    {
        lo[0] = std::min(lo[0], q.first); hi[0] = std::max(hi[0], q.first);
        lo[1] = std::min(lo[1], q.second); hi[1] = std::max(hi[1], q.second);
    }
    p.pop_back();

    const float ox = x + a / 2 - (lo[0] + hi[0]) / 2, oy = y + a / 2 - (lo[1] + hi[1]) / 2;

    for (auto &q : p)
    {
        q.first += ox;
        q.second += oy;
    }
    line(p, w, color);
    px += ox;
    py += oy;
    glBegin(GL_TRIANGLES);
    glVertex2f(px + hx * head, py + hy * head);
    glVertex2f(px - hy * 0.17f * a, py + hx * 0.17f * a);
    glVertex2f(px + hy * 0.17f * a, py - hx * 0.17f * a);
    glEnd();
}

static void crest(float x, float y, float a, bool jump, const float *color)
{
    std::vector<std::pair<float, float> > p;

    for (int i = 0; i <= 16; i++)
    {
        const float u = i / 16.0f;

        p.push_back(std::make_pair(x + a * (0.12f + 0.76f * u), y + a * (0.28f + 0.36f * sinf(u * 3.1416f))));
    }
    line(p, 0.09f * a, color);
    if (jump)
    {
        // A car in the air
        glBegin(GL_QUADS);
        glVertex2f(x + 0.36f * a, y + 0.76f * a);
        glVertex2f(x + 0.64f * a, y + 0.82f * a);
        glVertex2f(x + 0.62f * a, y + 0.92f * a);
        glVertex2f(x + 0.34f * a, y + 0.86f * a);
        glEnd();
    }
}

void RmCopilotDraw(const tCarElt *car, float W)
{
    static const float White[4] = { 1, 1, 1, 1 }, Grey[4] = { 0.72f, 0.75f, 0.78f, 1 }, Black[4] = { 0.02f, 0.03f, 0.04f, 1 };
    static const float Colors[7][4] =
    {
        { 0.85f, 0.87f, 0.90f, 1 }, { 1.0f, 0.25f, 0.20f, 1 }, { 1.0f, 0.45f, 0.15f, 1 }, { 1.0f, 0.66f, 0.15f, 1 },
        { 1.0f, 0.86f, 0.25f, 1 }, { 0.62f, 0.88f, 0.30f, 1 }, { 0.30f, 0.85f, 0.42f, 1 }
    };

    // The corner stays until its middle
    size_t first = 0;
    while (first < notes.size() && place > notes[first].from + std::min(40.0f, 0.5f * (notes[first].to - notes[first].from)))
        first++;

    const float sight = std::max(160.0f, (float)car->_speed_x * 9.0f);
    int nb = 0;

    while (nb < 3 && first + nb < notes.size() && notes[first + nb].from - place < sight)
        nb++;
    if (!nb)
        return;

    // The next one is large, at the middle of the screen, and the two others on its right
    float x = W / 2 - 62;
    const float top = std::min(792.0f, 900.0f * (1.0f - GfuiTopUsed()) - 12.0f); // below the mirror

    for (int i = 0; i < nb; i++)
    {
        const Note &c = notes[first + i];
        const float a = i ? 78.0f : 124.0f;
        const float *color = c.kind == Note::Finish || c.kind == Note::Crest ? Colors[0] : c.kind == Note::Jump ? Colors[2] : Colors[c.kind == Note::Hairpin ? 1 : c.level];
        const float y = top - a;
        char buf[48];

        RmOverlayBox(x, y, a, a, Black, i ? 0.55f : 0.72f);
        if (c.kind == Note::Crest || c.kind == Note::Jump)
            crest(x, y, a, c.kind == Note::Jump, color);
        else if (c.kind == Note::Finish)
        {
            for (int k = 0; k < 16; k++)
                RmOverlayBox(x + a * (0.2f + 0.15f * (k % 4)), y + a * (0.2f + 0.15f * (k / 4)), 0.15f * a, 0.15f * a, (k + k / 4) % 2 ? White : Black, 1.0f);
        }
        else
        {
            arrow(c, x + 0.06f * a, y + 0.08f * a, 0.80f * a, color);
            if (c.kind == Note::Corner)
            {
                snprintf(buf, sizeof(buf), "%d", c.level);
                RmOverlayText(c.side > 0 ? x + a - 6 : x + 6, y + 4, i ? 34 : 52, White, c.side > 0 ? GFUI_ALIGN_HR : GFUI_ALIGN_HL, buf);
            }
        }

        // Words below, the distance for the first one
        float ty = y - (i ? 20 : 30);
        const float middle = x + a / 2;

        if (!i)
        {
            const float away = c.from - place;

            if (away > 5.0f)
            {
                snprintf(buf, sizeof(buf), "%.0f m", roundf(away / 10.0f) * 10.0f);
                RmOverlayBox(x, ty - 2, a, 30, Black, 0.72f);
                RmOverlayText(middle, ty + 2, 26, White, GFUI_ALIGN_HC, buf);
                ty -= 26;
            }
        }

        const char *const more[3] = { c.tightens ? "se referme" : c.opens ? "s'ouvre" : NULL, c.overCrest ? "sur bosse" : NULL, c.lengthy ? "long" : NULL };

        for (const char *m : more)
            if (m)
            {
                RmOverlayBox(x - (i ? 6 : 0), ty - 2, a + (i ? 12 : 0), i ? 20 : 26, Black, 0.6f);
                RmOverlayText(middle, ty, i ? 17 : 22, m[0] == 's' && m[1] == 'e' ? Colors[2] : Grey, GFUI_ALIGN_HC, m);
                ty -= i ? 20 : 26;
            }
        x += a + 12;
    }
}
