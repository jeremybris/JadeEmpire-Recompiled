// Hooks for Jade Empire's default.xbe. A strong definition replaces the recompiled function at that address.
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#else
#include <strings.h>

#include <chrono>
#include <thread>
#endif

#include "app/app.h"
#include "xdk/hle.h"

// ---- NV2A miniport -------------------------------------------------------------------------------------------------
// The game's Direct3D is link time code generated, and D3DDevice_SetTile is inlined into game code (0x13F610,
// 0x1480C0), so the tile helpers below are reached without passing through any API the host replaces. They write the
// GPU's PFIFO / PGRAPH tile registers through the miniport's register base, which does not exist here. Tiles are a
// depth/colour compression aid of the console's GPU with no visible effect, so both succeed without doing anything.

// CMiniport::CreateTile: index in eax, miniport + six tile values on the stack (ret 0x1C), returns TRUE
X86_FUNC(sub_002CD895) {
    (void)base;
    kernel::Return(ctx, 1, 7);
}

// CMiniport::DestroyTile: miniport in eax, index in ebx, one stack argument (ret 4), returns TRUE
X86_FUNC(sub_002CDA82) {
    (void)base;
    kernel::Return(ctx, 1, 1);
}

// ---- Visibility tests ----------------------------------------------------------------------------------------------
// D3DDevice_GetVisibilityTestResult is inlined into the game (0x148EC0 after every Swap, and a dozen other places).
// While a result is pending it calls D3D_SetFence(0) to push the GPU along and looks again, forever. The host writes
// results back only when it presents or is flushed, and the game does not present while it waits, so it never left
// that loop. D3D_SetFence (0x2CAA60, one stack argument) is therefore taken over here: the host's own fence, after a
// flush when one of the game's visibility tests is still waiting for its result.
X86_EXTERN_FUNC(GUEST(D3D_SetFence));               // the host's, under the placeholder the config's 0 gives it
X86_EXTERN_FUNC(GUEST(D3D_KickOffAndWaitForIdle));  // the host's flush: every report asked for so far is written

namespace {
constexpr uint32_t kDevicePtr = 0x2D8BF8;        // D3D_pDevice
constexpr uint32_t kVisibilityBlocks = 0x7D4;    // device: pointers to blocks of 256 results, 16 bytes each
constexpr uint32_t kResultStatus = 0xC;          // 0xFFFFFFFF until the GPU has written the result
constexpr uint32_t kGameTestCount = 0x51A4E8;    // the game's count of tests it is waiting for this frame
constexpr uint32_t kSpinLimit = 64;              // calls without a result arriving before flushing anyway

bool VisibilityTestPending() {
    uint32_t dev = kernel::R32(kDevicePtr), count = kernel::R32(kGameTestCount);
    if (!dev || count > 0x1000) return false;
    for (uint32_t i = 0; i < count; i++) {
        uint32_t block = kernel::R32(dev + kVisibilityBlocks + (i >> 8) * 4);
        if (block && kernel::R32(block + (i & 0xFF) * 16 + kResultStatus) == 0xFFFFFFFF) return true;
    }
    return false;
}
}  // namespace

X86_FUNC(sub_002CAA60) {
    static thread_local uint32_t spins = 0;
    if (VisibilityTestPending() || ++spins > kSpinLimit) {
        spins = 0;
        ctx.esp -= 4;  // a return address slot for the argument-less host function to pop
        GUEST(D3D_KickOffAndWaitForIdle)(ctx, base);
    }
    GUEST(D3D_SetFence)(ctx, base);
}

// ---- Widescreen ----------------------------------------------------------------------------------------------------
// The game ignores the console's widescreen flag and always sets its camera up for the 4:3 viewport. The config hooks
// the camera setup right after it has computed the aspect ratio (xmm1, as a float): multiplied here, both the
// projection and the culling frustum built from it get wider, so the 640x480 frame holds a wider view that looks
// right once it is shown across the whole display (the menu's "Widescreen" aspect setting).
float g_jade_camera_widen = 1.0f;  // display aspect / (4:3) while widescreen is on, else 1 (gfx_menu.cpp)

// A camera with its own rectangle (the character preview beside the creation menus: width and height at +0x248 and
// +0x24C of the camera in ebp) is part of the 2D layout, which keeps its shape, so it keeps its aspect too.
void JadeCameraAspect(X86Context& ctx, uint8_t*) {
    bool own_rect = kernel::R32(ctx.ebp + 0x248) || kernel::R32(ctx.ebp + 0x24C);
    if (!own_rect) ctx.xmm[1].f[0] *= g_jade_camera_widen;
}

// The movie quad (0x205B24: x in ecx, y in eax, width in edx) covers the screen edge to edge, which the 2D squeeze
// leaves alone as it does fades and bars. In widescreen it is drawn two pixels in from each side instead (the squeeze counts a vertex within one pixel of a
// side as on it), so it is
// squeezed with the rest of the 2D layer and the 4:3 movie keeps its shape.
X86_EXTERN_FUNC(__imp__sub_00205B24);
X86_FUNC(sub_00205B24) {
    if (g_jade_camera_widen > 1.0f && ctx.ecx == 0 && ctx.edx == 640) {
        // nothing else draws while a movie plays, so what the narrower quad leaves at the sides is cleared first:
        // (count, rects, flags, colour, z, stencil), 0xF0 is the colour buffer
        uint32_t saved[3] = {ctx.eax, ctx.ecx, ctx.edx};
        GUEST_CALL(D3DDevice_Clear, ctx, {0, 0, 0xF0, 0xFF000000, 0x3F800000, 0});
        ctx.eax = saved[0];
        ctx.ecx = 2;
        ctx.edx = 636;
    }
    __imp__sub_00205B24(ctx, base);
}

// ---- Recomp settings in the Options list ---------------------------------------------------------------------------
// 0x119C67 builds the game's Video Settings panel (it loads the "opt_video" layout and finds "SliderBright") when that
// entry is chosen in the Options list, from the pause menu or the main menu. The port's graphics settings open over
// it then (src/common/gfx_menu.cpp), which makes "Video Settings" their place in the game's own menus.
void JadeOpenRecompMenu();
X86_EXTERN_FUNC(__imp__sub_00119C67);
X86_FUNC(sub_00119C67) {
    __imp__sub_00119C67(ctx, base);
    LOGR("recomp: Video Settings chosen, opening the graphics settings");
    JadeOpenRecompMenu();
}

// ---- Quit Game ------------------------------------------------------------------------------------------------------
// When the game's main loop ends it starts its own executable again with a reason: 4 to begin or load a game, 1 after
// "Quit Game" in the pause menu, which on the console could only go back to the title screen. Here that one closes
// the game. The reason is the dword the application object (the function's argument, [ebp+8]) points to at +0x9F4.
void JadeQuitToDesktop(X86Context& ctx, uint8_t*) {
    constexpr uint32_t kReasonField = 0x9F4, kQuitGame = 1;
    uint32_t app_object = kernel::R32(ctx.ebp + 8);
    if (kernel::R32(kernel::R32(app_object + kReasonField)) != kQuitGame) return;
    LOGR("quit: Quit Game chosen, closing");
#ifdef _WIN32
    PostMessageW(static_cast<HWND>(app::Window()), WM_CLOSE, 0, 0);
    for (;;) Sleep(1000);  // the window thread ends the process; this thread must not go on to relaunch
#else
    app::RequestClose();
    for (;;) std::this_thread::sleep_for(std::chrono::seconds(1));  // as above: the main thread ends the process
#endif
}

// ---- Intro videos ---------------------------------------------------------------------------------------------------
// At start-up the game queues the two logo movies by name (0x10483E "BWlogo", 0x104919 "GSL_Short") through
// 0x17554(movie player, CExoString* name), which adds the name to the player's list, and then plays the list. With
// the setting on, those two names are not added, so there is nothing to play and the title screen comes up at once.
// Every other movie (cutscenes, the attract reel, credits) goes through untouched.
bool g_jade_skip_intro = true;  // "Skip intro videos" in the Recomp menu, kept in settings.toml (game_info.cpp)

X86_EXTERN_FUNC(__imp__sub_00017554);
X86_FUNC(sub_00017554) {
    if (g_jade_skip_intro) {
        uint32_t string = kernel::R32(ctx.esp + 8);            // CExoString: its characters' address first
        uint32_t chars = string ? kernel::R32(string) : 0;
        const char* name = chars ? static_cast<const char*>(kernel::HostPtr(chars)) : "";
#ifdef _WIN32
        if (!_stricmp(name, "BWlogo") || !_stricmp(name, "GSL_Short")) {
#else
        if (!strcasecmp(name, "BWlogo") || !strcasecmp(name, "GSL_Short")) {
#endif
            kernel::Return(ctx, 0, 2);
            return;
        }
    }
    __imp__sub_00017554(ctx, base);
}

// ---- Bloom ----------------------------------------------------------------------------------------------------------
// 0x147D20 runs the frame's post-processing passes, chosen by a bit set it takes on the stack. Bit 2 is the bloom
// (0x1444A0: the frame is copied, its bright parts taken at half size, shrunk to 80 x 60, blurred and added back),
// which at PC resolutions reads as a soft, low resolution haze over the picture. With the setting off that bit is
// cleared and the other passes run as before.
uint32_t g_jade_bloom = 3;  // "Bloom" in the Recomp menu: 0 off, 1 original, 2 high, 3 very high, the default (gfx_menu.cpp)

X86_EXTERN_FUNC(__imp__sub_00147D20);
X86_FUNC(sub_00147D20) {
    constexpr uint32_t kBloomPass = 2;
    if (!g_jade_bloom) kernel::W32(ctx.esp + 4, kernel::R32(ctx.esp + 4) & ~kBloomPass);
    __imp__sub_00147D20(ctx, base);
}

// ---- Short sound effects --------------------------------------------------------------------------------------------
// XACT plays every wave of the game's sound banks through a stream it feeds from the bank's file with overlapped
// reads, two packets at a time (0x2E2AF1 reads a packet, 0x2E282B hands finished reads to the stream). A wave that
// fits in one packet, as footsteps, blows and most other effects do, is read whole by the first packet; the second
// finds nothing left and asks 0x2DDE00 whether any read is still in flight, and clears the track's "feeding" flag
// when none is. On the console the first read, issued a moment before, is always still pending there. Here file
// reads finish at once, so the answer was "none", the flag went, and the packet that had just been read was never
// handed over: every short effect was silent while music, voices and ambience (long waves) played.
// 0x2DDE00 (the track's packet table in ecx; two 32 byte entries from +0x10, state at +8 where 0xAAAA is "read, not
// yet handed to the stream") therefore also answers yes while such a packet waits.
X86_EXTERN_FUNC(__imp__sub_002DDE00);
X86_FUNC(sub_002DDE00) {
    constexpr uint32_t kRead = 0xAAAA;
    uint32_t packets = ctx.ecx;
    __imp__sub_002DDE00(ctx, base);
    for (uint32_t i = 0; i < 2 && !ctx.eax; i++)
        if (kernel::R32(packets + 0x10 + i * 0x20 + 8) == kRead) ctx.eax = 1;
}
