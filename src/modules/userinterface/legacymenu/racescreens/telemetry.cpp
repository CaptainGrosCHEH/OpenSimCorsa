/***************************************************************************

    file                 : telemetry.cpp
    copyright            : (C) 2026 OpenSimRacing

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
 *  Telemetry on the race screen: what the player does, what the car does, and
 *  what every wheel does. It is meant to be read in a video as well, hence the
 *  large figures at fixed places on a dark background.
 *  While it is shown, the same data are written to a file, 50 times per second.
 */

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <deque>
#include <string>
#include <vector>

#include <SDL2/SDL_opengl.h>

#include <tgf.h>
#include <tgfclient.h>
#include <isoundengine.h>
#include <car.h>
#include <raceman.h>

#include "legacymenu.h"
#include "racescreens.h"
#include "copilot.h"

static const char *ConfigFile = "config/telemetry.xml";
static std::string corner = "top right";    // of the screen, where the panel is
static float size = 0.7f;
static const char *Folder = "telemetrie/";
static const size_t MaxFiles = 10;
static const float Trail = 3.0f; // s, trace of the accelerations

static bool configRead = false;
static bool shown = false;
static FILE *file = NULL;
static double lastTime = -1000.0, lastFlush = 0.0;
static float gx, gy, gz;         // accelerations without the vibrations
static float fps = 0.0f;
static double lastFrame = 0.0;
static float systemVolume = -1.0f; // of the game in the mixer of Windows
static double lastVolume = -10.0;
static bool volumeTold = false;

struct GPoint { double t; float x, y; };
static std::deque<GPoint> trail;

// Left before right, as seen from the seat
static const int Order[4] = { FRNT_LFT, FRNT_RGT, REAR_LFT, REAR_RGT };
static const char *Names[4] = { "AV G", "AV D", "AR G", "AR D" };
static const char *Keys[4] = { "avg", "avd", "arg", "ard" };

static float deg(float rad)
{
    return rad * 57.29578f;
}

static float clamp(float v, float lo, float hi)
{
    return std::max(lo, std::min(hi, v));
}

static tCarElt *playerCar(tSituation *s)
{
    for (int i = 0; i < s->_ncars; i++)
        if (s->cars[i]->_driverType == RM_DRV_HUMAN && s->cars[i]->_networkPlayer == 0)
            return s->cars[i];

    return s->_ncars > 0 ? s->cars[0] : NULL;
}

struct Wheel
{
    float travel, range; // mm
    float load;          // kg
    float slip;          // %, negative when braking
    float angle;         // degrees
    float grip;          // use of the grip, 1 at the limit
    float tyre, brake;   // degrees Celsius
    float wear;          // %
    float pressure;      // bar
    const char *ground;
};

static Wheel wheelData(const tCarElt *car, int i)
{
    static const char *Grounds[] = { "piste", "vibreur", "herbe", "terre", "neige", "glace", "gravier" };
    const tWheelState &w = car->priv.wheel[i];
    Wheel d;

    d.travel = w.suspTravel * 1000.0f;
    d.range = w.suspRange * 1000.0f;
    d.load = w.Fz / 9.81f;

    // Speed of the ground under the wheel
    const float vx = car->_speed_x - car->_yaw_rate * w.relPos.y;
    const float vy = car->_speed_y + car->_yaw_rate * w.relPos.x;
    const float along = vx * cosf(w.relPos.az) + vy * sinf(w.relPos.az);
    const float across = -vx * sinf(w.relPos.az) + vy * cosf(w.relPos.az);
    const float roll = w.spinVel * car->_wheelRadius(i);

    d.slip = fabsf(along) > 1.5f ? clamp((roll - along) / fabsf(along) * 100.0f, -100.0f, 999.0f) : 0.0f;
    d.angle = fabsf(along) > 1.5f ? deg(atan2f(across, fabsf(along))) : 0.0f;
    d.grip = w.slipOpt > 0.0f ? w.slipNorm / w.slipOpt : 0.0f;
    d.tyre = (w.temp_in + w.temp_mid + w.temp_out) / 3.0f - 273.15f;
    d.brake = w.brakeTemp * 1000.0f;
    d.wear = w.currentWear * 100.0f;
    d.pressure = w.currentPressure / 100000.0f;

    const int kind = w.seg && w.seg->surface ? w.seg->surface->kind : 0;

    d.ground = w.Fz <= 0.0f ? "en l'air" : Grounds[kind >= 0 && kind < 7 ? kind : 0];

    return d;
}

static float steeringAngle(const tCarElt *car)
{
    return deg(car->_steerCmd * car->_steerWheelRot / 2.0f);
}

// Angle between where the car points and where it goes
static float driftAngle(const tCarElt *car)
{
    return car->_speed_xy > 2.0f ? deg(atan2f(car->_speed_y, fabsf(car->_speed_x))) : 0.0f;
}

static void soundState(float *level, float *volume)
{
    ISoundEngine *sound = LegacyMenu::self().soundEngine();

    *volume = sound ? sound->getVolume() * 100.0f : 0.0f;
    *level = sound ? sound->getLevel() : -1.0f;
}

/* ---- File ---- */

static void closeFile()
{
    if (file)
        fclose(file);
    file = NULL;
}

// Part of the load that the front wheels carry, in %. 0 in the air
static float frontLoad(const tCarElt *car)
{
    const float front = car->_wheelFz(FRNT_RGT) + car->_wheelFz(FRNT_LFT), all = front + car->_wheelFz(REAR_RGT) + car->_wheelFz(REAR_LFT);

    return all > 1.0f ? 100.0f * front / all : 0.0f;
}

static void openFile(const tCarElt *car)
{
    const std::string dir = std::string(GfLocalDir()) + Folder;
    std::vector<std::string> old;

    GfDirCreate(dir.c_str());

    // The oldest ones are removed: their names sort by date.
    if (tFList *list = GfDirGetListFiltered(dir.c_str(), "", ".csv"))
    {
        const tFList *f = list;

        do
        {
            if (f->name)
                old.push_back(f->name);
            f = f->next;
        }
        while (f != list);
        GfDirFreeList(list, NULL, true, true);
    }
    std::sort(old.begin(), old.end());
    for (size_t i = 0; i + MaxFiles <= old.size(); i++)
        remove((dir + old[i]).c_str());

    char name[64];
    const time_t now = time(NULL);

    strftime(name, sizeof(name), "%Y-%m-%d_%H-%M-%S.csv", localtime(&now));
    file = fopen((dir + name).c_str(), "w");
    if (!file)
    {
        GfLogError("Telemetry: cannot write %s%s\n", dir.c_str(), name);
        return;
    }

    GfLogInfo("Telemetry written to %s%s\n", dir.c_str(), name);
    fprintf(file, "# %s\n", car->_carName);
    fprintf(file, "t,tour,distance_m,vitesse_kmh,regime,rapport,accel,frein,embrayage,frein_main,"
            "volant_deg,ffb,g_long,g_lat,g_vert,lacet_degs,derive_deg,roulis_deg,tangage_deg,essence_l,son_db");
    for (int k = 0; k < 4; k++)
        fprintf(file, ",%s_susp_mm,%s_charge_kg,%s_gliss,%s_angle_deg,%s_adherence,%s_pneu_c,%s_frein_c,%s_usure,%s_frein_nm,%s_sol",
                Keys[k], Keys[k], Keys[k], Keys[k], Keys[k], Keys[k], Keys[k], Keys[k], Keys[k], Keys[k]);
    fprintf(file, ",echappement_c,petarades,force_petarade,flamme,turbo_bar,batterie_pct,electrique_kw,energie_tour_mj,recupere_tour_mj,ffb_poids,ffb_sol,ffb_suspension,ffb_grain,poids_avant_pct\n");
}

static void writeLine(const tSituation *s, const tCarElt *car)
{
    float level, volume;

    soundState(&level, &volume);
    fprintf(file, "%.3f,%d,%.1f,%.2f,%.0f,%d,%.3f,%.3f,%.3f,%.3f,%.1f,%.3f,%.3f,%.3f,%.3f,%.2f,%.2f,%.2f,%.2f,%.2f,%.1f",
            s->currentTime, car->_laps, car->_distFromStartLine, car->_speed_x * 3.6f,
            car->_enginerpm * 9.549297f, car->_gear, car->_accelCmd, car->_brakeCmd, car->_clutchCmd,
            (float)car->_ebrakeCmd, steeringAngle(car), car->priv.steerForce, car->_accel_x / 9.81f,
            car->_accel_y / 9.81f, car->_accel_z / 9.81f, deg(car->_yaw_rate), driftAngle(car),
            deg(car->_roll), deg(car->_pitch), car->_fuel, level > 0.0f ? 20.0f * log10f(level) : -99.0f);
    for (int k = 0; k < 4; k++)
    {
        const Wheel d = wheelData(car, Order[k]);

        fprintf(file, ",%.1f,%.0f,%.1f,%.2f,%.2f,%.1f,%.0f,%.2f,%.0f,%s", d.travel, d.load, d.slip, d.angle,
                d.grip, d.tyre, d.brake, d.wear, car->priv.wheel[Order[k]].brakeTq, d.ground);
    }
    fprintf(file, ",%.0f,%d,%.2f,%d,%.3f,%.1f,%.1f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.1f\n", car->priv.exhaustTemp, car->priv.backfires, car->priv.backfirePower, car->priv.backfireFlame,
            car->priv.boost, car->priv.charge * 100.0f, car->priv.electricPower, car->priv.energyLap, car->priv.energyBack,
            car->priv.steerPart[0], car->priv.steerPart[1], car->priv.steerPart[2], car->priv.steerPart[3], frontLoad(car));
}

/* ---- State ---- */

static void setShown(bool on)
{
    shown = on;
    if (!on)
        closeFile();
    trail.clear();

    void *h = GfParmReadFileLocal(ConfigFile, GFPARM_RMODE_REREAD | GFPARM_RMODE_CREAT);

    if (h)
    {
        GfParmSetStr(h, "Telemetry", "shown", on ? "yes" : "no");
        GfParmWriteFile(NULL, h, "Telemetry");
        GfParmReleaseHandle(h);
    }
}

void RmTelemetryUpdate(tSituation *s)
{
    if (!configRead)
    {
        configRead = true;

        void *h = GfParmReadFileLocal(ConfigFile, GFPARM_RMODE_REREAD | GFPARM_RMODE_CREAT);

        if (h)
        {
            shown = !strcmp(GfParmGetStr(h, "Telemetry", "shown", "no"), "yes");
            corner = GfParmGetStr(h, "Telemetry", "corner", "top right");
            size = clamp(GfParmGetNum(h, "Telemetry", "size", "%", 70.0f) / 100.0f, 0.4f, 1.0f);
            GfParmReleaseHandle(h);
        }
    }

    if (GfuiRequested(GFUI_REQ_TELEMETRY))
        setShown(!shown);

    const tCarElt *car = playerCar(s);

    RmCopilotUpdate(s, car);
    if (!shown || !car)
        return;

    if (s->currentTime < lastTime) // new race
    {
        closeFile();
        trail.clear();
        lastTime = -1000.0;
    }

    const float dt = (float)(s->currentTime - lastTime);

    if (dt < 0.0195f)
        return;

    const float k = clamp(dt / 0.06f, 0.0f, 1.0f);

    lastTime = s->currentTime;
    gx += (car->_accel_x / 9.81f - gx) * k;
    gy += (car->_accel_y / 9.81f - gy) * k;
    gz += (car->_accel_z / 9.81f - gz) * k;

    const GPoint p = { s->currentTime, gy, gx };

    trail.push_back(p);
    while (!trail.empty() && trail.front().t < s->currentTime - Trail)
        trail.pop_front();

    if (!file)
        openFile(car);
    if (file)
    {
        writeLine(s, car);
        // Nothing is lost if the game is closed abruptly.
        if (fabs(s->currentTime - lastFlush) > 2.0)
        {
            fflush(file);
            lastFlush = s->currentTime;
        }
    }
}

void RmTelemetryStop()
{
    RmCopilotStop();
    closeFile();
    trail.clear();
    lastTime = -1000.0;
    volumeTold = false;
}

/* ---- Drawing: the screen is 900 units high, and y goes up ---- */

static const float White[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
static const float Grey[4] = { 0.66f, 0.69f, 0.73f, 1.0f };
static const float Green[4] = { 0.20f, 0.85f, 0.35f, 1.0f };
static const float Red[4] = { 1.0f, 0.25f, 0.20f, 1.0f };
static const float Blue[4] = { 0.35f, 0.65f, 1.0f, 1.0f };
static const float Yellow[4] = { 1.0f, 0.82f, 0.20f, 1.0f };
static const float Orange[4] = { 1.0f, 0.55f, 0.15f, 1.0f };
static const float Black[4] = { 0.02f, 0.03f, 0.04f, 1.0f };
static const float Dark[4] = { 0.20f, 0.22f, 0.25f, 1.0f };

static void box(float x, float y, float w, float h, const float *c, float alpha = 1.0f)
{
    glColor4f(c[0], c[1], c[2], alpha);
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
}

static void text(float x, float y, float h, const float *c, int align, const char *fmt, ...)
{
    char buf[128];
    va_list args;

    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    GfuiText(buf, c, x, y, h, align);
}

// Name, bar and figure on one line
static void bar(float x, float y, const char *name, float value, const float *c)
{
    text(x, y, 19, Grey, GFUI_ALIGN_HL, "%s", name);
    box(x + 82, y + 3, 230, 14, Dark);
    box(x + 82, y + 3, 230 * clamp(value, 0.0f, 1.0f), 14, c);
    text(x + 380, y, 19, White, GFUI_ALIGN_HR, "%.0f %%", value * 100.0f);
}

// The same around zero. Values are positive towards the left.
static void centredBar(float x, float y, const char *name, float value, const float *c, const char *figure)
{
    const float w = 115 * clamp(-value, -1.0f, 1.0f);

    text(x, y, 19, Grey, GFUI_ALIGN_HL, "%s", name);
    box(x + 82, y + 3, 230, 14, Dark);
    box(x + 197 + std::min(w, 0.0f), y + 3, fabsf(w), 14, c);
    box(x + 196, y + 1, 2, 18, White);
    text(x + 380, y, 19, White, GFUI_ALIGN_HR, "%s", figure);
}

static void circle(float x, float y, float r)
{
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 40; i++)
        glVertex2f(x + r * cosf(i * 0.1570796f), y + r * sinf(i * 0.1570796f));
    glEnd();
}

// Height of the lines that only some cars have
// Loose ground under the front left wheel
static bool offTarmac(const tCarElt *car)
{
    const tTrackSeg *seg = car->_wheelSeg(FRNT_LFT);
    const int kind = seg && seg->surface ? seg->surface->kind : TR_KIND_ASPHALT;

    return kind != TR_KIND_ASPHALT && kind != TR_KIND_KERB;
}

static float moreLines(const tCarElt *car)
{
    return 20.0f + (offTarmac(car) ? 80.0f : 0.0f) + (car->priv.boostMax > 0.0f ? 20.0f : 0.0f) + (car->priv.hybrid ? 20.0f : 0.0f);
}

static void drawPanel(const tSituation *s, const tCarElt *car, float W)
{
    const float x = W - 410;
    char buf[64];
    float y = 802;

    const float more = moreLines(car);

    box(W - 420, 302 - more, 412, 526 + more, Black, 0.84f);

    // Time first: it lines the videos up with the file.
    static const char *Modes[] = { "", "auto", "palettes", "manuel" };
    const int mode = car->ctrl.shiftMode;

    text(x + 112, y, 19, White, GFUI_ALIGN_HR, "t = %.2f s", s->currentTime);
    const bool noAbs = car->priv.aids & RM_AID_ABS_NONE;
    const bool noTcs = car->priv.aids & RM_AID_TCS_NONE;
    float at = x + 126;
    const auto aid = [&](const char *what, const float *color, float width)
    {
        text(at, y, 19, color, GFUI_ALIGN_HL, "%s", what);
        at += width;
    };

    // Only what the car really has, or the helps that replace it
    if (noAbs && noTcs && !car->ctrl.brakeHelp && car->ctrl.tcs <= 0)
        aid("ni ABS ni TCS", Grey, 132);
    else
    {
        if (!noAbs)
            aid("ABS", car->ctrl.absOff ? Red : Green, 46);
        else if (car->ctrl.brakeHelp)
            aid("aide ABS", Yellow, 86);
        else if (!noTcs)
            aid("ni ABS", Grey, 66);
        if (!noTcs)
            aid("TCS", car->ctrl.tcs < 0 ? Red : Green, 46);
        else if (car->ctrl.tcs > 0)
            aid("aide TCS", Yellow, 86);
    }
    text(at, y, 19, Yellow, GFUI_ALIGN_HL, "%s", Modes[mode >= 0 && mode < 4 ? mode : 0]);
    text(x + 390, y, 19, Grey, GFUI_ALIGN_HR, "%.0f i/s", fps);

    y -= 36;
    text(x + 92, y, 34, White, GFUI_ALIGN_HR, "%.0f", car->_speed_x * 3.6f);
    text(x + 98, y + 3, 19, Grey, GFUI_ALIGN_HL, "km/h");
    if (car->_gear > 0)
        snprintf(buf, sizeof(buf), "%d", car->_gear);
    else
        snprintf(buf, sizeof(buf), "%s", car->_gear < 0 ? "R" : "N");
    text(x + 205, y, 34, Yellow, GFUI_ALIGN_HC, "%s", buf);
    text(x + 334, y, 34, car->_enginerpm > car->_enginerpmRedLine ? Red : White, GFUI_ALIGN_HR,
         "%.0f", car->_enginerpm * 9.549297f);
    text(x + 340, y + 3, 19, Grey, GFUI_ALIGN_HL, "tr/min");

    y -= 26;
    bar(x, y, "Accél.", car->_accelCmd, Green);
    y -= 22;
    bar(x, y, "Frein", car->_brakeCmd, Red);
    y -= 22;
    bar(x, y, "Embray.", car->_clutchCmd, Blue);
    y -= 22;
    bar(x, y, "F. main", (float)car->_ebrakeCmd, Orange);
    y -= 22;
    const float angle = steeringAngle(car);

    snprintf(buf, sizeof(buf), "%s %.0f°", angle > 0.5f ? "G" : angle < -0.5f ? "D" : "", fabsf(angle));
    centredBar(x, y, "Volant", car->_steerCmd, Yellow, buf);
    y -= 22;
    snprintf(buf, sizeof(buf), "%.0f %%", car->priv.steerForce * 100.0f);
    centredBar(x, y, "Retour F.", car->priv.steerForce, Orange, buf);

    // On loose ground, what this force is made of: the largest of the last moments, or it could not be read
    if (offTarmac(car))
    {
        static const char *const Parts[4] = { "  poids", "  sol", "  suspens.", "  grain" };
        static float held[4];

        for (int i = 0; i < 4; i++)
        {
            const float now = car->priv.steerPart[i];

            held[i] = fabsf(now) > fabsf(held[i]) ? now : held[i] * 0.94f;
            y -= 20;
            snprintf(buf, sizeof(buf), "%.0f %%", held[i] * 100.0f);
            centredBar(x, y, Parts[i], held[i], i ? Yellow : Orange, buf);
        }
    }

    // Accelerations: 1 g per circle, braking downwards
    const float cx = x + 66, cy = y - 72, g = 31;

    box(cx - 66, cy - 64, 132, 128, Dark, 0.6f);
    glColor4f(0.55f, 0.58f, 0.62f, 1.0f);
    glLineWidth(1.0f);
    circle(cx, cy, g);
    circle(cx, cy, 2 * g);
    glBegin(GL_LINES);
    glVertex2f(cx - 64, cy);
    glVertex2f(cx + 64, cy);
    glVertex2f(cx, cy - 62);
    glVertex2f(cx, cy + 62);
    glEnd();
    glLineWidth(2.0f);
    glBegin(GL_LINE_STRIP);
    for (size_t i = 0; i < trail.size(); i++)
    {
        glColor4f(1.0f, 0.82f, 0.2f, clamp(1.0f - (float)(s->currentTime - trail[i].t) / Trail, 0.05f, 0.9f));
        glVertex2f(cx - clamp(trail[i].x, -2.0f, 2.0f) * g, cy + clamp(trail[i].y, -2.0f, 2.0f) * g);
    }
    glEnd();
    box(cx - clamp(gy, -2.0f, 2.0f) * g - 4, cy + clamp(gx, -2.0f, 2.0f) * g - 4, 8, 8, Red);

    const struct { const char *name; float value; const char *unit; int digits; } Lines[] =
    {
        { "G long.", gx, "g", 2 },
        { "G lat.", fabsf(gy) < 0.005f ? 0.0f : gy, "g", 2 },
        { "Lacet", deg(car->_yaw_rate), "°/s", 0 },
        { "Dérive", driftAngle(car), "°", 1 },
        { "Roulis", deg(car->_roll), "°", 1 },
        { "Son", 0.0f, "", 0 }
    };
    float ly = y - 28;

    for (int i = 0; i < 5; i++, ly -= 21)
    {
        text(x + 146, ly, 19, Grey, GFUI_ALIGN_HL, "%s", Lines[i].name);
        text(x + 316, ly, 19, White, GFUI_ALIGN_HR, "%+.*f", Lines[i].digits, Lines[i].value);
        text(x + 324, ly, 19, Grey, GFUI_ALIGN_HL, "%s", Lines[i].unit);
    }

    float level, volume;

    soundState(&level, &volume);
    text(x + 146, ly, 19, Grey, GFUI_ALIGN_HL, "Son");
    if (level > 0.0f && systemVolume >= 0.0f)
        text(x + 390, ly, 19, systemVolume < 0.5f ? Red : White, GFUI_ALIGN_HR, "%.0f dB  Windows %.0f %%",
             20.0f * log10f(level), systemVolume * 100.0f);
    else if (level > 0.0f)
        text(x + 390, ly, 19, White, GFUI_ALIGN_HR, "%.0f dB (volume %.0f %%)", 20.0f * log10f(level), volume);
    else
        text(x + 390, ly, 19, volume > 5.0f && level < 0.0f ? White : Red, GFUI_ALIGN_HR, "volume %.0f %%", volume);

    // Wheels
    static float calm[4];

    y = ly - 27;
    for (int k = 0; k < 4; k++)
    {
        const Wheel d = wheelData(car, Order[k]);
        const float right = x + 156 + k * 78;
        float wy = y;
        const float *state = d.grip > 1.3f ? Red : d.grip > 0.8f ? Orange : White;

        text(right, wy, 19, Yellow, GFUI_ALIGN_HR, "%s", Names[k]);
        wy -= 20;
        text(right, wy, 19, d.travel >= d.range - 1.0f ? Red : White, GFUI_ALIGN_HR, "%.0f", d.travel);
        box(right - 64, wy + 2, 6, 15, Dark);
        box(right - 64, wy + 2, 6, 15 * clamp(d.range > 0.0f ? d.travel / d.range : 0.0f, 0.0f, 1.0f), Blue);
        wy -= 20;
        // Over a third of a second: the bumps hide the weight that goes from one wheel to another. The file has every value.
        static double before = -1e9;
        static float share = 1.0f;

        if (k == 0)
        {
            const double gone = s->currentTime - before;

            share = gone < 0.0 || gone > 1.0 ? 1.0f : (float)(1.0 - exp(-gone / 0.33));
            before = s->currentTime;
        }
        calm[k] += (d.load - calm[k]) * share;
        text(right, wy, 19, calm[k] < 5.0f ? Red : White, GFUI_ALIGN_HR, "%.0f", calm[k]);
        wy -= 20;
        text(right, wy, 19, state, GFUI_ALIGN_HR, "%+.0f", d.slip);
        wy -= 20;
        text(right, wy, 19, state, GFUI_ALIGN_HR, "%+.1f", d.angle);
        wy -= 20;
        text(right, wy, 19, White, GFUI_ALIGN_HR, "%.0f", d.tyre);
        wy -= 20;
        text(right, wy, 19, d.brake > 650.0f ? Red : White, GFUI_ALIGN_HR, "%.0f", d.brake);
        wy -= 20;
        text(right, wy, 19, White, GFUI_ALIGN_HR, "%.1f", d.wear);
        wy -= 20;
        text(right, wy, 17, strcmp(d.ground, "piste") ? Orange : White, GFUI_ALIGN_HR, "%s", d.ground);
    }

    static const char *Rows[] = { "", "Susp. mm", "Charge kg", "Gliss. %", "Dérive °", "Pneu °C", "Frein °C", "Usure %", "Sol" };

    for (int i = 0; i < 9; i++, y -= 20)
        text(x, y, 19, Grey, GFUI_ALIGN_HL, "%s", Rows[i]);

    const float all = calm[0] + calm[1] + calm[2] + calm[3];

    text(x, y, 19, Grey, GFUI_ALIGN_HL, "Poids avant");
    text(x + 390, y, 19, White, GFUI_ALIGN_HR, "%.0f %%", all > 1.0f ? 100.0f * (calm[0] + calm[1]) / all : 0.0f);
    y -= 20;

    // Only the cars that have them
    if (car->priv.boostMax > 0.0f)
    {
        text(x, y, 19, Grey, GFUI_ALIGN_HL, "Turbo");
        text(x + 390, y, 19, White, GFUI_ALIGN_HR, "%.2f / %.2f bar", car->priv.boost, car->priv.boostMax);
        y -= 20;
    }
    if (car->priv.hybrid)
    {
        text(x, y, 19, Grey, GFUI_ALIGN_HL, "Batterie");
        text(x + 390, y, 19, car->priv.charge < 0.1f ? Orange : White, GFUI_ALIGN_HR, "%.0f %%  %+.0f kW  %.2f MJ/tour", car->priv.charge * 100.0f,
             car->priv.electricPower, car->priv.energyLap);
    }
}

// ---------------------------------------------------------------- race control

static void disc(float x, float y, float r, const float *c)
{
    glColor4f(c[0], c[1], c[2], c[3]);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(x, y);
    for (int i = 0; i <= 32; i++)
        glVertex2f(x + r * cosf(i * 0.19635f), y + r * sinf(i * 0.19635f));
    glEnd();
}

// The five red lights of the start
static void drawLights(int lit, float W)
{
    static const float On[4] = { 1.0f, 0.10f, 0.05f, 1.0f }, Off[4] = { 0.16f, 0.05f, 0.05f, 1.0f };
    const float y = std::min(720.0f, 900 * (1 - GfuiTopUsed()) - 108);

    box(W / 2 - 185, y - 38, 370, 76, Black, 0.85f);
    for (int i = 0; i < 5; i++)
        disc(W / 2 + (i - 2) * 72, y, 28, i < lit ? On : Off);
}

// The most important of the flags shown to this driver
static void drawFlag(const tCarElt *car, float W)
{
    static const float Blue[4] = { 0.10f, 0.35f, 1.0f, 1.0f };
    static const struct { int flag; const char *name; const float *color; bool waved; } Flags[] =
    {
        { RM_FLAG_BLACK, "Disqualifié", Black, false },
        { RM_FLAG_RED, "Arrêt de la séance", Red, true },
        { RM_FLAG_CHEQUERED, "Arrivée", White, false },
        { RM_FLAG_DOUBLE_YELLOW, "Danger sur la piste", Yellow, true },
        { RM_FLAG_YELLOW, "Danger", Yellow, true },
        { RM_FLAG_BLUE, "Laisse passer", Blue, true },
        { RM_FLAG_ORANGE, "Va au stand", Black, false },
        { RM_FLAG_WHITE, "Voiture lente", White, true },
        { RM_FLAG_GREEN, "Vert", Green, true },
        { RM_FLAG_WARNING, "Dernier avertissement", Black, false }
    };
    const float w = 120, h = 76, x = 0.28f * W - w / 2, y = 765;

    for (const auto &f : Flags)
    {
        if (!(car->_marshalFlags & f.flag))
            continue;

        const float light = f.waved && fmod(GfTimeClock(), 0.6) > 0.3 ? 0.65f : 1.0f;
        const float color[3] = { f.color[0] * light, f.color[1] * light, f.color[2] * light };

        box(x - 3, y - 3, w + 6, h + 6, f.color == Black ? White : Black, 0.8f);
        box(x, y, w, h, color);
        if (f.flag == RM_FLAG_ORANGE)
            disc(x + w / 2, y + h / 2, 24, Orange);
        else if (f.flag == RM_FLAG_DOUBLE_YELLOW)
            box(x + w / 2 - 3, y, 6, h, Black);
        else if (f.flag == RM_FLAG_CHEQUERED)
        {
            for (int i = 0; i < 6; i++)
                for (int j = 0; j < 4; j++)
                    if ((i + j) % 2)
                        box(x + i * w / 6, y + j * h / 4, w / 6, h / 4, Black);
        }
        else if (f.flag == RM_FLAG_WARNING)
        {
            glColor4f(1, 1, 1, 1);
            glBegin(GL_TRIANGLES);
            glVertex2f(x, y);
            glVertex2f(x + w, y + h);
            glVertex2f(x, y + h);
            glEnd();
        }
        box(x - 40, y - 34, w + 80, 28, Black, 0.75f);
        text(x + w / 2, y - 29, 20, White, GFUI_ALIGN_HC, "%s", f.name);
        break;
    }

    if (car->_penaltyTime > 0)
    {
        box(x - 40, y - 66, w + 80, 28, Red, 0.85f);
        text(x + w / 2, y - 61, 20, White, GFUI_ALIGN_HC, "Pénalité : +%.0f s", car->_penaltyTime);
    }
}

void RmOverlayBox(float x, float y, float w, float h, const float *color, float alpha)
{
    box(x, y, w, h, color, alpha);
}

void RmOverlayText(float x, float y, float size, const float *color, int align, const char *what)
{
    text(x, y, size, color, align, "%s", what);
}

void RmTelemetryDraw(tSituation *s)
{
    const double now = GfTimeClock();

    if (now > lastFrame)
        fps += ((float)(1.0 / (now - lastFrame)) - fps) * 0.05f;
    lastFrame = now;

    const tCarElt *car = s ? playerCar(s) : NULL;

    if (now - lastVolume > 1.0 && LegacyMenu::self().soundEngine())
    {
        lastVolume = now;
        systemVolume = LegacyMenu::self().soundEngine()->getSystemVolume();
        if (!volumeTold && s && s->currentTime > 4.0)
        {
            volumeTold = true;
            GfLogInfo("Volume of the game in the mixer of the system: %.2f\n", systemVolume);
            if (systemVolume >= 0.0f && systemVolume < 0.5f)
            {
                char msg[160];

                snprintf(msg, sizeof(msg), "Windows baisse le son du jeu à %.0f %% : Ctrl + flèche haut pour le remonter",
                         systemVolume * 100.0f);
                GfuiNotice(msg);
            }
        }
    }

    const char *notice = GfuiCurrentNotice();

    if (!car)
        return;

    const bool lights = s->_startType == RM_START_LIGHTS && s->currentTime < 0;

    if (!shown && !notice && !lights && !RmCopilotShown() && !car->_marshalFlags && car->_penaltyTime <= 0)
        return;

    int sw, sh, vw, vh;

    GfScrGetSize(&sw, &sh, &vw, &vh);
    if (vh <= 0)
        return;

    const float W = 900.0f * vw / vh;

    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, W, 0, 900, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glDisable(GL_CULL_FACE);
    glDisable(GL_FOG);
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    if (shown)
    {
        // Drawn in the top right corner, then put where the player wants it: see the box of drawPanel
        const bool left = corner.find("left") != std::string::npos, bottom = corner.find("bottom") != std::string::npos;

        glPushMatrix();
        glTranslatef(left ? 8 - (W - 420) * size : W - 8 - (W - 8) * size, bottom ? 8 - (302 - moreLines(car)) * size : 828 - 828 * size, 0);
        glScalef(size, size, 1);
        drawPanel(s, car, W);
        glPopMatrix();
    }
    if (lights)
        drawLights(s->_startLights, W);
    drawFlag(car, W);
    if (RmCopilotShown() && !lights)
        RmCopilotDraw(car, W);
    if (notice)
    {
        const float w = GfuiTextWidth(notice, 30) + 40;

        box((W - w) / 2, 640, w, 48, Black, 0.8f);
        text(W / 2, 649, 30, White, GFUI_ALIGN_HC, "%s", notice);
    }

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
    glPopAttrib();
}
