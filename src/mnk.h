// mnk.h: mouse and keyboard for cnf. The keys become a fourth XInput pad; the mouse turns the title's own camera 1:1.
// What is known of the title here (its camera, its state, who sits where) and the stock keys come from VODKA's
// mouselook.rs, vehicle.rs and mnk.rs, which took them from Darner and others; all GPL-3.0. The addresses are of title
// build 1.0.2.1 and are used only when the code there is the expected one.
#pragma once
#include <windows.h>
#include <xinput.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
namespace mnk {
static void (*log)(const char *, ...); extern bool verbose;

// ---- the title's memory, read so that a bad pointer is an answer and not a crash
static const ULONG64 TITLE = 0x140000000ull;
static bool get(ULONG64 at, void *o, SIZE_T n) { SIZE_T r = 0; return at >= 0x10000 && !(at >> 47) && ReadProcessMemory(GetCurrentProcess(), (void *)at, o, n, &r) && r == n; }
template <class T> static T rd(ULONG64 at, T bad = T()) { T v; return get(at, &v, sizeof v) ? v : bad; }
template <class T> static T gl(ULONG64 rva, T bad = T()) { return rd<T>(TITLE + rva, bad); }

static volatile LONG ready;   // the title is the known build and its camera is hooked
static bool hud(DWORD hash) { ULONG64 m = gl<ULONG64>(0x999abd8), e = rd<ULONG64>(m + 0x20); int lo = 0, hi = rd<WORD>(m + 0x28); if (hi > 4096) return false;
    while (lo < hi) { int k = (lo + hi) / 2; DWORD h = rd<DWORD>(e + 16 * k); if (h < hash) lo = k + 1; else if (h > hash) hi = k; else {
        ULONG64 c = rd<ULONG64>(e + 16 * k + 8); if (rd<ULONG64>(rd<ULONG64>(c) + 0x28) != TITLE + 0x4df8430) return false;
        if (rd<BYTE>(c + 0x3a) != 2 || rd<WORD>(c + 0x38)) return false; DWORD v = rd<DWORD>(c + 0x34); return (v & 2) || !(v & 1); } }
    return false; }
enum Screen { WORLD, WHEEL, MENU };
static Screen screen() {
    if (!ready || gl<BYTE>(0x9848c01, 1) || gl<BYTE>(0xabbe2e0, 1) || gl<BYTE>(0xabbe2e1, 1) || gl<BYTE>(0x7446278, 1) || !gl<ULONG64>(0xab56e38)) return MENU;
    if (hud(0x01c46ad2) || hud(0x4ce02008)) return MENU;
    if (hud(0x2c790e9c)) return WHEEL;
    return gl<DWORD>(0x7453ed0) || rd<DWORD>(gl<ULONG64>(0x9e24df8) + 0x14) ? MENU : WORLD; }

enum Seat { FOOT, CAR, BOAT, AIR, PASSENGER };
static ULONG64 comp(ULONG64 stride_at, ULONG64 map_at, ULONG64 pools_at, DWORD handle, int id) {
    DWORD st = rd<DWORD>(stride_at); DWORD e = handle & 0x1ffff; if (e >= 0x10000 || st > 0x400 || id >= (int)st) return 0;
    WORD slot = rd<WORD>(rd<ULONG64>(map_at) + 2ull * (e * st + id), 0xffff); if (slot == 0xffff) return 0;
    ULONG64 p = rd<ULONG64>(pools_at) + 16 * id, base = rd<ULONG64>(p), size = rd<ULONG64>(p + 8); return base && size && size <= 0x40000 ? base + slot * size : 0; }
static ULONG64 ped_of(DWORD ref) { DWORD i = ref & 0x1ffff; if (i == 0x1ffff) return 0; ULONG64 p = gl<ULONG64>(0xabb6918); if (!p) p = gl<ULONG64>(0xabbe7d8);
    DWORD f = rd<DWORD>(rd<ULONG64>(p + 0x28) + 4ull * i), m = rd<DWORD>(p + 0x30); return m && (f & m) == m && (f & 0x7fe0000) == (ref & 0xfffe0000) ? rd<ULONG64>(p) + (ULONG64)i * rd<DWORD>(p + 8) : 0; }
static Seat seat() { ULONG64 me = gl<ULONG64>(0xab56e38), car = 0; if (rd<BYTE>(me + 0x30) != 3) return FOOT; DWORD h = rd<DWORD>(me + 0x9c); if ((h & 0x3e0000) != 0x60000) return FOOT;
    auto pc = [&](int id) { return comp(TITLE + 0xabbeecc, TITLE + 0xabbeed8, TITLE + 0xabbeee8, h, id); };
    ULONG64 c = pc(0x47); if (c && rd<DWORD>(c + 0x10) & 0x20) car = rd<ULONG64>(c + 0x898);
    if (rd<BYTE>(car + 0x30) != 2) { c = pc(0x46); car = c && rd<BYTE>(c + 0xdb2) & 1 ? rd<ULONG64>(c + 0xda0) : 0; if (rd<BYTE>(car + 0x30) != 2) return FOOT; }
    DWORD vh = rd<DWORD>(car + 0x9c); if ((vh & 0x3e0000) != 0x40000) return PASSENGER;
    ULONG64 reg = TITLE + 0xabbf3b0 + (vh >> 17 & 31) * 0x238ull, s = comp(reg + 0x14, reg + 0x20, reg + 0x30, vh, rd<BYTE>(reg + 0x77, 0xff)); if (!s) return PASSENGER;
    s += 0x40; BYTE d = rd<BYTE>(s, 0xff); if (d > 15 || ped_of(rd<DWORD>(s + 0x44 + 4 * d, ~0u)) != me) return PASSENGER;
    DWORD t = rd<DWORD>(rd<ULONG64>((car & ~15ull) + 0x20) + 0x1dc, 99); return t < 32 && 0x62 >> t & 1 ? AIR : t < 32 && 0xe00 >> t & 1 ? BOAT : CAR; }

// ---- the keys
// What a key does is one of the title's own actions, not a button: the title says on which button of a pad an action is now
// (its controller schemes differ), and that button is pressed. The number after an action is the button taken when the title
// does not say: the title's order, as in SRC.
static const WORD SRC[16] = { XINPUT_GAMEPAD_DPAD_UP, XINPUT_GAMEPAD_DPAD_RIGHT, XINPUT_GAMEPAD_DPAD_DOWN, XINPUT_GAMEPAD_DPAD_LEFT, XINPUT_GAMEPAD_Y, XINPUT_GAMEPAD_B, XINPUT_GAMEPAD_A, XINPUT_GAMEPAD_X, XINPUT_GAMEPAD_LEFT_SHOULDER, 0 /* LT */, XINPUT_GAMEPAD_LEFT_THUMB, XINPUT_GAMEPAD_RIGHT_SHOULDER, 0 /* RT */, XINPUT_GAMEPAD_RIGHT_THUMB, XINPUT_GAMEPAD_BACK, XINPUT_GAMEPAD_START };
enum { S_LT = 9, S_RT = 12, CHORD = 32 };   // CHORD + a button: pressed while D-pad down is held, as the title wants it
enum Where { PAD_ALL, ON_FOOT, IN_CAR, IN_AIR, IN_MENU, MOVE };
struct Act { const char *name; Where where; const char *keys; int src; const char *inputs; };
enum { UP, DOWN, LEFT, RIGHT, LOOKU, LOOKD, LOOKL, LOOKR, FIRST };
static const Act ACTS[] = {
    { "MoveUp", MOVE, "W", 0, "" }, { "MoveDown", MOVE, "S", 0, "" }, { "MoveLeft", MOVE, "A", 0, "" }, { "MoveRight", MOVE, "D", 0, "" }, { "LookUp", MOVE, "", 0, "" }, { "LookDown", MOVE, "", 0, "" }, { "LookLeft", MOVE, "", 0, "" }, { "LookRight", MOVE, "", 0, "" },
    { "Attack", ON_FOOT, "Mouse1", S_RT, "ATTACK" }, { "Aim", ON_FOOT, "Mouse2", S_LT, "AIM" }, { "Sprint", ON_FOOT, "Shift", 10, "SPRINT" }, { "Jump", ON_FOOT, "Space", 6, "JUMP" }, { "Crouch", ON_FOOT, "Ctrl", 5, "DUCK" }, { "Reload", ON_FOOT, "R", 7, "RELOAD" }, { "Cover", ON_FOOT, "Q", 11, "COVER" },
    { "Enter", ON_FOOT, "F", 4, "ENTER" }, { "Interact", ON_FOOT, "E", 1, "CONTEXT" }, { "LookBehind", ON_FOOT, "C", 13, "LOOK_BEHIND" }, { "Throw", ON_FOOT, "G", 1, "DETONATE" }, { "Shoulder", ON_FOOT, "X", 3, "SWITCH_SHOULDER" },
    { "CarGas", IN_CAR, "W", S_RT, "VEH_CAR_ACCELERATE VEH_BOAT_ACCELERATE VEH_ACCELERATE" }, { "CarBrake", IN_CAR, "S", S_LT, "VEH_CAR_BRAKE VEH_BOAT_BRAKE VEH_BRAKE" }, { "CarHandbrake", IN_CAR, "Space", 6, "VEH_HANDBRAKE" }, { "CarExit", IN_CAR, "F", 4, "VEH_EXIT" }, { "CarHorn", IN_CAR, "E", 10, "VEH_HORN" },
    { "CarAttack", IN_CAR, "Mouse1", 11, "VEH_CAR_ATTACK VEH_BOAT_ATTACK VEH_ATTACK" }, { "CarLights", IN_CAR, "H", 5, "VEH_HEADLIGHT_NEXT" }, { "CarRadio", IN_CAR, "Q", 3, "VEH_OPEN_VEHICLE_MENU" }, { "CarCinema", IN_CAR, "R", 13, "CINEMATIC_CAM_HOLD" }, { "CarDuck", IN_CAR, "X", 5, "VEH_DUCK" }, { "CarLookBehind", IN_CAR, "C", 13, "VEH_LOOK_BEHIND VEH_CAR_LOOK_BEHIND LOOK_BEHIND" },
    { "AirUp", IN_AIR, "W", S_RT, "" }, { "AirDown", IN_AIR, "S", S_LT, "" }, { "AirYawLeft", IN_AIR, "Q", 7, "VEH_FLY_YAW_LEFT VEH_PLANE_YAW_LEFT" }, { "AirYawRight", IN_AIR, "E", 5, "VEH_FLY_YAW_RIGHT VEH_PLANE_YAW_RIGHT" }, { "AirAttack", IN_AIR, "Mouse1,Space", 11, "VEH_FLY_ATTACK VEH_PLANE_ATTACK" }, { "AirGear", IN_AIR, "G", 10, "" }, { "AirExit", IN_AIR, "F", 4, "VEH_EXIT" }, { "AirLookBehind", IN_AIR, "C", 13, "VEH_LOOK_BEHIND" },
    { "MenuChoose", IN_MENU, "Enter,Space,Mouse1", 6, "" }, { "MenuBack", IN_MENU, "Backspace,Mouse2", 5, "" }, { "MenuLeftTab", IN_MENU, "Q", 8, "" }, { "MenuRightTab", IN_MENU, "E", 11, "" }, { "MenuX", IN_MENU, "X", 7, "" }, { "MenuY", IN_MENU, "F", 4, "" }, { "MenuLT", IN_MENU, "Z", S_LT, "" }, { "MenuRT", IN_MENU, "C", S_RT, "" },
    { "WeaponWheel", PAD_ALL, "Tab", 8, "" }, { "Map", PAD_ALL, "M", 14, "" }, { "Camera", PAD_ALL, "V", CHORD + 7, "" }, { "Pause", PAD_ALL, "Esc,P", 15, "" }, { "PadUp", PAD_ALL, "Up", 0, "" }, { "PadRight", PAD_ALL, "Right", 1, "" }, { "PadDown", PAD_ALL, "Down", 2, "" }, { "PadLeft", PAD_ALL, "Left", 3, "" },
    { "PadA", PAD_ALL, "Enter", 6, "" }, { "PadB", PAD_ALL, "Backspace", 5, "" }, { "PadX", PAD_ALL, "", 7, "" }, { "PadY", PAD_ALL, "", 4, "" }, { "PadLB", PAD_ALL, "", 8, "" }, { "PadRB", PAD_ALL, "", 11, "" }, { "PadLT", PAD_ALL, "", S_LT, "" }, { "PadRT", PAD_ALL, "", S_RT, "" }, { "PadLS", PAD_ALL, "CapsLock", 10, "" }, { "PadRS", PAD_ALL, "CapsLock", 13, "" } };
enum { ACTIONS = sizeof ACTS / sizeof *ACTS };
static DWORD joaat(const char *p, size_t n) { DWORD h = 0; for (size_t k = 0; k < n; k++) { h += (BYTE)tolower(p[k]); h += h << 10; h ^= h >> 6; } h += h << 3; h ^= h >> 11; return h + (h << 15); }
struct Want { DWORD hash; int act, rank; }; static std::vector<Want> wants; static signed char on_src[ACTIONS]; static bool known;   // the button each action is on now; -1: the title does not say
// reads the title's table: for each button, the mappings that are in force, and the action of each
static void where_are_they() { if (wants.empty()) for (int a = 0; a < ACTIONS; a++) { int rank = 0; for (const char *p = ACTS[a].inputs; *p;) { const char *e = strchr(p, ' '); if (!e) e = p + strlen(p); std::string n = "input_" + std::string(p, e); wants.push_back({ joaat(n.c_str(), n.size()), a, rank++ }); p = *e ? e + 1 : e; } }
    int best[ACTIONS]; for (int a = 0; a < ACTIONS; a++) on_src[a] = -1, best[a] = 99; known = true; DWORD n = gl<DWORD>(0xab77bd4), g = gl<DWORD>(0xab77e80) & 0xfffffff; ULONG64 c = gl<ULONG64>(0xab77bd8), gp = gl<ULONG64>(0xab77e88); if (g > 64) return; static BYTE b[0x790]; static ULONG64 list[256];
    for (DWORD k = 0; k < g; k++) { if (!get(gp + k * 0x790ull, b, sizeof b)) return; for (int j = 0; j < 16; j++) { if (b[j] >= 0x80) continue; BYTE *q = b + 16 + j * 0x78; DWORD key = *(DWORD *)q - 0x3000; if (key > 15) continue;
        for (int o : { 0xc, 0x1c }) { DWORD m = *(DWORD *)(q + o); if (!m || m > 256 || !get(*(ULONG64 *)(q + o + 4), list, 8 * m)) continue; for (DWORD i = 0; i < m; i++) { BYTE x[0x42]; if (!get(list[i], x, sizeof x) || x[0x41] != 1) continue; WORD id = *(WORD *)(x + 0x18); if (id >= n) continue;
            static std::vector<DWORD> hashes; static ULONG64 table; if (table != c || hashes.size() != n) { table = c; hashes.assign(n, 0); } if (!hashes[id]) hashes[id] = rd<DWORD>(c + id * 0x160ull + 0x128); DWORD h = hashes[id]; ULONG64 ent = 0; DWORD first[2];
            for (Want &w : wants) if (w.hash == h && w.rank < best[w.act] && rd<BYTE>(c + id * 0x160ull + 0x158) & 2) { if (!ent) ent = rd<ULONG64>(*(ULONG64 *)(x + 0x10) + 8); if (!get(ent, first, 8) || first[0] != key + 0x3000 || (first[1] != 0xf000)) break; best[w.act] = w.rank; on_src[w.act] = (signed char)key; } } } } } }
struct Keys { std::vector<BYTE> k[ACTIONS]; float aim = 0.0007f, center = 2.5f; bool invert = false, on = true; };
static Keys keys; static SRWLOCK lock = SRWLOCK_INIT;
static int key(std::string s) { static const struct { const char *n; int v; } T[] = { { "Mouse1", 1 }, { "Mouse2", 2 }, { "Mouse3", 4 }, { "Mouse4", 5 }, { "Mouse5", 6 }, { "Backspace", 8 }, { "Tab", 9 }, { "Enter", 13 }, { "Shift", 16 }, { "Ctrl", 17 }, { "Alt", 18 }, { "CapsLock", 20 }, { "Esc", 27 }, { "Space", 32 },
        { "PageUp", 33 }, { "PageDown", 34 }, { "End", 35 }, { "Home", 36 }, { "Left", 37 }, { "Up", 38 }, { "Right", 39 }, { "Down", 40 }, { "Insert", 45 }, { "Delete", 46 }, { "LShift", 0xa0 }, { "RShift", 0xa1 }, { "LCtrl", 0xa2 }, { "RCtrl", 0xa3 }, { "LAlt", 0xa4 }, { "RAlt", 0xa5 } };
    for (auto &t : T) if (!_stricmp(t.n, s.c_str())) return t.v;
    if (s.size() == 1 && isalnum((BYTE)s[0])) return toupper((BYTE)s[0]); if (toupper(s[0]) == 'F' && atoi(s.c_str() + 1) > 0 && atoi(s.c_str() + 1) < 25) return 0x6f + atoi(s.c_str() + 1);
    if (!_strnicmp(s.c_str(), "Num", 3) && s.size() == 4 && isdigit((BYTE)s[3])) return 0x60 + s[3] - '0'; return 0; }
static void parse(Keys &o, const std::string &text) { size_t at = 0; while (at < text.size()) { size_t e = text.find('\n', at); if (e == std::string::npos) e = text.size(); std::string l; for (char c : text.substr(at, e - at)) { if (c == '#') break; if (!isspace((BYTE)c)) l += c; } at = e + 1;
        size_t q = l.find('='); if (q == std::string::npos) continue; std::string n = l.substr(0, q), v = l.substr(q + 1);
        if (!_stricmp(n.c_str(), "Enabled")) { o.on = atoi(v.c_str()) != 0; continue; } if (!_stricmp(n.c_str(), "InvertY")) { o.invert = atoi(v.c_str()) != 0; continue; }
        if (!_stricmp(n.c_str(), "AimSensitivity")) { float f = (float)atof(v.c_str()); if (f >= 0.00005f && f <= 0.05f) o.aim = f; continue; }
        if (!_stricmp(n.c_str(), "CarCameraReturn")) { float f = (float)atof(v.c_str()); if (f >= 0 && f <= 60) o.center = f; continue; }
        int a = -1; for (int k = 0; k < ACTIONS; k++) if (!_stricmp(ACTS[k].name, n.c_str())) a = k; if (a < 0) { log("mnk: unknown line: %s\n", l.c_str()); continue; }
        o.k[a].clear(); for (size_t p = 0; p <= v.size();) { size_t c = v.find(',', p); if (c == std::string::npos) c = v.size(); std::string w = v.substr(p, c - p); int vk = key(w); if (vk) o.k[a].push_back((BYTE)vk); else if (!w.empty() && _stricmp(w.c_str(), "none")) log("mnk: unknown key: %s\n", w.c_str()); p = c + 1; } } }
// mouse-keyboard.ini beside cnf.exe, read again when it changes
static void load() { static FILETIME was = { 1 }; static DWORD next; DWORD now = GetTickCount(); if ((int)(now - next) < 0) return; next = now + 1000;
    char p[MAX_PATH]; GetModuleFileNameA(0, p, sizeof p); char *s = strrchr(p, '\\'); if (!s) return; strcpy(s + 1, "mouse-keyboard.ini"); WIN32_FILE_ATTRIBUTE_DATA a = {}; GetFileAttributesExA(p, GetFileExInfoStandard, &a); if (!CompareFileTime(&a.ftLastWriteTime, &was)) return; was = a.ftLastWriteTime;
    std::string t; if (FILE *f = fopen(p, "rb")) { char b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, f))) t.append(b, n); fclose(f); }
    Keys k; for (auto &a : ACTS) parse(k, std::string(a.name) + "=" + a.keys); parse(k, t); AcquireSRWLockExclusive(&lock); keys = k; ReleaseSRWLockExclusive(&lock); log("mnk: keys read, %u bytes of changes, sensitivity %g\n", (unsigned)t.size(), k.aim); }

// CNF_SHIM_MNK=2: the last seconds of mouse packets, camera calls and pad polls, and the title's table of controls, in files beside the log
struct Ev { char what; LONG64 t; LONG a, b; ULONG64 c; }; static Ev evs[6000]; static volatile LONG n_ev;
static LONG64 qpc() { LARGE_INTEGER q, f; QueryPerformanceCounter(&q); QueryPerformanceFrequency(&f); return q.QuadPart * 1000000 / f.QuadPart; }
static void ev(char w, LONG a, LONG b, ULONG64 c) { if (!verbose) return; LONG k = InterlockedIncrement(&n_ev) - 1; if (k < 6000) evs[k] = { w, qpc(), a, b, c }; }
static FILE *beside(const char *name) { char p[300]; if (!GetEnvironmentVariableA("CNF_SHIM_LOG", p, sizeof p)) return 0; char *q = strrchr(p, '\\'); strcpy(q ? q + 1 : p, name); return fopen(p, "a"); }
static void dump() { if (!verbose) return; static bool done; if (!done && n_ev >= 6000) { done = true; if (FILE *f = beside("mnk-trace.txt")) { for (Ev &e : evs) fprintf(f, "%c %lld %ld %ld %llx\n", e.what, e.t, e.a, e.b, e.c); fclose(f); } } }
static void controls(int seat) { FILE *f = beside("mnk-controls.txt"); if (!f) return; DWORD n = gl<DWORD>(0xab77bd4); ULONG64 c = gl<ULONG64>(0xab77bd8); DWORD g = gl<DWORD>(0xab77e80) & 0xfffffff; ULONG64 gp = gl<ULONG64>(0xab77e88); fprintf(f, "seat %d controls %lu groups %lu\n", seat, n, g); std::vector<ULONG64> seen;
    for (DWORD k = 0; k < g && g < 4096; k++) { BYTE b[0x790]; if (!get(gp + k * 0x790ull, b, sizeof b)) continue; for (int j = 0; j < 16; j++) { if (b[j] >= 0x80) continue; BYTE *q = b + 16 + j * 0x78; DWORD key = *(DWORD *)q; if (key < 0x3000 || key > 0x3013) continue;
        for (int o : { 0xc, 0x1c }) { DWORD m = *(DWORD *)(q + o); ULONG64 p = *(ULONG64 *)(q + o + 4); if (m > 256) continue; for (DWORD i = 0; i < m; i++) { ULONG64 x = rd<ULONG64>(p + 8 * i); bool was = false; for (ULONG64 y : seen) was |= y == x; if (was || rd<BYTE>(x + 0x41) != 1) continue; seen.push_back(x);
            WORD id = rd<WORD>(x + 0x18); ULONG64 e = c + id * 0x160ull, set = rd<ULONG64>(x + 0x10), ent = rd<ULONG64>(set + 8); fprintf(f, "%08lx on %d class %llx", rd<DWORD>(e + 0x128), rd<BYTE>(e + 0x158) >> 1 & 1, rd<ULONG64>(x) - TITLE); DWORD z = rd<DWORD>(set + 4); for (DWORD i = 0; i < z && z < 33; i++) fprintf(f, " %lx+%lx/%lx", rd<DWORD>(ent + 12 * i), rd<DWORD>(ent + 12 * i + 4), rd<DWORD>(ent + 12 * i + 8)); fprintf(f, "\n"); } } } }
    fclose(f); }
// ---- the mouse: cnf reads the raw packets for itself, and they are counted as they pass
static volatile LONG dx, dy, wheel, captured, used; static volatile DWORD moved;   // moved: when the mouse last did
typedef UINT(WINAPI *grid)(HRAWINPUT, UINT, LPVOID, PUINT, UINT); static grid o_grid;
static UINT WINAPI m_grid(HRAWINPUT h, UINT c, LPVOID o, PUINT n, UINT z) { UINT r = o_grid(h, c, o, n, z); if (r == (UINT)-1 || c != RID_INPUT || !o || r < sizeof(RAWINPUTHEADER)) return r; RAWINPUT *i = (RAWINPUT *)o; if (i->header.dwType == RIM_TYPEKEYBOARD && !used && i->data.keyboard.VKey != VK_RETURN) {   // cnf itself takes Enter for the start screen while there is no pad
        used = 1; log("mnk: a key, the keyboard is a pad now\n"); } if (i->header.dwType != RIM_TYPEMOUSE) return r;
    RAWMOUSE &m = i->data.mouse; ev('m', m.lLastX, m.lLastY, m.usFlags); if (captured && !(m.usFlags & MOUSE_MOVE_ABSOLUTE)) { if (m.lLastX || m.lLastY) moved = GetTickCount() | 1; InterlockedExchangeAdd(&dx, m.lLastX); InterlockedExchangeAdd(&dy, m.lLastY); } if (m.usButtonFlags & RI_MOUSE_WHEEL) InterlockedExchangeAdd(&wheel, (SHORT)m.usButtonData); return r; }

// ---- the camera: the title's function that fills the heading and pitch both cameras take, with the mouse added after it
typedef ULONG64 (*pull)(BYTE *, ULONG64, ULONG64, ULONG64); static pull o_pull; static volatile DWORD looked;   // when it last let itself be turned
static ULONG64 m_pull(BYTE *b, ULONG64 a, ULONG64 c, ULONG64 d) { ULONG64 r = o_pull(b, a, c, d); auto F = [&](int at) -> float & { return *(float *)(b + at); };
    // the title has taken the camera away (a cutscene, a minigame): leave it alone
    if (!*(DWORD *)(b + 0x34c) || (F(0x20) == 0 && F(0x24) == 0) || (F(0x30) == 0 && F(0x34) == 0)) return r;
    looked = GetTickCount(); if (!captured) return r; static SRWLOCK l = SRWLOCK_INIT; static BYTE *last; static DWORD tick; static LONG lx, ly; DWORD now = *(volatile DWORD *)(TITLE + 0xabbef40); LONG x, y;
    AcquireSRWLockExclusive(&l); if (last && last != b && tick == now) x = lx, y = ly;   // the second camera of the same moment gets the same
    else { x = lx = InterlockedExchange(&dx, 0); y = ly = InterlockedExchange(&dy, 0); last = b; tick = now; } ReleaseSRWLockExclusive(&l);
    ev('l', x, y, (ULONG64)b << 32 | now); if (!x && !y) return r; auto zoom = [&](int at) { float z = F(at); return z >= 0.02f && z <= 2 ? z : 1.f; };
    AcquireSRWLockShared(&lock); float s = keys.aim; bool inv = keys.invert; ReleaseSRWLockShared(&lock);
    F(0) = (isfinite(F(0)) ? F(0) : 0) - x * s * zoom(0x30); F(4) = (isfinite(F(4)) ? F(4) : 0) + (inv ? y : -y) * s * zoom(0x34); F(0x8c) = 1; *(DWORD *)(b + 0x90) = now; b[0x94] = 1; return r; }
// in a car the title turns the camera back behind it at once; after the mouse moved it waits (as VODKA's VehicleAutoCenter = auto)
typedef ULONG64 (*center)(BYTE *, ULONG64, ULONG64, ULONG64); static center o_center; static volatile LONG seated;
static ULONG64 m_center(BYTE *c, ULONG64 flag, ULONG64 x, ULONG64 y) { DWORD t = moved, wait = (DWORD)(keys.center * 1000); float *h = *(float **)(c + 0xd8), *p = *(float **)(c + 0xe0); bool hold = t && seated && captured && !(flag & 0xff) && (!wait || GetTickCount() - t < wait) && h && p && isfinite(*h) && isfinite(*p); float a[4] = { hold ? *h : 0, hold ? *p : 0, 0, 0 };
    ULONG64 r = o_center(c, flag, x, y); if (!hold) return r; auto F = [&](int at) -> float & { return *(float *)(c + at); }; if (void *o = *(void **)(c + 0xe8)) memcpy(o, a, 16); memcpy(c + 0xf0, a, 16);
    auto rest = [&](int at, float v) { F(at) = v; F(at + 4) = 0; F(at + 16) = v; F(at + 24) = 1; }; rest(0x48, 0); rest(0x64, 0); rest(0x80, a[0]); rest(0x9c, a[1]); F(0x178) = 0; return r; }
// puts a jump to f at the start of a function of the title; what stood there (n bytes, whole instructions) goes before a jump back
static bool detour(BYTE *p, const BYTE *was, int n, void *f, void **old) { BYTE b[32]; if (!get((ULONG64)p, b, n) || memcmp(b, was, n)) return false; BYTE *t = (BYTE *)VirtualAlloc(0, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE); DWORD o; if (!t) return false;
    auto jump = [](BYTE *at, void *to) { static const BYTE j[6] = { 0xff, 0x25 }; memcpy(at, j, 6); memcpy(at + 6, &to, 8); }; memcpy(t, was, n); jump(t + n, p + n); *old = t; if (!VirtualProtect(p, n, PAGE_EXECUTE_READWRITE, &o)) return false; jump(p, f); memset(p + 14, 0x90, n - 14); VirtualProtect(p, n, o, &o); FlushInstructionCache(GetCurrentProcess(), p, n); return true; }
static DWORD WINAPI hook(void *) { BYTE *p = (BYTE *)(TITLE + 0xe4e3d0); static const BYTE was[18] = { 0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xec, 0x58, 0xc5, 0x78, 0x29, 0x44, 0x24, 0x40 };
    static const BYTE was2[14] = { 0x56, 0x57, 0x53, 0x48, 0x83, 0xec, 0x20, 0x48, 0x8b, 0x81, 0xd8, 0, 0, 0 };
    for (int k = 0; k < 60000; k++, Sleep(1)) { if (!detour(p, was, 18, (void *)m_pull, (void **)&o_pull)) continue; bool c = detour((BYTE *)(TITLE + 0xb69900), was2, 14, (void *)m_center, (void **)&o_center); ready = 1; log("mnk: the mouse turns the camera (after %d ms), the camera behind a car waits: %d\n", k, c); return 0; }
    log("mnk: another build of the title: no mouse camera, keys as in menus\n"); return 0; }

// ---- the pad
typedef BYTE (*flag)(); static flag cnf_menu;   // cnf's own "a menu is open", found by the code that picks its cursor
static void find_menu() { BYTE *b = (BYTE *)GetModuleHandleA(0); auto *n = (IMAGE_NT_HEADERS64 *)(b + ((IMAGE_DOS_HEADER *)b)->e_lfanew); auto *s = IMAGE_FIRST_SECTION(n); BYTE *hit = 0; int k = 0;
    for (BYTE *p = b + s->VirtualAddress, *e = p + s->Misc.VirtualSize - 24; p < e; p++) if (p[0] == 0xe8 && p[5] == 0x84 && p[6] == 0xc0 && p[7] == 0x74 && !memcmp(p + 9, "\xba\x00\x7f\x00\x00\x33\xc9\xff\x15", 9)) hit = p, k++;
    if (k == 1) cnf_menu = (flag)(hit + 5 + *(int *)(hit + 1)); log("mnk: cnf's menu flag: %d place(s)\n", k); }
static void hold(HWND w, bool on) { static bool was; RECT r; POINT a = {}, z; if (on && GetClientRect(w, &r)) { z = { r.right, r.bottom }; ClientToScreen(w, &a); ClientToScreen(w, &z); r = { a.x + 1, a.y + 1, z.x - 1, z.y - 1 }; ClipCursor(&r); } else if (was) ClipCursor(0);
    if (on != was) { InterlockedExchange(&dx, 0); InterlockedExchange(&dy, 0); } was = on; captured = on; }
static void watch(const Keys &k, std::vector<BYTE> &v) { bool s[256] = {}; for (int b : { 1, 2, 4, 5, 6, VK_SHIFT, VK_CONTROL }) s[b] = true; for (auto &a : k.k) for (BYTE b : a) s[b] = true; v.clear(); for (int b = 1; b < 256; b++) if (s[b]) v.push_back((BYTE)b); }
static void make(XINPUT_GAMEPAD &g) { load(); AcquireSRWLockShared(&lock); Keys k = keys; ReleaseSRWLockShared(&lock);
    static DWORD stale; static Screen sc = MENU, prev = MENU; static Seat st = FOOT; DWORD now = GetTickCount(), pid = 0; HWND w = GetForegroundWindow(); GetWindowThreadProcessId(w, &pid);
    static BYTE ignore[256]; static float sx, sy; static bool away = true; static DWORD step, looked_up, settled; static int seat_was = -1, chord; static DWORD chord_at;
    if (!k.on || pid != GetCurrentProcessId() || (cnf_menu && cnf_menu())) { hold(w, false); wheel = 0; away = true; return; }
    if (now - stale > 15) { stale = now; sc = screen(); st = sc == MENU ? FOOT : seat(); seated = st != FOOT; if (verbose && settled && sc == WORLD && now - settled > 2000) { settled = 0; controls(st); } static int told = -1; if (verbose && told != sc * 8 + st) { told = sc * 8 + st; settled = now; log("mnk: screen %d (0 world, 1 weapon wheel, 2 menu) seat %d (0 foot, 1 car, 2 boat, 3 aircraft, 4 passenger)\n", sc, st); } }
    // a button or key held since before the game had them does nothing until it is let go
    BYTE down[256] = {}; static std::vector<BYTE> all; if (now - looked_up > 1000 || all.empty()) looked_up = now, watch(k, all); for (BYTE v : all) { down[v] = GetAsyncKeyState(v) < 0; if (away || ((sc == MENU) != (prev == MENU) && v < 7)) ignore[v] = down[v]; else if (!down[v]) ignore[v] = 0; if (ignore[v]) down[v] = 0; } away = false; prev = sc; hold(w, used && sc != MENU);
    auto on = [&](int a) { for (BYTE v : k.k[a]) if (down[v]) return true; return false; };
    static DWORD asked; if (sc == WORLD && (now - asked > 200 || seat_was != st)) { asked = now; seat_was = st; where_are_they(); static signed char said[ACTIONS]; if (verbose && memcmp(said, on_src, sizeof said)) { memcpy(said, on_src, sizeof said); std::string l; for (int a = FIRST; a < ACTIONS; a++) if (on_src[a] >= 0) l += std::string(" ") + ACTS[a].name + "=" + std::to_string(on_src[a]); log("mnk: seat %d:%.240s\n", st, l.c_str()); } }
    bool drive = sc != MENU && (st == CAR || st == BOAT), fly = sc != MENU && st == AIR; Where here = sc == MENU ? IN_MENU : drive || st == PASSENGER ? IN_CAR : fly ? IN_AIR : ON_FOOT; WORD b = 0; float lt = 0, rt = 0, x = (float)(on(RIGHT) - on(LEFT)), y = (float)(on(UP) - on(DOWN));
    if (drive || fly) y = (float)((down[VK_SHIFT] != 0) - (down[VK_CONTROL] != 0));   // lean and pitch
    for (int a = FIRST; a < ACTIONS; a++) { const Act &t = ACTS[a]; if ((t.where != PAD_ALL && t.where != here) || !on(a)) continue; int q = known && on_src[a] >= 0 ? on_src[a] : t.src; if (q < 0) continue; if (q >= CHORD) { if (!chord && t.where != IN_MENU && sc == WORLD) chord = q - CHORD + 1, chord_at = now; continue; } if (q == S_LT) lt = 1; else if (q == S_RT) rt = 1; else b |= SRC[q]; }
    if (chord) { DWORD p = now - chord_at; if (p < 620) b = XINPUT_GAMEPAD_DPAD_DOWN | (p > 380 && p < 500 ? SRC[chord - 1] : 0), lt = drive ? lt : 0; else { bool held = false; for (int a = FIRST; a < ACTIONS; a++) held |= ACTS[a].src == CHORD + chord - 1 && on(a); if (!held) chord = 0; } }   // once for each press
    if (sc == MENU) {   // the wheel: a press for each notch, with a gap
        static int dir; static DWORD since; if (dir && now - since > 110) dir = 0; if (!dir && (wheel >= 120 || wheel <= -120)) { dir = wheel > 0 ? 1 : -1; InterlockedExchangeAdd(&wheel, -120 * dir); since = now; } if (dir && now - since < 70) b |= dir > 0 ? XINPUT_GAMEPAD_DPAD_UP : XINPUT_GAMEPAD_DPAD_DOWN; } else wheel = 0;
    // the right stick: on the weapon wheel it points where the mouse went; where the title holds the camera itself, it follows the mouse
    float rx = (float)(on(LOOKR) - on(LOOKL)), ry = (float)(on(LOOKU) - on(LOOKD)); float dt = (float)(now - step); step = now; bool loose = sc == WORLD && now - looked > 250;
    if (sc == WHEEL || loose) { if (loose) { float f = expf(-dt / 60); sx *= f; sy *= f; } sx += InterlockedExchange(&dx, 0) * 0.02f; sy -= InterlockedExchange(&dy, 0) * 0.02f; float n = sqrtf(sx * sx + sy * sy); if (n > 1) sx /= n, sy /= n; if (!rx && !ry) rx = sx, ry = sy; } else sx = sy = 0;
    auto axis = [](float &p, float &q) { float n = sqrtf(p * p + q * q); if (n > 1) p /= n, q /= n; }; axis(x, y); axis(rx, ry);
    g.wButtons = b; g.bLeftTrigger = (BYTE)(lt * 255); g.bRightTrigger = (BYTE)(rt * 255); g.sThumbLX = (SHORT)(x * 32767); g.sThumbLY = (SHORT)(y * 32767); g.sThumbRX = (SHORT)(rx * 32767); g.sThumbRY = (SHORT)(ry * 32767); }

bool verbose;   // CNF_SHIM_MNK=2: every change of the pad is written to the log
static const DWORD PAD = 3;   // the last of XInput's four; a real pad there goes first
typedef DWORD(WINAPI *gst)(DWORD, XINPUT_STATE *); typedef DWORD(WINAPI *sst)(DWORD, XINPUT_VIBRATION *); typedef DWORD(WINAPI *gcp)(DWORD, DWORD, XINPUT_CAPABILITIES *); static gst o_gst; static sst o_sst; static gcp o_gcp;
static DWORD WINAPI m_gst(DWORD u, XINPUT_STATE *s) { DWORD r = o_gst(u, s); if (u != PAD || !r || !s) return r; static XINPUT_GAMEPAD last; static DWORD n; static XINPUT_GAMEPAD g; static DWORD at; DWORD now = GetTickCount(); if (now - at >= 4) { at = now; g = {}; LONG64 q = verbose ? qpc() : 0; make(g); if (verbose) ev('p', (LONG)(qpc() - q), 0, 0), dump(); }
    if (memcmp(&g, &last, sizeof g)) { last = g; n++; if (verbose) log("mnk: %lu ms: buttons %04x triggers %d %d left %d %d right %d %d\n", now, g.wButtons, g.bLeftTrigger, g.bRightTrigger, g.sThumbLX, g.sThumbLY, g.sThumbRX, g.sThumbRY); used = 1; }
    if (!used) return r;   // not a pad until a key was pressed, and one for good from then on
    s->dwPacketNumber = n; s->Gamepad = g; return 0; }
static DWORD WINAPI m_sst(DWORD u, XINPUT_VIBRATION *v) { DWORD r = o_sst(u, v); return u == PAD && used ? 0 : r; }
static DWORD WINAPI m_gcp(DWORD u, DWORD f, XINPUT_CAPABILITIES *c) { DWORD r = o_gcp(u, f, c); if (u != PAD || !r || !c || !used) return r; memset(c, 0, sizeof *c); c->Type = XINPUT_DEVTYPE_GAMEPAD; c->SubType = XINPUT_DEVSUBTYPE_GAMEPAD; memset(&c->Gamepad, 0xff, sizeof c->Gamepad); return 0; }

static void *swap_import(const char *dll, const char *name, int ordinal, void *f) { BYTE *b = (BYTE *)GetModuleHandleA(0); auto *n = (IMAGE_NT_HEADERS64 *)(b + ((IMAGE_DOS_HEADER *)b)->e_lfanew); auto *d = (IMAGE_IMPORT_DESCRIPTOR *)(b + n->OptionalHeader.DataDirectory[1].VirtualAddress);
    for (; d->Name; d++) if (!_stricmp((char *)b + d->Name, dll)) { auto *t = (ULONG64 *)(b + d->OriginalFirstThunk); auto **a = (void **)(b + d->FirstThunk);
        for (; *t; t++, a++) if (*t >> 63 ? (int)(*t & 0xffff) == ordinal : !strcmp((char *)b + *t + 2, name)) { DWORD o; void *was = *a; if (!VirtualProtect(a, 8, PAGE_READWRITE, &o)) return 0; *a = f; VirtualProtect(a, 8, o, &o); return was; } }
    return 0; }
// the mouse is taken only after the first key too, so that someone who plays with a pad keeps the pointer
// called once, when the device is made
static void start(void (*note)(const char *, ...)) { log = note; char e[4] = ""; GetEnvironmentVariableA("CNF_SHIM_MNK", e, 4); if (e[0] == '0') return; verbose = e[0] == '2'; find_menu(); load();
    // the originals are in place before cnf can reach the replacements
    HMODULE x = GetModuleHandleA("xinput1_4.dll"), u = GetModuleHandleA("user32.dll"); if (!x || !u) { log("mnk: no XInput in this cnf\n"); return; }
    o_gst = (gst)GetProcAddress(x, "XInputGetState"); o_sst = (sst)GetProcAddress(x, "XInputSetState"); o_gcp = (gcp)GetProcAddress(x, "XInputGetCapabilities"); o_grid = (grid)GetProcAddress(u, "GetRawInputData"); if (!o_gst || !o_sst || !o_gcp || !o_grid) return;
    bool ok = swap_import("xinput1_4.dll", "XInputSetState", 3, (void *)m_sst) && swap_import("xinput1_4.dll", "XInputGetCapabilities", 4, (void *)m_gcp) && swap_import("xinput1_4.dll", "XInputGetState", 2, (void *)m_gst) && swap_import("user32.dll", "GetRawInputData", 0, (void *)m_grid);
    log("mnk: %s\n", ok ? "on" : "an import is missing"); if (ok) CloseHandle(CreateThread(0, 0, hook, 0, 0, 0)); }
}
