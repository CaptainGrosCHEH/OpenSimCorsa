/***************************************************************************
    file      : pages.cpp
    copyright : (C) 2026 OpenSimRacing
    license   : GNU General Public License, version 2 or later
 ***************************************************************************/

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iomanip>
#include <sstream>

#include <SDL_opengl.h>

#include <car.h>
#include <raceman.h>
#include <robot.h>
#include <playerpref.h>
#include <tgf.h>
#include <tgfclient.h>
#include <cars.h>
#include <drivers.h>
#include <tracks.h>

#include "launcher.h"

// ---------------------------------------------------------------- helpers

static std::map<std::string, Texture> textures;

const Texture &texture(const std::string &file)
{
    std::map<std::string, Texture>::iterator it = textures.find(file);
    if (it != textures.end())
        return it->second;

    Texture t = { 0, 0, 0 };
    unsigned char *data = file.empty() || !GfFileExists(file.c_str()) ? NULL
        : GfTexReadImageFromFile(file.c_str(), 2.0f, &t.w, &t.h);
    if (data)
    {
        glGenTextures(1, &t.id);
        glBindTexture(GL_TEXTURE_2D, t.id);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, t.w, t.h, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
        free(data);
    }
    return textures[file] = t;
}

void texturesFree()
{
    for (std::map<std::string, Texture>::iterator it = textures.begin(); it != textures.end(); ++it)
        if (it->second.id)
            glDeleteTextures(1, &it->second.id);
    textures.clear();
}

void image(const std::string &file, float w, float h)
{
    const Texture &t = texture(file);
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::Dummy(ImVec2(w, h));
    ImDrawList *dl = ImGui::GetWindowDrawList();
    if (!t.id)
    {
        dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h), IM_COL32(35, 35, 38, 255));
        return;
    }
    const float k = std::min(w / t.w, h / t.h), iw = t.w * k, ih = t.h * k;
    const ImVec2 a(p.x + (w - iw) / 2, p.y + (h - ih) / 2);
    // The images are read from bottom to top.
    dl->AddImage((ImTextureID)(intptr_t)t.id, a, ImVec2(a.x + iw, a.y + ih), ImVec2(0, 1), ImVec2(1, 0));
}

void title(const char *text)
{
    ImGui::PushFont(fontTitle);
    ImGui::TextUnformatted(text);
    ImGui::PopFont();
    ImGui::Dummy(ImVec2(0, 4 * ui));
}

void help(const char *text)
{
    ImGui::SameLine(0, 8 * ui);
    ImGui::TextColored(Grey, "(?)");
    ImGui::SetItemTooltip("%s", text);
}

static const float Column = 330;

static void label(const char *text, const char *tip = NULL)
{
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(text);
    if (tip)
        help(tip);
    ImGui::SameLine(Column * ui);
    ImGui::SetNextItemWidth(300 * ui);
}

static void part(const char *text)
{
    ImGui::Dummy(ImVec2(0, 6 * ui));
    ImGui::PushFont(fontBig);
    ImGui::TextColored(Red, "%s", text);
    ImGui::PopFont();
    ImGui::Separator();
}

bool combo(const char *name, int *value, const char *const *items, int n)
{
    return ImGui::Combo(name, value, items, n);
}

static bool slider(const char *text, int *v, int lo, int hi, const char *format, const char *tip = NULL)
{
    ImGui::PushID(text);
    label(text, tip);
    const bool changed = ImGui::SliderInt("##v", v, lo, hi, format, ImGuiSliderFlags_AlwaysClamp);
    ImGui::PopID();
    return changed;
}

/* A card that can be clicked, with a red frame when selected. */
static bool cardBegin(const char *id, ImVec2 size, bool selected)
{
    ImGui::PushID(id);
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const bool clicked = ImGui::InvisibleButton("card", size);
    const bool over = ImGui::IsItemHovered() || ImGui::IsItemFocused();
    ImDrawList *dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(p, ImVec2(p.x + size.x, p.y + size.y), over ? IM_COL32(44, 44, 48, 255) : IM_COL32(28, 28, 31, 255), 2);
    if (selected)
        dl->AddRect(p, ImVec2(p.x + size.x, p.y + size.y), ImGui::GetColorU32(Red), 2, 0, 2.5f * ui);
    ImGui::SetCursorScreenPos(ImVec2(p.x + 14 * ui, p.y + 12 * ui));
    ImGui::BeginGroup();
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + size.x - 28 * ui);
    return clicked;
}

static void cardEnd(ImVec2 size, bool sameLine)
{
    ImGui::PopTextWrapPos();
    ImGui::EndGroup();
    const ImVec2 m = ImGui::GetItemRectMin();
    // Leave the layout as if the card was a single item.
    ImGui::SetCursorScreenPos(ImVec2(m.x - 14 * ui, m.y - 12 * ui));
    ImGui::Dummy(size);
    if (sameLine)
        ImGui::SameLine();
    ImGui::PopID();
}

static const GfCar *selectedCar()
{
    const GfCar *car = GfCars::self()->getCar(race.car);
    if (!car)
    {
        const std::vector<GfCar *> all = GfCars::self()->getCarsInCategory();
        car = GfCars::self()->getCar(Cfg::str(HM_DRV_FILE, "Robots/index/1", ROB_ATTR_CAR, ""));
        if (!car)
            car = all[0];
        race.car = car->getId();
        race.skin.clear();
    }
    return car;
}

static GfTrack *selectedTrack()
{
    GfTrack *track = GfTracks::self()->getTrack(race.track);
    if (!track)
    {
        track = GfTracks::self()->getFirstUsableTrack();
        if (!track)
            track = GfTracks::self()->getTracksInCategory()[0];
        race.track = track->getId();
    }
    return track;
}

static std::vector<GfDriverSkin> skins(const std::string &car)
{
    static std::string last;
    static std::vector<GfDriverSkin> list;
    if (car != last)
    {
        last = car;
        list = GfDrivers::self()->getDriversWithTypeAndCategory("human").empty() ? std::vector<GfDriverSkin>()
            : GfDrivers::self()->getDriversWithTypeAndCategory("human")[0]->getPossibleSkins(car);
    }
    return list;
}

static std::string preview(const std::string &car, const std::string &skin)
{
    const std::vector<GfDriverSkin> s = skins(car);
    for (size_t i = 0; i < s.size(); i++)
        if (s[i].getName() == skin || (skin.empty() && !i))
            return s[i].getCarPreviewFileName();
    return "";
}

static std::string skinName(const std::string &s)
{
    if (s.empty() || s == "standard")
        return "D'origine";
    std::string n = s;
    n[0] = (char)toupper((unsigned char)n[0]);
    return n;
}

// ---------------------------------------------------------------- the lists of conditions

static const char *const Times[] = { "Aube", "Matin", "Midi", "Après-midi", "Crépuscule", "Nuit",
    "Heure actuelle", "Heure réelle du circuit", "Celle du circuit", "Au hasard", "24 h en accéléré" };
static const int TimeSpecs[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 };
static const char *const Clouds[] = { "Ciel dégagé", "Voile léger", "Quelques nuages", "Nombreux nuages",
    "Gros nuages", "Nuages épars", "Très nuageux", "Couvert", "Au hasard" };
static const char *const Rains[] = { "Aucune", "Légère", "Moyenne", "Forte", "Au hasard" };
static const char *const States[] = { "Automatique (selon la pluie)", "Sec", "Humide", "Mouillé", "Inondé",
    "Terre", "Neige", "Verglas" };
static const char *const Seasons[] = { "Printemps", "Été", "Automne", "Hiver", "Actuelle" };
static const char *const Scenarios[] = { "Stable", "La pluie arrive", "Ça se dégage", "Averses", "Instable" };

static std::string weatherText()
{
    if (race.realWeather)
        return "Météo réelle du lieu";
    std::string s = Times[race.time];
    s += std::string(", ") + (race.scenario ? Scenarios[race.scenario] : race.rain ? std::string("pluie : ") + Rains[race.rain] : Clouds[race.clouds]);
    if (race.state)
        s += std::string(", sol : ") + States[race.state];
    return s;
}

// ---------------------------------------------------------------- pages

static void lengthOptions()
{
    label("Durée de la course");
    int t = race.timed ? 1 : 0;
    static const char *const kinds[] = { "En nombre de tours", "Au temps (endurance)" };
    if (combo("##timed", &t, kinds, 2))
        race.timed = t != 0;
    if (race.timed)
    {
        slider("Temps de course", &race.minutes, 1, 1440, "%d min",
               "Ctrl + clic pour taper une valeur. La course finit au passage de la ligne après la fin du temps.");
        ImGui::SameLine();
        static const int quick[] = { 20, 60, 180, 360, 1440 };
        static const char *const names[] = { "20 min", "1 h", "3 h", "6 h", "24 h" };
        for (int i = 0; i < 5; i++)
        {
            if (i)
                ImGui::SameLine(0, 5 * ui);
            if (ImGui::Button(names[i]))
                race.minutes = quick[i];
        }
    }
    else
        slider("Nombre de tours", &race.laps, 1, 100, "%d", "Ctrl + clic pour taper une valeur.");
}

void pageDrive()
{
    static const struct { const char *name, *text; } modes[] =
    {
        { "PARTIE RAPIDE", "Une course, tout de suite." },
        { "WEEK-END", "Essais, qualifications, course." },
        { "ESSAIS LIBRES", "Rouler et régler la voiture." },
        { "RALLYE", "Une spéciale chronométrée." }
    };

    title("Course");
    const float gap = ImGui::GetStyle().ItemSpacing.x;
    const float w = (ImGui::GetContentRegionAvail().x - 3 * gap) / 4;
    const ImVec2 size(w, 92 * ui);
    const Stage &stage = stageOf(selectedTrack());
    if (stage.only && race.mode != Race::Network)
        race.mode = Race::Rally;
    for (int i = 0; i < 4; i++)
    {
        const bool refused = stage.only && i != Race::Rally;
        ImGui::BeginDisabled(refused);
        if (cardBegin(modes[i].name, size, race.mode == i))
            race.mode = i;
        ImGui::PushFont(fontBig);
        ImGui::TextUnformatted(modes[i].name);
        ImGui::PopFont();
        ImGui::TextColored(Grey, "%s", modes[i].text);
        cardEnd(size, i < 3);
        ImGui::EndDisabled();
    }
    if (stage.only)
        ImGui::TextColored(Grey, "%s est une route ouverte, d'un point à un autre : mode Rallye seulement.", selectedTrack()->getName().c_str());
    if (race.mode == Race::Network)
        ImGui::TextColored(Grey, "Partie en réseau : choisie dans la page Réseau.");

    // What is going to be driven
    const GfCar *car = selectedCar();
    GfTrack *track = selectedTrack();
    const float w3 = (ImGui::GetContentRegionAvail().x - 2 * gap) / 3;
    const ImVec2 big(w3, 250 * ui);
    ImGui::Dummy(ImVec2(0, 4 * ui));
    if (cardBegin("car", big, false))
        page = PgCar;
    image(preview(car->getId(), race.skin), w3 - 28 * ui, 150 * ui);
    ImGui::PushFont(fontBig);
    ImGui::TextUnformatted(car->getName().c_str());
    ImGui::PopFont();
    ImGui::TextColored(Grey, "%s", car->getCategoryName().c_str());
    cardEnd(big, true);

    if (cardBegin("track", big, false))
        page = PgTrack;
    image(track->getOutlineFile(), w3 - 28 * ui, 150 * ui);
    ImGui::PushFont(fontBig);
    ImGui::TextUnformatted(track->getName().c_str());
    ImGui::PopFont();
    ImGui::TextColored(Grey, "%s", weatherText().c_str());
    cardEnd(big, true);

    if (cardBegin("opp", big, false))
        page = PgOpponents;
    ImGui::PushFont(fontTitle);
    const int opponents = opponentsOn(track);
    ImGui::Text("%d", opponents);
    ImGui::PopFont();
    ImGui::PushFont(fontBig);
    ImGui::TextUnformatted(opponents > 1 ? "adversaires" : "adversaire");
    ImGui::PopFont();
    if (opponents)
        ImGui::TextColored(Grey, "Niveau %d %%", race.level);
    cardEnd(big, false);

    part("DÉROULEMENT");
    if (race.mode == Race::Weekend)
    {
        ImGui::Checkbox("Essais libres", &race.practice.on);
        ImGui::SameLine(Column * ui);
        ImGui::SetNextItemWidth(300 * ui);
        ImGui::BeginDisabled(!race.practice.on);
        ImGui::SliderInt("##practice", &race.practice.minutes, 1, 60, "%d min", ImGuiSliderFlags_AlwaysClamp);
        ImGui::EndDisabled();
        ImGui::Checkbox("Qualifications", &race.qualif.on);
        ImGui::SameLine(Column * ui);
        ImGui::SetNextItemWidth(300 * ui);
        ImGui::BeginDisabled(!race.qualif.on);
        ImGui::SliderInt("##qualif", &race.qualif.minutes, 1, 60, "%d min", ImGuiSliderFlags_AlwaysClamp);
        ImGui::EndDisabled();
        if (race.qualif.on)
            ImGui::TextColored(Grey, "La grille de départ est l'ordre des qualifications.");
        lengthOptions();
    }
    else if (race.mode == Race::Practice)
        slider("Durée des essais", &race.practice.minutes, 1, 180, "%d min");
    else if (race.mode == Race::Rally)
    {
        const float len = track->getLength();
        if (stage.given)
            ImGui::TextColored(Grey, "Spéciale de %.2f km : le circuit fixe son départ et son arrivée.", (stage.finish - stage.start) / 1000);
        else
        {
        slider("Départ de la spéciale", &race.stageStart, 0, 95 - race.stageLength > 0 ? 95 - race.stageLength : 0, "%d %% du tracé");
        slider("Longueur", &race.stageLength, 5, 95, "%d %% du tracé");
        if (race.stageStart + race.stageLength > 98)
            race.stageStart = 98 - race.stageLength > 0 ? 98 - race.stageLength : 0;
        ImGui::TextColored(Grey, "Spéciale de %.1f km, départ et arrivée séparés.", len * race.stageLength / 100000.0f);
        }
        slider("Départs espacés de", &race.interval, 0, 120, "%d s", "0 : tout le monde part ensemble.\nSinon tu pars en premier, et le temps passe plus vite après ton arrivée.");
        ImGui::TextColored(Grey, "Le sol se choisit dans la page Circuit et météo : terre, neige, verglas...");
    }
    else
        lengthOptions();

    part("RÈGLES");
    slider("Dégâts", &race.damage, 0, 200, "%d %%");
    slider("Consommation d'essence", &race.fuel, 0, 500, "%d %%", "Plus de 100 % : pour voir des ravitaillements même en course courte.");
    slider("Usure des pneus", &race.tyres, 0, 500, "%d %%", "0 : pneus toujours neufs et à bonne température.");
    if (race.mode != Race::Rally)
    {
        if (race.mode != Race::Practice && race.mode != Race::Network)
        {
            static const char *const Starts[] = { "Arrêté, cinq feux rouges", "Lancé, après un tour de formation", "Arrêté, compte à rebours" };
            label("Départ");
            combo("##startType", &race.startType, Starts, 3);
            if (race.startType == 0)
                ImGui::TextColored(Grey, "Les feux s'éteignent après un délai au hasard. Départ volé : +5 s.");
            else if (race.startType == 1)
                ImGui::TextColored(Grey, "Suis la voiture devant toi jusqu'au feu vert. On ne double qu'après la ligne.");
        }
        ImGui::Checkbox("Drapeaux", &race.flags);
        ImGui::Checkbox("Limites de piste : 3 avertissements, puis +5 s à chaque fois", &race.cutPenalty);
        ImGui::Checkbox("Tour non compté hors des limites de piste", &race.cutInvalid);
        ImGui::Checkbox("Tour non compté quand on touche un mur", &race.wallInvalid);
    }
}

// ---------------------------------------------------------------- car and setup

namespace
{
struct SetupItem
{
    std::string type, section, param, unit, label;
    int page, precision;
    float def, min, max;
    std::string sdef;
    std::vector<std::string> in;
};
struct Setup
{
    std::string car;
    std::vector<SetupItem> items;
} setup;

void setupLoad(const std::string &car)
{
    if (setup.car == car)
        return;
    setup.car = car;
    setup.items.clear();

    void *items = GfParmReadFile("data/menu/carsetupmenuitems.xml", GFPARM_RMODE_STD);
    const std::string file = GfCars::self()->getCar(car)->getDescriptorFileName();
    void *h = GfParmReadFile(file, GFPARM_RMODE_REREAD);
    void *cat = h ? GfParmReadFileBoth(std::string("cars/categories/") + GfParmGetStr(h, SECT_CAR, PRM_CATEGORY, "")
                                       + PARAMEXT, GFPARM_RMODE_REREAD) : NULL;
    if (!items || !h)
        return;
    if (cat)
        h = GfParmMergeHandles(cat, h, GFPARM_MMODE_SRC | GFPARM_MMODE_DST | GFPARM_MMODE_RELSRC | GFPARM_MMODE_RELDST);

    const std::vector<std::string> names = GfParmListGetSectionNamesList(items);
    for (size_t i = 0; i < names.size(); i++)
    {
        const char *s = names[i].c_str();
        SetupItem it;
        it.type = GfParmGetStr(items, s, "type", "");
        it.section = GfParmGetStr(items, s, "section", "");
        it.param = GfParmGetStr(items, s, "param", "");
        it.unit = GfParmGetStr(items, s, "unit", "");
        it.label = GfParmGetStr(items, s, "label-fra", GfParmGetStr(items, s, "label", s));
        it.page = (int)GfParmGetNum(items, s, "page", NULL, 0);
        it.precision = (int)GfParmGetNum(items, s, "precision", NULL, 0);
        it.def = it.min = it.max = 0;
        if (it.section == SECT_TIRESET)
            continue; // has its own control
        if (it.type == "edit")
        {
            if (GfParmGetNumWithLimits(h, it.section.c_str(), it.param.c_str(), it.unit.c_str(), &it.def, &it.min, &it.max)
                || it.min == it.max)
                continue;
        }
        else
        {
            it.sdef = GfParmGetStr(h, it.section.c_str(), it.param.c_str(), "");
            it.in = GfParmGetStrIn(h, it.section.c_str(), it.param.c_str());
            if (it.in.size() < 2)
                continue;
        }
        setup.items.push_back(it);
    }
    GfParmReleaseHandle(h);
    GfParmReleaseHandle(items);
}

const char *french(const std::string &v)
{
    static const char *const t[][2] = { {"SPOOL", "Bloqué"}, {"FREE", "Libre"}, {"LIMITED SLIP", "À glissement limité"},
        {"VISCOUS COUPLER", "Viscocoupleur"}, {"ELECTRONIC LSD", "Piloté"}, {"NONE", "Aucun"},
        {"1.5 WAY LSD", "1,5 voie"}, {"RATCHET", "À crabots"}, {0, 0} };
    for (int i = 0; t[i][0]; i++)
        if (v == t[i][0])
            return t[i][1];
    return v.c_str();
}

void setupPage()
{
    static const char *const tyres[] = { "Automatique (selon le sol)", "Tendre", "Medium", "Dur", "Intermédiaire",
        "Pluie", "Terre", "Neige" };
    const std::string file = "drivers/human/cars/" + race.car + "/" + race.track + PARAMEXT;
    setupLoad(race.car);

    ImGui::TextColored(Grey, "Réglages pour ce circuit. Les valeurs en rouge sont différentes de l'origine.");
    ImGui::SameLine();
    if (ImGui::Button("Tout remettre d'origine"))
    {
        GfParmClean(Cfg::open(file));
        Cfg::setNum(file, SECT_TIRESET, PRM_COMPOUNDS_SET, NULL, 0);
    }

    int tyre = (int)Cfg::num(file, SECT_TIRESET, PRM_COMPOUNDS_SET, NULL, 0);
    label("Pneus", "Un mauvais choix se paye : tendre = vite usé, dur = long à chauffer.");
    if (combo("##tyre", &tyre, tyres, 8))
        Cfg::setNum(file, SECT_TIRESET, PRM_COMPOUNDS_SET, NULL, (float)tyre);

    bool fuel = !GfParmExistsParam(Cfg::open(file), SECT_CAR, PRM_FUEL);
    label("Essence au départ calculée", "Selon la durée de la course et les arrêts prévus.");
    if (ImGui::Checkbox("##fuel", &fuel))
    {
        Cfg::setNum(file, SECT_CAR, PRM_FUEL, "l", 40);
        if (fuel)
            GfParmRemove(Cfg::open(file), SECT_CAR, PRM_FUEL);
    }

    if (!ImGui::BeginTabBar("setup", ImGuiTabBarFlags_FittingPolicyScroll))
        return;
    static const struct { const char *name; const char *sections[8]; } tabs[] =
    {
        { "Général", { "Car", "Brake System", "Steer", "Front Wing", "Rear Wing", "Front Anti-Roll Bar", "Rear Anti-Roll Bar", 0 } },
        { "Boîte", { "Gearbox/", 0 } },
        { "Différentiels", { "Front Differential", "Rear Differential", "Central Differential", 0 } },
        { "Roues", { "Front Right Wheel", "Front Left Wheel", "Rear Right Wheel", "Rear Left Wheel", 0 } },
        { "Suspensions avant", { "Front Right Suspension", "Front Left Suspension", 0 } },
        { "Suspensions arrière", { "Rear Right Suspension", "Rear Left Suspension", 0 } }
    };
    for (size_t t = 0; t < sizeof(tabs) / sizeof(tabs[0]); t++)
    {
        bool any = false;
        for (size_t i = 0; i < setup.items.size() && !any; i++)
            for (const char *const *s = tabs[t].sections; *s; s++)
                any = any || !setup.items[i].section.compare(0, strlen(*s), *s);
        if (!any || !ImGui::BeginTabItem(tabs[t].name))
            continue;
        ImGui::BeginChild("items", ImVec2(0, 0));
        for (const char *const *s = tabs[t].sections; *s; s++)
            for (size_t i = 0; i < setup.items.size(); i++)
            {
                const SetupItem &it = setup.items[i];
                if (it.section.compare(0, strlen(*s), *s) || (fuel && it.param == PRM_FUEL))
                    continue;
                ImGui::PushID((int)i);
                if (it.type == "edit")
                {
                    float v = Cfg::num(file, it.section, it.param.c_str(), it.unit.c_str(), it.def);
                    const bool changed = fabs(v - it.def) > 1e-4 * std::max(1.0, (double)fabs(it.def));
                    const std::string text = it.label + (it.unit.empty() ? "" : " (" + it.unit + ")");
                    ImGui::AlignTextToFramePadding();
                    ImGui::TextColored(changed ? Red : Light, "%s", text.c_str());
                    ImGui::SameLine(400 * ui);
                    ImGui::SetNextItemWidth(260 * ui);
                    char format[8];
                    snprintf(format, sizeof(format), "%%.%df", std::min(6, std::max(0, it.precision)));
                    if (ImGui::SliderFloat("##v", &v, it.min, it.max, format, ImGuiSliderFlags_AlwaysClamp))
                    {
                        GfParmSetNum(Cfg::open(file), it.section.c_str(), it.param.c_str(), it.unit.c_str(), v, it.min, it.max);
                        Cfg::setNum(file, it.section, it.param.c_str(), it.unit.c_str(), v);
                    }
                    ImGui::SameLine();
                    ImGui::BeginDisabled(!changed);
                    if (ImGui::Button("Origine"))
                        Cfg::setNum(file, it.section, it.param.c_str(), it.unit.c_str(), it.def);
                    ImGui::EndDisabled();
                }
                else
                {
                    const std::string v = Cfg::str(file, it.section, it.param.c_str(), it.sdef.c_str());
                    ImGui::AlignTextToFramePadding();
                    ImGui::TextColored(v != it.sdef ? Red : Light, "%s", it.label.c_str());
                    ImGui::SameLine(400 * ui);
                    ImGui::SetNextItemWidth(260 * ui);
                    if (ImGui::BeginCombo("##v", french(v)))
                    {
                        for (size_t k = 0; k < it.in.size(); k++)
                            if (ImGui::Selectable(french(it.in[k]), it.in[k] == v))
                            {
                                GfParmSetStrAndIn(Cfg::open(file), it.section.c_str(), it.param.c_str(), it.in[k].c_str(), it.in);
                                Cfg::setStr(file, it.section, it.param.c_str(), it.in[k]);
                            }
                        ImGui::EndCombo();
                    }
                }
                ImGui::PopID();
            }
        ImGui::EndChild();
        ImGui::EndTabItem();
    }
    ImGui::EndTabBar();
}
}

void pageCar()
{
    static int tab = 0;
    const GfCar *car = selectedCar();

    title("Voiture");
    if (ImGui::BeginTabBar("car"))
    {
        if (ImGui::BeginTabItem("Choix"))
        {
            tab = 0;
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Réglages"))
        {
            tab = 1;
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
    if (tab == 1)
    {
        setupPage();
        return;
    }

    ImGui::BeginChild("list", ImVec2(300 * ui, 0), ImGuiChildFlags_AlwaysUseWindowPadding);
    const std::vector<std::string> &cats = GfCars::self()->getCategoryIds();
    for (size_t c = 0; c < cats.size(); c++)
    {
        const std::vector<GfCar *> cars = GfCars::self()->getCarsInCategory(cats[c]);
        ImGui::TextColored(Red, "%s", cars.empty() ? cats[c].c_str() : cars[0]->getCategoryName().c_str());
        for (size_t i = 0; i < cars.size(); i++)
            if (ImGui::Selectable((cars[i]->getName() + "##" + cars[i]->getId()).c_str(), cars[i] == car))
            {
                race.car = cars[i]->getId();
                race.skin.clear();
                car = cars[i];
            }
    }
    ImGui::EndChild();
    ImGui::SameLine();
    ImGui::BeginChild("detail", ImVec2(0, 0));
    image(preview(car->getId(), race.skin), ImGui::GetContentRegionAvail().x, 330 * ui);
    ImGui::PushFont(fontTitle);
    ImGui::TextUnformatted(car->getName().c_str());
    ImGui::PopFont();

    const std::vector<GfDriverSkin> s = skins(car->getId());
    if (s.size() > 1)
    {
        label("Peinture");
        if (ImGui::BeginCombo("##skin", skinName(race.skin).c_str()))
        {
            for (size_t i = 0; i < s.size(); i++)
                if (ImGui::Selectable(skinName(s[i].getName()).c_str(), s[i].getName() == race.skin))
                    race.skin = s[i].getName();
            ImGui::EndCombo();
        }
    }

    static const char *const drives[] = { "Propulsion", "Traction", "Quatre roues motrices" };
    if (ImGui::BeginTable("spec", 2, ImGuiTableFlags_RowBg))
    {
        const struct { const char *name; std::string v; } rows[] =
        {
            { "Puissance", std::to_string((int)(car->getMaxPower() / 735.5f + 0.5f)) + " ch à "
                + std::to_string((int)(car->getMaxPowerSpeed() * 30 / M_PI / 100 + 0.5) * 100) + " tr/min" },
            { "Couple", std::to_string((int)(car->getMaxTorque() + 0.5f)) + " Nm" },
            { "Masse", std::to_string((int)(car->getMass() + 0.5f)) + " kg" },
            { "Vitesse maximale", std::to_string((int)(car->getTopSpeed() * 3.6f + 0.5f)) + " km/h (théorique)" },
            { "Transmission", drives[std::max(0, std::min(2, (int)car->getDriveTrain()))] },
            { "Boîte", std::to_string(car->getGearsCount()) + " rapports" },
            { "Catégorie", car->getCategoryName() }
        };
        for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); i++)
        {
            ImGui::TableNextColumn();
            ImGui::TextColored(Grey, "%s", rows[i].name);
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(rows[i].v.c_str());
        }
        ImGui::EndTable();
    }
    ImGui::EndChild();
}

// ---------------------------------------------------------------- track

void pageTrack()
{
    GfTrack *track = selectedTrack();

    title("Circuit et météo");
    ImGui::BeginChild("list", ImVec2(260 * ui, 300 * ui), ImGuiChildFlags_AlwaysUseWindowPadding);
    const std::vector<std::string> &cats = GfTracks::self()->getCategoryIds();
    for (size_t c = 0; c < cats.size(); c++)
    {
        const std::vector<GfTrack *> tracks = GfTracks::self()->getTracksInCategory(cats[c]);
        ImGui::TextColored(Red, "%s", cats[c].c_str());
        for (size_t i = 0; i < tracks.size(); i++)
            if (ImGui::Selectable((tracks[i]->getName() + "##" + tracks[i]->getId()).c_str(), tracks[i] == track))
            {
                race.track = tracks[i]->getId();
                track = tracks[i];
                if (stageOf(track).only && race.mode != Race::Network)
                    race.mode = Race::Rally;
            }
    }
    ImGui::EndChild();
    ImGui::SameLine();
    ImGui::BeginGroup();
    const float w = ImGui::GetContentRegionAvail().x;
    image(track->getPreviewFile(), w * 0.62f, 210 * ui);
    ImGui::SameLine();
    image(track->getOutlineFile(), w * 0.38f - 12 * ui, 210 * ui);
    ImGui::PushFont(fontBig);
    ImGui::TextUnformatted(track->getName().c_str());
    ImGui::PopFont();
    ImGui::TextColored(Grey, "%.3f km, %d emplacements de stand", track->getLength() / 1000, track->getMaxNumOfPitSlots());
    ImGui::PushTextWrapPos(0);
    ImGui::TextColored(Grey, "%s", track->getDescription().c_str());
    ImGui::PopTextWrapPos();
    ImGui::EndGroup();

    part("SOL ET CIEL");
    label("État du sol", "Terre, neige et verglas recouvrent tout le circuit.");
    combo("##state", &race.state, States, 8);
    label("Moment de la journée");
    combo("##time", &race.time, Times, 11);
    label("Saison");
    combo("##season", &race.season, Seasons, 5);

    part("MÉTÉO");
    ImGui::Checkbox("Météo réelle du lieu", &race.realWeather);
    help("Télécharge les relevés de la station la plus proche. Il faut internet ;\nsans réponse, la météo est tirée du climat du lieu.");
    if (!race.realWeather)
    {
        label("Évolution", "Stable : la même du début à la fin.\nLes autres changent pendant la séance : la piste se mouille, puis une trajectoire sèche sous les roues.");
        combo("##scenario", &race.scenario, Scenarios, 5);
        label(race.scenario ? "Force des averses" : "Pluie");
        if (race.scenario && (race.rain == 0 || race.rain == 4))
            race.rain = 2;
        if (race.scenario)
        {
            int k = race.rain - 1;
            if (combo("##rain", &k, Rains + 1, 3))
                race.rain = k + 1;
        }
        else
            combo("##rain", &race.rain, Rains, 5);
        static const char *const When[] = { "", "Départ au sec, puis la pluie s'installe.", "Départ sous la pluie, puis elle s'arrête.",
            "Première averse dans la minute et demie, ou dès le départ. Les autres suivent toutes les 3 à 15 minutes, selon la durée.",
            "La pluie va et vient sans prévenir. Elle peut arriver dans la minute, ou dès le départ." };
        if (race.scenario)
        {
            ImGui::PushTextWrapPos(0.0f);
            ImGui::TextColored(Grey, "%s", When[race.scenario]);
            ImGui::PopTextWrapPos();
        }
        if (race.scenario == 1 || race.scenario == 2)
            slider("Change vers", &race.changeAt, 0, 100, "%d %% de la séance");
        if (!race.scenario)
        {
            label("Nuages");
            combo("##clouds", &race.clouds, Clouds, 9);
        }
    }
}

// ---------------------------------------------------------------- opponents

void pageOpponents()
{
    static const char *const grids[] = { "Dernier", "Premier", "Au milieu", "Au hasard" };
    const std::vector<std::string> &types = GfDrivers::self()->getTypes();

    title("Adversaires");
    slider("Nombre", &race.opponents, 0, 39, "%d");
    const int pits = selectedTrack()->getMaxNumOfPitSlots();
    if (opponentsOn(selectedTrack()) < race.opponents)
        ImGui::TextColored(Red, "Route étroite : %d voitures au plus, la tienne comprise. Il y aura donc %d adversaires.",
                           stageOf(selectedTrack()).maxCars, opponentsOn(selectedTrack()));
    else if (pits > 0 && !stageOf(selectedTrack()).only && race.opponents + 1 > pits)
        ImGui::TextColored(Red, "Ce circuit n'a que %d emplacements de stand : certains n'auront pas le leur.", pits);

    part("NIVEAU");
    slider("Difficulté", &race.level, 70, 100, "%d %%", "Vitesse visée par les pilotes : 100 %% = tout ce que la voiture peut faire.");
    ImGui::SameLine();
    static const struct { const char *name; int level; } presets[] =
        { {"Facile", 78}, {"Moyen", 86}, {"Dur", 93}, {"Pro", 100} };
    for (int i = 0; i < 4; i++)
    {
        if (i)
            ImGui::SameLine(0, 5 * ui);
        if (ImGui::Button(presets[i].name))
            race.level = presets[i].level;
    }
    slider("Écart de niveau", &race.spread, 0, 15, "%d %%", "Différence entre le plus rapide et le plus lent.");
    slider("Agressivité", &race.aggression, 0, 100, "%d %%", "Prise en compte par Shadow, Simplix et USR.");
    label("Ta place au départ", "En week-end, les qualifications décident.");
    combo("##grid", &race.grid, grids, 4);

    part("TYPE DE PILOTES");
    if (race.robots.empty())
    {
        race.robots.push_back("shadow");
        race.robots.push_back("simplix");
    }
    for (int i = 0; i < NbRobots; i++)
    {
        if (std::find(types.begin(), types.end(), Robots[i].module) == types.end())
            continue;
        std::vector<std::string>::iterator it = std::find(race.robots.begin(), race.robots.end(), Robots[i].module);
        bool on = it != race.robots.end();
        if (ImGui::Checkbox(Robots[i].name, &on))
        {
            if (on)
                race.robots.push_back(Robots[i].module);
            else if (race.robots.size() > 1)
                race.robots.erase(it);
        }
        ImGui::SameLine(200 * ui);
        ImGui::TextColored(Grey, "%s", Robots[i].help);
    }

    part("CATÉGORIES");
    const std::vector<std::string> &cats = GfCars::self()->getCategoryIds();
    const std::string own = selectedCar()->getCategoryId();
    int total = 0;
    for (std::map<std::string, int>::iterator it = race.classes.begin(); it != race.classes.end(); ++it)
        total += it->second;
    ImGui::PushTextWrapPos(0);
    ImGui::TextColored(Grey, "Coche plusieurs catégories pour une course multi-catégories : chacune a son classement. "
                       "Rien de coché : la même que ta voiture (%s).", selectedCar()->getCategoryName().c_str());
    ImGui::PopTextWrapPos();
    for (size_t c = 0; c < cats.size(); c++)
    {
        const std::vector<GfCar *> cars = GfCars::self()->getCarsInCategory(cats[c]);
        if (cars.empty())
            continue;
        ImGui::PushID((int)c);
        int &share = race.classes[cats[c]];
        bool on = share > 0;
        if (ImGui::Checkbox(cars[0]->getCategoryName().c_str(), &on))
            share = on ? 50 : 0;
        ImGui::SameLine(Column * ui);
        if (on)
        {
            ImGui::SetNextItemWidth(300 * ui);
            ImGui::SliderInt("##share", &share, 1, 100, "part %d", ImGuiSliderFlags_AlwaysClamp);
            if (total > 0)
            {
                ImGui::SameLine();
                ImGui::TextColored(Grey, "environ %d", (int)(race.opponents * share / (float)total + 0.5f));
            }
        }
        else
            ImGui::TextColored(Grey, "%d voiture%s", (int)cars.size(), cars.size() > 1 ? "s" : "");
        ImGui::PopID();
    }
}

// ---------------------------------------------------------------- network

void pageNetwork()
{
    title("Réseau");
    ImGui::PushTextWrapPos(0);
    ImGui::TextColored(Grey, "Une course en réseau local. Tout le monde doit avoir la même version, les mêmes voitures "
                       "et les mêmes circuits.");
    ImGui::PopTextWrapPos();

    bool on = race.mode == Race::Network;
    if (ImGui::Checkbox("Jouer en réseau", &on))
        race.mode = on ? Race::Network : Race::Quick;
    ImGui::BeginDisabled(!on);
    int host = race.host ? 0 : 1;
    ImGui::RadioButton("Héberger la partie", &host, 0);
    ImGui::SameLine();
    ImGui::RadioButton("Rejoindre une partie", &host, 1);
    race.host = host == 0;

    label("Port");
    ImGui::InputInt("##port", &race.port);
    race.port = std::max(1024, std::min(65534, race.port));
    if (race.host)
    {
        ImGui::PushTextWrapPos(0);
        ImGui::TextUnformatted("Le circuit, la météo et la durée sont ceux des autres pages. Il n'y a pas de pilotes "
                               "de l'ordinateur en réseau. "
                               "Donne ton adresse aux autres joueurs, et autorise le jeu dans le pare-feu "
                               "quand Windows le demande.");
        ImGui::PopTextWrapPos();
        lengthOptions();
    }
    else
    {
        char buf[64];
        snprintf(buf, sizeof(buf), "%s", race.address.c_str());
        label("Adresse de celui qui héberge", "Par exemple 192.168.1.20");
        if (ImGui::InputText("##address", buf, sizeof(buf), ImGuiInputTextFlags_CharsNoBlank))
            race.address = buf;
    }
    ImGui::EndDisabled();
}

// ---------------------------------------------------------------- results

static std::vector<std::string> results;
static ResultFile result;
static int resultSession = 0;

static void resultShow(const std::string &name)
{
    if (!resultRead(name, result))
        result = ResultFile();
    result.file = name;
    resultSession = result.sessions.empty() ? 0 : (int)result.sessions.size() - 1;
}

void resultsLatest()
{
    const std::string before = results.empty() ? "" : results[0];
    results = resultList();
    if (!results.empty() && results[0] != before)
    {
        resultShow(results[0]);
        if (!result.sessions.empty())
            page = PgResults;
    }
}

void pageResults()
{
    title("Résultats");
    if (ImGui::IsWindowAppearing() || (results.empty() && ImGui::GetFrameCount() % 60 == 0))
        results = resultList();
    if (results.empty())
        results = resultList();
    if (results.empty())
    {
        ImGui::TextColored(Grey, "Aucune course terminée pour l'instant.");
        return;
    }
    if (result.file.empty())
        resultShow(results[0]);

    ImGui::BeginChild("list", ImVec2(250 * ui, 0), ImGuiChildFlags_AlwaysUseWindowPadding);
    for (size_t i = 0; i < results.size(); i++)
    {
        // results-2026-12-30-23-24.xml
        const size_t p = results[i].find("results-");
        std::string name = results[i];
        if (p != std::string::npos && results[i].size() >= p + 24)
        {
            const std::string d = results[i].substr(p + 8);
            name = d.substr(8, 2) + "/" + d.substr(5, 2) + "/" + d.substr(0, 4) + "  " + d.substr(11, 2) + " h " + d.substr(14, 2);
        }
        if (ImGui::Selectable((name + "##" + results[i]).c_str(), results[i] == result.file))
            resultShow(results[i]);
    }
    ImGui::EndChild();
    ImGui::SameLine();
    ImGui::BeginChild("detail", ImVec2(0, 0));
    if (result.sessions.empty())
        ImGui::TextColored(Grey, "Pas de classement : la course n'est pas allée au bout.");
    else
    {
        ImGui::PushFont(fontBig);
        ImGui::TextUnformatted(result.track.c_str());
        ImGui::PopFont();
        for (size_t i = 0; i < result.sessions.size(); i++)
        {
            if (i)
                ImGui::SameLine();
            ImGui::PushStyleColor(ImGuiCol_Button, (int)i == resultSession ? Red : ImGui::GetStyle().Colors[ImGuiCol_Button]);
            // Names are plain ASCII in the files, since the game writes them on its own screens too.
            const std::string &name = result.sessions[i].name;
            if (ImGui::Button(name == "Speciale" ? "Spéciale" : name == "Online Race" ? "Course en réseau" : name.c_str()))
                resultSession = (int)i;
            ImGui::PopStyleColor();
        }
        const ResultSession &s = result.sessions[resultSession];
        bool classes = false;
        double best = 0;
        for (size_t i = 0; i < s.lines.size(); i++)
        {
            classes = classes || s.lines[i].category != s.lines[0].category;
            if (s.lines[i].bestLap > 0 && (best <= 0 || s.lines[i].bestLap < best))
                best = s.lines[i].bestLap;
        }
        if (ImGui::BeginTable("res", classes ? 8 : 7, ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY | ImGuiTableFlags_SizingStretchProp))
        {
            ImGui::TableSetupScrollFreeze(0, 1);
            ImGui::TableSetupColumn("");
            ImGui::TableSetupColumn("Pilote");
            if (classes)
                ImGui::TableSetupColumn("Catégorie");
            ImGui::TableSetupColumn("Voiture");
            ImGui::TableSetupColumn("Tours");
            ImGui::TableSetupColumn("Temps");
            ImGui::TableSetupColumn("Meilleur tour");
            ImGui::TableSetupColumn("Dégâts");
            ImGui::TableHeadersRow();
            for (size_t i = 0; i < s.lines.size(); i++)
            {
                const ResultLine &l = s.lines[i];
                const bool human = l.module == "human" || l.module == "networkhuman";
                ImGui::PushStyleColor(ImGuiCol_Text, human ? ImVec4(1, 0.4f, 0.42f, 1) : Light);
                ImGui::TableNextColumn();
                ImGui::Text("%d", l.pos);
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(l.name.c_str());
                if (classes)
                {
                    ImGui::TableNextColumn();
                    ImGui::Text("%d. %s", l.classPos, l.category.c_str());
                }
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(l.car.c_str());
                ImGui::TableNextColumn();
                ImGui::Text("%d", l.laps);
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(l.time.c_str());
                ImGui::TableNextColumn();
                ImGui::TextColored(l.bestLap > 0 && l.bestLap == best ? ImVec4(0.75f, 0.45f, 1, 1) : human ? ImVec4(1, 0.4f, 0.42f, 1) : Light,
                                   "%s", l.best.c_str());
                ImGui::TableNextColumn();
                ImGui::Text("%d", l.damage);
                ImGui::PopStyleColor();
            }
            ImGui::EndTable();
        }
    }
    ImGui::EndChild();
}

// ---------------------------------------------------------------- profiles

void pageProfiles()
{
    static char name[40] = "";
    static std::string asked;
    const std::string dir = "profiles/";

    title("Profils");
    ImGui::PushTextWrapPos(0);
    ImGui::TextColored(Grey, "Un profil garde tout le choix de course : voiture, circuit, météo, adversaires, durée et règles. "
                       "Le volant et l'affichage n'en font pas partie.");
    ImGui::PopTextWrapPos();

    ImGui::SetNextItemWidth(300 * ui);
    ImGui::InputTextWithHint("##name", "Nom du profil", name, sizeof(name));
    ImGui::SameLine();
    std::string clean;
    for (const char *c = name; *c; c++)
        clean += strchr("/\\:*?\"<>|%", *c) || (unsigned char)*c < 32 ? '_' : *c;
    while (!clean.empty() && (clean[clean.size() - 1] == ' ' || clean[clean.size() - 1] == '.'))
        clean.erase(clean.size() - 1);
    ImGui::BeginDisabled(clean.empty());
    if (ImGui::Button("Enregistrer la course actuelle"))
    {
        GfDirCreate((std::string(GfLocalDir()) + dir).c_str());
        race.save(dir + clean + PARAMEXT);
        notice = std::string("Profil enregistré : ") + clean;
        noticeBad = false;
        name[0] = 0;
    }
    ImGui::EndDisabled();
    ImGui::Dummy(ImVec2(0, 6 * ui));

    const std::vector<std::string> files = listDir(std::string(GfLocalDir()) + dir, false);
    for (size_t i = 0; i < files.size(); i++)
    {
        if (files[i].size() <= 4 || files[i].substr(files[i].size() - 4) != PARAMEXT)
            continue;
        const std::string id = files[i].substr(0, files[i].size() - 4);
        ImGui::PushID((int)i);
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(id.c_str());
        ImGui::SameLine(Column * ui);
        if (ImGui::Button("Charger"))
        {
            race.load(dir + files[i]);
            notice = std::string("Profil chargé : ") + id;
            noticeBad = false;
            page = PgDrive;
        }
        ImGui::SameLine();
        if (asked == id)
        {
            if (ImGui::Button("Confirmer la suppression"))
            {
                remove((std::string(GfLocalDir()) + dir + files[i]).c_str());
                asked.clear();
            }
            ImGui::SameLine();
            if (ImGui::Button("Garder"))
                asked.clear();
        }
        else if (ImGui::Button("Supprimer"))
            asked = id;
        ImGui::PopID();
    }
}

// ---------------------------------------------------------------- content

void pageContent()
{
    title("Contenu");
    ImGui::PushTextWrapPos(0);
    ImGui::TextUnformatted("Fais glisser ici un fichier .zip ou un dossier qui contient des voitures ou des circuits : "
                           "ils sont reconnus et installés tout seuls. Les archives de Speed Dreams et de TORCS "
                           "au format .zip conviennent, si la catégorie de la voiture existe dans le jeu.");
    ImGui::PopTextWrapPos();
    if (ImGui::Button("Ouvrir le dossier du contenu ajouté"))
        openFolder(GfLocalDir());
    ImGui::SameLine();
    if (ImGui::Button("Relire les voitures et circuits"))
        dataReload();

    static char given[1024];
    ImGui::SetNextItemWidth(560);
    ImGui::InputTextWithHint("##path", "Ou colle ici le chemin du .zip ou du dossier", given, sizeof(given));
    ImGui::SameLine();
    if (ImGui::Button("Installer") && given[0])
    {
        // Windows copies a path between quotes.
        std::string p = given;
        if (p.size() > 2 && p[0] == '"' && p[p.size() - 1] == '"')
            p = p.substr(1, p.size() - 2);
        contentDrop(p.c_str());
        given[0] = 0;
    }

    part("INSTALLÉ");
    if (ImGui::BeginTable("content", 3, ImGuiTableFlags_RowBg))
    {
        ImGui::TableSetupColumn("Nom");
        ImGui::TableSetupColumn("Catégorie");
        ImGui::TableSetupColumn("Origine");
        ImGui::TableHeadersRow();
        const std::string local = GfLocalDir();
        const std::vector<GfCar *> cars = GfCars::self()->getCarsInCategory();
        for (size_t i = 0; i < cars.size(); i++)
        {
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(cars[i]->getName().c_str());
            ImGui::TableNextColumn();
            ImGui::TextColored(Grey, "Voiture, %s", cars[i]->getCategoryName().c_str());
            ImGui::TableNextColumn();
            ImGui::TextColored(Grey, "%s", GfDirExists((local + "cars/models/" + cars[i]->getId()).c_str()) ? "Ajoutée" : "Jeu");
        }
        const std::vector<GfTrack *> tracks = GfTracks::self()->getTracksInCategory();
        for (size_t i = 0; i < tracks.size(); i++)
        {
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(tracks[i]->getName().c_str());
            ImGui::TableNextColumn();
            ImGui::TextColored(Grey, "Circuit, %s", tracks[i]->getCategoryId().c_str());
            ImGui::TableNextColumn();
            ImGui::TextColored(Grey, "%s", GfDirExists((local + "tracks/" + tracks[i]->getCategoryId() + "/" + tracks[i]->getId()).c_str()) ? "Ajouté" : "Jeu");
        }
        ImGui::EndTable();
    }
}
