/***************************************************************************
    file      : wheel.cpp
    copyright : (C) 2026 OpenSimRacing
    license   : GNU General Public License, version 2 or later
 ***************************************************************************/

/** @file
    Wheel, pedals and buttons : live display, and an assistant which finds them by watching
    what the player moves. Writes the same settings as the menus of the game. */

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

#include <playerpref.h>
#include <tgfclient.h>

#include "launcher.h"

static const char *const Sect = "Preferences/Drivers/1";
static const int NbAxes = GFCTRL_JOY_NUMBER * GFCTRL_JOY_MAX_AXES;
static const int NbButtons = GFCTRL_JOY_NUMBER * GFCTRL_JOY_MAX_BUTTONS;

enum Kind { Steer, Pedal, Hand, Button };

struct Command
{
    Kind kind;
    const char *name, *ask;                 ///< label, and what the assistant says
    const char *att, *min, *max, *pow;
};

static const Command Commands[] =
{
    { Steer, "Direction", "Tourne le volant d'un demi-tour vers la GAUCHE, puis tiens-le.",
      HM_ATT_LEFTSTEER, HM_ATT_LEFTSTEER_MIN, HM_ATT_LEFTSTEER_MAX, HM_ATT_LEFTSTEER_POW },
    { Pedal, "Accélérateur", "Appuie à fond sur l'ACCÉLÉRATEUR, puis relâche-le.",
      HM_ATT_THROTTLE, HM_ATT_THROTTLE_MIN, HM_ATT_THROTTLE_MAX, HM_ATT_THROTTLE_POW },
    { Pedal, "Frein", "Appuie à fond sur le FREIN, puis relâche-le.",
      HM_ATT_BRAKE, HM_ATT_BRAKE_MIN, HM_ATT_BRAKE_MAX, HM_ATT_BRAKE_POW },
    { Pedal, "Embrayage", "Appuie à fond sur l'EMBRAYAGE, puis relâche-le.",
      HM_ATT_CLUTCH, HM_ATT_CLUTCH_MIN, HM_ATT_CLUTCH_MAX, HM_ATT_CLUTCH_POW },
    { Hand, "Frein à main", "Tire le FREIN À MAIN à fond, puis relâche-le.",
      HM_ATT_EBRAKE_CMD, HM_ATT_EBRAKE_MIN, HM_ATT_EBRAKE_MAX, 0 },
    { Button, "Monter un rapport", "Actionne la palette ou le bouton pour MONTER un rapport.", HM_ATT_UP_SHFT, 0, 0, 0 },
    { Button, "Descendre un rapport", "Actionne la palette ou le bouton pour DESCENDRE un rapport.", HM_ATT_DN_SHFT, 0, 0, 0 },
    // The assistant stops here : the others are set one by one.
    { Button, "Marche arrière", "Appuie sur le bouton voulu.", HM_ATT_GEAR_R, 0, 0, 0 },
    { Button, "Point mort", "Appuie sur le bouton voulu.", HM_ATT_GEAR_N, 0, 0, 0 },
    { Button, "ABS : marche / arrêt (touche A)", "Appuie sur le bouton voulu.", HM_ATT_ABS_CMD, 0, 0, 0 },
    { Button, "TCS : marche / arrêt (touche T)", "Appuie sur le bouton voulu.", HM_ATT_ASR_CMD, 0, 0, 0 },
    { Button, "Limiteur des stands", "Appuie sur le bouton voulu.", HM_ATT_SPDLIM_CMD, 0, 0, 0 },
    { Button, "Télémétrie (touche I)", "Appuie sur le bouton voulu.", HM_ATT_TELEMETRY_CMD, 0, 0, 0 },
    { Button, "Changer de vue (touche E)", "Appuie sur le bouton ou la touche du clavier voulus.", HM_ATT_CAMERA_CMD, 0, 0, 0 },
    { Button, "Phares : marche / arrêt (touche L)", "Appuie sur le bouton ou la touche du clavier voulus.", HM_ATT_LIGHT1_CMD, 0, 0, 0 },
    { Button, "Feux de route (touche G)", "Appuie sur le bouton ou la touche du clavier voulus.", HM_ATT_LIGHT2_CMD, 0, 0, 0 },
    { Button, "Feu arrière de pluie (touche F)", "Appuie sur le bouton ou la touche du clavier voulus.", HM_ATT_RAINLIGHT_CMD, 0, 0, 0 },
    { Button, "Clignotant gauche", "Appuie sur le bouton ou la touche du clavier voulus.", HM_ATT_INDLEFT_CMD, 0, 0, 0 },
    { Button, "Clignotant droit", "Appuie sur le bouton ou la touche du clavier voulus.", HM_ATT_INDRIGHT_CMD, 0, 0, 0 },
    { Button, "Rétroviseurs (touche 9)", "Appuie sur le bouton ou la touche du clavier voulus.", HM_ATT_MIRROR_CMD, 0, 0, 0 },
    { Button, "Regarder à gauche", "Appuie sur le bouton voulu.", HM_ATT_LEFTGLANCE, 0, 0, 0 },
    { Button, "Regarder à droite", "Appuie sur le bouton voulu.", HM_ATT_RIGHTGLANCE, 0, 0, 0 },
    { Button, "Regarder derrière", "Appuie sur le bouton voulu.", HM_ATT_CAM_LOOKBACK, 0, 0, 0 },
    { Button, "Tableau de bord : suivant", "Appuie sur le bouton voulu.", HM_ATT_DASHB_NEXT, 0, 0, 0 },
    { Button, "Tableau de bord : précédent", "Appuie sur le bouton voulu.", HM_ATT_DASHB_PREV, 0, 0, 0 },
    { Button, "Tableau de bord : plus", "Appuie sur le bouton voulu.", HM_ATT_DASHB_INC, 0, 0, 0 },
    { Button, "Tableau de bord : moins", "Appuie sur le bouton voulu.", HM_ATT_DASHB_DEC, 0, 0, 0 }
};
static const int NbCommands = sizeof(Commands) / sizeof(Commands[0]);
static const int NbGuided = 7;

static tCtrlJoyInfo *joy = NULL;

// What is awaited from the player
static int step = -1;           ///< command being set, -1 : none
static bool guided = false;     ///< the whole assistant, or this command only
static float rest[NbAxes];      ///< position of the axes when the step began
static bool held[NbButtons];
static int moved = -1;          ///< axis that the player moves
static float peak, last;
static Uint32 still, doneAt;
static bool reveal = false;     ///< what is asked may be out of sight, higher in the page
static bool refused = false;    ///< a key already used was pressed
static std::string done;        ///< what was found, shown for a moment
static std::vector<int> taken;  ///< axes given during this assistant

// ---------------------------------------------------------------- devices

bool wheelActive()
{
    return joy != NULL;
}

void wheelClose()
{
    // The game needs the wheel for itself.
    if (!joy)
        return;
    GfctrlJoyRelease(joy);
    joy = NULL;
    gfctrlJoyShutdown();
    step = -1;
    done.clear();
}

static void wheelOpen()
{
    if (!joy)
        joy = GfctrlJoyCreate();
}

static void begin(int command)
{
    step = command;
    refused = false;
    reveal = true;
    moved = -1;
    done.clear();
    std::copy(joy->ax, joy->ax + NbAxes, rest);
    for (int i = 0; i < NbButtons; i++)
        held[i] = joy->levelup[i] != 0;
}

// ---------------------------------------------------------------- settings

static tCtrlRef assigned(const char *att)
{
    return *GfctrlGetRefByName(Cfg::str(HM_PREF_FILE, Sect, att, "").c_str());
}

static float value(const char *att, float def)
{
    return Cfg::num(HM_PREF_FILE, Sect, att, 0, def);
}

static void setRange(const Command &c, float from, float to, float pow)
{
    Cfg::setNum(HM_PREF_FILE, Sect, c.min, 0, from);
    Cfg::setNum(HM_PREF_FILE, Sect, c.max, 0, to);
    if (c.pow)
        Cfg::setNum(HM_PREF_FILE, Sect, c.pow, 0, pow);
}

static void setSteer(int axis, float left)
{
    const char *name = GfctrlGetNameByRef(GFCTRL_TYPE_JOY_AXIS, axis);
    if (!name)
        return;
    const std::string s = name;
    Cfg::setStr(HM_PREF_FILE, Sect, HM_ATT_LEFTSTEER, s);
    Cfg::setNum(HM_PREF_FILE, Sect, HM_ATT_LEFTSTEER_MIN, 0, 0);
    Cfg::setNum(HM_PREF_FILE, Sect, HM_ATT_LEFTSTEER_MAX, 0, left);
    Cfg::setNum(HM_PREF_FILE, Sect, HM_ATT_LEFTSTEER_POW, 0, left);
    Cfg::setStr(HM_PREF_FILE, Sect, HM_ATT_RIGHTSTEER, s);
    Cfg::setNum(HM_PREF_FILE, Sect, HM_ATT_RIGHTSTEER_MIN, 0, 0);
    Cfg::setNum(HM_PREF_FILE, Sect, HM_ATT_RIGHTSTEER_MAX, 0, -left);
    Cfg::setNum(HM_PREF_FILE, Sect, HM_ATT_RIGHTSTEER_POW, 0, -left);
}

static std::string describe(const tCtrlRef &ref)
{
    char buf[200];

    switch (ref.type)
    {
    case GFCTRL_TYPE_JOY_AXIS:
    case GFCTRL_TYPE_JOY_ATOB:
    {
        const int d = ref.index / GFCTRL_JOY_MAX_AXES;
        const std::string &name = GfctrlJoyName(d);
        snprintf(buf, sizeof(buf), "Axe %d, %s", ref.index % GFCTRL_JOY_MAX_AXES + 1,
                 name.empty() ? "appareil débranché" : name.c_str());
        return buf;
    }
    case GFCTRL_TYPE_JOY_BUT:
    {
        const int d = ref.index / GFCTRL_JOY_MAX_BUTTONS;
        const std::string &name = GfctrlJoyName(d);
        snprintf(buf, sizeof(buf), "Bouton %d, %s", ref.index % GFCTRL_JOY_MAX_BUTTONS + 1,
                 name.empty() ? "appareil débranché" : name.c_str());
        return buf;
    }
    case GFCTRL_TYPE_KEYBOARD:
    {
        const char *name = GfctrlGetNameByRef(ref.type, ref.index);
        return std::string("Touche ") + (name ? name : "?");
    }
    default:
        return "Rien";
    }
}

/** Position from 0 (released) to 1, as the game computes it. -1 to 1 for the wheel. */
static float position(const Command &c)
{
    const tCtrlRef ref = assigned(c.att);

    if (ref.type == GFCTRL_TYPE_JOY_BUT && ref.index >= 0 && ref.index < NbButtons)
        return joy->levelup[ref.index] ? 1.0f : 0.0f;
    if ((ref.type != GFCTRL_TYPE_JOY_AXIS && ref.type != GFCTRL_TYPE_JOY_ATOB) || ref.index < 0 || ref.index >= NbAxes)
        return 0;

    const float ax = joy->ax[ref.index];
    if (c.kind == Steer)
        return value(HM_ATT_LEFTSTEER_MAX, -1) < 0 ? ax : -ax;

    const float from = value(c.min, 0), to = value(c.max, 1);
    if (from == to)
        return 0;
    const float p = (ax - from) / (to - from);
    if (c.kind == Hand && ref.type == GFCTRL_TYPE_JOY_ATOB)
    {
        float rest = value(HM_ATT_EBRAKE_REST, 0), full = value(HM_ATT_EBRAKE_FULL, 0);
        HmHandbrakeRange(from, to, &rest, &full);
        return HmPedalCurve(HmHandbrakePull(ax, rest, full), 1, 1);
    }
    if (ref.type == GFCTRL_TYPE_JOY_ATOB)
        return p >= 0 ? 1.0f : 0.0f;
    return p < 0 ? 0.0f : p > 1 ? 1.0f : p;
}

static void invert(const Command &c)
{
    const tCtrlRef ref = assigned(c.att);

    if (c.kind == Steer)
        setSteer(ref.index, value(HM_ATT_LEFTSTEER_MAX, -1) < 0 ? 1.0f : -1.0f);
    else if (ref.type == GFCTRL_TYPE_JOY_ATOB)
    {
        float rest = value(HM_ATT_EBRAKE_REST, 0), full = value(HM_ATT_EBRAKE_FULL, 0);
        HmHandbrakeRange(value(c.min, 0), value(c.max, 1), &rest, &full);
        Cfg::setNum(HM_PREF_FILE, Sect, HM_ATT_EBRAKE_REST, 0, full);
        Cfg::setNum(HM_PREF_FILE, Sect, HM_ATT_EBRAKE_FULL, 0, rest);

        // Only the end of the travel, where the button is on
        const float end = value(c.min, 0) + value(c.max, 1) > 0 ? -1.0f : 1.0f;
        setRange(c, end * 0.34f, end * 1.01f, 0);
    }
    else
        setRange(c, value(c.max, 1), value(c.min, 0), 1);
}

// ---------------------------------------------------------------- finding what moves

static void found(const std::string &what)
{
    done = what;
    doneAt = SDL_GetTicks();
}

static void next()
{
    if (guided && step + 1 < NbGuided)
        begin(step + 1);
    else
    {
        if (guided)
        {
            notice = "Volant et pédales enregistrés. Vérifie les barres : elles doivent suivre tes mouvements.";
            noticeBad = false;
        }
        step = -1;
        done.clear();
    }
}

// Letters that the game does not use by itself: the others would do two things at once.
static const char FreeKeys[] = "bdfhjkmnrsuxyz";

// The camera may also be changed with a key of the keyboard.
static bool watchKeyboard(const Command &c)
{
    for (int k = SDLK_a; k <= SDLK_z; k++)
    {
        if (!ImGui::IsKeyPressed((ImGuiKey)(ImGuiKey_A + k - SDLK_a), false))
            continue;
        refused = !strchr(FreeKeys, k);
        for (int i = 0; i < NbCommands; i++)
        {
            const tCtrlRef ref = assigned(Commands[i].att);
            if (&Commands[i] != &c && ref.type == GFCTRL_TYPE_KEYBOARD && ref.index == k)
                refused = true;
        }
        if (refused)
            continue;
        Cfg::setStr(HM_PREF_FILE, Sect, c.att, std::string(1, (char)k));
        found(describe(assigned(c.att)));
        return true;
    }
    return false;
}

static void watch()
{
    if (step < 0)
        return;

    const Uint32 now = SDL_GetTicks();
    if (!done.empty())
    {
        if (now - doneAt > 900)
            next();
        return;
    }

    const Command &c = Commands[step];

    // A button
    if (c.kind == Button || c.kind == Hand)
    {
        if (strstr(c.ask, "clavier") && watchKeyboard(c))
            return;
        for (int i = 0; i < NbButtons; i++)
        {
            const bool on = joy->levelup[i] != 0;
            if (on && !held[i] && moved < 0)
            {
                const char *name = GfctrlGetNameByRef(GFCTRL_TYPE_JOY_BUT, i);
                if (!name)
                    continue;
                Cfg::setStr(HM_PREF_FILE, Sect, c.att, name);
                found(describe(assigned(c.att)));
                return;
            }
            if (!on)
                held[i] = false;
        }
        if (c.kind == Button)
            return;
    }

    // An axis : the one which moves the most
    if (moved < 0)
    {
        float most = c.kind == Steer ? 0.25f : 0.35f;
        for (int i = 0; i < NbAxes; i++)
        {
            if (std::find(taken.begin(), taken.end(), i) != taken.end())
                continue;
            const float d = std::fabs(joy->ax[i] - rest[i]);
            if (d > most)
            {
                most = d;
                moved = i;
            }
        }
        if (moved < 0)
            return;
        peak = last = joy->ax[moved];
        still = now;
    }

    const float ax = joy->ax[moved];
    if (std::fabs(ax - last) > 0.02f)
    {
        last = ax;
        still = now;
    }

    if (c.kind == Steer)
    {
        if (now - still < 300)
            return;
        setSteer(moved, ax < rest[moved] ? -1.0f : 1.0f);
        // Those meant for a keyboard make a wheel imprecise
        Cfg::setNum(HM_PREF_FILE, Sect, HM_ATT_STEER_SENS, 0, 1);
        Cfg::setNum(HM_PREF_FILE, Sect, HM_ATT_STEER_DEAD, 0, 0);
        Cfg::setNum(HM_PREF_FILE, Sect, HM_ATT_STEER_SPD, 0, 0);
    }
    else
    {
        if (std::fabs(ax - rest[moved]) > std::fabs(peak - rest[moved]))
            peak = ax;
        // Released, for good. This is a better rest position than the first one, which some
        // devices only tell once they have moved.
        if (std::fabs(peak - ax) < 0.3f || now - still < 400)
            return;

        if (c.kind == Hand)
        {
            const char *name = GfctrlGetNameByRef(GFCTRL_TYPE_JOY_ATOB, moved);
            Cfg::setStr(HM_PREF_FILE, Sect, c.att, name ? name : "");
            setRange(c, ax + (peak - ax) * 0.33f, peak > ax ? 1.01f : -1.01f, 0);
            Cfg::setNum(HM_PREF_FILE, Sect, HM_ATT_EBRAKE_REST, 0, ax);
            Cfg::setNum(HM_PREF_FILE, Sect, HM_ATT_EBRAKE_FULL, 0, peak);
        }
        else
        {
            const char *name = GfctrlGetNameByRef(GFCTRL_TYPE_JOY_AXIS, moved);
            Cfg::setStr(HM_PREF_FILE, Sect, c.att, name ? name : "");
            // Pedals seldom reach exactly both ends
            setRange(c, ax + (peak - ax) * 0.03f, ax + (peak - ax) * 0.97f, 1);
        }
    }

    taken.push_back(moved);
    found(describe(assigned(c.att)));
}

// ---------------------------------------------------------------- display

static void bar(float v, bool centred, float width)
{
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const float h = ImGui::GetFrameHeight();
    ImDrawList *l = ImGui::GetWindowDrawList();
    const ImU32 back = IM_COL32(44, 44, 48, 255), fill = ImGui::GetColorU32(Red);

    l->AddRectFilled(p, ImVec2(p.x + width, p.y + h), back);
    if (centred)
    {
        const float mid = p.x + width / 2, x = mid + v * width / 2;
        l->AddRectFilled(ImVec2(x < mid ? x : mid, p.y), ImVec2(x < mid ? mid : x, p.y + h), fill);
        l->AddLine(ImVec2(mid, p.y), ImVec2(mid, p.y + h), IM_COL32(200, 200, 200, 255));
    }
    else
        l->AddRectFilled(p, ImVec2(p.x + width * v, p.y + h), fill);
    ImGui::Dummy(ImVec2(width, h));
}

// How the brake or the hand brake answers: the curve, where the foot is on it, and what the game gets.
static void brakeCurve(const Command &c, const char *effortAtt, const char *sensAtt)
{
    const tCtrlRef ref = assigned(c.att);

    if (ref.type != GFCTRL_TYPE_JOY_AXIS && ref.type != GFCTRL_TYPE_JOY_ATOB)
        return;

    float raw;
    const float ax = ref.index >= 0 && ref.index < NbAxes ? joy->ax[ref.index] : 0.0f;
    if (c.kind == Hand)
    {
        float rest = value(HM_ATT_EBRAKE_REST, 0), full = value(HM_ATT_EBRAKE_FULL, 0);
        HmHandbrakeRange(value(c.min, 0), value(c.max, 1), &rest, &full);
        raw = HmHandbrakePull(ax, rest, full);
    }
    else
    {
        const float from = value(c.min, 0), to = value(c.max, 1);
        raw = from == to ? 0.0f : std::max(0.0f, (ax - from) / (to - from));
    }

    float effort = Cfg::num(HM_PREF_FILE, Sect, effortAtt, "%", 100), power = 1.0f / std::max(0.2f, value(sensAtt, 1));
    const float got = HmPedalCurve(raw, effort / 100.0f, 1.0f / power);

    ImGui::PushID(c.name);
    ImGui::Dummy(ImVec2(0, 4 * ui));
    ImGui::BeginGroup();

    // The curve
    const float s = 128 * ui;
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImDrawList *l = ImGui::GetWindowDrawList();
    const auto at = [&](float x, float y) { return ImVec2(p.x + s * std::min(1.0f, x / 1.25f), p.y + s * (1 - y)); };

    l->AddRectFilled(p, ImVec2(p.x + s, p.y + s), IM_COL32(44, 44, 48, 255));
    l->AddLine(at(1, 0), at(1, 1), IM_COL32(90, 90, 96, 255)); // where it was when calibrated
    for (int i = 0; i < 40; i++)
    {
        const float a = i / 32.0f, b = (i + 1) / 32.0f;
        l->AddLine(at(a, HmPedalCurve(a, effort / 100.0f, 1.0f / power)), at(b, HmPedalCurve(b, effort / 100.0f, 1.0f / power)), IM_COL32(200, 200, 200, 255), 2 * ui);
    }
    l->AddCircleFilled(at(raw, got), 5 * ui, ImGui::GetColorU32(Red));
    ImGui::Dummy(ImVec2(s, s));
    ImGui::EndGroup();
    ImGui::SameLine(0, 18 * ui);
    ImGui::BeginGroup();
    ImGui::Text("%s : tu appuies à %.0f %%, la voiture freine à %.0f %%", c.name, raw * 100, got * 100);
    bar(got, false, 300 * ui);
    ImGui::SetNextItemWidth(300 * ui);
    if (ImGui::SliderFloat("Progressivité", &power, 1, 3, power < 1.05f ? "droite" : "%.1f", ImGuiSliderFlags_AlwaysClamp))
        Cfg::setNum(HM_PREF_FILE, Sect, sensAtt, 0, 1.0f / power);
    help("Plus haut : doux au début, fort à la fin. Droite : deux fois plus d'appui, deux fois plus de frein, comme une vraie voiture de course avec un capteur de force.");
    ImGui::SetNextItemWidth(300 * ui);
    if (ImGui::SliderFloat("Force maximale", &effort, 50, 200, "%.0f %%", ImGuiSliderFlags_AlwaysClamp))
        Cfg::setNum(HM_PREF_FILE, Sect, effortAtt, "%", effort);
    help("L'appui qu'il faut pour freiner à fond. 100 : comme pendant l'étalonnage. Plus haut : il faut appuyer plus fort, les roues se bloquent moins vite. Si la pédale est déjà au bout, elle ne donnera plus tout le frein.");
    if (ImGui::Button("Refaire l'étalonnage") && step < 0)
    {
        guided = false;
        taken.clear();
        begin((int)(&c - Commands));
    }
    ImGui::EndGroup();
    ImGui::PopID();
}

static void assistant()
{
    const Command &c = Commands[step];

    if (reveal)
        ImGui::SetScrollHereY(0.3f);
    reveal = false;
    ImGui::Dummy(ImVec2(0, 6 * ui));
    if (guided)
        ImGui::TextColored(Grey, "Étape %d sur %d", step + 1, NbGuided);
    ImGui::PushFont(fontBig);
    if (done.empty())
        ImGui::TextWrapped("%s", c.ask);
    else
        ImGui::TextColored(ImVec4(0.35f, 0.85f, 0.45f, 1), "C'est bon : %s", done.c_str());
    ImGui::PopFont();
    if (refused && done.empty())
        ImGui::TextColored(Red, "Cette touche sert déjà dans le jeu, choisis-en une autre.");

    if (done.empty() && moved >= 0 && c.kind != Steer)
        bar(std::min(1.0f, std::fabs(joy->ax[moved] - rest[moved]) / 2), false, 400 * ui);
    else
        ImGui::Dummy(ImVec2(0, ImGui::GetFrameHeight()));

    if (guided && step > 0 && ImGui::Button("Je n'en ai pas"))
    {
        // Whatever was there may be on a device that moves for something else.
        if (done.empty())
            Cfg::setStr(HM_PREF_FILE, Sect, c.att, "");
        next();
        return;
    }
    if (guided && step > 0)
        ImGui::SameLine();
    if (ImGui::Button("Arrêter"))
    {
        step = -1;
        done.clear();
    }
    ImGui::Dummy(ImVec2(0, 6 * ui));
}

void wheelSection()
{
    wheelOpen();
    if (!joy)
        return;
    GfctrlJoyGetCurrentStates(joy);
    watch();

    std::string names;
    for (int i = 0; i < GFCTRL_JOY_NUMBER; i++)
        if (!GfctrlJoyName(i).empty())
            names += (names.empty() ? "" : "   +   ") + GfctrlJoyName(i);

    if (names.empty())
        ImGui::TextColored(Red, "Aucun volant ni manette détecté. Branche-les, puis clique sur Actualiser.");
    else
        ImGui::TextWrapped("Détecté : %s", names.c_str());

    if (step >= 0)
        assistant();
    else
    {
        if (!names.empty())
        {
            ImGui::PushStyleColor(ImGuiCol_Button, Red);
            if (ImGui::Button("Régler mon volant et mes pédales"))
            {
                Cfg::reload();
                guided = true;
                taken.clear();
                begin(0);
            }
            ImGui::PopStyleColor();
            help("Tu bouges chaque commande quand c'est demandé, le reste est automatique.\n"
                 "Commence volant droit et pédales relâchées.");
            ImGui::SameLine();
        }
        if (ImGui::Button("Actualiser"))
        {
            wheelClose();
            wheelOpen();
            return;
        }
    }

    const float col = 330 * ui;
    for (int i = 0; i < NbCommands; i++)
    {
        const Command &c = Commands[i];
        if (i == NbGuided)
        {
            if (!ImGui::TreeNodeEx("Autres boutons", ImGuiTreeNodeFlags_NoTreePushOnOpen | ImGuiTreeNodeFlags_DefaultOpen))
                break;
        }

        const tCtrlRef ref = assigned(c.att);
        const bool axis = ref.type == GFCTRL_TYPE_JOY_AXIS || ref.type == GFCTRL_TYPE_JOY_ATOB;

        ImGui::PushID(i);
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(c.name);
        ImGui::SameLine(col);
        bar(position(c), c.kind == Steer, c.kind == Button ? 40 * ui : 200 * ui);
        ImGui::SameLine(col + 215 * ui);
        if (ImGui::Button("Changer") && step < 0)
        {
            guided = false;
            taken.clear();
            begin(i);
        }
        ImGui::SameLine();
        if (c.kind == Button)
        {
            if (ImGui::Button("Effacer"))
                Cfg::setStr(HM_PREF_FILE, Sect, c.att, "");
        }
        else
        {
            ImGui::BeginDisabled(!axis);
            if (ImGui::Button("Inverser"))
                invert(c);
            ImGui::EndDisabled();
        }
        ImGui::SameLine(col + 430 * ui);
        ImGui::TextColored(Grey, "%s", describe(ref).c_str());
        ImGui::PopID();

        if (i == NbGuided - 1)
        {
            brakeCurve(Commands[2], HM_ATT_BRAKE_EFFORT, HM_ATT_BRAKE_SENS);
            brakeCurve(Commands[4], HM_ATT_EBRAKE_EFFORT, HM_ATT_EBRAKE_SENS);
            ImGui::Dummy(ImVec2(0, 6 * ui));
        }
    }
}
