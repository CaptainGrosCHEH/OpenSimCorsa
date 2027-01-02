/***************************************************************************
    file      : settings.cpp
    copyright : (C) 2026 OpenSimRacing
    license   : GNU General Public License, version 2 or later
 ***************************************************************************/

/** @file
    Settings of the game itself, described by tables : adding one is adding a line. */

#include <cmath>
#include <cstdio>
#include <fstream>

#include <forcefeedback.h>
#include <graphic.h>
#include <guiscreen.h>
#include <playerpref.h>
#include <raceman.h>
#include <robot.h>
#include <sound.h>
#include <tgf.h>

#include "launcher.h"

struct Choice { const char *value, *name; };

struct Option
{
    const char *label, *help;
    const char *file, *sect, *att, *unit;
    const Choice *choices;      ///< NULL for a number
    float min, max, def;        ///< number, or index of the default choice
    const char *format;         ///< number ; "%d" for an integer
    float scale;                ///< displayed = stored * scale
};

static const float Column = 330;

static void draw(const Option *o, int n)
{
    for (int i = 0; i < n; i++, o++)
    {
        ImGui::PushID(o);
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(o->label);
        if (o->help)
            help(o->help);
        ImGui::SameLine(Column * ui);
        ImGui::SetNextItemWidth(300 * ui);

        if (o->choices)
        {
            const std::string cur = Cfg::str(o->file, o->sect, o->att, o->choices[(int)o->def].value);
            const char *name = cur.c_str();
            for (const Choice *c = o->choices; c->value; c++)
                if (cur == c->value)
                    name = c->name;
            if (ImGui::BeginCombo("##v", name))
            {
                for (const Choice *c = o->choices; c->value; c++)
                    if (ImGui::Selectable(c->name, cur == c->value))
                        Cfg::setStr(o->file, o->sect, o->att, c->value);
                ImGui::EndCombo();
            }
        }
        else
        {
            const float stored = Cfg::num(o->file, o->sect, o->att, o->unit, o->def);
            const float scale = o->scale ? o->scale : 1.0f;
            float v = stored * scale;
            if (std::string(o->format).find('d') != std::string::npos)
            {
                int k = (int)floor(v + 0.5f);
                if (ImGui::SliderInt("##v", &k, (int)o->min, (int)o->max, o->format, ImGuiSliderFlags_AlwaysClamp))
                    Cfg::setNum(o->file, o->sect, o->att, o->unit, k / scale);
            }
            else if (ImGui::SliderFloat("##v", &v, o->min, o->max, o->format, ImGuiSliderFlags_AlwaysClamp))
                Cfg::setNum(o->file, o->sect, o->att, o->unit, v / scale);
        }
        ImGui::PopID();
    }
}

#define DRAW(t) draw(t, sizeof(t) / sizeof(t[0]))

static void part(const char *text)
{
    ImGui::Dummy(ImVec2(0, 6 * ui));
    ImGui::PushFont(fontBig);
    ImGui::TextColored(Red, "%s", text);
    ImGui::PopFont();
    ImGui::Separator();
}

static const Choice YesNo[] = { {"yes", "Oui"}, {"no", "Non"}, {0, 0} };
static const Choice OnOff[] = { {"on", "Oui"}, {"off", "Non"}, {0, 0} };
static const Choice Enabled[] = { {"enabled", "Oui"}, {"disabled", "Non"}, {0, 0} };

#define PREF HM_PREF_FILE, "Preferences/Drivers/1"
#define DRV HM_DRV_FILE, "Robots/index/1"
#define FFG HM_PREF_FILE, "forceFeedback/default/effectsConfig/globalEffect"
#define FFA HM_PREF_FILE, "forceFeedback/default/effectsConfig/advanced"

// ---------------------------------------------------------------- driving

// Field of view that makes the picture as large as the real thing, seen from where the player sits.
static void fieldHelp()
{
    static const Option seat[] =
    {
        { "Taille de ton écran", "La diagonale, en pouces. Elle est écrite sur la boîte : 24, 27, 32...", GR_PARAM_FILE, GR_SCT_GRAPHIC, GR_ATT_SCREEN_SIZE, 0, 0, 15, 65, 27, "%.0f pouces" },
        { "Distance de tes yeux à l'écran", 0, GR_PARAM_FILE, GR_SCT_GRAPHIC, GR_ATT_SCREEN_AWAY, 0, 0, 30, 250, 75, "%.0f cm" }
    };
    const float w = Cfg::num(GFSCR_CONF_FILE, GFSCR_SECT_VALIDPROPS, GFSCR_ATT_WIN_X, 0, 1920), h = Cfg::num(GFSCR_CONF_FILE, GFSCR_SECT_VALIDPROPS, GFSCR_ATT_WIN_Y, 0, 1080);

    ImGui::Dummy(ImVec2(0, 4 * ui));
    ImGui::TextUnformatted("Angle de vue d'après ton écran");
    DRAW(seat);

    const float inches = Cfg::num(GR_PARAM_FILE, GR_SCT_GRAPHIC, GR_ATT_SCREEN_SIZE, 0, 27), away = Cfg::num(GR_PARAM_FILE, GR_SCT_GRAPHIC, GR_ATT_SCREEN_AWAY, 0, 75);
    const float height = inches * 2.54f * h / sqrtf(w * w + h * h);
    const float exact = 2.0f * atanf(0.5f * height / away) * 57.29578f;
    // Half as tall again, as most players do with a single screen: the mirrors and the dashboard come into view
    const float wide = std::min(90.0f, 2.0f * atanf(1.5f * 0.5f * height / away) * 57.29578f);
    const float choice[2] = { std::max(15.0f, exact), std::max(15.0f, wide) };
    char text[2][80];

    snprintf(text[0], sizeof(text[0]), "Mettre l'angle exact : %.0f°", choice[0]);
    snprintf(text[1], sizeof(text[1]), "Mettre un peu plus large : %.0f°", choice[1]);
    for (int i = 0; i < 2; i++)
    {
        if (i)
            ImGui::SameLine();
        if (ImGui::Button(text[i]))
        {
            const float field = floorf(choice[i] + 0.5f);

            // The views from inside: the driver's eye with and without moves, and the dashboard
            Cfg::setNum(GR_PARAM_FILE, GR_SCT_DISPMODE "/0", GR_ATT_FOVY "-0-0", 0, field);
            Cfg::setNum(GR_PARAM_FILE, GR_SCT_DISPMODE "/0", GR_ATT_FOVY "-0-1", 0, field);
            Cfg::setNum(GR_PARAM_FILE, GR_SCT_GRAPHIC, GR_ATT_DASH_FIELD, 0, field);
            notice = "Angle de vue réglé pour les vues intérieures.";
            noticeBad = false;
        }
    }
    help("L'angle exact montre la route à sa vraie taille : distances et vitesse des virages sont justes, mais on voit peu sur les côtés.\nPlus large : on voit mieux autour et le bord de la route défile plus vite, mais tout paraît plus loin.\nEn course, les touches habituelles du zoom changent encore cet angle.");
}

static void importSettings()
{
    // Settings of a former version, kept in another folder.
    static std::string found = "?";
    if (found == "?")
    {
        found.clear();
#ifdef _WIN32
        static const char *const names[] = { "../speed-dreams-2.settings/" };
#else
        static const char *const names[] = { "../.speed-dreams-2/" };
#endif
        for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++)
            if (GfFileExists((std::string(GfLocalDir()) + names[i] + HM_PREF_FILE).c_str()))
                found = std::string(GfLocalDir()) + names[i];
    }
    if (found.empty())
        return;

    if (ImGui::Button("Reprendre les réglages de volant de l'ancienne version"))
    {
        static const char *const files[] = { HM_PREF_FILE };
        bool ok = true;
        Cfg::reload();
        for (size_t i = 0; i < sizeof(files) / sizeof(files[0]); i++)
        {
            const std::string to = std::string(GfLocalDir()) + files[i];
            ok = GfFileCopy((found + files[i]).c_str(), to.c_str()) && ok;
        }
        notice = ok ? "Volant, pédales, touches et retour de force repris." : "La copie a échoué.";
        noticeBad = !ok;
    }
    help("Copie le volant, les pédales, les touches et le retour de force déjà réglés dans la version d'avant.\n"
         "L'ancienne version n'est pas modifiée.");
}

void pageControls()
{
    static const Choice gears[] = { {"auto", "Automatique"}, {"sequential", "Séquentielle (palettes)"},
        {"grid", "En H, par boutons"}, {"hbox", "En H, par axes"}, {0, 0} };
    static const Choice skills[] = { {"arcade", "Arcade"}, {"rookie", "Débutant"}, {"amateur", "Amateur"},
        {"semi-pro", "Semi-pro"}, {"pro", "Pro"}, {0, 0} };
    static const Option car[] =
    {
        { "Boîte de vitesses", 0, PREF, HM_ATT_TRANS, 0, gears, 0, 0, 0 },
        { "Marche arrière automatique", "En boîte automatique seulement.", PREF, HM_ATT_AUTOREVERSE, 0, YesNo, 0, 0, 0 },
        { "ABS au départ", "En course : touche A, ou un bouton du volant.", PREF, HM_ATT_ABS, 0, YesNo, 0, 0, 0 },
        { "ABS d'aide (voitures sans ABS)", "ABS d'aide pour les voitures sans ABS, comme la Frelon WRC : chaque roue est relâchée juste\navant de se bloquer. Interdit en vrai sur une WRC. En course : touche A, ou le bouton ABS du volant.", PREF, HM_ATT_BRAKE_HELP, 0, YesNo, 0, 0, 1 },
        { "Antipatinage (TCS) au départ", "En course : touche T, ou un bouton du volant.", PREF, HM_ATT_ASR, 0, YesNo, 0, 0, 0 },
        { "Aide antipatinage sans TCS", "Pour les voitures qui n'ont pas d'antipatinage, comme la Frelon WRC.\nNon : comme en vrai. En course : touche T.", PREF, HM_ATT_TRACTION_HELP, 0, YesNo, 0, 0, 1 },
        { "Niveau du pilote", "La physique est la même à tous les niveaux.\nLe niveau change les dégâts subis et la sévérité des règles.",
          DRV, ROB_ATTR_LEVEL, 0, skills, 0, 0, 1 },
        { "Arrêts au stand prévus", "Sert à calculer l'essence au départ.", PREF, HM_ATT_NBPITS, 0, 0, 0, 10, 0, "%d" },
        { "Levier en H relâché = point mort", 0, PREF, HM_ATT_REL_BUT_NEUTRAL, 0, YesNo, 0, 0, 1 }
    };
    static const Option steer[] =
    {
        { "Sensibilité de la direction", 0, PREF, HM_ATT_STEER_SENS, 0, 0, 0.1f, 2, 0.6f, "%.2f" },
        { "Zone morte", "0 pour un volant.", PREF, HM_ATT_STEER_DEAD, 0, 0, 0, 0.3f, 0, "%.3f" },
        { "Durcissement avec la vitesse", "0 pour un volant.", PREF, HM_ATT_STEER_SPD, 0, 0, 0, 2, 0, "%.2f" }
    };
    static const Option ffb[] =
    {
        { "Force générale", 0, FFG, "multiplier", "", 0, 0, 300, 100, "%d %%" },
        { "Rotation du volant", "L'angle réglé dans le pilote du volant.\n0 : utiliser la plage calibrée.",
          FFG, "rotation", "", 0, 0, 1080, 900, "%d°" },
        { "Force minimale", "-1 : automatique selon le volant.", FFG, "minimumForce", "", 0, -1, 30, -1, "%d %%" },
        { "Amortissement", "-1 : automatique selon le volant.", FFG, "damping", "", 0, -1, 100, -1, "%d %%" }
    };
    static const Option feel[] =
    {
        { "Retour au centre", "Le poids de la direction, donné par les pneus, et le rappel quand la voiture glisse.", FFA, "align", "", 0, 0, 200, 100, "%d %%" },
        { "Allègement en sous-virage", 0, FFA, "understeer", "", 0, 0, 100, 50, "%d %%" },
        { "Terre : résistance du sol", "Le gravier que les roues poussent quand tu tournes le volant.", FFA, "groundDrag", "", 0, 0, 200, 100, "%d %%" },
        { "Terre : suspension", "Les grands mouvements : compression, talonnage, roue qui retombe.", FFA, "suspension", "", 0, 0, 200, 100, "%d %%" },
        { "Texture de la route", "Le grain du sol : asphalte, terre, gravier, herbe.", FFA, "road", "", 0, 0, 200, 100, "%d %%" },
        { "Bosses et vibreurs", 0, FFA, "bumps", "", 0, 0, 200, 100, "%d %%" },
        { "Frottement des pneus", 0, FFA, "detail", "", 0, 0, 200, 60, "%d %%" },
        { "Blocage et ABS", 0, FFA, "lockup", "", 0, 0, 200, 100, "%d %%" },
        { "Finesse des détails", "Les petites variations des pneus et du sol, roue par roue.\nPlus haut : plus de grain. 0 : volant plus lisse.",
          FFA, "fine", "", 0, 0, 200, 100, "%d %%" },
        { "À-coup en montant un rapport", 0, FFA, "shiftUp", "", 0, 0, 200, 100, "%d %%" },
        { "À-coup en rétrogradant", 0, FFA, "shiftDown", "", 0, 0, 200, 100, "%d %%" },
        { "Moteur", 0, FFA, "engine", "", 0, 0, 200, 20, "%d %%" },
        { "Direction lourde à l'arrêt", 0, FFA, "parking", "", 0, 0, 200, 50, "%d %%" }
    };

    title("Pilotage");
    importSettings();

    part("VOLANT ET PÉDALES");
    wheelSection();
    ImGui::Dummy(ImVec2(0, 4 * ui));
    DRAW(steer);

    static const Choice when[] = { {"stage", "En rallye"}, {"always", "Partout"}, {"never", "Jamais"}, {0, 0} };
    static const Option codriver[] =
    {
        { "Copilote", "Il annonce la route, de 1 (très lent) à 6 (presque à fond). Ses notes sont calculées d'après le tracé, pas écrites par un vrai copilote.",
          "config/codriver.xml", "Co-driver", "when", 0, when, 0, 0, 0 },
        { "Copilote : images", "Les flèches en haut de l'écran.", "config/codriver.xml", "Co-driver", "pictures", 0, YesNo, 0, 0, 0 },
        { "Copilote : voix", "0 : muet.", "config/codriver.xml", "Co-driver", "voice", "%", 0, 0, 120, 100, "%.0f %%" },
        { "Copilote : avance de la voix", "Combien de temps avant le virage il commence à parler.", "config/codriver.xml", "Co-driver", "early", "s", 0, 2, 8, 4.5f, "%.1f s" }
    };

    part("COPILOTE");
    DRAW(codriver);

    part("CONDUITE");
    char name[32];
    snprintf(name, sizeof(name), "%s", Cfg::str(HM_DRV_FILE, "Robots/index/1", ROB_ATTR_NAME, "Player").c_str());
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Nom du pilote");
    ImGui::SameLine(Column * ui);
    ImGui::SetNextItemWidth(300 * ui);
    if (ImGui::InputText("##name", name, sizeof(name)) && name[0])
    {
        Cfg::setStr(HM_DRV_FILE, "Robots/index/1", ROB_ATTR_NAME, name);
        Cfg::setStr(HM_DRV_FILE, "Robots/index/1", ROB_ATTR_SNAME, name);
    }
    DRAW(car);

    part("RETOUR DE FORCE");
    bool on = Cfg::num(HM_PREF_FILE, "forceFeedback/default/effectsConfig/globalEffect", "enabled", "", 1) != 0;
    if (ImGui::Checkbox("Activé", &on))
        Cfg::setNum(HM_PREF_FILE, "forceFeedback/default/effectsConfig/globalEffect", "enabled", "", on);
    bool rev = Cfg::num(HM_PREF_FILE, "forceFeedback/default/effectsConfig/globalEffect", "reverse", "", 0) != 0;
    ImGui::SameLine();
    if (ImGui::Checkbox("Sens inversé", &rev))
        Cfg::setNum(HM_PREF_FILE, "forceFeedback/default/effectsConfig/globalEffect", "reverse", "", rev);
    help("À cocher seulement si le volant part tout seul sur le côté.");
    DRAW(ffb);
    ImGui::Dummy(ImVec2(0, 4 * ui));
    ImGui::TextColored(Grey, "Ce que tu sens dans le volant");
    DRAW(feel);
    ImGui::TextColored(Grey, "Un réglage fait en jeu pour une voiture précise passe avant ceux-ci.");
}

// ---------------------------------------------------------------- display and sound

static void screen()
{
    static const char *const sect = GFSCR_SECT_VALIDPROPS;
    const char *file = GFSCR_CONF_FILE;
    const int nd = SDL_GetNumVideoDisplays();
    int disp = (int)Cfg::num(file, sect, GFSCR_ATT_STARTUPDISPLAY, 0, 0);
    if (disp < 0 || disp >= nd)
        disp = 0;

    // A test pending from the menus of the game would replace what is chosen here.
    if (GfParmExistsSection(Cfg::open(file), GFSCR_SECT_INTESTPROPS))
        GfParmRemoveSection(Cfg::open(file), GFSCR_SECT_INTESTPROPS);

    if (nd > 1)
    {
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted("Écran");
        ImGui::SameLine(Column * ui);
        ImGui::SetNextItemWidth(300 * ui);
        if (ImGui::BeginCombo("##disp", (std::to_string(disp + 1) + " : " + SDL_GetDisplayName(disp)).c_str()))
        {
            for (int i = 0; i < nd; i++)
                if (ImGui::Selectable((std::to_string(i + 1) + " : " + SDL_GetDisplayName(i)).c_str(), i == disp))
                    Cfg::setNum(file, sect, GFSCR_ATT_STARTUPDISPLAY, 0, (float)i);
            ImGui::EndCombo();
        }
    }

    const int w = (int)Cfg::num(file, sect, GFSCR_ATT_WIN_X, 0, 1280), h = (int)Cfg::num(file, sect, GFSCR_ATT_WIN_Y, 0, 720);
    char cur[64];
    snprintf(cur, sizeof(cur), "%d x %d", w, h);
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Résolution");
    ImGui::SameLine(Column * ui);
    ImGui::SetNextItemWidth(300 * ui);
    if (ImGui::BeginCombo("##res", cur))
    {
        int lw = 0, lh = 0;
        for (int i = 0; i < SDL_GetNumDisplayModes(disp); i++)
        {
            SDL_DisplayMode m;
            if (SDL_GetDisplayMode(disp, i, &m) || (m.w == lw && m.h == lh) || m.w < 800)
                continue;
            lw = m.w;
            lh = m.h;
            snprintf(cur, sizeof(cur), "%d x %d", m.w, m.h);
            if (ImGui::Selectable(cur, m.w == w && m.h == h))
            {
                Cfg::setNum(file, sect, GFSCR_ATT_WIN_X, 0, (float)m.w);
                Cfg::setNum(file, sect, GFSCR_ATT_WIN_Y, 0, (float)m.h);
            }
        }
        ImGui::EndCombo();
    }
}

static void choiceNum(const char *label, const char *tip, const char *file, const char *sect, const char *att,
                      const int *values, const char *const *names, int n, int def)
{
    ImGui::PushID(label);
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(label);
    if (tip)
        help(tip);
    ImGui::SameLine(Column * ui);
    ImGui::SetNextItemWidth(300 * ui);
    const int cur = (int)Cfg::num(file, sect, att, 0, (float)def);
    const char *name = "?";
    for (int i = 0; i < n; i++)
        if (values[i] == cur)
            name = names[i];
    if (ImGui::BeginCombo("##v", name))
    {
        for (int i = 0; i < n; i++)
            if (ImGui::Selectable(names[i], values[i] == cur))
                Cfg::setNum(file, sect, att, 0, (float)values[i]);
        ImGui::EndCombo();
    }
    ImGui::PopID();
}

void pageDisplay()
{
    static const char Selected[] = "OpenGL Selected Features";
    static const Choice units[] = { {"kph", "km/h"}, {"mph", "mph"}, {0, 0} };
    static const Choice pressures[] = { {"bar", "bar"}, {"psi", "psi"}, {0, 0} };
    static const Choice corners[] = { {"top right", "En haut à droite"}, {"bottom right", "En bas à droite"},
        {"top left", "En haut à gauche"}, {"bottom left", "En bas à gauche"}, {0, 0} };
    static const Choice quality[] = { {GR_ATT_AGR_LITTLE, "Basse"}, {GR_ATT_AGR_MEDIUM, "Moyenne"},
        {GR_ATT_AGR_FULL, "Haute"}, {0, 0} };
    static const Choice shadows[] = { {GR_ATT_SHADOW_NONE, "Aucune"}, {GR_ATT_SHADOW_LSPM, "Dynamiques"}, {0, 0} };
    static const Choice shadowOf[] = { {GR_ATT_AGR_LITTLE, "Voitures seulement"},
        {GR_ATT_AGR_FULL, "Tout (arbres, talus...)"}, {0, 0} };
    static const Choice plants[] = { {"low", "Basse"}, {"medium", "Moyenne"}, {"high", "Haute"}, {0, 0} };
    static const Choice reflections[] = { {"256", "Simples"}, {"512", "Nets"}, {"1024", "Très nets"}, {0, 0} };
    static const Choice monitors[] = { {GR_VAL_MONITOR_NONE, "Automatique"}, {GR_VAL_MONITOR_16BY9, "16:9"},
        {GR_VAL_MONITOR_21BY9, "21:9"}, {GR_VAL_MONITOR_4BY3, "4:3"}, {0, 0} };
    static const Choice sounds[] = { {"openal", "Activé"}, {"disabled", "Coupé"}, {0, 0} };
    static const Choice synth[] = { {"yes", "Simulé"}, {"no", "Enregistrement d'origine"}, {0, 0} };
    static const Choice languages[] = { {"", "Celle du système"}, {"fra", "Français"}, {"eng", "English"},
        {"spa", "Español"}, {"cat", "Català"}, {0, 0} };

    static const Option disp[] =
    {
        { "Plein écran", 0, GFSCR_CONF_FILE, GFSCR_SECT_VALIDPROPS, GFSCR_ATT_FSCR, 0, YesNo, 0, 0, 0 },
        { "Limite d'images par seconde", 0, GFSCR_CONF_FILE, GFSCR_SECT_VALIDPROPS, GFSCR_ATT_MAXREFRESH, 0, 0, 30, 360, 60, "%d" }
    };
    static const Option multi[] =
    {
        { "Type d'écran", 0, GR_PARAM_FILE, GR_SCT_GRAPHIC, GR_ATT_MONITOR, 0, monitors, 0, 0, 0 },
        { "Répartir sur plusieurs écrans", "Une vue par écran, pour trois écrans autour de toi.",
          GR_PARAM_FILE, GR_SCT_GRAPHIC, GR_ATT_SPANSPLIT, 0, YesNo, 0, 0, 1 },
        { "Compensation des bords", 0, GR_PARAM_FILE, GR_SCT_GRAPHIC, GR_ATT_BEZELCOMP, "%", 0, 80, 150, 110, "%.0f %%" },
        { "Distance à l'écran", 0, GR_PARAM_FILE, GR_SCT_GRAPHIC, GR_ATT_SCREENDIST, 0, 0, 0.3f, 3, 1, "%.2f" },
        { "Courbure des écrans", 0, GR_PARAM_FILE, GR_SCT_GRAPHIC, GR_ATT_ARCRATIO, 0, 0, 0, 2, 1, "%.2f" }
    };
    static const Option gfx[] =
    {
        { "Qualité des effets", 0, GR_PARAM_FILE, GR_SCT_GRAPHIC, GR_ATT_SHADERS, 0, quality, 0, 0, 0 },
        { "Ombres", 0, GR_PARAM_FILE, GR_SCT_GRAPHIC, GR_ATT_SHADOW_TYPE, 0, shadows, 0, 0, 1 },
        { "Ombres douces", "Bords plus doux, et les voitures reçoivent l'ombre du décor.",
          GR_PARAM_FILE, GR_SCT_GRAPHIC, GR_ATT_SOFTSHADOWS, 0, YesNo, 0, 0, 0 },
        { "Ombres de", "Tout : arbres, haies, poteaux et talus aussi. Plus beau, mais plus lourd : si le jeu saccade, garde Voitures seulement.", GR_PARAM_FILE, GR_SCT_GRAPHIC, GR_ATT_AGR_QUALITY, 0, shadowOf, 0, 0, 1 },
        { "Éclairage de la piste", "Grain du bitume, soleil rasant, route mouillée, faisceaux des phares la nuit.",
          GR_PARAM_FILE, GR_SCT_GRAPHIC, GR_ATT_SCENERYLIGHT, 0, YesNo, 0, 0, 0 },
        { "Image finale", "Hautes lumières plus douces, halo du soleil, des phares et des flammes.",
          GR_PARAM_FILE, GR_SCT_GRAPHIC, GR_ATT_FINALIMAGE, 0, YesNo, 0, 0, 0 },
        { "Creux assombris", "Sous les voitures et dans les coins. Demande l'image finale.",
          GR_PARAM_FILE, GR_SCT_GRAPHIC, GR_ATT_HOLLOWS, 0, YesNo, 0, 0, 0 },
        { "Végétation", "Distance jusqu'où l'herbe et les pierres sont dessinées, et finesse du bord des feuilles. Basse : pour gagner des images par seconde.",
          GR_PARAM_FILE, GR_SCT_GRAPHIC, GR_ATT_VEGETATION, 0, plants, 0, 0, 1 },
        { "Reflets des voitures", 0, GR_PARAM_FILE, GR_SCT_GRAPHIC, GR_ATT_REFLECTIONS, 0, reflections, 0, 0, 1 },
        { "Vernis des voitures", "Reflets plus forts sur les bords, comme un vrai vernis. Paillettes pour les peintures métallisées.",
          GR_PARAM_FILE, GR_SCT_GRAPHIC, GR_ATT_METALLIC, 0, YesNo, 0, 0, 0 },
        { "Volant visible en cockpit", "Touche W en course.", GR_PARAM_FILE, GR_SCT_GRAPHIC, GR_ATT_STEERWHEEL, 0, YesNo, 0, 0, 0 },
        { "Densité de la pluie", 0, GR_PARAM_FILE, GR_SCT_GRAPHIC, GR_ATT_PRECIPDENSITY, "%", 0, 0, 100, 20, "%.0f %%" },
        { "Fumée des pneus", 0, GR_PARAM_FILE, GR_SCT_GRAPHIC, GR_ATT_SMOKENB, 0, 0, 0, 600, 0, "%d" },
        { "Traces de pneus par roue", 0, GR_PARAM_FILE, GR_SCT_GRAPHIC, GR_ATT_MAXSTRIPBYWHEEL, 0, 0, 0, 50, 0, "%d" },
        { "Vitesse affichée en", 0, "config/osghudconfig.xml", "settings/speed", "unit", 0, units, 0, 0, 0 },
        { "Pression des pneus en", "À l'écran et dans la voiture.", "config/osghudconfig.xml", "settings/pressure", "unit", 0, pressures, 0, 0, 0 },
        { "Télémétrie : place", "Touche I en course.", "config/telemetry.xml", "Telemetry", "corner", 0, corners, 0, 0, 0 },
        { "Télémétrie : taille", 0, "config/telemetry.xml", "Telemetry", "size", "%", 0, 40, 100, 70, "%.0f %%" }
    };
    static const Choice mirrors[] = { {GR_VAL_MIRRORS_CAR, "Voiture"}, {GR_VAL_MIRRORS_VIRTUAL, "Virtuel, en haut de l'écran"},
        {GR_VAL_MIRRORS_BOTH, "Les deux"}, {GR_VAL_MIRRORS_NONE, "Aucun"}, {0, 0} };
    static const Choice mirrorQuality[] = { {GR_VAL_MIRROR_LOW, "Basse"}, {GR_VAL_MIRROR_MEDIUM, "Moyenne"},
        {GR_VAL_MIRROR_HIGH, "Haute"}, {0, 0} };
    static const Option views[] =
    {
        { "Rétroviseurs", "Touche 9 en course. « Voiture » : ceux de l'habitacle. Si la voiture n'en a pas, ou vue de l'extérieur, celui du haut de l'écran les remplace.",
          GR_PARAM_FILE, GR_SCT_GRAPHIC, GR_ATT_MIRRORS, 0, mirrors, 0, 0, 0 },
        { "Qualité des rétroviseurs", "L'arrière est dessiné une deuxième fois. « Basse » : une image sur deux.",
          GR_PARAM_FILE, GR_SCT_GRAPHIC, GR_ATT_MIRROR_QUALITY, 0, mirrorQuality, 0, 0, 1 },
        { "Rétroviseur virtuel : largeur", "Part de la largeur de l'écran.",
          GR_PARAM_FILE, GR_SCT_GRAPHIC, GR_ATT_MIRROR_WIDTH, "%", 0, 15, 60, 32, "%.0f %%" },
        { "Rétroviseur virtuel : distance du haut", "Part de la hauteur de l'écran.",
          GR_PARAM_FILE, GR_SCT_GRAPHIC, GR_ATT_MIRROR_TOP, "%", 0, 0, 40, 7, "%.0f %%" },
        { "Rétroviseur virtuel : angle", "Un vrai rétroviseur central montre environ 24 degrés. Plus large : les voitures paraissent plus loin.",
          GR_PARAM_FILE, GR_SCT_GRAPHIC, GR_ATT_MIRROR_FIELD, 0, 0, 20, 100, 50, "%.0f°" },
        { "Mouvements de tête", "Vue intérieure et vue tableau de bord : la tête suit un peu les freinages, les virages et les bosses.\n100 : environ 3 cm pour 1 g. 0 : caméra fixe.",
          GR_PARAM_FILE, GR_SCT_GRAPHIC, GR_ATT_HEAD_MOVES, "%", 0, 0, 200, 100, "%.0f %%" },
        { "Vue tableau de bord : hauteur", "Ajoutée à la place prévue pour la voiture. Vue sans volant ni pilote, touche E en course.",
          GR_PARAM_FILE, GR_SCT_GRAPHIC, GR_ATT_DASH_HEIGHT, 0, 0, -20, 20, 0, "%.0f cm" },
        { "Vue tableau de bord : avance", "Vers le pare-brise.",
          GR_PARAM_FILE, GR_SCT_GRAPHIC, GR_ATT_DASH_FORWARD, 0, 0, -30, 50, 0, "%.0f cm" },
        { "Vue tableau de bord : angle", "Hauteur de l'image. Tant que tu n'y touches pas, celle prévue pour la voiture. Le plus juste dépend de la taille de ton écran et de ta distance.",
          GR_PARAM_FILE, GR_SCT_GRAPHIC, GR_ATT_DASH_FIELD, 0, 0, 15, 90, 65, "%.0f°" }
    };
    static const Option snd[] =
    {
        { "Son", 0, SND_PARAM_FILE, SND_SCT_SOUND, SND_ATT_SOUND_STATE, 0, sounds, 0, 0, 0 },
        { "Volume", 0, SND_PARAM_FILE, SND_SCT_SOUND, SND_ATT_SOUND_VOLUME, "%", 0, 0, 100, 100, "%.0f %%" },
        { "Gouttes sur le toit", "Bruit de la pluie, entendu de l'habitacle. 0 : aucun.",
          SND_PARAM_FILE, SND_SCT_SOUND, SND_ATT_ROOF_VOLUME, "%", 0, 0, 100, 0, "%.0f %%" },
        { "Roulement sur la terre", "Le bruit des pneus qui écrasent la terre. 0 : coupé.",
          SND_PARAM_FILE, SND_SCT_SOUND, SND_ATT_EARTH_VOLUME, "%", 0, 0, 200, 100, "%.0f %%" },
        { "Cailloux sous la caisse", "Les pierres lancées par les roues, entendues à travers le plancher. 0 : coupé.",
          SND_PARAM_FILE, SND_SCT_SOUND, SND_ATT_STONES_VOLUME, "%", 0, 0, 200, 100, "%.0f %%" },
        { "Vent", "L'air autour de la voiture. 0 : coupé.",
          SND_PARAM_FILE, SND_SCT_SOUND, SND_ATT_WIND_VOLUME, "%", 0, 0, 200, 100, "%.0f %%" },
        { "Eau sous les pneus", "Bruit de la route mouillée et des flaques. 100 : le plus proche du réel. 0 : aucun.",
          SND_PARAM_FILE, SND_SCT_SOUND, SND_ATT_TYREWATER_VOLUME, "%", 0, 0, 200, 100, "%.0f %%" },
        { "Bruit des moteurs", 0, SND_PARAM_FILE, SND_SCT_SOUND, SND_ATT_ENGINE_SYNTH, 0, synth, 0, 0, 0 },
        { "Musique des menus", 0, SND_PARAM_FILE, SND_SCT_MUSIC, SND_ATT_MUSIC_STATE, 0, Enabled, 0, 0, 0 },
        { "Volume de la musique", 0, SND_PARAM_FILE, SND_SCT_MUSIC, SND_ATT_MUSIC_VOLUME, "%", 0, 0, 100, 40, "%.0f %%" },
        { "Sons des menus", 0, SND_PARAM_FILE, SND_SCT_MENUSFX, SND_ATT_MENUSFX_STATE, 0, Enabled, 0, 0, 0 },
        { "Volume des sons de menu", 0, SND_PARAM_FILE, SND_SCT_MENUSFX, SND_ATT_MENUSFX_VOLUME, "%", 0, 0, 100, 50, "%.0f %%" }
    };
    static const Option game[] =
    {
        { "Langue du jeu", 0, "config/language.xml", "Language", "language", 0, languages, 0, 0, 0 },
        { "Attendre avant le départ", "La course ne démarre que quand tu appuies sur Entrée.",
          RACE_ENG_CFG, RM_SECT_RACE_ENGINE, RM_ATTR_STARTPAUSED, 0, OnOff, 0, 0, 0 },
        { "Rouler après l'arrivée", 0, RACE_ENG_CFG, RM_SECT_RACE_ENGINE, RM_ATTR_COOLDOWN, 0, OnOff, 0, 0, 0 }
    };

    title("Affichage et son");

    part("ÉCRAN");
    screen();
    DRAW(disp);
    DRAW(multi);

    part("GRAPHISMES");
    static const int aa[] = { 1, 2, 4, 8, 16 }, tex[] = { 1024, 2048, 4096, 8192, 16384 },
        sh[] = { 512, 1024, 2048, 4096, 8192 }, an[] = { 0, 1, 2 };
    static const char *const aan[] = { "Non", "2x", "4x", "8x", "16x" },
        *const texn[] = { "1024", "2048", "4096", "8192", "16384" },
        *const shn[] = { "512", "1024", "2048", "4096", "8192" },
        *const ann[] = { "Non", "Bilinéaire", "Trilinéaire" };
    choiceNum("Anticrénelage", "Si le jeu ne démarre plus, remets Non.", GFSCR_CONF_FILE, Selected, "multi-sampling samples", aa, aan, 5, 1);
    choiceNum("Taille des textures", 0, GFSCR_CONF_FILE, Selected, "max texture size", tex, texn, 5, 1024);
    choiceNum("Filtrage des textures", "Rend la route nette au loin.", GFSCR_CONF_FILE, Selected, "anisotropic filtering", an, ann, 3, 1);
    choiceNum("Finesse des ombres", 0, GR_PARAM_FILE, GR_SCT_GRAPHIC, GR_ATT_SHADOW_SIZE, sh, shn, 5, 1024);
    DRAW(gfx);

    part("VUES ET RÉTROVISEURS");
    DRAW(views);
    fieldHelp();

    part("SON");
    DRAW(snd);

    part("JEU");
    DRAW(game);
}
