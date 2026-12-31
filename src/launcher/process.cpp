/***************************************************************************
    file      : process.cpp
    copyright : (C) 2026 OpenSimCorsa
    license   : GNU General Public License, version 2 or later
 ***************************************************************************/

#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#else
#include <cerrno>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

#include <tgf.h>

#include "launcher.h"

static int exitCode = 0;

#ifdef _WIN32
static HANDLE process = NULL;

bool gameStart(const std::vector<std::string> &args)
{
    const std::string exe = std::string(GfBinDir()) + "speed-dreams-2.exe";
    std::string cmd = "\"" + exe + "\"";

    for (size_t i = 0; i < args.size(); i++)
        cmd += " \"" + args[i] + "\"";

    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    ZeroMemory(&pi, sizeof(pi));
    si.cb = sizeof(si);

    std::vector<char> line(cmd.begin(), cmd.end());
    line.push_back('\0');

    if (!CreateProcessA(exe.c_str(), &line[0], NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi))
    {
        GfLogError("Launcher : could not start %s (error %lu)\n", exe.c_str(), GetLastError());
        return false;
    }

    // The player clicked here, so that we are the one allowed to give the focus.
    AllowSetForegroundWindow(pi.dwProcessId);
    CloseHandle(pi.hThread);
    process = pi.hProcess;
    return true;
}

bool gameRunning()
{
    if (!process)
        return false;
    if (WaitForSingleObject(process, 0) == WAIT_TIMEOUT)
        return true;

    DWORD code = 0;
    GetExitCodeProcess(process, &code);
    exitCode = (int)code;
    CloseHandle(process);
    process = NULL;
    return false;
}

void openFolder(const std::string &path)
{
    ShellExecuteA(NULL, "open", path.c_str(), NULL, NULL, SW_SHOWNORMAL);
}
#else
static pid_t process = 0;

static pid_t spawn(const std::string &exe, const std::vector<std::string> &args)
{
    std::vector<char *> argv;
    argv.push_back(const_cast<char *>(exe.c_str()));
    for (size_t i = 0; i < args.size(); i++)
        argv.push_back(const_cast<char *>(args[i].c_str()));
    argv.push_back(NULL);

    const pid_t pid = fork();
    if (!pid)
    {
        execvp(exe.c_str(), &argv[0]);
        _exit(127);
    }
    return pid;
}

bool gameStart(const std::vector<std::string> &args)
{
    const std::string exe = std::string(GfBinDir()) + "speed-dreams-2";

    if (access(exe.c_str(), X_OK))
    {
        GfLogError("Launcher : %s not found\n", exe.c_str());
        return false;
    }
    process = spawn(exe, args);
    return process > 0;
}

bool gameRunning()
{
    if (process <= 0)
        return false;

    int status = 0;
    const pid_t r = waitpid(process, &status, WNOHANG);
    if (!r || (r < 0 && errno == EINTR))
        return true;

    exitCode = r > 0 && WIFEXITED(status) ? WEXITSTATUS(status) : 255;
    process = 0;
    return false;
}

void openFolder(const std::string &path)
{
    const pid_t pid = spawn("xdg-open", std::vector<std::string>(1, path));
    if (pid > 0)
        waitpid(pid, NULL, WNOHANG);
}
#endif

int gameExitCode() { return exitCode; }

static void start(const std::vector<std::string> &args)
{
    Cfg::save();
    if (!gameStart(args))
    {
        notice = "Le jeu n'a pas pu démarrer : le fichier speed-dreams-2 est introuvable ou bloqué.";
        noticeBad = true;
    }
}

void launchRace()
{
    race.save("config/launcher.xml");
    notice = raceWrite();
    noticeBad = !notice.empty();
    if (noticeBad)
        return;

    std::vector<std::string> args;
    args.push_back("--startrace");
    args.push_back(race.mode != Race::Network ? "launcher" : race.host ? "netserver" : "netclient");
    args.push_back("--oneshot");
    start(args);
}

void launchMenus()
{
    race.save("config/launcher.xml");
    start(std::vector<std::string>());
}
