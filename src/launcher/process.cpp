/***************************************************************************
    file      : process.cpp
    copyright : (C) 2026 OpenSimRacing
    license   : GNU General Public License, version 2 or later
 ***************************************************************************/

#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#else
#include <cerrno>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

#include <tgf.h>

#include "launcher.h"

static int exitCode = 0;
static const char *const Journal = "journal.txt"; ///< in the user folder

#ifdef _WIN32
static HANDLE process = NULL;

bool gameStart(const std::vector<std::string> &args)
{
    const std::string exe = std::string(GfBinDir()) + "opensimracing-game.exe";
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

    // No console window : what the game says goes to a file, to look into problems.
    SECURITY_ATTRIBUTES inherit = { sizeof(inherit), NULL, TRUE };
    HANDLE log = CreateFileA((std::string(GfLocalDir()) + Journal).c_str(), GENERIC_WRITE, FILE_SHARE_READ,
                             &inherit, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (log != INVALID_HANDLE_VALUE)
    {
        si.dwFlags = STARTF_USESTDHANDLES;
        si.hStdOutput = si.hStdError = log;
    }

    const BOOL ok = CreateProcessA(exe.c_str(), &line[0], NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi);
    if (log != INVALID_HANDLE_VALUE)
        CloseHandle(log);
    if (!ok)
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

static pid_t spawn(const std::string &exe, const std::vector<std::string> &args, const std::string &log = "")
{
    std::vector<char *> argv;
    argv.push_back(const_cast<char *>(exe.c_str()));
    for (size_t i = 0; i < args.size(); i++)
        argv.push_back(const_cast<char *>(args[i].c_str()));
    argv.push_back(NULL);

    const pid_t pid = fork();
    if (!pid)
    {
        const int f = log.empty() ? -1 : open(log.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (f >= 0)
        {
            dup2(f, 1);
            dup2(f, 2);
        }
        execvp(exe.c_str(), &argv[0]);
        _exit(127);
    }
    return pid;
}

bool gameStart(const std::vector<std::string> &args)
{
    const std::string exe = std::string(GfBinDir()) + "opensimracing-game";

    if (access(exe.c_str(), X_OK))
    {
        GfLogError("Launcher : %s not found\n", exe.c_str());
        return false;
    }
    process = spawn(exe, args, std::string(GfLocalDir()) + Journal);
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
    wheelClose();
    if (!gameStart(args))
    {
        notice = "Le jeu n'a pas pu démarrer : le fichier opensimracing-game est introuvable ou bloqué.";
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
