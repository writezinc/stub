/* What Stub needs from Windows that Zinc and the C library do not give it.
   windows/run.zn calls these in place of the Unix calls in src/run.zn. */
#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <fcntl.h>
#include <io.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* Text is UTF-8 on Zinc's side. */
static wchar_t *wide(const char *s) {
    int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, NULL, 0);
    wchar_t *w = n > 0 ? malloc(sizeof(wchar_t) * n) : NULL;
    if (w) MultiByteToWideChar(CP_UTF8, 0, s, -1, w, n);
    return w;
}

/* A UTF-8 copy with forward slashes, which Stub and Windows both read. */
static char *narrow_path(const wchar_t *w) {
    int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, NULL, 0, NULL, NULL);
    char *s = n > 0 ? malloc(n) : NULL;
    if (!s) return NULL;
    WideCharToMultiByte(CP_UTF8, 0, w, -1, s, n, NULL, NULL);
    for (char *p = s; *p; p++)
        if (*p == '\\') *p = '/';
    return s;
}

/* The C library of MinGW has this only as an inline function. */
struct tm *localtime_r(const time_t *when, struct tm *out) {
    return localtime_s(out, when) ? NULL : out;
}

/* Fonts that are added from files are only seen by Pango's Fontconfig
   backend. It has to be chosen before the first text is shaped. */
__attribute__((constructor)) static void use_fontconfig(void) {
    if (!getenv("PANGOCAIRO_BACKEND")) _putenv("PANGOCAIRO_BACKEND=fc");
}

/* The person's folder, or NULL. */
char *stub_home(void) {
    const wchar_t *w = _wgetenv(L"USERPROFILE");
    return w ? narrow_path(w) : NULL;
}

/* Where programs keep their data, or NULL. */
char *stub_appdata(void) {
    const wchar_t *w = _wgetenv(L"APPDATA");
    return w ? narrow_path(w) : NULL;
}

char *stub_myself(void) {
    wchar_t w[4096];
    DWORD n = GetModuleFileNameW(NULL, w, 4096);
    return n == 0 || n >= 4096 ? NULL : narrow_path(w);
}

int stub_is_folder(const char *path) {
    wchar_t *w = wide(path);
    DWORD a = w ? GetFileAttributesW(w) : INVALID_FILE_ATTRIBUTES;
    free(w);
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}

/* The size of a file in bytes, or -1. */
int stub_size_of(const char *path) {
    WIN32_FILE_ATTRIBUTE_DATA d;
    wchar_t *w = wide(path);
    BOOL ok = w && GetFileAttributesExW(w, GetFileExInfoStandard, &d);
    free(w);
    if (!ok || d.nFileSizeHigh || d.nFileSizeLow > 0x7fffffff) return -1;
    return (int)d.nFileSizeLow;
}

/* A file that one process holds open without sharing is the lock. It goes
   away with the process, however that ends. */
static HANDLE held = INVALID_HANDLE_VALUE;
int stub_lock(const char *path) {
    wchar_t *w = wide(path);
    if (!w) return 1;
    held = CreateFileW(w, GENERIC_WRITE, 0, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    DWORD why = GetLastError();
    free(w);
    return held != INVALID_HANDLE_VALUE || why != ERROR_SHARING_VIOLATION;
}

/* Only the folders in PATH are searched, never the current one. */
static int find(const char *program, wchar_t *out, DWORD room) {
    const wchar_t *path = _wgetenv(L"PATH");
    wchar_t *w = wide(program);
    DWORD n = 0;
    if (w && path) n = SearchPathW(path, w, L".exe", room, out, NULL);
    free(w);
    return n > 0 && n < room;
}

int stub_has(const char *program) {
    wchar_t found[4096];
    return find(program, found, 4096);
}

/* One word of a command line, quoted the way the C library reads it back. */
static size_t quote(const wchar_t *s, wchar_t *out) {
    size_t n = 0, slashes = 0;
    /* A word that needs no quotes stays as it is: not every program strips them. */
    if (*s && !wcspbrk(s, L" \t\n\v\"")) {
        while (*s) out[n++] = *s++;
        return n;
    }
    out[n++] = L'"';
    for (; *s; s++) {
        if (*s == L'\\') {
            slashes++;
        } else {
            if (*s == L'"')
                for (size_t i = 0; i <= slashes; i++) out[n++] = L'\\';
            slashes = 0;
        }
        out[n++] = *s;
    }
    for (size_t i = 0; i < slashes; i++) out[n++] = L'\\';
    out[n++] = L'"';
    return n;
}

static wchar_t *command_line(char **words) {
    size_t room = 1;
    for (int i = 0; words[i]; i++) room += 2 * strlen(words[i]) + 3;
    wchar_t *line = malloc(sizeof(wchar_t) * room);
    if (!line) return NULL;
    size_t n = 0;
    for (int i = 0; words[i]; i++) {
        wchar_t *w = wide(words[i]);
        if (!w) { free(line); return NULL; }
        if (i) line[n++] = L' ';
        n += quote(w, line + n);
        free(w);
    }
    line[n] = 0;
    return line;
}

enum { most = 64 };
static struct { int id; HANDLE process; } children[most];
static HANDLE job;

/* Starts words[0]. With want_in, pipes[0] is what writes to it; with
   want_out, pipes[1] is what reads from it. Unless `alone`, it ends with
   this program. Returns its process number, or -1. */
int stub_spawn(char **words, int want_in, int want_out, int alone, int *pipes) {
    wchar_t program[4096];
    int slot = 0;
    pipes[0] = pipes[1] = -1;
    while (slot < most && children[slot].process) slot++;
    if (slot == most || !find(words[0], program, 4096)) return -1;

    SECURITY_ATTRIBUTES open = { sizeof open, NULL, TRUE };
    HANDLE in_read = NULL, in_write = NULL, out_read = NULL, out_write = NULL;
    HANDLE none = CreateFileW(L"NUL", GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE, &open, OPEN_EXISTING, 0, NULL);
    if (want_in && CreatePipe(&in_read, &in_write, &open, 1 << 16))
        SetHandleInformation(in_write, HANDLE_FLAG_INHERIT, 0);
    if (want_out && CreatePipe(&out_read, &out_write, &open, 1 << 16))
        SetHandleInformation(out_read, HANDLE_FLAG_INHERIT, 0);

    /* The program gets these three and nothing else that happens to be open. */
    HANDLE std[3] = { want_in ? in_read : none, want_out ? out_write : none, none };
    HANDLE given[3];
    DWORD count = 0;
    for (int i = 0; i < 3; i++) {
        DWORD k = 0;
        while (k < count && given[k] != std[i]) k++;
        if (k == count && std[i]) given[count++] = std[i];
    }
    SIZE_T size = 0;
    InitializeProcThreadAttributeList(NULL, 1, 0, &size);
    STARTUPINFOEXW s;
    memset(&s, 0, sizeof s);
    s.StartupInfo.cb = sizeof s;
    s.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    s.StartupInfo.hStdInput = std[0];
    s.StartupInfo.hStdOutput = std[1];
    s.StartupInfo.hStdError = std[2];
    s.lpAttributeList = malloc(size);
    wchar_t *line = command_line(words);
    PROCESS_INFORMATION p;
    BOOL ok = line && s.lpAttributeList
        && InitializeProcThreadAttributeList(s.lpAttributeList, 1, 0, &size)
        && UpdateProcThreadAttribute(s.lpAttributeList, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
            given, count * sizeof(HANDLE), NULL, NULL)
        && CreateProcessW(program, line, NULL, NULL, TRUE,
            CREATE_NO_WINDOW | CREATE_SUSPENDED | EXTENDED_STARTUPINFO_PRESENT,
            NULL, NULL, &s.StartupInfo, &p);
    if (s.lpAttributeList) free(s.lpAttributeList);
    free(line);
    if (none != INVALID_HANDLE_VALUE) CloseHandle(none);
    if (in_read) CloseHandle(in_read);
    if (out_write) CloseHandle(out_write);
    if (!ok) {
        if (in_write) CloseHandle(in_write);
        if (out_read) CloseHandle(out_read);
        return -1;
    }
    if (!alone) {
        if (!job) {
            JOBOBJECT_EXTENDED_LIMIT_INFORMATION limit;
            memset(&limit, 0, sizeof limit);
            limit.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
            job = CreateJobObjectW(NULL, NULL);
            if (job) SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limit, sizeof limit);
        }
        if (job) AssignProcessToJobObject(job, p.hProcess);
    }
    ResumeThread(p.hThread);
    CloseHandle(p.hThread);
    children[slot].id = (int)p.dwProcessId;
    children[slot].process = p.hProcess;
    if (in_write) pipes[0] = _open_osfhandle((intptr_t)in_write, _O_BINARY);
    if (out_read) pipes[1] = _open_osfhandle((intptr_t)out_read, _O_BINARY);
    return (int)p.dwProcessId;
}

/* 0 while it runs. Else 1, and *code is what it returned. */
int stub_ended(int id, int wait, int *code) {
    for (int i = 0; i < most; i++) {
        if (!children[i].process || children[i].id != id) continue;
        if (WaitForSingleObject(children[i].process, wait ? INFINITE : 0) == WAIT_TIMEOUT) return 0;
        DWORD c = 1;
        GetExitCodeProcess(children[i].process, &c);
        CloseHandle(children[i].process);
        children[i].process = NULL;
        *code = (int)c;
        return 1;
    }
    *code = 1;
    return 1;
}

int stub_kill(int id) {
    for (int i = 0; i < most; i++)
        if (children[i].process && children[i].id == id) TerminateProcess(children[i].process, 1);
    return 0;
}

/* Is there something to read, or has the other side closed? */
int stub_ready(int fd, int ms) {
    HANDLE pipe = (HANDLE)_get_osfhandle(fd);
    ULONGLONG until = GetTickCount64() + (ms < 0 ? 0 : ms);
    for (;;) {
        DWORD there = 0;
        if (!PeekNamedPipe(pipe, NULL, 0, NULL, &there, NULL) || there) return 1;
        if (ms >= 0 && GetTickCount64() >= until) return 0;
        Sleep(5);
    }
}
