// Ghostbusters: The Video Game Remastered (PC) - ultrawide / FPS / HUD / cutscene fix
// Proxy dinput8.dll. Every patch site is byte-checked before anything is written.
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

static uint8_t *g;                       // game module base
static const DWORD kTimestamp = 0x5FA8FC04u;  // Steam build, Nov 2020
static char dir[MAX_PATH], logPath[MAX_PATH], ini[MAX_PATH];
static struct { float fps, menuFps, fov; float hudAspect; int vsync, hud, video, unlock, borderless, blur, grain, aniso; } cfg;

// Data that patched game code addresses rip-relative: lives in a page near the exe.
struct Near { float markerScale; float videoZoom; int loadingW; int pad; };
static Near *nd; static uint8_t *code;

static void Log(const char *f, ...) {
    FILE *h = fopen(logPath, "a"); if (!h) return;
    va_list a; va_start(a, f); vfprintf(h, f, a); va_end(a); fputc('\n', h); fclose(h);
}
template <class T> static T &At(uint32_t rva) { return *(T *)(g + rva); }
template <class T> static T Fn(uint32_t rva) { return (T)(g + rva); }

// ---- viewport helpers -------------------------------------------------------
struct VP { float l, t, w, h; };
static bool GetVP(VP &v) {
    v.l = At<float>(0x236b8ec); v.t = At<float>(0x236b904);
    v.w = At<float>(0x236b918) - v.l; v.h = At<float>(0x236b91c) - v.t;
    return v.w >= 1 && v.h >= 1;
}

// ---- FOV value: automatic from the aspect ratio, or picked with the on-screen bar ---
static const float kFovMin = 0.7f, kFovMax = 1.6f;
static float AutoFov(float aspect) {              // 16:9 = 1.0, 21:9 = 1.25, 32:9 = 1.3
    float m = 1 + 0.73f * (aspect / (16.0f / 9.0f) - 1);
    return m < 1 ? 1 : m > 1.3f ? 1.3f : m;
}
static float Aspect() { int w = At<int>(0xdd674c), h = At<int>(0xdd6750); return w > 0 && h > 0 ? (float)w / h : 16.0f / 9.0f; }
static float FovMul() { return cfg.fov > 0 ? cfg.fov : AutoFov(Aspect()); }
static float StepFov(float f, int d) {
    f = roundf(f * 20 + d) / 20;
    return f < kFovMin ? kFovMin : f > kFovMax ? kFovMax : f;
}
static ULONGLONG barUntil;
static void ShowFov(int d) {                      // +1 wider, -1 narrower, 0 back to automatic
    cfg.fov = d ? StepFov(FovMul(), d) : 0;
    char b[16]; snprintf(b, sizeof b, cfg.fov > 0 ? "%.2f" : "0", cfg.fov);
    WritePrivateProfileStringA("GBFix", "FOVMultiplier", b, ini);
    barUntil = GetTickCount64() + 3000;
}
static void Hotkeys() {
    static const struct { int vk, d; } k[] = {{VK_PRIOR, 1}, {VK_ADD, 1}, {VK_OEM_PLUS, 1}, {VK_NEXT, -1}, {VK_SUBTRACT, -1}, {VK_OEM_MINUS, -1}, {VK_HOME, 0}};
    static ULONGLONG next; static bool was;
    bool hit = false; int d = 0;
    if (GetAsyncKeyState(VK_CONTROL) & 0x8000)
        for (auto &e : k) if (GetAsyncKeyState(e.vk) & 0x8000) { hit = true; d = e.d; }
    ULONGLONG now = GetTickCount64();
    if (hit && (!was || (d && now >= next))) {
        DWORD pid = 0; GetWindowThreadProcessId(GetForegroundWindow(), &pid);
        if (pid == GetCurrentProcessId()) ShowFov(d);
        next = now + (was ? 110 : 400);
    }
    was = hit;
}

// ---- FOV bar, drawn with the game's own filled rectangle ---------------------------
static float hfov;                                // last horizontal FOV used in gameplay, degrees
static void Rect(uint32_t argb, float x, float y, float w, float h) {
    Fn<void (*)(uint32_t)>(0x300500)(argb);
    Fn<void (*)(int, int, int, int)>(0x2f6940)((int)x, (int)y, (int)(x + w) - 1, (int)(y + h) - 1);
}
static void Text(const char *t, float x, float y, float u) {
    static const char *set = "0123456789FOVAUT";   // 3x5 pixel font, one octal digit per row
    static const uint16_t g35[] = {075557, 026227, 071747, 071717, 055711, 074717, 074757, 071111, 075757, 075717, 074644, 075557, 055552, 075755, 055557, 072222};
    for (; *t; t++, x += 4 * u) {
        const char *p = strchr(set, *t); if (!p) continue;
        for (int r = 0; r < 5; r++) for (int c = 0; c < 3; c++)
            if (g35[p - set] >> (3 * (4 - r) + 2 - c) & 1) Rect(0xffffffff, x + c * u, y + r * u, u, u);
    }
}
static void DrawBar(int W, int H) {
    float u = floorf(H / 360.0f); if (u < 1) u = 1;
    float w = 200 * u, h = 26 * u, x = floorf((W - w) / 2), y = floorf(H * 0.12f);
    float bx = x + 8 * u, bw = w - 16 * u, by = y + 17 * u;
    auto pos = [&](float f) { return floorf(bx + bw * (f - kFovMin) / (kFovMax - kFovMin)); };
    Rect(0xff101010, x, y, w, h);
    char t[16]; snprintf(t, sizeof t, "FOV %d", (int)(hfov + 0.5f)); Text(t, bx, y + 5 * u, u);
    if (cfg.fov <= 0) Text("AUTO", x + w - 24 * u, y + 5 * u, u);
    float p = pos(FovMul());
    Rect(0xff505050, bx, by, bw, 3 * u);
    Rect(0xff40c040, bx, by, p - bx > 1 ? p - bx : 1, 3 * u);
    Rect(0xffa0a0a0, pos(AutoFov(Aspect())), by - u, u, 5 * u);     // automatic position
    Rect(0xffffffff, p - u, by - 2 * u, 3 * u, 7 * u);
}
static void FrameEnd(uint8_t *game) {             // last 2D pass of the frame (screen fades)
    Fn<void (*)(uint8_t *)>(0x2e10e0)(game);
    int W = At<int>(0xdd674c), H = At<int>(0xdd6750);
    if (GetTickCount64() >= barUntil || W < 320 || H < 200) return;
    uint32_t color = At<uint32_t>(0x237268c); int blend = At<int>(0x236ed94);
    // same setup the game does before its own full-screen rectangles
    Fn<void (*)(float, float, float, float)>(0x302200)(0, 0, (float)W, (float)H);
    At<int>(0x236ed94) = 0;
    Fn<void (*)(void *)>(0x3019b0)(g + 0x23ca1c8);
    Fn<void (*)(void *)>(0x3021c0)(g + 0x23ca1a8);
    Fn<void (*)(float, int)>(0x302520)(1.0f, 0);
    DrawBar(W, H);
    At<int>(0x236ed94) = blend; Fn<void (*)(uint32_t)>(0x300500)(color);
}

// ---- borderless full screen ---------------------------------------------------
// The game never uses exclusive full screen: its own "full screen" is a popup window over the
// monitor. runWindowed=1 in its settings gives a framed window instead. Always use the popup,
// and put the window back if anything leaves it framed or smaller than the monitor.
static void KeepBorderless() {
    static ULONGLONG next; static int fixes, logW, logH;
    ULONGLONG now = GetTickCount64(); if (now < next) return; next = now + 500;
    HWND w = At<HWND>(0x2a87b00); RECT r; MONITORINFO m = {sizeof m};
    if (!w || IsIconic(w) || !GetWindowRect(w, &r) || !GetMonitorInfoA(MonitorFromWindow(w, MONITOR_DEFAULTTONEAREST), &m)) return;
    const RECT &t = m.rcMonitor; LONG st = GetWindowLongA(w, GWL_STYLE);
    bool frame = (st & (WS_CAPTION | WS_THICKFRAME)) != 0;
    if ((frame || !EqualRect(&r, &t)) && fixes < 20) {
        fixes++;
        if (frame) SetWindowLongA(w, GWL_STYLE, (st & ~(WS_OVERLAPPEDWINDOW)) | WS_POPUP);
        SetWindowPos(w, nullptr, t.left, t.top, t.right - t.left, t.bottom - t.top, SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        Log("Janela ajustada: %ldx%ld%s para %ldx%ld", r.right - r.left, r.bottom - r.top, frame ? " com moldura" : "", t.right - t.left, t.bottom - t.top);
    }
    int W = At<int>(0xdd674c), H = At<int>(0xdd6750);
    if (W != logW || H != logH) {
        logW = W; logH = H;
        Log("Resolucao do jogo %dx%d, monitor %ldx%ld", W, H, t.right - t.left, t.bottom - t.top);
    }
}
static void ClipGame(const RECT *r) {             // do not hold the mouse after alt-tab
    ClipCursor(GetForegroundWindow() == At<HWND>(0x2a87b00) ? r : nullptr);
}
static void DpiAware() {                          // real pixels when Windows scaling is above 100%
    HMODULE u = GetModuleHandleA("user32.dll"); if (!u) return;
    auto f = (BOOL(WINAPI *)(HANDLE))(void *)GetProcAddress(u, "SetProcessDpiAwarenessContext");
    if (!f || !(f((HANDLE)-4) || f((HANDLE)-3))) SetProcessDPIAware();
}

// ---- FPS --------------------------------------------------------------------
static void Limiter(uint8_t *game, float fps) {
    int W = At<int>(0xdd674c), H = At<int>(0xdd6750);
    if (W > 0 && H > 0) { int m = (int)(H * 16.0f / 9.0f + 0.5f); nd->loadingW = W < m ? W : m; }
    At<int>(0x23726f4) = 0;              // wideScreenFlag: 1/2 distort the aspect ratio
    Hotkeys();
    if (cfg.borderless) KeepBorderless();
    if (cfg.unlock) {
        // +4a9c0 set: the game is in a menu, paused or loading
        fps = game[0x4a9c0] ? cfg.menuFps : cfg.fps;
        if (fps <= 0 || fps > 1000) fps = 1000;  // the clock has 1/65536 s steps
    }
    Fn<void (*)(uint8_t *, float)>(0x2d9cf0)(game, fps);
}

// ---- FOV --------------------------------------------------------------------
static void SetZoom(float zoom, int mode) {
    VP v; auto orig = Fn<void (*)(float, int)>(0x302520);
    if (!GetVP(v)) { orig(zoom, mode); return; }
    if (mode == 1 && v.w / v.h > 16.0f / 9.0f) { zoom *= 16.0f / 9.0f; mode = 2; } // Vert- -> Hor+
    float mul = FovMul();
    if (mul != 1.0f) {
        uint8_t *game = At<uint8_t *>(0xdcf680);
        float cine = game ? *(float *)(game + 0x3adb0) : 0;   // 0 gameplay .. 1 cinematic bars
        if (!(cine > 0)) cine = 0; if (cine > 1) cine = 1;
        zoom /= mul + (1.0f - mul) * cine;
    }
    orig(zoom, mode);
    hfov = 2 * atanf(1 / At<float>(0x236edc4)) * 57.29578f;
}

// ---- HUD: fit the 1280x720 canvas inside the viewport, centred ----------------
static float FitScale(const VP &v) { float a = v.w / 1280, b = v.h / 720; return a < b ? a : b; }
static void HudPos(void *canvas, float x, float y, float z) {
    VP v; if (GetVP(v)) {
        float s = FitScale(v);
        x = v.l + (v.w - 1280 * s) * 0.5f; y = v.t + (v.h - 720 * s) * 0.5f;
    }
    Fn<void (*)(void *, float, float, float)>(0x255de0)(canvas, x, y, z);
}
// Edge anchoring: elements directly under the overlay canvas move out to the screen sides.
static uint8_t *hudRoot; static float hudShift;   // shift in canvas units
static void HudPosMain(uint8_t *canvas, float x, float y, float z) {
    VP v; hudRoot = canvas; hudShift = 0;
    if (cfg.hud == 2 && GetVP(v)) {
        float a = v.w / v.h; if (a > cfg.hudAspect) a = cfg.hudAspect;
        if (a > 16.0f / 9.0f) hudShift = (720 * a - 1280) / 2;
    }
    HudPos(canvas, x, y, z);
}
static int HudSide(uint32_t off) {                // offset inside COverlay
    switch (off) {
    case 0x34e0: case 0x38e8: case 0x5e70: return -1;
    case 0x00d8: case 0x3f28: case 0x4e00: case 0x6338: case 0x6900: return 1;
    }
    return 0;
}
static float *HudLocal(uint8_t *e, float *m) {    // element-to-parent matrix, row vectors
    float *r = Fn<float *(*)(uint8_t *, float *)>(0x2561a0)(e, m);
    if (hudShift && *(uint8_t **)(e + 0x98) == hudRoot)
        r[12] += hudShift * HudSide((uint32_t)(e - (hudRoot - 0x20)));
    return r;
}
static void HudScale(void *canvas, float s, float t) {
    VP v; if (GetVP(v)) { s = FitScale(v); nd->markerScale = v.w / s; } // 1280 at 16:9
    Fn<void (*)(void *, float, float)>(0x255ee0)(canvas, s, t);
}

// ---- Pre-rendered videos ------------------------------------------------------
// Story videos are 16:9 files with a 2.22:1 picture and black bars baked in (10% each side).
static bool stripDirty, seen;
static bool VideoOpen(void *a, void *b, void *c, void *d) {
    stripDirty = seen = false;
    return Fn<bool (*)(void *, void *, void *, void *)>(0x475d80)(a, b, c, d);
}
static void ScanLuma(const uint8_t *p, int w, int h, int pitch) {
    if (stripDirty || !p || w < 64 || h < 64 || abs(pitch) < w) return;
    seen = true;
    for (int i = 0; i < 6; i++) {
        int y = (int)(h * (0.012f + 0.015f * i));             // 1.2% .. 8.7%
        const uint8_t *top = p + (intptr_t)y * pitch, *bot = p + (intptr_t)(h - 1 - y) * pitch;
        int hot = 0;
        for (int k = 1; k < 64; k++) { int x = w * k / 64; hot += (top[x] > 32) + (bot[x] > 32); }
        if (hot > 2) { stripDirty = true; return; }
    }
}
static void SetVideoZoom(int w, int h) {
    VP v; nd->videoZoom = 1;
    if (!cfg.video || w <= 0 || h <= 0 || !GetVP(v)) return;
    float sx = v.w / w, sy = v.h / h, fit = sx < sy ? sx : sy, s = fit;
    if (cfg.video == 2) s = sx > sy ? sx : sy;
    else if (seen && !stripDirty) { float a = v.h / (h * 0.8f); s = sx < a ? sx : a; }
    nd->videoZoom = s > fit ? s / fit : 1;
}
static void Mp4Upload(int tex, int w, int h, int pitch, const uint8_t *data) {
    ScanLuma(data, w, h, pitch);
    Fn<void (*)(int, int, int, int, const uint8_t *)>(0x3e6f10)(tex, w, h, pitch, data);
}
static void Mp4Draw(uint8_t *t) {
    SetVideoZoom(*(int *)(t + 0xf0), *(int *)(t + 0xf4));
    Fn<void (*)(uint8_t *)>(0x507d30)(t);
}
static void OgvDraw(uint8_t *t) {
    int w = *(int *)(t + 0x610), h = *(int *)(t + 0x614), stride = *(int *)(t + 0x61c), th = *(int *)(t + 0x620);
    if (h <= th) ScanLuma(*(uint8_t **)(t + 0x650), w, h, stride);
    SetVideoZoom(w, h);
    Fn<void (*)(uint8_t *)>(0x50ba30)(t);
}

// ---- patching -----------------------------------------------------------------
static bool Is(uint32_t rva, const char *hex) {
    for (const char *p = hex; *p; p += 2, rva++) {
        unsigned b; sscanf(p, "%2x", &b);
        if (g[rva] != b) return false;
    }
    return true;
}
// call/jmp rel32 at rva currently going to target
static bool Rel(uint32_t rva, uint8_t op, uint32_t target) {
    return g[rva] == op && rva + 5 + *(int32_t *)(g + rva + 1) == target;
}
static void Write(uint32_t rva, const void *src, size_t n) {
    DWORD o; VirtualProtect(g + rva, n, PAGE_EXECUTE_READWRITE, &o);
    memcpy(g + rva, src, n); VirtualProtect(g + rva, n, o, &o);
    FlushInstructionCache(GetCurrentProcess(), g + rva, n);
}
static uint8_t *Thunk(void *fn) {        // jmp [rip+0]; dq fn
    uint8_t *t = code; const uint8_t j[6] = {0xff, 0x25};
    memcpy(t, j, 6); memcpy(t + 6, &fn, 8); code += 16; return t;
}
static void Redirect(uint32_t rva, uint8_t *to) {
    int32_t d = (int32_t)(to - (g + rva + 5)); Write(rva + 1, &d, 4);
}
static void Disp(uint32_t rva, int off, int len, void *to) {
    int32_t d = (int32_t)((uint8_t *)to - (g + rva + len)); Write(rva + off, &d, 4);
}
// minss a,b ; mulss a,[videoZoom] ; mulss c,a ; ret   (replaces "minss ; mulss", 8 bytes)
static void ZoomStub(uint32_t rva, const uint8_t mul[4]) {
    uint8_t *t = code; memcpy(t, g + rva, 4); memcpy(t + 4, mul, 4);
    int32_t d = (int32_t)((uint8_t *)&nd->videoZoom - (t + 12)); memcpy(t + 8, &d, 4);
    memcpy(t + 12, g + rva + 4, 4); t[16] = 0xc3; code += 32;
    uint8_t p[8] = {0xe8, 0, 0, 0, 0, 0x0f, 0x1f, 0x00};
    d = (int32_t)(t - (g + rva + 5)); memcpy(p + 1, &d, 4); Write(rva, p, 8);
}
static bool AllocNear() {
    SYSTEM_INFO si; GetSystemInfo(&si);
    uintptr_t gran = si.dwAllocationGranularity, base = (uintptr_t)g;
    for (uintptr_t off = gran; off < 0x70000000 && off < base; off += gran) {
        void *p = VirtualAlloc((void *)((base - off) & ~(gran - 1)), 0x1000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
        if (p) { nd = (Near *)p; code = (uint8_t *)p + 64; *nd = {1280.0f, 1.0f, 1280, 0}; return true; }
    }
    return false;
}

static float IniF(const char *k, float d, const char *ini) {
    char b[64]; GetPrivateProfileStringA("GBFix", k, "", b, sizeof b, ini);
    for (char *p = b; *p; p++) if (*p == ',') *p = '.';
    char *e; float f = strtof(b, &e); return e == b || !isfinite(f) ? d : f;
}
static void Status(const char *n, bool ok) { Log("%s: %s", n, ok ? "ativado" : "NAO aplicado (bytes diferentes do esperado)"); }

static void Install() {
    snprintf(ini, sizeof ini, "%sgbfix.ini", dir);
    snprintf(logPath, sizeof logPath, "%sgbfix.log", dir); DeleteFileA(logPath);
    cfg.unlock = IniF("UnlockFPS", 1, ini) != 0;
    cfg.fps = IniF("FPSLimit", 0, ini);   cfg.menuFps = IniF("MenuFPS", 60, ini);
    cfg.vsync = (int)IniF("VSync", 0, ini); cfg.fov = IniF("FOVMultiplier", 0, ini);
    cfg.hud = (int)IniF("FixHUD", 2, ini); cfg.hudAspect = IniF("HUDMaxAspect", 2.4f, ini); cfg.video = (int)IniF("VideoMode", 1, ini);
    cfg.borderless = IniF("Borderless", 1, ini) != 0; cfg.blur = IniF("MotionBlur", 0, ini) != 0;
    cfg.grain = IniF("FilmGrain", 0, ini) != 0; cfg.aniso = (int)IniF("Anisotropic", 16, ini);
    if (cfg.aniso > 16) cfg.aniso = 16;
    if (cfg.fov > 0) cfg.fov = cfg.fov < 0.5f ? 0.5f : cfg.fov > 2 ? 2 : cfg.fov;

    auto nt = (IMAGE_NT_HEADERS *)(g + ((IMAGE_DOS_HEADER *)g)->e_lfanew);
    Log("GBFix 1.3 - timestamp do exe %08lx", nt->FileHeader.TimeDateStamp);
    if (nt->FileHeader.TimeDateStamp != kTimestamp || nt->OptionalHeader.SizeOfImage < 0x2a86000) {
        Log("Versao do ghost.exe desconhecida: nada foi alterado."); return;
    }
    if (!AllocNear()) { Log("Sem memoria perto do exe: nada foi alterado."); return; }

    bool ok = Rel(0x1f1c5a, 0xe8, 0x2d9cf0) && g[0x1f05bd] == 0x74 && g[0x1f05de] == 0x74;
    if (ok) {
        Redirect(0x1f1c5a, Thunk((void *)Limiter));
        if (cfg.unlock) { uint8_t jmp = 0xeb; Write(0x1f05bd, &jmp, 1); Write(0x1f05de, &jmp, 1); }
    }
    Status("FPS", ok);
    if (cfg.vsync == 0 || cfg.vsync == 1) {
        ok = Is(0x3f5a55, "8b155d479e00") && At<int>(0xdda1b8) == 1;
        if (ok) At<int>(0xdda1b8) = cfg.vsync;
        Status("VSync", ok);
    }
    ok = Rel(0x455067, 0xe8, 0x302520);
    if (ok) Redirect(0x455067, Thunk((void *)SetZoom));
    Status("FOV Hor+", ok);
    ok = Rel(0x1f1f28, 0xe8, 0x2e10e0);
    if (ok) Redirect(0x1f1f28, Thunk((void *)FrameEnd));
    Status("Barra de FOV", ok);

    if (cfg.borderless) {
        ok = Is(0x2439cb, "39") && Is(0x2439d1, "0f95c3891d7e2db900") && Is(0x4580fc, "ff154ea82d00");
        if (ok) {
            const uint8_t nop[3] = {0x0f, 0x1f, 0x00}; Write(0x2439d1, nop, 3); // ebx stays 0 = popup window
            uint8_t p[6] = {0xe8, 0, 0, 0, 0, 0x90}, *t = Thunk((void *)ClipGame);
            int32_t d = (int32_t)(t - (g + 0x4580fc + 5)); memcpy(p + 1, &d, 4); Write(0x4580fc, p, 6);
            DpiAware();
        }
        Status("Tela cheia em janela", ok);
    }
    if (!cfg.blur) {
        ok = Is(0x20582c, "0f2ff70f8616010000");         // full-screen radial blur of the game view
        if (ok) { const uint8_t p[6] = {0xe9, 0x17, 0x01, 0x00, 0x00, 0x90}; Write(0x20582f, p, 6); }
        Status("Motion blur desligado", ok);
    }
    if (!cfg.grain) {
        ok = Is(0x41ca30, "40534883ec20");               // film grain pass (normal view and PKE goggles)
        if (ok) { const uint8_t ret = 0xc3; Write(0x41ca30, &ret, 1); }
        Status("Granulado desligado", ok);
    }
    if (cfg.aniso > 0) {
        ok = Is(0x3eef11, "c744243c01000000");           // D3D11_SAMPLER_DESC.MaxAnisotropy; the filter already is ANISOTROPIC
        if (ok) { uint8_t n = (uint8_t)cfg.aniso; Write(0x3eef15, &n, 1); }
        Status("Filtro anisotropico", ok);
    }

    if (cfg.hud) {
        ok = Rel(0x253210, 0xe8, 0x255de0) && Rel(0x25321f, 0xe8, 0x255ee0) && Rel(0x2544fa, 0xe8, 0x255de0) &&
             Rel(0x254508, 0xe8, 0x255ee0) && Rel(0x2562ce, 0xe8, 0x2561a0) && Is(0x24d995, "f30f592defd05600") && Is(0x243252, "660f6e05f234b900") &&
             At<float>(0xdd2068) == 1280 && At<float>(0xdd206c) == 720;
        if (ok) {
            uint8_t *p = Thunk((void *)HudPos), *s = Thunk((void *)HudScale);
            Redirect(0x253210, Thunk((void *)HudPosMain)); Redirect(0x2562ce, Thunk((void *)HudLocal)); Redirect(0x25321f, s); Redirect(0x2544fa, p); Redirect(0x254508, s);
            Disp(0x24d995, 4, 8, &nd->markerScale);
            Disp(0x243252, 4, 8, &nd->loadingW);
            At<float>(0xdd2068) = 5120; At<float>(0xdd206c) = 1440; // full-screen fade quad (plain white texture)
        }
        Status("HUD", ok);
    }
    if (cfg.video) {
        ok = Rel(0x1f4693, 0xe8, 0x475d80) && Rel(0x2429a4, 0xe8, 0x475d80) && Rel(0x2df301, 0xe8, 0x475d80) &&
             Rel(0x508866, 0xe8, 0x3e6f10) && Rel(0x507b34, 0xe9, 0x507d30) && Rel(0x50b71b, 0xe8, 0x50ba30) &&
             Is(0x507dda, "f30f5dc8f30f59d9") && Is(0x50baca, "f30f5df0f30f59ce");
        if (ok) {
            uint8_t *o = Thunk((void *)VideoOpen);
            Redirect(0x1f4693, o); Redirect(0x2429a4, o); Redirect(0x2df301, o);
            Redirect(0x508866, Thunk((void *)Mp4Upload));
            Redirect(0x507b34, Thunk((void *)Mp4Draw));
            Redirect(0x50b71b, Thunk((void *)OgvDraw));
            const uint8_t m1[4] = {0xf3, 0x0f, 0x59, 0x0d}, m6[4] = {0xf3, 0x0f, 0x59, 0x35};
            ZoomStub(0x507dda, m1); ZoomStub(0x50baca, m6);
        }
        Status("Videos", ok);
    }
    Log("FPSLimit=%g MenuFPS=%g VSync=%d FOVMultiplier=%g VideoMode=%d FixHUD=%d HUDMaxAspect=%g Borderless=%d MotionBlur=%d FilmGrain=%d Anisotropic=%d", cfg.fps, cfg.menuFps, cfg.vsync, cfg.fov, cfg.video, cfg.hud, cfg.hudAspect, cfg.borderless, cfg.blur, cfg.grain, cfg.aniso);
}

extern "C" __declspec(dllexport) HRESULT WINAPI DirectInput8Create(HINSTANCE i, DWORD v, REFIID r, LPVOID *o, LPUNKNOWN u) {
    static HRESULT(WINAPI *real)(HINSTANCE, DWORD, REFIID, LPVOID *, LPUNKNOWN);
    if (!real) {
        char p[MAX_PATH]; UINT n = GetSystemDirectoryA(p, MAX_PATH - 16);
        strcpy(p + n, "\\dinput8.dll");
        HMODULE m = LoadLibraryA(p);
        if (m) real = (decltype(real))GetProcAddress(m, "DirectInput8Create");
        if (!real) return E_FAIL;
    }
    return real(i, v, r, o, u);
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD why, LPVOID) {
    if (why == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(h);
        GetModuleFileNameA(h, dir, sizeof dir);
        char *s = strrchr(dir, '\\'); if (s) s[1] = 0;
        g = (uint8_t *)GetModuleHandleA(nullptr);
        Install();
    }
    return TRUE;
}
