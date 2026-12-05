/* What the port changes in AdSanguo.exe (Dragon Throne: Battle of Red Cliffs, build 2002-02-28), in memory only.

   - Registry: the game reads its install key (HKLM\SOFTWARE\Object Software (Beijing) Co., Ltd.\Fate of the Dragon
     Expansion\1.00.000: Language, InstallType, Path) and MFC keeps its profile in HKCU. Every key the game opens or
     creates is virtual: the install values come from our ini ([game] language) and the game folder, anything else
     the game writes goes to [registry] of DragonThrone.ini. Windows' registry is never touched.
   - Languages: English, Traditional Chinese (the disc), Italian, French, German, Spanish, Polish, Russian (the
     current digital edition). Only the text differs (DATA\<LANGUAGE>.TIB/.TXD/.TXS side by side): the registry value
     Language picks it (the exe's table knows all of them). Polish and Russian text are single-byte code pages stored
     one byte per UTF-16 unit, drawn by fonts whose Latin-1 glyphs are replaced: the digital edition's fonts, in
     DATA\BASE (Polish letters) and DATA\RUSSIAN (Cyrillic); the game's opens of DATA\*Point.fnt go there. Voices and
     movies are the same for all; the movies have no subtitles in this game.
   - DirectX check (0x471340): the game asks Windows' DirectDraw, DirectInput and Direct3D 8 for "exactly DirectX
     8.0"; it is answered "yes". CD check (0x4882a0): answers "disc found".
   - Videos: Indeo 5 (IV50), which Windows 10/11 no longer has: Ir50_32.dll next to the game is registered for this
     process only (ICInstall with ICINSTALL_FUNCTION); video.c plays them instead of Mfx.dll.
   - Private profile files named without a path stay in the game folder.
   The exe is named DragonThroneGame.exe in the game folder: Windows' compatibility database matches adsanguo.exe
   (with LEVS\shu_01.dmo and two SCNS maps next to it) and gives it the WinXPSp2_GW layer, AdditiveRunAsHighest
   included: an administrator was asked for elevation, and its shims (VirtualRegistry, DirectXVersionLie, ...) would
   sit between the game and these hooks. */
#include "dd.h"
#include <vfw.h>
#include <stdio.h>
#include <stdlib.h>

static char g_dir[MAX_PATH], g_ini[MAX_PATH]; /* g_dir without trailing backslash */
static char g_lang[8];                       /* en, zh, it, fr, de, es, pl, ru */
static char g_fonts[16];                     /* folder under DATA\ with the language's fonts, empty: DATA\ itself */

static const struct { const char *code, *name, *fonts; } langs[] = {
    { "en", "ENGLISH", "" }, { "zh", "CHINESETAIWAN", "" }, { "it", "ITALIAN", "" }, { "fr", "FRENCH", "" },
    { "de", "GERMAN", "" }, { "es", "SPANISH", "" }, { "pl", "POLISH", "BASE" }, { "ru", "RUSSIAN", "RUSSIAN" },
};

static int lang_index(void)
{
    for (int i = 0; i < ARRAYSIZE(langs); i++)
        if (!lstrcmpiA(g_lang, langs[i].code)) return i;
    return 0;
}

static const char *lang_name(void) { return langs[lang_index()].name; }

/* ---- patches of the known build ---- */

typedef struct { DWORD va; const char *orig, *repl, *what; } Patch;

static const Patch patches[] = {
    /* FUN_00471340 asks FUN_00470ec0 for the DirectX version, found by loading DirectDraw, DirectInput and
       D3D8.DLL by hand, and wants exactly 0x320 (8.0): "you need DirectX 8.0" otherwise. It returns 1. */
    { 0x471340, "81ec08010000", "b801000000c3", "DirectX check: DirectX 8.0 present" },
    /* FUN_004882a0, the CD locator (at start and before a game): a random one of four d:\*.AFP files, then every
       CD drive for autorun.inf with ObjectKey; for English a missing disc means "insert the disc". With
       InstallType Maximum nothing of the disc is used (the movies are in DATA\): it returns 1, "disc found". */
    { 0x4882a0, "81ec14020000", "b801000000c3", "CD check: disc found" },
    /* The main loop (FUN_00487770) runs the game (FUN_00488d60, display mode included) only while the flag
       0x7714dc is set, which only WM_ACTIVATE/WM_ACTIVATEAPP set; otherwise it waits in WaitMessage. A window that
       is not activated at start (a click elsewhere while it starts, or a test run) stayed black forever. The game
       always runs, as it does after a focus loss (present.c does not pass the inactive messages). */
    { 0x4877a9, "7566", "eb66", "main loop: run when not activated too" },
};

static int unhex(const char *s, BYTE *out)
{
    int n = 0;
    for (; s[0] && s[1]; s += 2) {
        unsigned v;
        sscanf(s, "%2x", &v);
        out[n++] = (BYTE)v;
    }
    return n;
}

static BOOL apply_patch(const Patch *p)
{
    BYTE o[32], r[32];
    int n = unhex(p->orig, o);
    unhex(p->repl, r);
    BYTE *at = (BYTE *)(ULONG_PTR)p->va;
    if (memcmp(at, o, n)) {
        log_line("patch 0x%06lx (%s): unexpected bytes, skipped", p->va, p->what);
        return FALSE;
    }
    DWORD old;
    VirtualProtect(at, n, PAGE_EXECUTE_READWRITE, &old);
    memcpy(at, r, n);
    VirtualProtect(at, n, old, &old);
    FlushInstructionCache(GetCurrentProcess(), at, n);
    log_debug("patch 0x%06lx: %s", p->va, p->what);
    return TRUE;
}

/* ---- files ---- */

static HANDLE (WINAPI *real_CreateFileA)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);

/* <dir>\16Point.fnt (20, 24) -> <dir>\<g_fonts>\16Point.fnt when the language has its own fonts */
static LPCSTR font_path(LPCSTR name, char *buf, int size)
{
    const char *file = name;
    for (const char *p = name; *p; p++)
        if (*p == '\\' || *p == '/') file = p + 1;
    if (!g_fonts[0] || (lstrcmpiA(file, "16Point.fnt") && lstrcmpiA(file, "20Point.fnt") &&
                        lstrcmpiA(file, "24Point.fnt")))
        return name;
    _snprintf(buf, size, "%.*s%s\\%s", (int)(file - name), name, g_fonts, file);
    return buf;
}

static HANDLE WINAPI my_CreateFileA(LPCSTR name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES sa, DWORD disp,
                                    DWORD flags, HANDLE tmpl)
{
    char font[MAX_PATH];
    if (name) name = font_path(name, font, sizeof font);
    HANDLE h = real_CreateFileA(name, access, share, sa, disp, flags, tmpl);
    if (h == INVALID_HANDLE_VALUE) log_debug("open %s failed: %lu", name, GetLastError());
    else log_trace("open %s", name);
    return h;
}

/* Mfx.dll (the developer's media library) plays the music and the voices: MP3 through DirectShow, one at a time.
   Logged only. The movies are video.c's. */
static int (__cdecl *real_mp3_play)(char *, unsigned long, unsigned long, int);
static int (__cdecl *mp3_volume)(void), (__cdecl *mp3_max)(void);

static int __cdecl my_mp3_play(char *path, unsigned long a, unsigned long b, int c)
{
    int r = real_mp3_play(path, a, b, c);
    log_debug("MP3 %s (%lu, %lu, %d) => %d, volume %d of %d", path ? path : "(null)", a, b, c, r,
              mp3_volume ? mp3_volume() : -1, mp3_max ? mp3_max() : -1);
    return r;
}

/* Mfx.dll sets the CD-audio volume with the old mixer API (the "CD" source line of the speakers): on Windows 98
   a line of its own, on Windows 10/11 the volume of the whole program in the volume mixer. Its options and menus
   set it to 0 (the main menu: no music, no sound) and the audio service then remembers that volume for
   AdSanguo.exe. There is no CD audio here: the volume is left alone. */
static MMRESULT WINAPI my_mixerSetControlDetails(HMIXEROBJ mixer, LPMIXERCONTROLDETAILS d, DWORD flags)
{
    DWORD v = d && d->cbDetails >= sizeof(DWORD) && d->paDetails ? *(DWORD *)d->paDetails : 0;
    log_debug("Mfx.dll mixerSetControlDetails control %lu value %lu: ignored", d ? d->dwControlID : 0, v);
    return MMSYSERR_NOERROR;
}

/* ---- registry ---- */

typedef struct {
    DWORD magic;
    char path[400];             /* HKLM\..., HKCU\... */
} VKey;
#define VKEY_MAGIC 0x5652454bu

static VKey *vkey_from(HKEY k)
{
    VKey *v = (VKey *)k;
    if (!k || (ULONG_PTR)k >= 0x80000000u) return NULL;
    __try {
        return v->magic == VKEY_MAGIC ? v : NULL;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return NULL;
    }
}

static const char *root_name(HKEY k)
{
    if (k == HKEY_LOCAL_MACHINE) return "HKLM";
    if (k == HKEY_CURRENT_USER) return "HKCU";
    if (k == HKEY_CLASSES_ROOT) return "HKCR";
    if (k == HKEY_USERS) return "HKU";
    return NULL;
}

static HKEY vkey_open(HKEY parent, LPCSTR sub)
{
    VKey *p = vkey_from(parent);
    const char *base = p ? p->path : root_name(parent);
    if (!base) return NULL;
    VKey *v = calloc(1, sizeof *v);
    v->magic = VKEY_MAGIC;
    while (sub && *sub == '\\') sub++;
    _snprintf(v->path, sizeof v->path - 1, sub && *sub ? "%s\\%s" : "%s", base, sub);
    size_t n = strlen(v->path);
    while (n && v->path[n - 1] == '\\') v->path[--n] = 0;
    return (HKEY)v;
}

static BOOL is_install_key(const VKey *v)
{
    static const char key[] = "\\SOFTWARE\\Object Software (Beijing) Co., Ltd.\\Fate of the Dragon Expansion\\1.00.000";
    const char *p = strchr(v->path, '\\');
    return p && !lstrcmpiA(p, key);
}

/* the value as the game should see it: type and bytes; FALSE if there is none */
static BOOL value_get(const VKey *v, LPCSTR name, DWORD *type, BYTE *data, DWORD *size)
{
    char s[512];
    const char *n = name ? name : "";
    *type = REG_SZ;
    if (is_install_key(v) && !lstrcmpiA(n, "Language")) lstrcpyA(s, lang_name());
    else if (is_install_key(v) && !lstrcmpiA(n, "InstallType")) lstrcpyA(s, "Maximum");
    /* Publisher picks the edition (FUN_00486fd0: LianBang, ?, Strategy First, ?): main menu logo, window title,
       first movie. Unset, the game decides by language: English gets the Strategy First menu, Chinese its own, any
       other language the Strategy First background with the Chinese title over the "Battle of Red Cliffs" banner
       (FUN_00487120/FUN_00487320). The digital edition sets "Strategy First"; Chinese keeps its own menu. */
    else if (is_install_key(v) && !lstrcmpiA(n, "Publisher") && lstrcmpiA(g_lang, "zh"))
        lstrcpyA(s, "Strategy First");
    else if (is_install_key(v) && !lstrcmpiA(n, "Path")) lstrcpynA(s, g_dir, sizeof s);
    else if (is_install_key(v) && !lstrcmpiA(n, "Exec")) _snprintf(s, sizeof s, "\"%s\\DragonThroneGame.exe\"", g_dir);
    else {
        char key[512], raw[1024];
        _snprintf(key, sizeof key, "%s\\%s", v->path, n);
        key[sizeof key - 1] = 0;
        if (!GetPrivateProfileStringA("registry", key, "", raw, sizeof raw, g_ini) || raw[0] == 0) return FALSE;
        if (!strncmp(raw, "dword:", 6)) {
            DWORD d = strtoul(raw + 6, NULL, 16);
            *type = REG_DWORD;
            memcpy(data, &d, 4);
            *size = 4;
            return TRUE;
        }
        if (!strncmp(raw, "hex:", 4)) {
            *type = REG_BINARY;
            *size = unhex(raw + 4, data);
            return TRUE;
        }
        lstrcpynA(s, !strncmp(raw, "sz:", 3) ? raw + 3 : raw, sizeof s);
    }
    *size = lstrlenA(s) + 1;
    memcpy(data, s, *size);
    return TRUE;
}

static LSTATUS (WINAPI *real_RegOpenKeyExA)(HKEY, LPCSTR, DWORD, REGSAM, PHKEY);
static LSTATUS (WINAPI *real_RegCreateKeyExA)(HKEY, LPCSTR, DWORD, LPSTR, DWORD, REGSAM, LPSECURITY_ATTRIBUTES, PHKEY, LPDWORD);
static LSTATUS (WINAPI *real_RegQueryValueExA)(HKEY, LPCSTR, LPDWORD, LPDWORD, LPBYTE, LPDWORD);
static LSTATUS (WINAPI *real_RegSetValueExA)(HKEY, LPCSTR, DWORD, DWORD, const BYTE *, DWORD);
static LSTATUS (WINAPI *real_RegCloseKey)(HKEY);

static LSTATUS WINAPI my_RegOpenKeyExA(HKEY root, LPCSTR sub, DWORD opt, REGSAM sam, PHKEY out)
{
    HKEY k = vkey_open(root, sub);
    if (!k) return real_RegOpenKeyExA(root, sub, opt, sam, out);
    log_debug("registry: open %s", ((VKey *)k)->path);
    *out = k;
    return ERROR_SUCCESS;
}

static LSTATUS WINAPI my_RegCreateKeyExA(HKEY root, LPCSTR sub, DWORD res, LPSTR cls, DWORD opt, REGSAM sam,
                                         LPSECURITY_ATTRIBUTES sa, PHKEY out, LPDWORD disp)
{
    HKEY k = vkey_open(root, sub);
    if (!k) return real_RegCreateKeyExA(root, sub, res, cls, opt, sam, sa, out, disp);
    log_debug("registry: create %s", ((VKey *)k)->path);
    *out = k;
    if (disp) *disp = REG_OPENED_EXISTING_KEY;
    return ERROR_SUCCESS;
}

static LSTATUS WINAPI my_RegQueryValueExA(HKEY key, LPCSTR name, LPDWORD res, LPDWORD type, LPBYTE data, LPDWORD size)
{
    VKey *v = vkey_from(key);
    if (!v) return real_RegQueryValueExA(key, name, res, type, data, size);
    BYTE buf[1024];
    DWORD t, n;
    if (!value_get(v, name, &t, buf, &n)) {
        log_debug("registry: %s\\%s not set", v->path, name ? name : "");
        return ERROR_FILE_NOT_FOUND;
    }
    log_debug("registry: %s\\%s read (%lu bytes)", v->path, name ? name : "", n);
    if (type) *type = t;
    if (data) {
        if (!size || *size < n) {
            if (size) *size = n;
            return ERROR_MORE_DATA;
        }
        memcpy(data, buf, n);
    }
    if (size) *size = n;
    return ERROR_SUCCESS;
}

static LSTATUS WINAPI my_RegSetValueExA(HKEY key, LPCSTR name, DWORD res, DWORD type, const BYTE *data, DWORD size)
{
    VKey *v = vkey_from(key);
    if (!v) return real_RegSetValueExA(key, name, res, type, data, size);
    char k[512], val[1100];
    _snprintf(k, sizeof k, "%s\\%s", v->path, name ? name : "");
    k[sizeof k - 1] = 0;
    if ((type == REG_DWORD) && size == 4) {
        sprintf(val, "dword:%08lx", *(const DWORD *)data);
    } else if (type == REG_SZ || type == REG_EXPAND_SZ) {
        _snprintf(val, sizeof val - 1, "sz:%.*s", (int)min(size, 1000), (const char *)data);
        val[sizeof val - 1] = 0;
    } else {
        lstrcpyA(val, "hex:");
        for (DWORD i = 0; i < size && i < 500; i++) sprintf(val + 4 + 2 * i, "%02x", data[i]);
    }
    WritePrivateProfileStringA("registry", k, val, g_ini);
    log_debug("registry: %s = %s", k, val);
    return ERROR_SUCCESS;
}

static LSTATUS WINAPI my_RegCloseKey(HKEY key)
{
    VKey *v = vkey_from(key);
    if (!v) return real_RegCloseKey(key);
    v->magic = 0;
    free(v);
    return ERROR_SUCCESS;
}

/* ---- private profile files without a path: in the game folder, not in Windows ---- */

static DWORD (WINAPI *real_GetPrivateProfileStringA)(LPCSTR, LPCSTR, LPCSTR, LPSTR, DWORD, LPCSTR);
static BOOL (WINAPI *real_WritePrivateProfileStringA)(LPCSTR, LPCSTR, LPCSTR, LPCSTR);

static LPCSTR local_ini(LPCSTR name, char *buf)
{
    if (!name || strchr(name, '\\') || strchr(name, '/') || strchr(name, ':')) return name;
    _snprintf(buf, MAX_PATH, "%s\\%s", g_dir, name);
    buf[MAX_PATH - 1] = 0;
    return buf;
}

static DWORD WINAPI my_GetPrivateProfileStringA(LPCSTR sec, LPCSTR key, LPCSTR def, LPSTR out, DWORD n, LPCSTR file)
{
    char buf[MAX_PATH];
    return real_GetPrivateProfileStringA(sec, key, def, out, n, local_ini(file, buf));
}

static BOOL WINAPI my_WritePrivateProfileStringA(LPCSTR sec, LPCSTR key, LPCSTR val, LPCSTR file)
{
    char buf[MAX_PATH];
    log_debug("profile: [%s] %s = %s in %s", sec ? sec : "", key ? key : "", val ? val : "", local_ini(file, buf));
    return real_WritePrivateProfileStringA(sec, key, val, local_ini(file, buf));
}

/* ---- Indeo 5 ---- */

/* Windows sends ICM_GETINFO (and other queries) to a codec installed as a function with no open instance (driver
   id 0): Indeo 5.04 then reads its instance at address 8 and crashes. Those messages go to an instance of ours. */
static DRIVERPROC g_indeo;
static DWORD_PTR g_indeo_query_id;

static LRESULT CALLBACK indeo_proc(DWORD_PTR id, HDRVR drv, UINT msg, LPARAM a, LPARAM b)
{
    if (!id && msg >= DRV_USER) {
        if (!g_indeo_query_id) {
            ICOPEN open = { sizeof open, ICTYPE_VIDEO, mmioFOURCC('i', 'v', '5', '0'), 0, ICMODE_QUERY };
            g_indeo(0, drv, DRV_LOAD, 0, 0);
            g_indeo(0, drv, DRV_ENABLE, 0, 0);
            g_indeo_query_id = g_indeo(0, drv, DRV_OPEN, 0, (LPARAM)&open);
            if (!g_indeo_query_id) return ICERR_ERROR;
        }
        id = g_indeo_query_id;
    }
    LRESULT r = g_indeo(id, drv, msg, a, b);
    log_trace("Indeo 5: id %p message 0x%x => 0x%lx", (void *)id, msg, (long)r);
    return r;
}

static void install_indeo(void)
{
    char path[MAX_PATH];
    wsprintfA(path, "%s\\Ir50_32.dll", g_dir);
    HMODULE m = LoadLibraryA(path);
    g_indeo = m ? (DRIVERPROC)GetProcAddress(m, "DriverProc") : NULL;
    if (!g_indeo) {
        log_line("Indeo 5: cannot load %s (%lu): the movies will not play", path, GetLastError());
        return;
    }
    BOOL ok = ICInstall(ICTYPE_VIDEO, mmioFOURCC('i', 'v', '5', '0'), (LPARAM)indeo_proc, NULL, ICINSTALL_FUNCTION);
    log_line("Indeo 5: %s registered for this process: %s", path, ok ? "ok" : "FAILED");
}

void game_init(HMODULE game, const char *dir, const char *ini)
{
    lstrcpynA(g_dir, dir, sizeof g_dir);
    lstrcpynA(g_ini, ini, sizeof g_ini);
    char v[16];
    GetPrivateProfileStringA("game", "language", "en", g_lang, sizeof g_lang, ini);
    if (GetEnvironmentVariableA("DT_LANGUAGE", v, sizeof v)) lstrcpynA(g_lang, v, sizeof g_lang);
    lstrcpyA(g_fonts, langs[lang_index()].fonts);
    if (GetEnvironmentVariableA("DT_FONTS", v, sizeof v)) /* disc, BASE or RUSSIAN, for comparisons */
        lstrcpynA(g_fonts, lstrcmpiA(v, "disc") ? v : "", sizeof g_fonts);
    BYTE *base = (BYTE *)game;
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(base + ((IMAGE_DOS_HEADER *)base)->e_lfanew);
    BOOL known = nt->FileHeader.TimeDateStamp == 0x3c7dee66 && base == (BYTE *)0x400000;
    log_line("game executable time stamp 0x%08lx%s; language %s (%s)", nt->FileHeader.TimeDateStamp,
             known ? " (AdSanguo.exe 2002-02-28)" : ": unknown build, no patches", g_lang, lang_name());
    if (g_fonts[0]) log_line("fonts from DATA\\%s", g_fonts);
    if (known)
        for (int i = 0; i < ARRAYSIZE(patches); i++) apply_patch(&patches[i]);

#define HOOK(dll, fn) hook_iat(game, dll, #fn, my_##fn, (void **)&real_##fn)
    HOOK("advapi32.dll", RegOpenKeyExA);
    HOOK("advapi32.dll", RegCreateKeyExA);
    HOOK("advapi32.dll", RegQueryValueExA);
    HOOK("advapi32.dll", RegSetValueExA);
    HOOK("advapi32.dll", RegCloseKey);
    HOOK("kernel32.dll", CreateFileA);
    HOOK("kernel32.dll", GetPrivateProfileStringA);
    HOOK("kernel32.dll", WritePrivateProfileStringA);
#undef HOOK
    HMODULE mfx = GetModuleHandleA("Mfx.dll");
    mp3_volume = (void *)GetProcAddress(mfx, "?Mfx_MP3_GetValume@@YAHXZ");
    mp3_max = (void *)GetProcAddress(mfx, "?Mfx_MP3_GetMaxValume@@YAHXZ");
    hook_iat(game, "Mfx.dll", "?Mfx_MP3_Play@@YAHPADKKH@Z", my_mp3_play, (void **)&real_mp3_play);
    if (mfx) {
        static void *real_mixer_set;
        hook_iat(mfx, "winmm.dll", "mixerSetControlDetails", my_mixerSetControlDetails, &real_mixer_set);
    }
    video_install(game);
    install_indeo();
}
