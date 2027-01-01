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
enum { LT = 16, RT, LEFT, RIGHT, DOWN, UP, LOOKL, LOOKR, LOOKD, LOOKU, HORN, HANDBRAKE, YAWL, YAWR, PITCHF, PITCHB, GEAR, ACTIONS };
static const char *NAMES[ACTIONS] = { "DpadUp", "DpadDown", "DpadLeft", "DpadRight", "Menu", "View", "LS", "RS", "LB", "RB", 0, 0, "A", "B", "X", "Y",   // the bits of XINPUT_GAMEPAD
    "LT", "RT", "MoveLeft", "MoveRight", "MoveDown", "MoveUp", "LookLeft", "LookRight", "LookDown", "LookUp", "Horn", "Handbrake", "AircraftYawLeft", "AircraftYawRight", "AircraftPitchForward", "AircraftPitchBack", "AircraftGear" };
static const char *STOCK = "MoveUp=W\nMoveDown=S\nMoveLeft=A\nMoveRight=D\nRT=Mouse1\nLT=Mouse2\nA=Shift,Enter\nB=R,Backspace\nX=Space\nY=F\nLB=Tab\nRB=Q,Mouse5\nLS=Ctrl\nRS=C,Mouse3\nMenu=Esc\nView=V\n"
    "DpadUp=Up\nDpadDown=Down\nDpadLeft=Left\nDpadRight=E,Right\nLookUp=I\nLookDown=K\nLookLeft=J\nLookRight=L\nHorn=N\nHandbrake=Space\nAircraftYawLeft=Q\nAircraftYawRight=E\nAircraftPitchForward=Shift\nAircraftPitchBack=Ctrl\nAircraftGear=G\n";
struct Keys { std::vector<BYTE> k[ACTIONS]; float aim = 0.0015f; bool invert = false, on = true; };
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
        int a = -1; for (int k = 0; k < ACTIONS; k++) if (NAMES[k] && !_stricmp(NAMES[k], n.c_str())) a = k; if (a < 0) { log("mnk: unknown line: %s\n", l.c_str()); continue; }
        o.k[a].clear(); for (size_t p = 0; p <= v.size();) { size_t c = v.find(',', p); if (c == std::string::npos) c = v.size(); std::string w = v.substr(p, c - p); int vk = key(w); if (vk) o.k[a].push_back((BYTE)vk); else if (!w.empty() && _stricmp(w.c_str(), "none")) log("mnk: unknown key: %s\n", w.c_str()); p = c + 1; } } }
// mouse-keyboard.ini beside cnf.exe, read again when it changes
static void load() { static FILETIME was = { 1 }; static DWORD next; DWORD now = GetTickCount(); if ((int)(now - next) < 0) return; next = now + 1000;
    char p[MAX_PATH]; GetModuleFileNameA(0, p, sizeof p); char *s = strrchr(p, '\\'); if (!s) return; strcpy(s + 1, "mouse-keyboard.ini"); WIN32_FILE_ATTRIBUTE_DATA a = {}; GetFileAttributesExA(p, GetFileExInfoStandard, &a); if (!CompareFileTime(&a.ftLastWriteTime, &was)) return; was = a.ftLastWriteTime;
    std::string t; if (FILE *f = fopen(p, "rb")) { char b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, f))) t.append(b, n); fclose(f); }
    Keys k; parse(k, STOCK); parse(k, t); AcquireSRWLockExclusive(&lock); keys = k; ReleaseSRWLockExclusive(&lock); log("mnk: keys read, %u bytes of changes, sensitivity %g\n", (unsigned)t.size(), k.aim); }

// ---- the mouse: cnf reads the raw packets for itself, and they are counted as they pass
static volatile LONG dx, dy, wheel, captured; static volatile LONG used;
typedef UINT(WINAPI *grid)(HRAWINPUT, UINT, LPVOID, PUINT, UINT); static grid o_grid;
static UINT WINAPI m_grid(HRAWINPUT h, UINT c, LPVOID o, PUINT n, UINT z) { UINT r = o_grid(h, c, o, n, z); if (r == (UINT)-1 || c != RID_INPUT || !o || r < sizeof(RAWINPUTHEADER)) return r; RAWINPUT *i = (RAWINPUT *)o; if (i->header.dwType != RIM_TYPEMOUSE) return r;
    RAWMOUSE &m = i->data.mouse; if (captured && !(m.usFlags & MOUSE_MOVE_ABSOLUTE)) { InterlockedExchangeAdd(&dx, m.lLastX); InterlockedExchangeAdd(&dy, m.lLastY); } if (m.usButtonFlags & RI_MOUSE_WHEEL) InterlockedExchangeAdd(&wheel, (SHORT)m.usButtonData); return r; }

// ---- the camera: the title's function that fills the heading and pitch both cameras take, with the mouse added after it
typedef ULONG64 (*pull)(BYTE *, ULONG64, ULONG64, ULONG64); static pull o_pull; static volatile DWORD looked;   // when it last let itself be turned
static ULONG64 m_pull(BYTE *b, ULONG64 a, ULONG64 c, ULONG64 d) { ULONG64 r = o_pull(b, a, c, d); auto F = [&](int at) -> float & { return *(float *)(b + at); };
    // the title has taken the camera away (a cutscene, a minigame): leave it alone
    if (!*(DWORD *)(b + 0x34c) || (F(0x20) == 0 && F(0x24) == 0) || (F(0x30) == 0 && F(0x34) == 0)) return r;
    looked = GetTickCount(); if (!captured) return r; static SRWLOCK l = SRWLOCK_INIT; static BYTE *last; static DWORD tick; static LONG lx, ly; DWORD now = *(volatile DWORD *)(TITLE + 0xabbef40); LONG x, y;
    AcquireSRWLockExclusive(&l); if (last && last != b && tick == now) x = lx, y = ly;   // the second camera of the same moment gets the same
    else { x = lx = InterlockedExchange(&dx, 0); y = ly = InterlockedExchange(&dy, 0); last = b; tick = now; } ReleaseSRWLockExclusive(&l);
    if (!x && !y) return r; auto zoom = [&](int at) { float z = F(at); return z >= 0.02f && z <= 2 ? z : 1.f; };
    AcquireSRWLockShared(&lock); float s = keys.aim; bool inv = keys.invert; ReleaseSRWLockShared(&lock);
    F(0) = (isfinite(F(0)) ? F(0) : 0) - x * s * zoom(0x30); F(4) = (isfinite(F(4)) ? F(4) : 0) + (inv ? y : -y) * s * zoom(0x34); F(0x8c) = 1; *(DWORD *)(b + 0x90) = now; b[0x94] = 1; return r; }
static DWORD WINAPI hook(void *) { BYTE *p = (BYTE *)(TITLE + 0xe4e3d0); static const BYTE was[18] = { 0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xec, 0x58, 0xc5, 0x78, 0x29, 0x44, 0x24, 0x40 };
    for (int k = 0; k < 60000; k++, Sleep(1)) { BYTE b[18]; if (!get((ULONG64)p, b, 18) || memcmp(b, was, 18)) continue;
        BYTE *t = (BYTE *)VirtualAlloc(0, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE); if (!t) break; auto jump = [](BYTE *at, void *to) { static const BYTE j[6] = { 0xff, 0x25 }; memcpy(at, j, 6); memcpy(at + 6, &to, 8); };
        memcpy(t, was, 18); jump(t + 18, p + 18); o_pull = (pull)t; DWORD o; if (!VirtualProtect(p, 18, PAGE_EXECUTE_READWRITE, &o)) break; jump(p, (void *)m_pull); memset(p + 14, 0x90, 4); VirtualProtect(p, 18, o, &o); FlushInstructionCache(GetCurrentProcess(), p, 18); ready = 1; log("mnk: the mouse turns the camera (after %d ms)\n", k); return 0; }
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
    static BYTE ignore[256]; static float sx, sy; static bool away = true; static DWORD step, looked_up;
    if (!k.on || pid != GetCurrentProcessId() || (cnf_menu && cnf_menu())) { hold(w, false); wheel = 0; away = true; return; }
    if (now - stale > 15) { stale = now; sc = screen(); st = sc == MENU ? FOOT : seat(); static int told = -1; if (verbose && told != sc * 8 + st) { told = sc * 8 + st; log("mnk: screen %d (0 world, 1 weapon wheel, 2 menu) seat %d (0 foot, 1 car, 2 boat, 3 aircraft, 4 passenger)\n", sc, st); } }
    // a button or key held since before the game had them does nothing until it is let go
    BYTE down[256] = {}; static std::vector<BYTE> all; if (now - looked_up > 1000 || all.empty()) looked_up = now, watch(k, all); for (BYTE v : all) { down[v] = GetAsyncKeyState(v) < 0; if (away || ((sc == MENU) != (prev == MENU) && v < 7)) ignore[v] = down[v]; else if (!down[v]) ignore[v] = 0; if (ignore[v]) down[v] = 0; } away = false; prev = sc; hold(w, used && sc != MENU);
    auto on = [&](int a) { for (BYTE v : k.k[a]) if (down[v]) return true; return false; }; auto has = [&](int a, int v) { for (BYTE q : k.k[a]) if (q == v) return true; return false; };
    bool drive = sc == WORLD && (st == CAR || st == BOAT), fly = sc == WORLD && st == AIR, mouse = sc != MENU; WORD b = 0; float lt = 0, rt = 0, x = (float)(on(RIGHT) - on(LEFT)), y = (float)(on(UP) - on(DOWN));
    for (int a = 0; a < 16; a++) if (NAMES[a]) for (BYTE v : k.k[a]) { if (!down[v] || (sc == MENU && v < 7)) continue;
        if (drive && (v == VK_SHIFT || v == VK_CONTROL || has(HORN, v) || (st == CAR && has(HANDBRAKE, v)))) continue; if (fly && (has(YAWL, v) || has(YAWR, v) || has(PITCHF, v) || has(PITCHB, v) || has(GEAR, v))) continue; b |= 1 << a; }
    if (mouse && !drive) { lt = on(LT); rt = on(RT); }
    if (drive) { rt = on(UP); lt = on(DOWN); y = (float)((down[VK_SHIFT] != 0) - (down[VK_CONTROL] != 0)); if (on(RT)) b |= XINPUT_GAMEPAD_RIGHT_SHOULDER; if (on(HORN)) b |= XINPUT_GAMEPAD_LEFT_THUMB; if (st == CAR && on(HANDBRAKE)) b |= XINPUT_GAMEPAD_A; }
    if (fly) { rt = fmaxf(rt, on(UP)); lt = fmaxf(lt, on(DOWN)); y = (float)(on(PITCHF) - on(PITCHB)); if (on(YAWL)) b |= XINPUT_GAMEPAD_X; if (on(YAWR)) b |= XINPUT_GAMEPAD_B; if (on(GEAR)) b |= XINPUT_GAMEPAD_LEFT_THUMB; }
    if (sc == MENU) { if (down[1]) b |= XINPUT_GAMEPAD_A; if (down[2]) b |= XINPUT_GAMEPAD_B;   // the wheel: a press for each notch, with a gap
        static int dir; static DWORD since; if (dir && now - since > 110) dir = 0; if (!dir && (wheel >= 120 || wheel <= -120)) { dir = wheel > 0 ? 1 : -1; InterlockedExchangeAdd(&wheel, -120 * dir); since = now; } if (dir && now - since < 70) b |= dir > 0 ? XINPUT_GAMEPAD_DPAD_UP : XINPUT_GAMEPAD_DPAD_DOWN; } else wheel = 0;
    // the right stick: on the weapon wheel it points where the mouse went; where the title holds the camera itself, it follows the mouse
    float rx = (float)(on(LOOKR) - on(LOOKL)), ry = (float)(on(LOOKU) - on(LOOKD)); float dt = (float)(now - step); step = now; bool loose = sc == WORLD && now - looked > 250;
    if (sc == WHEEL || loose) { if (loose) { float f = expf(-dt / 60); sx *= f; sy *= f; } sx += InterlockedExchange(&dx, 0) * 0.02f; sy -= InterlockedExchange(&dy, 0) * 0.02f; float n = sqrtf(sx * sx + sy * sy); if (n > 1) sx /= n, sy /= n; if (!rx && !ry) rx = sx, ry = sy; } else sx = sy = 0;
    auto axis = [](float &p, float &q) { float n = sqrtf(p * p + q * q); if (n > 1) p /= n, q /= n; }; axis(x, y); axis(rx, ry);
    g.wButtons = b; g.bLeftTrigger = (BYTE)(lt * 255); g.bRightTrigger = (BYTE)(rt * 255); g.sThumbLX = (SHORT)(x * 32767); g.sThumbLY = (SHORT)(y * 32767); g.sThumbRX = (SHORT)(rx * 32767); g.sThumbRY = (SHORT)(ry * 32767); }

bool verbose;   // CNF_SHIM_MNK=2: every change of the pad is written to the log
static const DWORD PAD = 3;   // the last of XInput's four; a real pad there goes first
typedef DWORD(WINAPI *gst)(DWORD, XINPUT_STATE *); typedef DWORD(WINAPI *sst)(DWORD, XINPUT_VIBRATION *); typedef DWORD(WINAPI *gcp)(DWORD, DWORD, XINPUT_CAPABILITIES *); static gst o_gst; static sst o_sst; static gcp o_gcp;
static DWORD WINAPI m_gst(DWORD u, XINPUT_STATE *s) { DWORD r = o_gst(u, s); if (u != PAD || !r || !s) return r; static XINPUT_GAMEPAD last; static DWORD n; static XINPUT_GAMEPAD g; static DWORD at; DWORD now = GetTickCount(); if (now - at >= 4) { at = now; g = {}; make(g); }
    if (memcmp(&g, &last, sizeof g)) { last = g; n++; if (verbose) log("mnk: %lu ms: buttons %04x triggers %d %d left %d %d right %d %d\n", now, g.wButtons, g.bLeftTrigger, g.bRightTrigger, g.sThumbLX, g.sThumbLY, g.sThumbRX, g.sThumbRY); if (!used) log("mnk: first key, the keyboard is a pad now\n"); used = 1; }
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
