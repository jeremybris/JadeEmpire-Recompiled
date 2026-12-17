#include "app/app.h"
#include "gpu/shaders.h"

void JadePadInput(int port, input::Pad& pad);  // pad_input.cpp: keyboard and scripted pad
// gfx_menu.cpp: the in-game graphics menu (F1)
extern uint32_t g_jade_aspect;
extern bool g_jade_show_fps;
extern uint32_t g_jade_language;
extern bool g_jade_sharp;
extern bool g_jade_skip_intro;  // src/game/hooks.cpp
extern uint32_t g_jade_bloom;   // src/game/hooks.cpp
void JadeApplySettings();
bool JadeMenuMessage(void* hwnd, uint32_t msg, uintptr_t wp, intptr_t lp, intptr_t* result);
void JadeMenuUi(double fps);

// what the runtime asks of the game; strings must be set, hooks may stay null
const app::GameInfo app::kGame = {
    .title = L"Jade Empire",               // window and splash
    .short_title = L"Jade Empire",               // message boxes
    .name = L"JadeEmpire",                      // window classes, crash dumps, handover event
    .log = "jadeempire",                        // log file prefix
    .settings = "settings.toml",          // settings file beside the exe
    .splash = L"splash",                  // optional splash.png or splash.bmp beside the exe
    .missing = L"Put the game in the assets folder: its disc image (.iso), or default.xbe with its folders beside it.",
    .images = {{"default.xbe", "JadeEmpire"}},  // each recompiled xbe and its exe, for title launches
    .options = {{"aspect", nullptr, &g_jade_aspect}, {"show_fps", &g_jade_show_fps, nullptr},
                {"skip_intro", &g_jade_skip_intro, nullptr}, {"language", nullptr, &g_jade_language}, {"sharp_textures", &g_jade_sharp, nullptr},
                {"bloom_quality", nullptr, &g_jade_bloom},
                {"hdr", &gpu::g_hdr, nullptr}, {"hdr_white_nits", nullptr, &gpu::g_hdr_paper},
                {"hdr_peak_nits", nullptr, &gpu::g_hdr_peak}},                        // game settings kept in the settings file
    .load = nullptr,                      // reads more from the settings file's toml::table
    .save = nullptr,                      // writes more into it
    .init = JadeApplySettings,                      // after the settings load, before the window and boot
    .loaded = nullptr,                    // image in memory, before its entry point runs
    .window = nullptr,                    // the game window is up
    .message = JadeMenuMessage,                   // window messages first; true takes one
    .ui = JadeMenuUi,                        // ImGui drawing each frame
    .pad = JadePadInput,                 // keyboard as port 0, scripted pad (pad_input.cpp)
    .rumble = nullptr,                    // changes a rumble before it is set
    // Jade Empire reads the console's widescreen flag (ExQueryNonVolatileSetting 8) but draws the same 4:3 picture
    // either way, so the console is always reported as 4:3. How the frame is shown is the menu's aspect setting.
    .widescreen = 0,
};
