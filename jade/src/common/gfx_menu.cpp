// The port's graphics settings ("Recomp"), drawn with the runtime's Dear ImGui each frame.
//
// It opens two ways: from the game, when "Video Settings" is chosen in the Options list (src/game/hooks.cpp sees the
// game build that panel and calls JadeOpenRecompMenu), and with F1 anywhere. While it is open it has the controller
// and the keyboard and the game gets neither (pad_input.cpp). Closing it after the game opened it presses B for the
// game, which leaves the game's own Video Settings panel behind it and returns to the Options list; the "Brightness"
// button closes it without that, for the game's brightness slider.
// Changes apply at once; "Save" writes them to settings.toml beside the exe, where the runtime reads them at start.
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

#include <algorithm>
#include <atomic>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iterator>

#include "app/app.h"
#include "core/log.h"
#include "gpu/shaders.h"
#include "imgui.h"

// The release this source is, first in every log so a report says what it came from. Set it with each release.
constexpr char kJadeVersion[] = "0.6.4";

#ifndef _WIN32
// Linux: the runtime hands GameInfo::message its key presses in Windows' terms (app.h)
constexpr uint32_t WM_KEYDOWN = app::kMsgKeyDown;
constexpr uintptr_t VK_F1 = 0x70;
#endif

// kept in the settings file through GameInfo::options (game_info.cpp)
uint32_t g_jade_aspect = 0;    // 0: 4:3 as the game draws it, 1: stretched to fill the display, 2: widescreen
extern float g_jade_camera_widen;  // src/game/hooks.cpp: what the camera setup multiplies its aspect ratio by
bool g_jade_show_fps = false;  // frame rate in the corner
// The language the console is set to, which the game reads at start-up as it did on an Xbox: 0 until one is chosen
// (JadeApplySettings then takes the computer's), else a number of kLanguages. Kept by number, so the list only grows.
uint32_t g_jade_language = 0;
bool g_jade_sharp = false;     // enlarged textures (2D art, text) through the sharper filter, gpu::g_sharp_magnify
extern uint32_t g_jade_bloom;   // src/game/hooks.cpp: 0 off, 1 original, 2 high, 3 very high
extern bool g_jade_skip_intro;  // src/game/hooks.cpp: the two logo movies at start-up are not played

namespace {

std::atomic<bool> g_open_request{false};  // from the game's thread: Video Settings was chosen
bool g_open = false;
bool g_from_game = false;   // opened by Video Settings: closing presses B for the game
bool g_to_brightness = false;  // closed with the Brightness button: the game's panel stays
bool g_focus = false;       // take the focus at the next frame
bool g_dirty = false;  // changed since the last save
using Clock = std::chrono::steady_clock;
std::atomic<int64_t> g_back_until{0};  // B is held for the game until this time, in Clock ticks
constexpr auto kBackHold = std::chrono::milliseconds(150);

struct Res {
    uint32_t w, h;
};
constexpr Res kResolutions[] = {{1280, 720},  {1280, 800},  {1366, 768},  {1600, 900},  {1600, 1200}, {1920, 1080},
                                {1920, 1200}, {2560, 1080}, {2560, 1440}, {2560, 1600}, {3440, 1440}, {3840, 2160}};

template <class T, class U>
bool Combo(const char* label, T& value, const U* values, const char* const* names, int count) {
    int at = 0;
    for (int i = 0; i < count; i++)
        if (T(values[i]) == value) at = i;
    bool changed = false;
    if (ImGui::BeginCombo(label, names[at])) {
        for (int i = 0; i < count; i++)
            if (ImGui::Selectable(names[i], i == at) && i != at) {
                value = T(values[i]);
                changed = true;
            }
        ImGui::EndCombo();
    }
    return changed;
}

void Help(const char* text) {
    ImGui::SameLine();
    ImGui::TextDisabled("(?)");
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", text);
}

// The ten most spoken languages, then the ones this game has besides. xbox is the console's language number
// (XC_LANGUAGE) where this disc has the language's text and speech, 0 where it has none and the game plays in
// English; windows the primary language id, code the ISO 639 code a Linux locale starts with.
struct Language {
    uint32_t id;
    const char* name;
    uint32_t xbox;
    uint32_t windows;
    const char* code;
};
constexpr Language kLanguages[] = {
    {1, "English", 1, 0x09, "en"},
    {2, "Chinese (not in this game)", 0, 0x04, "zh"},
    {3, "Hindi (not in this game)", 0, 0x39, "hi"},
    {4, "Spanish", 5, 0x0A, "es"},
    {5, "Arabic (not in this game)", 0, 0x01, "ar"},
    {6, "French (not in this game)", 0, 0x0C, "fr"},
    {7, "Bengali (not in this game)", 0, 0x45, "bn"},
    {8, "Portuguese (not in this game)", 0, 0x16, "pt"},
    {9, "Russian (not in this game)", 0, 0x19, "ru"},
    {10, "Indonesian (not in this game)", 0, 0x21, "id"},
    {11, "Italian", 6, 0x10, "it"},
};

// the computer's language as a number of kLanguages, English when it is none of them
uint32_t SystemLanguage() {
#ifdef _WIN32
    uint32_t primary = GetUserDefaultUILanguage() & 0x3FF;
    for (const Language& l : kLanguages)
        if (l.windows == primary) return l.id;
#else
    // as gettext reads them: LANGUAGE is a list, the first of the others that is set names the locale
    for (const char* name : {"LANGUAGE", "LC_ALL", "LC_MESSAGES", "LANG"}) {
        const char* value = std::getenv(name);
        if (!value || !*value || !std::strcmp(value, "C") || !std::strcmp(value, "POSIX")) continue;
        for (const Language& l : kLanguages)
            if (!std::strncmp(value, l.code, 2) && !std::isalpha(static_cast<unsigned char>(value[2]))) return l.id;
        break;
    }
#endif
    return 1;
}

// every setting of the menu as a new install has it; true if the window or screen mode changed with it
bool SetDefaults() {
    app::Settings& s = app::Get();
    const app::Settings fresh;
    bool display = s.display_mode != fresh.display_mode || s.width != fresh.width || s.height != fresh.height;
    s.display_mode = fresh.display_mode;
    s.width = fresh.width;
    s.height = fresh.height;
    s.vsync = fresh.vsync;
    s.fps_cap = fresh.fps_cap;
    s.render_percent = fresh.render_percent;
    s.aniso = fresh.aniso;
    s.renderer = fresh.renderer;
    g_jade_aspect = 0;
    app::g_frame_aspect = 0.0f;
    g_jade_bloom = 3;
    g_jade_sharp = false;
    gpu::g_hdr = false;
    gpu::g_hdr_paper = 200;
    gpu::g_hdr_peak = 0;  // the display's own peak
    g_jade_show_fps = false;
    g_jade_skip_intro = true;
    g_jade_language = SystemLanguage();
    return display;
}

void DrawMenu() {
    app::Settings& s = app::Get();
    ImGuiIO& io = ImGui::GetIO();
    float scale = std::max(io.DisplaySize.y / 900.0f, 1.0f);
    ImGui::SetNextWindowPos({io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f}, ImGuiCond_Appearing, {0.5f, 0.5f});
    ImGui::SetNextWindowSize({520 * scale, 0}, ImGuiCond_Always);
    if (g_focus) ImGui::SetNextWindowFocus();
    ImGui::Begin("Recomp - Graphics", &g_open,
                 ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings);
    if (g_focus) ImGui::SetKeyboardFocusHere();  // the first setting, so a controller or the arrow keys start there
    g_focus = false;
    ImGui::SetWindowFontScale(scale);
    ImGui::PushItemWidth(260 * scale);
    bool display = false, changed = false;

    ImGui::SeparatorText("Display");
    {
        static const app::DisplayMode values[] = {app::DisplayMode::Borderless, app::DisplayMode::Fullscreen,
                                                  app::DisplayMode::Windowed};
        static const char* const names[] = {"Borderless window", "Exclusive full screen", "Window"};
        display |= Combo("Mode", s.display_mode, values, names, 3);
    }
    {
        app::Mode desk = app::Desktop();
        char current[48];
        if (s.width && s.height) std::snprintf(current, sizeof(current), "%u x %u", s.width, s.height);
        else std::snprintf(current, sizeof(current), "Desktop (%u x %u)", desk.width, desk.height);
        if (ImGui::BeginCombo("Resolution", current)) {
            if (ImGui::Selectable("Desktop", !s.width) && s.width) {
                s.width = s.height = 0;
                display = true;
            }
            for (const Res& r : kResolutions) {
                if (r.w > desk.width || r.h > desk.height) continue;
                char name[32];
                std::snprintf(name, sizeof(name), "%u x %u", r.w, r.h);
                bool selected = s.width == r.w && s.height == r.h;
                if (ImGui::Selectable(name, selected) && !selected) {
                    s.width = r.w;
                    s.height = r.h;
                    display = true;
                }
            }
            ImGui::EndCombo();
        }
        Help("The size of the window or of the full screen mode.\nA borderless window always uses the desktop size.");
    }
    {
        static const uint32_t values[] = {0, 2, 1};
        static const char* const names[] = {"4:3 (original)", "Widescreen", "Stretch to fill"};
        if (Combo("Aspect ratio", g_jade_aspect, values, names, 3)) {
            app::g_frame_aspect = g_jade_aspect ? -1.0f : 0.0f;
            changed = true;
        }
        Help("The game draws a 4:3 picture.\n4:3 shows it undistorted, with bars at the sides of a wider screen.\n"
             "Widescreen fills the screen with a wider 3D view; the HUD and menus keep their shape.\n"
             "Stretch fills the screen and makes everything wider.");
    }
    changed |= ImGui::Checkbox("Vertical sync", &s.vsync);
    {
        static const uint32_t values[] = {30, 60, app::kFpsCapRefresh, 120, 144, 0};
        static const char* const names[] = {"30", "60", "Monitor refresh rate", "120", "144", "Unlimited"};
        changed |= Combo("Frame rate limit", s.fps_cap, values, names, 6);
        Help("The game was made for 30 frames a second on the console.\n"
             "Higher limits have not been checked for game speed problems.");
    }

    ImGui::SeparatorText("Quality");
    {
        int percent = int(s.render_percent);
        if (ImGui::SliderInt("Render scale", &percent, 25, 200, "%d%%")) {
            s.render_percent = uint32_t(std::clamp(percent, 25, 200));
            changed = true;
        }
        Help("Rendering height as a share of the output height.\n"
             "Below 100% is faster and softer, above 100% is supersampling.");
    }
    {
        static const uint32_t values[] = {0, 2, 4, 8, 16};
        static const char* const names[] = {"As the game asks", "2x", "4x", "8x", "16x"};
        changed |= Combo("Anisotropic filtering", s.aniso, values, names, 5);
    }
#ifdef _WIN32
    {
        static const app::Renderer values[] = {app::Renderer::D3D12, app::Renderer::D3D11, app::Renderer::Vulkan};
        static const char* const names[] = {"Direct3D 12", "Direct3D 11", "Vulkan"};
        changed |= Combo("Renderer", s.renderer, values, names, 3);
        Help("Switches while the game runs. One that fails to start falls back to another.");
    }
#endif  // Linux has Vulkan alone, so nothing to choose

    {
        static const uint32_t values[] = {0, 1, 2, 3};
        static const char* const names[] = {"Off", "Original", "High", "Very high"};
        changed |= Combo("Bloom", g_jade_bloom, values, names, 4);
        Help("The game's glow around bright areas.\n"
             "Off: no glow, the sharpest picture.\n"
             "Original: as the game makes it, from an 80 x 60 pixel image.\n"
             "High, Very high: the same glow made with 2 or 4 times the pixels each way.");
    }

    changed |= ImGui::Checkbox("Sharper enlarged textures", &g_jade_sharp);
    Help("Enlarges the game's low resolution art (logo, menu text, textures seen up close)\n"
         "with a sharper filter than the original smooth one.");

    ImGui::SeparatorText("HDR");
    {
        int state = gpu::g_hdr_state.load();
        bool can = state == gpu::kHdrOff || state == gpu::kHdrOn;
        ImGui::BeginDisabled(!can && !gpu::g_hdr);
        changed |= ImGui::Checkbox("HDR output", &gpu::g_hdr);
        ImGui::EndDisabled();
        Help("Shows the game in HDR on an HDR display.\n"
             "The game's picture is 8-bit: its colours stay as they are, white is shown at the brightness set\n"
             "below, and only the brightest parts (glow, fire, sky) are raised towards the peak brightness.\n"
#ifdef _WIN32
             "Needs HDR turned on in Windows (Settings > System > Display) and Direct3D 12 or Vulkan.");
#else
             "Needs HDR turned on for this display in the desktop's display settings.");
#endif
        const char* note = state == gpu::kHdrOn        ? "HDR is on."
                           : state == gpu::kHdrOff     ? "This display is ready for HDR."
#ifdef _WIN32
                           : state == gpu::kHdrDisplayOff ? "HDR is turned off in Windows for this display."
#else
                           : state == gpu::kHdrDisplayOff ? "HDR is off in the desktop's settings."
#endif
                                                       : "Not available with this renderer.";
        ImGui::SameLine();
        ImGui::TextDisabled("%s", note);
        ImGui::BeginDisabled(!gpu::g_hdr);
        int paper = int(std::clamp(gpu::g_hdr_paper, 80u, 500u));
        if (ImGui::SliderInt("White brightness", &paper, 80, 500, "%d nits")) {
            gpu::g_hdr_paper = uint32_t(std::clamp(paper, 80, 500));
            changed = true;
        }
        Help("How bright the game's white is: the overall brightness of the picture.\n"
             "Around 200 suits a normally lit room.");
        int peak = int(gpu::g_hdr_peak ? gpu::g_hdr_peak : uint32_t(gpu::g_hdr_display_peak.load()));
        peak = std::clamp(peak, 300, 4000);
        if (ImGui::SliderInt("Peak brightness", &peak, 300, 4000, "%d nits")) {
            gpu::g_hdr_peak = uint32_t(std::clamp(peak, 300, 4000));
            changed = true;
        }
        Help("How bright the brightest highlights get. Starts at what the display reports as its peak.\n"
             "Set it equal to the white brightness for no highlight boost.");
        ImGui::EndDisabled();
    }

    ImGui::SeparatorText("Other");
    {
        static uint32_t values[std::size(kLanguages)];
        static const char* names[std::size(kLanguages)];
        for (size_t i = 0; i < std::size(kLanguages); i++) values[i] = kLanguages[i].id, names[i] = kLanguages[i].name;
        changed |= Combo("Language", g_jade_language, values, names, int(std::size(kLanguages)));
        Help("The language the console is set to, which the game reads when it starts, as on an Xbox.\n"
             "This disc has English, Spanish and Italian; with another the game plays in English.\n"
             "Takes effect at the next start.");
    }
    changed |= ImGui::Checkbox("Show frame rate", &g_jade_show_fps);
    changed |= ImGui::Checkbox("Skip intro videos", &g_jade_skip_intro);
    Help("The two logo movies when the game starts. Takes effect at the next start.");

    ImGui::PopItemWidth();
    ImGui::Spacing();
    ImGui::Separator();
    // four buttons share the row when the game opened the menu
    float button = std::min(120 * scale, (ImGui::GetContentRegionAvail().x - 3 * ImGui::GetStyle().ItemSpacing.x) / 4);
    bool defaults = ImGui::Button("Default", {button, 0});
    if (ImGui::IsItemHovered() || ImGui::IsItemFocused())
        ImGui::SetTooltip("Puts every setting here back to what a new install has.\nSave keeps it.");
    if (defaults) {
        display |= SetDefaults();
        changed = true;
    }
    ImGui::SameLine();
    if (display) app::ApplyDisplay();
    g_dirty |= display || changed;
    ImGui::BeginDisabled(!g_dirty);
    if (ImGui::Button("Save", {button, 0})) {
        app::Save();
        g_dirty = false;
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button("Close", {button, 0})) g_open = false;
    if (g_from_game) {
        ImGui::SameLine();
        if (ImGui::Button("Brightness", {button, 0})) {
            g_to_brightness = true;
            g_open = false;
        }
        if (ImGui::IsItemHovered() || ImGui::IsItemFocused()) ImGui::SetTooltip("The game's own Video Settings panel.");
    }
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
    ImGui::TextWrapped("%s", g_dirty ? "Not saved."
                                     : "D-pad or arrows move, A or Space selects, B or Esc closes.\nF1 opens this anywhere.");
    ImGui::PopStyleColor();
    // B or Esc closes the window once no list is open to take it
    bool cancel = ImGui::IsKeyPressed(ImGuiKey_GamepadFaceRight, false) || ImGui::IsKeyPressed(ImGuiKey_Escape, false);
    if (cancel && !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel)) g_open = false;
    ImGui::End();
}

}  // namespace

// the menu is up, or about to be: the game gets no input
bool JadeMenuOpen() { return g_open || g_open_request.load(); }

// the game's thread: its Video Settings panel was built
void JadeOpenRecompMenu() { g_open_request = true; }

// pad_input.cpp: B is pressed for the game, to leave its Video Settings panel after the menu closed
bool JadeMenuBackHeld() { return Clock::now().time_since_epoch().count() < g_back_until.load(); }

// GameInfo::init: after the settings load
void JadeApplySettings() {
    LOGR("Jade Empire Recompiled %s", kJadeVersion);
    // The first start takes the computer's language and keeps it, so that it is the player's choice from then on
    bool known = false;
    for (const Language& l : kLanguages) known |= l.id == g_jade_language;
    if (!known) {
        g_jade_language = SystemLanguage();
        app::Save();
    }
    for (const Language& l : kLanguages)
        if (l.id == g_jade_language) app::g_console_language = l.xbox ? l.xbox : 1;
    app::g_frame_aspect = g_jade_aspect ? -1.0f : 0.0f;
    if (g_jade_bloom > 3) g_jade_bloom = 3;
}

// GameInfo::message: window thread, every message
bool JadeMenuMessage(void*, uint32_t msg, uintptr_t wp, intptr_t, intptr_t*) {
    if (msg == WM_KEYDOWN && wp == VK_F1) {
        g_open = !g_open;
        g_focus = g_open;
    }
    return false;
}

// GameInfo::ui: inside the ImGui frame
void JadeMenuUi(double fps) {
    ImGuiIO& io = ImGui::GetIO();
    io.MouseDrawCursor = g_open;
    // widescreen: the camera's 4:3 aspect times how much wider than 4:3 the window is
    float shape = io.DisplaySize.y > 0 ? io.DisplaySize.x / io.DisplaySize.y : 4.0f / 3.0f;
    g_jade_camera_widen = g_jade_aspect == 2 ? std::max(shape / (4.0f / 3.0f), 1.0f) : 1.0f;
    gpu::g_squeeze_2d = g_jade_camera_widen;  // and the HUD, text and menus keep their shape
    gpu::g_sharp_magnify = g_jade_sharp;
    gpu::g_small_target_boost = g_jade_bloom == 3 ? 4.0f : g_jade_bloom == 2 ? 2.0f : 1.0f;  // the glow chain's detail
    if (g_jade_show_fps) {
        float scale = std::max(io.DisplaySize.y / 900.0f, 1.0f);
        ImGui::SetNextWindowPos({8 * scale, 8 * scale});
        ImGui::SetNextWindowBgAlpha(0.45f);
        ImGui::Begin("##fps", nullptr,
                     ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_AlwaysAutoResize |
                         ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav);
        ImGui::SetWindowFontScale(scale);
        ImGui::Text("%.0f fps", fps);
        ImGui::End();
    }
    if (g_open_request.exchange(false)) {
        g_open = g_from_game = g_focus = true;
        g_to_brightness = false;
    }
    bool was_open = g_open;
    if (g_open) DrawMenu();
    if (was_open && !g_open) {
        if (g_from_game && !g_to_brightness) g_back_until = (Clock::now() + kBackHold).time_since_epoch().count();
        g_from_game = g_to_brightness = false;
    }
}
