/***************************************************************************
    file      : main.cpp
    copyright : (C) 2026 OpenSimRacing
    license   : GNU General Public License, version 2 or later
 ***************************************************************************/

#ifdef _WIN32
#define SDL_MAIN_HANDLED
#include <windows.h>
#endif

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>

#include <SDL_opengl.h>

#include <portability.h>
#include <tgf.h>
#include <tgf.hpp>
#include <tgfclient.h>
#include <guiscreen.h>
#include <playerpref.h>

#include "imgui_impl_opengl2.h"
#include "imgui_impl_sdl2.h"
#include "launcher.h"

float ui = 1.0f;
ImFont *fontText, *fontBig, *fontTitle;
const ImVec4 Red(0.86f, 0.10f, 0.13f, 1), Grey(0.58f, 0.58f, 0.62f, 1), Light(0.95f, 0.95f, 0.96f, 1);
int page = PgDrive;
std::string notice;
bool noticeBad = false;

static SDL_Window *window;
static SDL_GLContext context;

static void fail(const char *text)
{
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "OpenSimRacing", text, window);
}

static void style()
{
    ImGui::StyleColorsDark();
    ImGuiStyle &s = ImGui::GetStyle();
    s.WindowRounding = s.ChildRounding = s.FrameRounding = s.GrabRounding = s.PopupRounding = s.ScrollbarRounding = 2;
    s.WindowBorderSize = 0;
    s.ChildBorderSize = 0;
    s.FramePadding = ImVec2(12, 8);
    s.ItemSpacing = ImVec2(12, 10);
    s.WindowPadding = ImVec2(22, 18);
    s.ScrollbarSize = 14;
    s.GrabMinSize = 14;

    ImVec4 *c = s.Colors;
    const ImVec4 panel(0.095f, 0.095f, 0.105f, 1), field(0.16f, 0.16f, 0.175f, 1), hover(0.23f, 0.23f, 0.25f, 1);
    c[ImGuiCol_Text] = Light;
    c[ImGuiCol_TextDisabled] = Grey;
    c[ImGuiCol_WindowBg] = ImVec4(0.055f, 0.055f, 0.062f, 1);
    c[ImGuiCol_ChildBg] = panel;
    c[ImGuiCol_PopupBg] = ImVec4(0.12f, 0.12f, 0.135f, 1);
    c[ImGuiCol_Border] = ImVec4(0.25f, 0.25f, 0.27f, 1);
    c[ImGuiCol_FrameBg] = field;
    c[ImGuiCol_FrameBgHovered] = c[ImGuiCol_FrameBgActive] = hover;
    c[ImGuiCol_Button] = field;
    c[ImGuiCol_ButtonHovered] = hover;
    c[ImGuiCol_ButtonActive] = Red;
    c[ImGuiCol_Header] = ImVec4(0.55f, 0.07f, 0.09f, 1);
    c[ImGuiCol_HeaderHovered] = hover;
    c[ImGuiCol_HeaderActive] = Red;
    c[ImGuiCol_CheckMark] = c[ImGuiCol_SliderGrabActive] = ImVec4(1.0f, 0.25f, 0.28f, 1);
    c[ImGuiCol_SliderGrab] = Red;
    c[ImGuiCol_Separator] = ImVec4(0.2f, 0.2f, 0.22f, 1);
    c[ImGuiCol_NavCursor] = Red;
    c[ImGuiCol_Tab] = field;
    c[ImGuiCol_TabHovered] = hover;
    c[ImGuiCol_TabSelected] = c[ImGuiCol_Header];
    c[ImGuiCol_TabSelectedOverline] = Red;
    c[ImGuiCol_TextSelectedBg] = c[ImGuiCol_Header];
    c[ImGuiCol_TableHeaderBg] = field;
    c[ImGuiCol_TableRowBgAlt] = ImVec4(1, 1, 1, 0.025f);
    s.ScaleAllSizes(ui);
}

static ImFont *font(const char *file, float size)
{
    // Latin with the accents of all Europe (names of drivers), and some punctuation.
    static const ImWchar range[] = { 0x20, 0x17F, 0x2010, 0x2026, 0x20AC, 0x20AC, 0 };
    const std::string path = std::string("data/fonts/") + file;
    ImFont *f = GfFileExists(path.c_str())
        ? ImGui::GetIO().Fonts->AddFontFromFileTTF(path.c_str(), size * ui, NULL, range) : NULL;
    return f ? f : ImGui::GetIO().Fonts->AddFontDefault();
}

static bool openWindow()
{
    SDL_SetHint(SDL_HINT_VIDEO_HIGHDPI_DISABLED, "0");
#ifdef SDL_HINT_WINDOWS_DPI_AWARENESS
    SDL_SetHint(SDL_HINT_WINDOWS_DPI_AWARENESS, "permonitorv2");
#endif
    // No joystick here : the wheel has to stay free for the game.
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER))
        return false;

    SDL_Rect area = { 0, 0, 1280, 800 };
    SDL_GetDisplayUsableBounds(0, &area);
    ui = area.h >= 2000 ? 2.0f : area.h >= 1300 ? 1.35f : 1.0f;
    int w = (int)(1280 * ui), h = (int)(800 * ui);
    if (w > area.w) w = area.w;
    if (h > area.h - 40) h = area.h - 40;

    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    const Uint32 flags = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI;
    window = SDL_CreateWindow("OpenSimRacing", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, h, flags);
    if (SDL_Surface *icon = SDL_LoadBMP((std::string(GfDataDir()) + "data/icons/icon.bmp").c_str()))
    {
        SDL_SetColorKey(icon, SDL_TRUE, SDL_MapRGB(icon->format, 0, 0, 0));
        if (window)
            SDL_SetWindowIcon(window, icon);
        SDL_FreeSurface(icon);
    }
    if (!window)
        return false;
    SDL_SetWindowMinimumSize(window, (int)(1000 * ui) < area.w ? (int)(1000 * ui) : area.w, (int)(620 * ui));
    context = SDL_GL_CreateContext(window);
    if (!context)
        return false;
    SDL_GL_SetSwapInterval(1);

    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = NULL;
    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    fontText = font("DroidSans/DroidSans.ttf", 17);
    fontBig = font("Montserrant/Montserrat-Bold.ttf", 20);
    fontTitle = font("Montserrant/Montserrat-Bold.ttf", 30);
    style();
    return ImGui_ImplSDL2_InitForOpenGL(window, context) && ImGui_ImplOpenGL2_Init();
}

static void menu()
{
    static const struct { Page page; const char *name; } items[] =
    {
        { PgDrive, "COURSE" }, { PgCar, "VOITURE" }, { PgTrack, "CIRCUIT ET MÉTÉO" },
        { PgOpponents, "ADVERSAIRES" }, { PgNetwork, "RÉSEAU" }, { NbPages, "" },
        { PgControls, "PILOTAGE" }, { PgDisplay, "AFFICHAGE ET SON" }, { NbPages, "" },
        { PgResults, "RÉSULTATS" }, { PgProfiles, "PROFILS" }, { PgContent, "CONTENU" }
    };

    ImGui::BeginChild("menu", ImVec2(268 * ui, 0), ImGuiChildFlags_AlwaysUseWindowPadding);
    ImGui::PushFont(fontTitle);
    ImGui::TextUnformatted("OPENSIM");
    ImGui::SameLine(0, 0);
    ImGui::TextColored(Red, "RACING");
    ImGui::PopFont();
    ImGui::Dummy(ImVec2(0, 10 * ui));

    ImGui::PushFont(fontBig);
    ImGui::PushStyleVar(ImGuiStyleVar_SelectableTextAlign, ImVec2(0.0f, 0.5f));
    for (size_t i = 0; i < sizeof(items) / sizeof(items[0]); i++)
    {
        if (items[i].page == NbPages)
        {
            ImGui::Dummy(ImVec2(0, 8 * ui));
            continue;
        }
        const bool sel = page == items[i].page;
        const ImVec2 p = ImGui::GetCursorScreenPos();
        ImGui::PushStyleColor(ImGuiCol_Text, sel ? Light : Grey);
        ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(1, 1, 1, 0.05f));
        if (ImGui::Selectable((std::string("   ") + items[i].name).c_str(), sel, 0, ImVec2(0, 34 * ui)))
        {
            page = items[i].page;
            notice.clear();
        }
        ImGui::PopStyleColor(2);
        if (sel)
            ImGui::GetWindowDrawList()->AddRectFilled(p, ImVec2(p.x + 4 * ui, p.y + 34 * ui),
                                                      ImGui::GetColorU32(Red));
    }
    ImGui::PopStyleVar();
    ImGui::PopFont();

    const float y = ImGui::GetWindowHeight() - 60 * ui;
    if (y > ImGui::GetCursorPosY())
        ImGui::SetCursorPosY(y);
    if (ImGui::Button("Menus du jeu", ImVec2(-1, 0)))
        launchMenus();
    ImGui::SetItemTooltip("Ouvre le jeu avec ses propres menus, sans passer par le launcher.");
    ImGui::EndChild();
}

static void frame(bool playing)
{
    static void (*const pages[NbPages])() = { pageDrive, pageCar, pageTrack, pageOpponents, pageNetwork,
        pageControls, pageDisplay, pageResults, pageProfiles, pageContent };

    ImGui_ImplOpenGL2_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    ImGui::NewFrame();

    const ImGuiViewport *v = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(v->WorkPos);
    ImGui::SetNextWindowSize(v->WorkSize);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::Begin("OpenSimRacing", NULL, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove
                 | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::PopStyleVar();

    if (playing)
    {
        const char *text = "Le jeu est lancé. Le launcher revient quand tu le quittes.";
        const ImVec2 t = ImGui::CalcTextSize(text);
        ImGui::SetCursorPos(ImVec2((v->WorkSize.x - t.x) / 2, v->WorkSize.y / 2));
        ImGui::TextUnformatted(text);
    }
    else
    {
        menu();
        ImGui::SameLine(0, 14 * ui);
        ImGui::BeginGroup();
        const float bar = 84 * ui;
        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0));
        ImGui::BeginChild("page", ImVec2(0, -bar), ImGuiChildFlags_AlwaysUseWindowPadding | ImGuiChildFlags_NavFlattened);
        ImGui::PopStyleColor();
        pages[page]();
        ImGui::EndChild();

        ImGui::BeginChild("bar", ImVec2(0, 0), ImGuiChildFlags_AlwaysUseWindowPadding, ImGuiWindowFlags_NoScrollbar);
        const float bw = 230 * ui, wide = ImGui::GetContentRegionAvail().x - bw - 24 * ui;
        ImGui::BeginGroup();
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + wide);
        if (!notice.empty())
            ImGui::TextColored(noticeBad ? ImVec4(1, 0.45f, 0.4f, 1) : ImVec4(0.5f, 0.85f, 0.55f, 1), "%s", notice.c_str());
        else
            ImGui::TextColored(Grey, "Tout est enregistré automatiquement.");
        ImGui::PopTextWrapPos();
        ImGui::EndGroup();
        ImGui::SetCursorPos(ImVec2(ImGui::GetWindowWidth() - bw - 22 * ui, 16 * ui));
        ImGui::PushFont(fontTitle);
        ImGui::PushStyleColor(ImGuiCol_Button, Red);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.98f, 0.18f, 0.2f, 1));
        if (ImGui::Button("PILOTER", ImVec2(bw, 52 * ui)))
            launchRace();
        ImGui::PopStyleColor(2);
        ImGui::PopFont();
        ImGui::EndChild();
        ImGui::EndGroup();
    }
    ImGui::End();

    ImGui::Render();
    const ImGuiIO &io = ImGui::GetIO();
    glViewport(0, 0, (int)(io.DisplaySize.x * io.DisplayFramebufferScale.x),
               (int)(io.DisplaySize.y * io.DisplayFramebufferScale.y));
    glClearColor(0.055f, 0.055f, 0.062f, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL2_RenderDrawData(ImGui::GetDrawData());
    SDL_GL_SwapWindow(window);
}

/* First time : full screen, at the size of the desktop. */
static void firstRun()
{
    SDL_DisplayMode m;
    if (SDL_GetDesktopDisplayMode(0, &m))
        return;
    Cfg::setNum(GFSCR_CONF_FILE, GFSCR_SECT_VALIDPROPS, GFSCR_ATT_WIN_X, NULL, (float)m.w);
    Cfg::setNum(GFSCR_CONF_FILE, GFSCR_SECT_VALIDPROPS, GFSCR_ATT_WIN_Y, NULL, (float)m.h);
    Cfg::setStr(GFSCR_CONF_FILE, GFSCR_SECT_VALIDPROPS, GFSCR_ATT_FSCR, GFSCR_VAL_YES);
    if (m.refresh_rate >= 30)
        Cfg::setNum(GFSCR_CONF_FILE, GFSCR_SECT_VALIDPROPS, GFSCR_ATT_MAXREFRESH, NULL, (float)m.refresh_rate);
    Cfg::save();
}

void contentDrop(const char *file)
{
    std::string path = file;
#ifdef _WIN32
    // The rest of the program uses the names of files in the code page of the system.
    wchar_t wide[1024];
    char local[1024];
    if (MultiByteToWideChar(CP_UTF8, 0, file, -1, wide, 1024)
        && WideCharToMultiByte(CP_ACP, 0, wide, -1, local, sizeof(local), NULL, NULL))
        path = local;
#endif
    bool ok;
    notice = contentInstall(path, ok);
    noticeBad = !ok;
    page = PgContent;
}

int main(int argc, char *argv[])
{
    SDL_SetMainReady();
    srand((unsigned)time(NULL));

    GfApplication *app = new GfApplication("OpenSimRacing", VERSION_LONG, "launcher");
    app->initialize(true, argc, argv);
    app->registerOption("p", "prepare", false);
    app->addOptionsHelpSyntaxLine("[-p|--prepare]");
    app->addOptionsHelpExplainLine("- prepare : write the race from the last choices, without opening the launcher");
    if (!app->parseOptions())
        return 1;

    if (chdir(GfDataDir()))
    {
        fail("Le dossier des données du jeu est introuvable.\n"
             "As-tu bien extrait tout le contenu de l'archive ?");
        return 1;
    }
    app->updateUserSettings();

    if (app->hasOption("prepare"))
    {
        const bool data = dataInit();
        race.load("config/launcher.xml");
        const std::string error = data ? raceWrite() : "no data";
        Cfg::reload();
        if (!error.empty())
            fprintf(stderr, "%s\n", error.c_str());
        dataShutdown();
        return error.empty() ? 0 : 1;
    }

    if (!openWindow())
    {
        fail((std::string("Impossible d'ouvrir la fenêtre : ") + SDL_GetError()).c_str());
        return 1;
    }
    if (!dataInit())
    {
        fail("Aucune voiture ou aucun circuit trouvé.");
        return 1;
    }

    if (!GfFileExists((std::string(GfLocalDir()) + "config/launcher.xml").c_str()))
        firstRun();
    race.load("config/launcher.xml");

    bool quit = false, playing = false;
    int awake = 5; // frames to draw before sleeping
    while (!quit)
    {
        SDL_Event e;
        // Nothing moves on its own here : sleep until something happens.
        bool any = SDL_WaitEventTimeout(&e, awake > 0 ? 15 : playing ? 300 : 500) != 0;
        if (any)
            awake = 5;
        else if (awake > 0)
            awake--;
        for (; any; any = SDL_PollEvent(&e) != 0)
        {
            ImGui_ImplSDL2_ProcessEvent(&e);
            if (e.type == SDL_QUIT)
                quit = true;
            else if (e.type == SDL_DROPFILE)
            {
                if (!playing)
                    contentDrop(e.drop.file);
                SDL_free(e.drop.file);
            }
        }

        const bool running = gameRunning();
        if (running && !playing)
            SDL_MinimizeWindow(window);
        else if (!running && playing)
        {
            SDL_RestoreWindow(window);
            SDL_RaiseWindow(window);
            Cfg::reload();
            awake = 5;
            if (gameExitCode())
            {
                notice = "Le jeu s'est arrêté sur une erreur (code " + std::to_string(gameExitCode()) + "). Détails dans journal.txt, dossier des réglages.";
                noticeBad = true;
            }
            else
                resultsLatest();
        }
        playing = running;

        // Bars which follow the wheel have to be drawn all the time.
        if (playing || page != PgControls)
            wheelClose();
        frame(playing);
        if (wheelActive())
            awake = 2;
        if (!playing && !ImGui::IsAnyItemActive())
            Cfg::save();
    }

    if (!playing)
        race.save("config/launcher.xml");
    Cfg::reload();
    texturesFree();
    ImGui_ImplOpenGL2_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();
    SDL_GL_DeleteContext(context);
    SDL_DestroyWindow(window);
    dataShutdown();
    SDL_Quit();
    delete app;
    return 0;
}
