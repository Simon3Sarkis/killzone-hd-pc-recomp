// The settings of Killzone HD. Out of the kit's launcher/src/options.cpp, which this file hides: rows that do nothing in this game yet stand on `no`: nobody sees them, keys and buttons have the names of this game's own page Controls
#include "game_file.h"
#include "options.h"
#include <filesystem>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <windows.h>
#include <rex/ui/virtual_key.h>
#define TMX_SETTINGS_RULE_ONLY
#include "../../runtime/src/settings.cpp"
#undef TMX_SETTINGS_RULE_ONLY
namespace tmx::ui {
bool show_unready = false;
// THE TABLE. To switch an option on: teach the game to read [part] name with these values (kSettings in the game's settings.cpp), then turn `no` into `yes`.
// Until then players do not see it, and it is never written into the file, because the game reports entries it does not know.
// The wording is that of the launcher of our other ports, so that the same row says the same thing everywhere.
// TMX_INPUT_LAYER=1 (launcher/build.py --input-layer): the game is built with the input layer (input.cpp), which reads [controls] and [keys] with other names than the first version's [mouse] and [keys].
#ifndef TMX_INPUT_LAYER
#define TMX_INPUT_LAYER 0
#endif
// TMX_OVERLAY=1 (--overlay): the runtime has the performance overlay and the menu (launcher/overlay).
#ifndef TMX_OVERLAY
#define TMX_OVERLAY 0
#endif
static constexpr bool yes = true, no = false, live = true, start = false, layer = TMX_INPUT_LAYER, over = TMX_OVERLAY; static const char *const kLight = "DualSense and DualShock 4 light bar.", *const kFelt = "DualSense: the weapon is felt in L2 and R2. With the Modern layout you fire with R2.", *const kDrift = "Ignores small stick movements: for worn sticks that drift.";
#if TMX_INPUT_LAYER
static char here(char c) { static const char* const rows[3] = { "QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM" }; static const UINT first[3] = { 0x10, 0x1E, 0x2C }; for (int r = 0; r < 3; r++) if (const char* p = strchr(rows[r], c)) { UINT v = MapVirtualKeyW(first[r] + (UINT)(p - rows[r]), MAPVK_VSC_TO_VK); return v >= 'A' && v <= 'Z' ? (char)v : c; } return c; }
#endif
std::vector<Option>& options() {
    static std::vector<Option> t = [] {
        auto percent = [](int from, int to, int step, int own, const char* tip) { std::vector<Value> v; for (int i = from; i <= to; i += step) v.push_back({ i == 0 ? "Off" : std::to_string(i) + "%" + (i == own ? " (original)" : ""), std::to_string(i), tip }); return v; };
        auto steps = [](int from, int to, int step, int part) { std::vector<Value> v; for (int i = from; i <= to; i += step) { char b[16]; snprintf(b, sizeof b, "%g", (double)i / part); v.push_back({ i ? (i > 0 ? "+" : "") + std::string(b) : "0 (original)", b, "" }); } return v; };      // around the middle
        std::vector<Option> o = {
    // ---- Display
    { "monitor", "Display", "Display", "The monitor the game is shown on.", "picture", "monitor", "0", no, start, { { "Main display", "0", "The one Windows calls the main display." } } },
    { "screen_mode", "Display", "Screen mode", "A window on the desktop, or the whole screen. Alt+Enter or F11 switches in the game.", "picture", "fullscreen", "0", yes, live, { { "Windowed", "0", "A window on the desktop. Alt+Enter or F11 switches at any time." }, { "Borderless fullscreen", "1", "Covers the screen without changing the display mode. Quick to switch." } } },
    { "window_size", "Display", "Window size", "How big the window is.", "picture", "window", "1280x720", yes, live, { { "1280 x 720", "1280x720", "" } } },
    { "vsync", "Display", "Vsync", "On: no tearing, slightly more latency.", "picture", "vsync", "1", yes, live, { { "Off", "0", "Lowest latency; the picture may tear." }, { "On", "1", "No tearing; slightly more latency." } } },
    { "aspect", "Display", "Aspect ratio", "Wider shapes show more to the left and right. The main menu and films stay 16:9.", "picture", "aspect", "16:9", yes, live, { { "16:9 (original)", "16:9", "As on the console; black bars on other displays." }, { "Auto (your display)", "auto", "The shape of your display or window." }, { "16:10", "16:10", "" }, { "21:9", "21:9", "Ultrawide." }, { "32:9", "32:9", "Super ultrawide." } } },
    { "fov", "Display", "Field of view", "How much the camera sees.", "picture", "fov", "1", yes, live, { { "80% (74°)", "0.8", "Closer." }, { "90% (81°)", "0.9", "" }, { "100% (original)", "1", "As on the console." }, { "110% (93°)", "1.1", "" }, { "120% (98°)", "1.2", "" }, { "130% (102°)", "1.3", "Things look smaller." }, { "140% (106°)", "1.4", "Things look smaller." }, { "150% (110°)", "1.5", "Things look smaller." } } },
    { "fov_weapon", "Display", "Weapon field of view", "How large your weapon and hands look. They can follow the field of view, or have their own.", "picture", "fov_weapon", "auto", yes, live, { { "Like the field of view", "auto", "The weapon changes together with the world." }, { "80%", "0.8", "Larger and closer." }, { "90%", "0.9", "" }, { "100% (original)", "1", "As on the console." }, { "110%", "1.1", "" }, { "120%", "1.2", "" }, { "130%", "1.3", "" }, { "140%", "1.4", "" }, { "150%", "1.5", "Smaller and further away." } } },
    { "detail", "Performance", "World detail", "How much of the distant scenery is drawn. Enemies and items always stay.", "picture", "detail", "original", no, live, { { "Original", "original", "As on the console." }, { "Reduced", "reduced", "Small things far away are left out. Hard to see." }, { "Low", "low", "More is left out, also at medium distance. About 15% less to draw, for slower processors." } } },
    { "hud", "Display", "HUD position", "Where health and ammunition stand in a wide picture.", "picture", "hud", "edges", yes, live, { { "Edges", "edges", "At the sides of the picture." }, { "Centre", "centre", "Together, as far from the middle as on the console." } } },
    { "hud_size", "Display", "HUD size", "Health, ammunition and grenades. For one player.", "picture", "hud_size", "1", yes, live, { { "50%", "0.5", "" }, { "60%", "0.6", "" }, { "70%", "0.7", "" }, { "80%", "0.8", "" }, { "90%", "0.9", "" }, { "100% (original)", "1", "As on the console." }, { "110%", "1.1", "" }, { "120%", "1.2", "" }, { "130%", "1.3", "" }, { "140%", "1.4", "" }, { "150%", "1.5", "" } } },
    { "crosshair_shake", "Display", "Crosshair shake", "The crosshair jumps with every shot. For one player.", "picture", "crosshair_shake", "1", yes, live, { { "Off", "0", "It stays in the middle. Where the bullets go does not change." }, { "On (original)", "1", "As on the console." } } },
    { "crosshair_size", "Display", "Crosshair size", "The circle in the middle of the picture. For one player.", "picture", "crosshair_size", "1", yes, live, { { "25%", "0.25", "" }, { "50%", "0.5", "" }, { "75%", "0.75", "" }, { "100% (original)", "1", "As on the console." }, { "125%", "1.25", "" }, { "150%", "1.5", "" }, { "200%", "2", "" } } },
    { "hdr", "Display", "HDR", "Fire, sparks and lamps brighter than white. For a display with HDR.", "picture", "hdr", "0", yes, live, { { "Off (original)", "0", "The picture as on the console." }, { "On", "1", "Needs HDR switched on in Windows. Menus, films and signs keep their own brightness." } } },
    { "hdr_peak", "Display", "HDR brightest light", "What the display can do at most, in nits.", "picture", "hdr_peak", "auto", yes, live, { { "Auto", "auto", "What the display says about itself." }, { "250", "250", "" }, { "300", "300", "" }, { "350", "350", "" }, { "400", "400", "" }, { "450", "450", "" }, { "500", "500", "" }, { "600", "600", "" }, { "700", "700", "" }, { "800", "800", "" }, { "900", "900", "" }, { "1000", "1000", "" }, { "1100", "1100", "" }, { "1200", "1200", "" }, { "1300", "1300", "" }, { "1400", "1400", "" }, { "1500", "1500", "" }, { "1600", "1600", "" }, { "1800", "1800", "" }, { "2000", "2000", "" }, { "2500", "2500", "" }, { "3000", "3000", "" }, { "4000", "4000", "" } } },
    { "hdr_scene", "Display", "HDR scene", "How bright white is in the 3D scene, in nits.", "picture", "hdr_scene", "200", yes, live, { { "80", "80", "" }, { "100", "100", "" }, { "120", "120", "" }, { "140", "140", "" }, { "160", "160", "" }, { "180", "180", "" }, { "200 (standard)", "200", "" }, { "220", "220", "" }, { "250", "250", "" }, { "280", "280", "" }, { "300", "300", "" }, { "350", "350", "" }, { "400", "400", "" }, { "450", "450", "" }, { "500", "500", "" } } },
    { "hdr_menus", "Display", "HDR menus and signs", "How bright white is in menus, signs and films, in nits.", "picture", "hdr_menus", "200", yes, live, { { "80", "80", "" }, { "100", "100", "" }, { "120", "120", "" }, { "140", "140", "" }, { "160", "160", "" }, { "180", "180", "" }, { "200 (standard)", "200", "" }, { "220", "220", "" }, { "250", "250", "" }, { "280", "280", "" }, { "300", "300", "" }, { "350", "350", "" }, { "400", "400", "" }, { "450", "450", "" }, { "500", "500", "" } } },
    { "hdr_black", "Display", "HDR dark parts", "For displays that swallow the darkest steps.", "picture", "hdr_black", "0", yes, live, { { "As they are", "0", "" }, { "+10%", "0.1", "" }, { "+20%", "0.2", "" }, { "+30%", "0.3", "" }, { "+40%", "0.4", "" }, { "+50%", "0.5", "" }, { "+60%", "0.6", "" }, { "+70%", "0.7", "" }, { "+80%", "0.8", "" }, { "+90%", "0.9", "" }, { "+100%", "1", "" } } },
    { "hdr_look", "Display", "HDR light above white", "How far the lights go beyond white.", "picture", "hdr_look", "middle", yes, live, { { "Faithful", "faithful", "Only what the game itself paints brighter than white: next to nothing." }, { "Medium", "middle", "Fire, sparks and lamps shine." }, { "Strong", "strong", "Fire and lamps brighter still." } } },
    { "overlay", "Display", "Performance overlay", "Basic: frame rate. Advanced: also frame time, CPU, GPU, memory.", "picture", "overlay", "off", over, live, { { "Off (original)", "off", "No overlay (F2 toggles it too)." }, { "Basic", "basic", "Frames per second, in a corner the game's HUD doesn't use." }, { "Advanced", "advanced", "Also frame time and its graph, CPU and GPU use, RAM and VRAM." } } },
    { "pause_background", "Display", "Pause in the background", "When another window comes to the front.", "game", "pause_background", "1", yes, live, { { "Off", "0", "The game plays on behind other windows." }, { "On", "1", "The game opens its pause menu, stands still and is silent until you come back." } } },
    { "notify_updates", "Display", "Notify me of updates", "A small notice in the main menu when there is a new version. The port's page on GitHub is asked once at each start; nothing is loaded by itself.", "game", "notify_updates", "1", yes, live, { { "Off", "0", "Only \"Check for updates\" asks." }, { "On", "1", "One question to the port's page at each start." } } },
    { "skip_intro", "Display", "Skip intro", "No notices, no logos, no film: straight to the main menu.", "game", "skip_intro", "0", yes, start, { { "Off (original)", "0", "The notices and logos are shown. A button skips each of them." }, { "On", "1", "From the next start on: straight to the main menu." } } },
    // ---- Graphics
    { "resolution", "Graphics", "Resolution", "The size everything is drawn at.", "picture", "resolution", "1280x720", yes, live, { { "1280 x 720 (original)", "1280x720", "As on the console." }, { "1920 x 1080 (1080p)", "1920x1080", "" }, { "2560 x 1440 (1440p)", "2560x1440", "" }, { "3840 x 2160 (4K)", "3840x2160", "" }, { "Display", "display", "As large as your display or window." } } },
    { "upscaling", "Graphics", "Upscaling", "Draws the 3D scene smaller and makes a sharp, smooth picture of it. Health, weapons and menus stay at full resolution.", "picture", "upscaling", "off", yes, live, { { "Off (original)", "off", "" }, { "FSR 3", "fsr3", "Every card. Built in. Not tried on a desktop Radeon or Intel card yet: reports are welcome." }, { "FSR 4 (Beta)", "fsr4", "Radeon RX 6000 and newer. Beta: please try it, and send a report." }, { "DLSS", "dlss", "GeForce RTX cards." }, { "XeSS", "xess", "Most cards; best on Intel Arc." } } },
    { "upscaling_quality", "Graphics", "Upscaling quality", "How much smaller the scene is drawn. Counts when Upscaling is on.", "picture", "upscaling_quality", "quality", yes, live, { { "Native AA", "native", "" }, { "Ultra Quality Plus", "ultra_quality_plus", "" }, { "Ultra Quality", "ultra_quality", "" }, { "Quality", "quality", "" }, { "Balanced", "balanced", "" }, { "Performance", "performance", "" }, { "Ultra Performance", "ultra_performance", "" } } },
    { "dlss_preset", "Graphics", "DLSS preset", "Only with DLSS: which of NVIDIA's models makes the picture. NVIDIA's own app can overrule this.", "picture", "dlss_preset", "default", yes, live, { { "Default", "default", "NVIDIA's choice for each quality." }, { "Preset J", "j", "Like K: a little less ghosting, a little more flicker." }, { "Preset K", "k", "Good picture for the least work." }, { "Preset L", "l", "Sharper and calmer than K, but the most work." }, { "Preset M", "m", "Nearly as good as L for less work." } } },
    { "supersampling", "Graphics", "Internal resolution", "How large the 3D scene is drawn. Below 100%: much less work for weak graphics cards, signs and menus stay sharp. Above: finer, smoother edges, costs graphics card time.", "picture", "scale", "1", yes, live, { { "25%", "0.25", "Very soft. Only for the weakest graphics cards." }, { "50%", "0.5", "Softer, a quarter of the pixels." }, { "75%", "0.75", "A little softer, about half of the pixels." }, { "100% (original)", "1", "Drawn at the resolution itself." }, { "125%", "1.25", "" }, { "150%", "1.5", "" }, { "175%", "1.75", "" }, { "200%", "2", "Four times the pixels. For strong graphics cards." }, { "300%", "3", "Nine times the pixels. Needs a lot of graphics memory. If the card cannot do it, the game takes the most it can and says so." }, { "400%", "4", "Sixteen times the pixels, meant for 1080p. If the card cannot do it, the game takes the most it can and says so." } } },
    { "motion_blur", "Effects", "Motion blur", "", "picture", "motion_blur", "1", yes, live, { { "Off", "0", "Every picture stays clear." }, { "On (original)", "1", "As on the console." } } },
    { "grain", "Effects", "Film grain", "", "picture", "grain", "1", yes, live, { { "Off", "0", "A clean picture." }, { "On (original)", "1", "As on the console." } } },
    { "camera_sway", "Effects", "Camera sway", "The view rocks a little while you walk and sprint.", "picture", "camera_sway", "1", yes, live, { { "Off", "0", "The view stays calm while you walk." }, { "On (original)", "1", "As on the console." } } },
    { "effects_style", "Effects", "Effects style", "The effects that the PlayStation 2 game showed differently.", "picture", "effects_style", "original", yes, start, { { "PS3 (original)", "original", "As on the console." }, { "PS2", "ps2", "Muzzle flashes, glow, foliage and reflections as on the PlayStation 2." } } },
    { "colour_exposure", "Colour", "Exposure", "Brighter or darker, as a camera does it: 1 is twice as much light.", "picture", "colour_exposure", "0", yes, live, steps(-300, 300, 25, 100) },
    { "colour_contrast", "Colour", "Contrast", "Bright and dark further apart, or nearer together.", "picture", "colour_contrast", "0", yes, live, steps(-100, 100, 10, 1) },
    { "colour_highlights", "Colour", "Highlights", "Only what is bright: sky, fire, sunlit walls.", "picture", "colour_highlights", "0", yes, live, steps(-100, 100, 10, 1) },
    { "colour_shadows", "Colour", "Shadows", "Only what is dark: more to be seen in it, or less.", "picture", "colour_shadows", "0", yes, live, steps(-100, 100, 10, 1) },
    { "colour_saturation", "Colour", "Saturation", "How strong the colours are. -100: black and white.", "picture", "colour_saturation", "0", yes, live, steps(-100, 100, 10, 1) },
    { "colour_temperature", "Colour", "Temperature", "Warmer, more orange, or colder, more blue.", "picture", "colour_temperature", "0", yes, live, steps(-100, 100, 10, 1) },
    { "colour_gamma", "Colour", "Gamma", "The middle tones, for a bright or a dark room.", "picture", "colour_gamma", "0", yes, live, steps(-100, 100, 10, 1) },
    { "colour_black", "Colour", "Black level", "Lifts black, or lets more of the darkness sink into it.", "picture", "colour_black", "0", yes, live, steps(-100, 100, 10, 1) },
    // ---- Colour: of the 3D scene, not of menus and signs. The middle is the original (runtime/src/colour.h)
    // ---- Performance
    { "frame_rate", "Performance", "Frame rate", "The game keeps its normal speed. Tested up to 240.", "picture", "fps", "30", yes, live, { { "30 FPS (as on the console)", "30", "The console's frame rate." }, { "60 FPS", "60", "Up to 60 times a second." }, { "90 FPS", "90", "Up to 90 times a second." }, { "120 FPS", "120", "Up to 120 times a second." }, { "144 FPS", "144", "Up to 144 times a second." }, { "Display", "display", "As often as your display can show." }, { "Unlocked", "unlimited", "As many as this PC can, at most 240. With Vsync off the picture may tear." } } },
    { "display_type", "Performance", "Display type", "", "picture", "variable_refresh", "0", no, live, { { "Fixed refresh rate", "0", "Each frame is held for its share of refreshes." }, { "Variable (G-Sync / FreeSync / VRR)", "1", "The display refreshes when the game has a new frame, so any frame rate below its top rate is even." } } },
    // ---- Audio
    { "sound", "Audio", "Sound", "Everything the game plays.", "sound", "on", "1", yes, live, { { "Off", "0", "Silent." }, { "On", "1", "Through this PC's sound output." } } },
    { "sound_device", "Audio", "Sound output", "Where the sound is played.", "sound", "device", "auto", yes, live, { { "Windows' choice", "auto", "The output that Windows uses, also when that changes." } } },      // the others are filled in while the game runs (overlay/connect.cpp)
    { "night_mode", "Audio", "Night mode", "Quiet and loud closer together.", "sound", "night_mode", "0", yes, live, { { "Off (original)", "0", "As loud and as quiet as on the console." }, { "On", "1", "Quiet things louder, loud things quieter: for playing at a low volume." } } },
    { "volume", "Audio", "Volume", "Everything the game plays.", "sound", "volume", "100", no, live, percent(0, 100, 10, 100, "Everything the game plays, through this PC's sound output.") },
    { "speakers", "Audio", "Speakers", "", "sound", "speakers", "stereo", no, start, { { "Stereo", "stereo", "Two channels, for speakers and headphones." }, { "Surround 5.1 (original)", "surround", "The game's own 5.1 mix, when the sound device has six channels (else stereo)." } } },
    { "button_layout", "Controls", "Button layout", "Which controller button does what. You can still change single buttons.", "picture", "button_layout", "original", yes, live, {
        { "Original", "original", "As on the console: fire with the right shoulder button, zoom with a press on the right stick.", "", { { "pad_r1", "Pad R1" }, { "pad_r2", "Pad R2" }, { "pad_r3", "Pad right stick press" }, { "pad_l2", "Pad L2" }, { "pad_circle", "Pad right" } } },
        { "Modern", "modern", "As in newer games: fire with the right trigger, zoom with the left one, crouch with the right button.", "", { { "pad_r1", "Pad R2" }, { "pad_r2", "Pad R1" }, { "pad_r3", "Pad L2" }, { "pad_l2", "Pad right" }, { "pad_circle", "Pad right stick press" } } } } },
    { "zoom_button", "Controls", "Zoom", "How the zoom button works, on a controller and on the mouse.", "picture", "zoom_button", "toggle", yes, live, { { "Press on, press off (original)", "toggle", "One press zooms, the next one ends it." }, { "Hold", "hold", "Zooms as long as you hold the button." } } },
    { "sprint_button", "Controls", "Sprint", "How the sprint button works, on a controller and on the keyboard.", "picture", "sprint_button", "hold", yes, live, { { "Hold (original)", "hold", "Sprints as long as you hold the button." }, { "Toggle", "toggle", "One press sprints until you stop, use your weapon or press again." } } },
    { "pictures", "Controls", "Button pictures", "Which buttons the game's menus and hints show.", "controls", "pictures", "auto", no, live, { { "Automatic", "auto", "The buttons of the controller used last, or the keys after a key press or mouse use. Every PlayStation controller keeps the original pictures." }, { "PlayStation (original)", "playstation", "Always PlayStation buttons." }, { "Xbox", "xbox", "Always Xbox buttons." }, { "Nintendo Switch", "nintendo", "Always Nintendo buttons." }, { "Keyboard", "keyboard", "Always the keys." } } },
    // ---- Controls
    // Names and values are those of the input layer (runtime/src/input_options.cpp), whose options() has more of them than a player needs here. Which controller plays needs no row: every one that is connected gets a place by itself
    { "vibration", "Controls", "Vibration", "Rumble strength; 100% as on the console.", "controls", "vibration", "100", layer, live, percent(0, 100, 25, 100, "The game's vibration, or weaker.") },
    { "adaptive_triggers", "Controls", "Adaptive triggers", "DualSense only. Works together with the vibration.", "controls", "adaptive_triggers", "off", layer, live, { { "Off (original)", "off", kFelt }, { "Light", "light", kFelt }, { "Medium", "medium", kFelt }, { "Strong", "strong", kFelt } } },
    { "haptics", "Controls", "Haptics", "DualSense on its USB cable, and Switch Pro.", "controls", "haptics", "off", layer, live, { { "Off (original)", "off", "The simple motors, as on the console." }, { "Vibration", "vibration", "The game's own vibration as fine pulses." }, { "Full", "full", "You feel every shot, hits, explosions and your steps, made from the game's own sounds." } } },
    { "haptics_strength", "Controls", "Haptics strength", "Only for haptics; the motors have the row Vibration.", "controls", "haptics_strength", "100", layer, live, percent(25, 150, 25, 100, "How strong the haptics are.") },
    { "trigger_motors", "Controls", "Trigger vibration", "Xbox One and newer.", "controls", "trigger_motors", "off", layer, live, { { "Off (original)", "off", "Xbox One and newer: the motors in the triggers stay still." }, { "On", "on", "Xbox One and newer: the motors in the triggers shake along with the others." } } },
    { "light", "Controls", "Light bar", "", "controls", "light", "player", layer, live, { { "By player (original)", "player", "Each player's own colour." }, { "Off", "off", "No light." }, { "White", "white", kLight }, { "Red", "red", kLight }, { "Blue", "blue", kLight }, { "Green", "green", kLight }, { "Yellow", "yellow", kLight }, { "Orange", "orange", kLight }, { "Purple", "purple", kLight } } },
    { "nintendo", "Controls", "Nintendo buttons", "Which button of a Switch controller confirms.", "controls", "nintendo_labels", "off", layer, live, { { "By position (original)", "off", "Switch Pro / Joy-Con: the bottom button confirms, as cross does on a PlayStation controller." }, { "By label", "on", "Switch Pro / Joy-Con: A confirms and B goes back, as on a Switch." } } },
    { "menu_buttons", "Controls", "Menu buttons", "What the controller buttons do in menus after you have changed them for the game.", "controls", "menu_buttons", "on", layer, live, { { "Always the same", "on", "Changes count only while you play." }, { "As changed", "off", "Your changes count in menus too." } } },
    { "deadzone", "Controls", "Stick deadzone", "Ignores small stick movements: for worn sticks that drift.", "controls", "dead_zone", "0", layer, live, { { "Game's own (original)", "0", "Only the game's own deadzone." }, { "5%", "5", kDrift }, { "10%", "10", kDrift }, { "15%", "15", kDrift }, { "20%", "20", kDrift }, { "25%", "25", kDrift }, { "30%", "30", kDrift } } },
#if TMX_INPUT_LAYER
    { "diagonal_speed", "Controls", "Diagonal walking", "How fast you are when you walk forward and to the side at once.", "picture", "diagonal_speed", "1", yes, live, { { "Slower (original)", "0", "As on the console: about a quarter slower." }, { "Full speed", "1", "As fast as straight on." } } },
    { "mouse_pace", "Controls", "Mouse sensitivity", "For looking around and aiming.", "controls", "mouse_speed", "100", yes, live, percent(25, 300, 25, -1, ""), false, 1, 1000 },
    { "zoom_pace", "Controls", "Zoom sensitivity", "The mouse while you zoom. 100% feels the same as without zoom.", "controls", "zoom_speed", "100", yes, live, percent(25, 300, 25, -1, ""), false, 1, 1000 },
    { "invert_y", "Controls", "Invert mouse up and down", "For looking around and aiming with the mouse.", "controls", "invert_y", "off", yes, live, { { "Off", "off", "" }, { "On", "on", "" } } },
#else
    { "mouse_pace", "Controls", "Mouse sensitivity", "How strongly the mouse steers.", "mouse", "pace", "1", yes, start, { { "0.25", "0.25", "" }, { "0.5", "0.5", "" }, { "0.75", "0.75", "" }, { "1 (default)", "1", "" }, { "1.25", "1.25", "" }, { "1.5", "1.5", "" }, { "2", "2", "" }, { "3", "3", "" } } },
#endif
        };
#if TMX_INPUT_LAYER
        // The keys of the input layer: what a key does, the same in all three control layouts of the game. Letters are places on an American keyboard and become the letter that lies there, as in the layer
        static const struct { const char *button, *label, *keys, *help; } keys[] = {
            { "ly-", "Forward", "W", "" },
            { "ly+", "Back", "S", "" },
            { "lx-", "Left", "A", "" },
            { "lx+", "Right", "D", "" },
            { "l3", "Sprint", "Left Shift", "" },
            { "l2", "Crouch", "Left Ctrl, C", "" },
            { "cross", "Action", "E, Space", "Doors, switches, ladders. Chooses in menus." },
            { "r1", "Primary fire", "Left mouse button", "" },
            { "l1", "Secondary fire", "Middle mouse button, F", "" },
            { "r3", "Zoom", "Right mouse button", "" },
            { "up", "Next weapon", "Wheel up", "While you look through a scope: zoom in." },
            { "down", "Previous weapon", "Wheel down", "While you look through a scope: zoom out." },
            { "square", "Reload", "R", "" },
            { "triangle", "Select weapon", "Q", "Held: picks up a weapon that lies there." },
            { "r2", "Throw a grenade", "G", "" },
            { "circle", "Heat vision", "V", "Luger only. Back in menus." },
            { "select", "Objectives", "Tab", "" },
            { "start", "Pause", "Esc", "" },
            { "left", "D-pad left", "none", "" },
            { "right", "D-pad right", "none", "" },
            { "rx-", "Look left", "Left arrow", "" },
            { "rx+", "Look right", "Right arrow", "" },
            { "ry-", "Look up", "Up arrow", "" },
            { "ry+", "Look down", "Down arrow", "" },
        };
        for (auto& k : keys) { std::string v = k.keys; for (size_t i = 0; i < v.size(); i++) if (v[i] >= 'A' && v[i] <= 'Z' && (i + 1 == v.size() || v[i + 1] == ',') && (!i || v[i - 1] == ' ')) v[i] = here(v[i]); o.push_back({ std::string("key_") + k.button, "Keys", k.label, k.help, "keys", k.button, v, yes, live, {}, true }); }
        // The buttons of a controller: which of them does the job of each button of the console's controller. The menu shows both by the names of the player's own controller
        static const struct { const char *name, *label, *pad, *help; } pads[] = { { "cross", "Action", "Pad bottom", "Doors, switches, ladders. Chooses in menus." }, { "circle", "Heat vision", "Pad right", "Luger only. Back in menus." }, { "square", "Reload", "Pad left", "" }, { "triangle", "Select weapon", "Pad top", "Held: picks up a weapon that lies there." }, { "l1", "Secondary fire", "Pad L1", "" }, { "r1", "Primary fire", "Pad R1", "" }, { "l2", "Crouch", "Pad L2", "" }, { "r2", "Throw a grenade", "Pad R2", "" }, { "l3", "Sprint", "Pad left stick press", "" }, { "r3", "Zoom", "Pad right stick press", "" }, { "up", "Next weapon", "Pad d-pad up", "While you look through a scope: zoom in." }, { "down", "Previous weapon", "Pad d-pad down", "While you look through a scope: zoom out." }, { "left", "D-pad left", "Pad d-pad left", "" }, { "right", "D-pad right", "Pad d-pad right", "" }, { "select", "Objectives", "Pad select", "" }, { "start", "Pause", "Pad start", "" } };
        for (auto& k : pads) o.push_back({ std::string("pad_") + k.name, "Buttons", k.label, k.help, "buttons", k.name, k.pad, yes, live, {}, true });
#else
        // The keys. What the buttons do is said for the controls the game starts with (Classic TM); the defaults are those of the game's key_bindings (pads.cpp)
        static const struct { const char *button, *label, *keys, *help; } keys[] = {
            { "square", "Gas", "W", "Square. Twice: turbo." }, { "circle", "Brake", "S, Backspace", "Circle. Twice: reverse. Back in menus." }, { "lx-", "Steer left", "A", "Left stick." }, { "lx+", "Steer right", "D", "Left stick." }, { "cross", "Tight turn", "Space, Enter", "Cross. Select in menus." },
            { "r2", "Main weapon", "Mouse1, F", "R2." }, { "l2", "Sidearm", "Mouse2, V", "L2." }, { "r1", "Next weapon", "E", "R1. With L1: jump." }, { "l1", "Previous weapon", "Q", "L1. With R1: jump." }, { "triangle", "Special weapon", "R", "Triangle: standard or alternative special. With L1: headlights." },
            { "up", "Freeze", "Up", "Direction pad up." }, { "right", "Shield", "Right", "Direction pad right." }, { "down", "Rear fire", "Down", "Direction pad down." }, { "left", "Mine", "Left", "Direction pad left." }, { "l3", "Turbo in flight", "Z", "Left stick pressed." }, { "r3", "Change target", "C", "Right stick pressed." },
            { "select", "Camera", "Tab", "SELECT." }, { "start", "Pause", "Escape", "START." }, { "ly-", "Fly forward", "T", "Left stick." }, { "ly+", "Fly back", "G", "Left stick." }, { "rx-", "Look left", "J", "Right stick." }, { "rx+", "Look right", "L", "Right stick." }, { "ry-", "Fly up", "I", "Right stick." }, { "ry+", "Fly down, reverse", "K, X", "Right stick." } };
        for (auto& k : keys) o.push_back({ std::string("key_") + k.button, "Keys", k.label, k.help, "keys", k.button, k.keys, yes, start, {}, true });
#endif
        return o;
    }(); return t;
}
static Option* find(std::string_view key) { for (auto& o : options()) if (o.key == key) return &o; return nullptr; }
void options_for_display(bool any) {
    struct Screens { std::vector<Value> v; int w = 0, h = 0; } s; if (!any) EnumDisplayMonitors(nullptr, nullptr, [](HMONITOR m, HDC, LPRECT, LPARAM p) -> BOOL {
        auto& s = *(Screens*)p; MONITORINFOEXW i{}; i.cbSize = sizeof i; if (!GetMonitorInfoW(m, &i)) return TRUE; DEVMODEW d{}; d.dmSize = sizeof d; if (!EnumDisplaySettingsW(i.szDevice, ENUM_CURRENT_SETTINGS, &d)) return TRUE; DISPLAY_DEVICEW n{}; n.cb = sizeof n; EnumDisplayDevicesW(i.szDevice, 0, &n, 0); bool main = i.dwFlags & MONITORINFOF_PRIMARY;
        std::string label = narrow(n.DeviceString[0] ? n.DeviceString : i.szDevice) + "  (" + std::to_string(d.dmPelsWidth) + " x " + std::to_string(d.dmPelsHeight) + ", " + std::to_string(d.dmDisplayFrequency) + " Hz)"; Value v{ label, "", "" }; if (main) { s.w = (int)d.dmPelsWidth; s.h = (int)d.dmPelsHeight; s.v.insert(s.v.begin(), v); } else s.v.push_back(v); return TRUE; }, (LPARAM)&s);
    if (!s.v.empty()) { for (size_t i = 0; i < s.v.size(); i++) { s.v[i].value = std::to_string(i); s.v[i].label = std::to_string(i + 1) + ": " + s.v[i].label; } find("monitor")->values = s.v; }
    auto& w = find("window_size")->values; w.clear(); static const int sizes[][2] = { { 1280, 720 }, { 1600, 900 }, { 1920, 1080 }, { 2560, 1440 }, { 3200, 1800 }, { 3840, 2160 } };
    for (auto& z : sizes) if (z[0] == 1280 || !s.w || (z[0] <= s.w && z[1] <= s.h)) w.push_back({ std::to_string(z[0]) + " x " + std::to_string(z[1]) + (z[0] == s.w && z[1] == s.h ? "  (your display)" : ""), std::to_string(z[0]) + "x" + std::to_string(z[1]), "The size of the window, for when it does not cover the screen." });
}
// ---- files and text
std::string narrow(std::wstring_view w) { int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr); std::string s(n, 0); WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), s.data(), n, nullptr, nullptr); return s; }
std::wstring widen(std::string_view s) { int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0); std::wstring w(n, 0); MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), w.data(), n); return w; }
bool read_file(const std::wstring& p, std::string& o) { o.clear(); HANDLE f = CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr); if (f == INVALID_HANDLE_VALUE) return false; char b[65536]; DWORD n = 0; bool ok; while ((ok = ReadFile(f, b, sizeof b, &n, nullptr)) && n) o.append(b, n); CloseHandle(f); return ok; }
bool write_file(const std::wstring& p, const std::string& s) {
    std::wstring t = p + L"~new"; HANDLE f = CreateFileW(t.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr); if (f == INVALID_HANDLE_VALUE) return false; DWORD n = 0; bool ok = WriteFile(f, s.data(), (DWORD)s.size(), &n, nullptr) && n == s.size() && FlushFileBuffers(f); CloseHandle(f); if (ok) ok = MoveFileExW(t.c_str(), p.c_str(), MOVEFILE_REPLACE_EXISTING); if (!ok) DeleteFileW(t.c_str()); return ok;
}
static std::string trim(std::string_view s) { size_t a = s.find_first_not_of(" \t\r"), b = s.find_last_not_of(" \t\r"); return a == s.npos ? "" : std::string(s.substr(a, b - a + 1)); }
static std::string lower(std::string s) { for (char& x : s) if (x >= 'A' && x <= 'Z') x += 32; return s; }
static bool same(std::string_view a, std::string_view b) { return lower(std::string(a)) == lower(std::string(b)); }
static size_t note(const std::string& l); static std::string head(const std::string& l);
// Which of several entries of one name counts: exactly as when the game reads the file (runtime/src/settings.cpp, settings_apply). [picture], [sound], [game]: the first one that it can use. [controls], [keys], [buttons]: the last one that the input layer takes.
// None that can be used: the last, so that the menu shows what stands there. tests/same_rule_test.cpp asks the game itself, with thousands of files
static bool layer_takes(std::string_view part, const std::string& name, const std::string& value) {      // as input::set (runtime/src/input_options.cpp)
    auto plain = [](std::string s) { std::erase(s, ' '); return lower(s); };
    if (same(part, "controls")) {
        static const struct { const char* name; int from, to; } numbers[] = { { "dead_zone", 0, 50 }, { "trigger_zone", 0, 90 }, { "vibration", 0, 100 }, { "haptics_strength", 25, 150 }, { "mouse_speed", 1, 1000 }, { "zoom_speed", 1, 1000 }, { "key_steering", 0, 500 }, { "poll", 1, 16 } };
        for (auto& n : numbers) if (same(n.name, name)) { char* end; const double v = strtod(value.c_str(), &end); return !value.empty() && !*end && v >= n.from && v <= n.to && (v == (long)v || n.to == 1000); }
        for (auto& o : options()) if (same(o.part, part) && same(o.name, name)) { for (auto& c : o.values) if (plain(c.value) == plain(value)) return true; return false; }
        for (auto n : { "keyboard_shares", "background", "swap_sticks", "pressure", "mouse_menu" }) if (same(n, name)) return same(value, "on") || same(value, "off"); if (same(name, "ps3_driver")) return same(value, "auto") || same(value, "sony") || same(value, "other"); return true;      // rows that the menu does not show
    }
    if (value.empty() || same(value, "none")) return true; const bool pad = same(part, "buttons");
    for (size_t a = 0; a <= value.size();) {
        const size_t b = std::min(value.find(',', a), value.size()); const std::string k = trim(std::string_view(value).substr(a, b - a)), bare = plain(k); a = b + 1; if (k.empty() || bare.starts_with("pad") != pad) return false; bool there = false; int n = 0;
        if (pad) { for (auto& x : pad_names()) there |= plain(x) == bare; if (there) continue; return false; }
        static const char* const more[] = { "wheelup", "wheeldown", "numpadenter", "printscreen", "leftwindows", "rightwindows", "semicolon", "equals", "hash", "leftbracket", "rightbracket", "up", "down", "left", "right", "escape", "return" }; for (auto x : more) there |= bare == x;      // names that the layer knows and the menu's own table does not
        there |= vk_from_key(k) != 0 || (bare.size() == 1 && !strchr(";=[]#", bare[0])) || (unsigned char)bare[0] >= 0x80 || (sscanf(bare.c_str(), "key%d", &n) == 1 && n > 0 && n < 256); for (int c = 1; c < 256 && !there; c++) there = !key_from_vk(c).empty() && plain(key_from_vk(c)) == bare; if (!there) return false;
    } return true;
}
static size_t which(std::string_view part, std::string_view name, const std::vector<std::string>& values) {
    const std::string p = lower(std::string(part)), n = lower(std::string(name)); const rt::Setting* s = nullptr; for (auto& x : rt::kSettings) if (p == x.part && n == x.name) s = &x;
    if (s) for (size_t i = 0; i < values.size(); i++) if (rt::fits(*s, lower(values[i]))) return i;
    if (p == "controls" || p == "keys" || p == "buttons") for (size_t i = values.size(); i-- > 0;) if (layer_takes(p, n, lower(values[i]))) return i;
    return values.size() - 1;
}
// Up to 0.2.0 the game wrote [picture] twice, with fps, resolution and effects in the second one. Another program (RecompLauncher) and set() write into the first, so a row can stand in both. So two parts of one name become one, in the
// place of the first. The value that counted stays the one that counts, comments and rows that nobody knows stay too. On the drive the setup does it when it updates (app.cpp, join_settings), else the next change that is saved. A file without such parts is not touched
static bool join_parts(std::vector<std::string>& lines) {
    struct Part { std::string name; std::vector<std::string> lines; bool twice = false; }; std::vector<Part> parts(1); size_t now = 0; bool any = false; auto blank = [](const std::string& l) { return trim(l).empty(); };
    for (auto& l : lines) {
        const std::string h = lower(head(l)); if (h.empty()) { parts[now].lines.push_back(l); continue; }
        size_t i = 1; while (i < parts.size() && parts[i].name != h) i++; now = i; if (i == parts.size()) { parts.push_back({ h, { l } }); continue; }
        any = parts[i].twice = true; auto& v = parts[i].lines; while (v.size() > 1 && blank(v.back())) v.pop_back(); if (size_t c = note(l); c != l.npos) v.push_back(l.substr(c));      // what is said beside the second heading
    }
    if (!any) return false; lines.clear();
    for (auto& p : parts) {
        if (p.twice) for (size_t i = 0; i < p.lines.size(); i++) {      // a row that stands in both: one row, in the first place, with the value that counts
            auto name = [](const std::string& l) { std::string s = l.substr(0, note(l)); size_t e = s.find('='); return e == s.npos ? std::string() : lower(trim(std::string_view(s).substr(0, e))); }; const std::string n = name(p.lines[i]); if (n.empty()) continue;
            auto value = [](const std::string& l) { const std::string s = l.substr(0, note(l)); return trim(std::string_view(s).substr(s.find('=') + 1)); }; std::vector<std::string> all{ value(p.lines[i]) }; for (size_t k = i + 1; k < p.lines.size(); k++) if (name(p.lines[k]) == n) all.push_back(value(p.lines[k])); if (all.size() < 2) continue; const std::string counts = all[which(p.name, n, all)];
            for (size_t k = i + 1; k < p.lines.size(); k++) if (name(p.lines[k]) == n) {
                std::string &a = p.lines[i], b = p.lines[k]; const size_t ca = note(a), cb = note(b); std::string said = ca == a.npos ? "" : a.substr(ca), other = cb == b.npos ? "" : b.substr(cb), s = a.substr(0, ca); s = trim(std::string_view(s).substr(0, s.find('='))) + " = " + counts;
                if (said.empty()) said = other, other.clear(); if (!said.empty()) { s.resize(std::max(s.size() + 1, ca == a.npos ? cb : ca), ' '); s += said; } a = s; p.lines.erase(p.lines.begin() + k--); if (!other.empty() && other != said) p.lines.insert(p.lines.begin() + i + 1, other), k++;
            }
        }
        if (p.twice && &p != &parts.back() && !blank(p.lines.back())) p.lines.push_back(""); lines.insert(lines.end(), p.lines.begin(), p.lines.end());
    }
    return true;
}
void Ini::parse(const std::string& t) { lines.clear(); std::string s = t.starts_with("\xEF\xBB\xBF") ? t.substr(3) : t; for (size_t a = 0; a < s.size();) { size_t b = std::min(s.find('\n', a), s.size()); std::string l = s.substr(a, b - a); if (!l.empty() && l.back() == '\r') l.pop_back(); lines.push_back(l); a = b + 1; } joined = join_parts(lines); }
std::string Ini::text() const { std::string o; for (auto& l : lines) o += l + "\n"; return o; }
static size_t note(const std::string& l) {                              // where a comment begins: at any ; as in the game's own reader (runtime/src/settings.cpp), only not inside the name of a folder: "disc = C:\Games;old\disc"
    const size_t e = l.find('='); for (size_t i = 0; i < l.size(); i++) if (l[i] == ';' && (!i || (unsigned char)l[i - 1] <= ' ' || e == l.npos || i < e || l.substr(e, i - e).find_first_of("\\/") == l.npos)) return i; return l.npos; }
static std::string head(const std::string& l) { std::string s = trim(std::string_view(l).substr(0, note(l))); return s.size() > 1 && s[0] == '[' ? trim(std::string_view(s).substr(1, s.find(']') - 1)) : std::string(); }
const std::string* Ini::find(std::string_view part, std::string_view name, std::string& out) const {       // several entries: the one that counts for the game
    std::string p; std::vector<std::string> all; for (auto& l : lines) { if (std::string h = head(l); !h.empty()) { p = h; continue; } std::string s = l.substr(0, note(l)); size_t e = s.find('='); if (e != s.npos && same(p, part) && same(trim(std::string_view(s).substr(0, e)), name)) all.push_back(trim(std::string_view(s).substr(e + 1))); } if (all.empty()) return nullptr; out = all.size() == 1 ? all[0] : all[which(part, name, all)]; return &out;
}
void Ini::set(std::string_view part, std::string_view name, const std::string& v) {
    std::string p; size_t last = lines.size(); bool have = false, in = false;
    for (size_t i = 0; i < lines.size(); i++) {
        std::string& l = lines[i]; if (std::string h = head(l); !h.empty()) { p = h; if ((in = same(p, part))) { have = true; last = i + 1; } continue; } if (!in) continue; size_t c = note(l), e = l.substr(0, c).find('='); if (e == l.npos) { continue; } last = i + 1; if (!same(trim(std::string_view(l).substr(0, e)), name)) continue;
        std::string rest = c == l.npos ? "" : l.substr(c), n = trim(std::string_view(l).substr(0, e)) + " = " + v; if (!rest.empty()) n.resize(std::max(n.size() + 1, c), ' '); l = n + rest; in = false; for (size_t k = i + 1; k < lines.size(); k++) if (!head(lines[k]).empty()) break; else { std::string s = lines[k].substr(0, note(lines[k])); size_t q = s.find('='); if (q != s.npos && same(trim(std::string_view(s).substr(0, q)), name)) lines.erase(lines.begin() + k--); } return;
    }
    std::string n = std::string(name) + " = " + v; if (have) lines.insert(lines.begin() + last, n); else { if (!lines.empty() && !lines.back().empty()) lines.push_back(""); lines.push_back("[" + std::string(part) + "]"); lines.push_back(n); }
}
// ---- the names of keys, as the game's settings.cpp has them
#if TMX_INPUT_LAYER
static const struct { const char* name; int key; } kKeys[] = { { "Left mouse button", VK_LBUTTON }, { "Right mouse button", VK_RBUTTON }, { "Middle mouse button", VK_MBUTTON }, { "Mouse button 4", VK_XBUTTON1 }, { "Mouse button 5", VK_XBUTTON2 }, { "Space", VK_SPACE }, { "Enter", VK_RETURN }, { "Backspace", VK_BACK }, { "Esc", VK_ESCAPE }, { "Tab", VK_TAB }, { "Up arrow", VK_UP }, { "Down arrow", VK_DOWN }, { "Left arrow", VK_LEFT }, { "Right arrow", VK_RIGHT }, { "Left Shift", VK_LSHIFT }, { "Right Shift", VK_RSHIFT },
    { "Left Ctrl", VK_LCONTROL }, { "Right Ctrl", VK_RCONTROL }, { "Left Alt", VK_LMENU }, { "Right Alt", VK_RMENU }, { "Caps Lock", VK_CAPITAL }, { "Insert", VK_INSERT }, { "Delete", VK_DELETE }, { "Home", VK_HOME }, { "End", VK_END }, { "Page Up", VK_PRIOR }, { "Page Down", VK_NEXT }, { "Pause", VK_PAUSE }, { "Num Lock", VK_NUMLOCK }, { "Scroll Lock", VK_SCROLL }, { "Menu key", VK_APPS }, { "Comma", VK_OEM_COMMA },
    { "Numpad +", VK_ADD }, { "Numpad -", VK_SUBTRACT }, { "Numpad *", VK_MULTIPLY }, { "Numpad /", VK_DIVIDE }, { "Numpad .", VK_DECIMAL }, { "Numpad 0", VK_NUMPAD0 }, { "Numpad 1", VK_NUMPAD1 }, { "Numpad 2", VK_NUMPAD2 }, { "Numpad 3", VK_NUMPAD3 }, { "Numpad 4", VK_NUMPAD4 }, { "Numpad 5", VK_NUMPAD5 }, { "Numpad 6", VK_NUMPAD6 }, { "Numpad 7", VK_NUMPAD7 }, { "Numpad 8", VK_NUMPAD8 }, { "Numpad 9", VK_NUMPAD9 },
    { "Key 186", VK_OEM_1 }, { "Key 187", VK_OEM_PLUS }, { "Key 189", VK_OEM_MINUS }, { "Key 190", VK_OEM_PERIOD }, { "Key 191", VK_OEM_2 }, { "Key 192", VK_OEM_3 }, { "Key 219", VK_OEM_4 }, { "Key 220", VK_OEM_5 }, { "Key 221", VK_OEM_6 }, { "Key 222", VK_OEM_7 }, { "Key 226", VK_OEM_102 } };      // signs lie elsewhere on every keyboard: the layer takes them by number and shows what is printed on them
#else
static const struct { const char* name; int key; } kKeys[] = { { "Space", VK_SPACE }, { "Enter", VK_RETURN }, { "Backspace", VK_BACK }, { "Escape", VK_ESCAPE }, { "Tab", VK_TAB }, { "Up", VK_UP }, { "Down", VK_DOWN }, { "Left", VK_LEFT }, { "Right", VK_RIGHT }, { "LeftShift", VK_LSHIFT }, { "RightShift", VK_RSHIFT }, { "LeftCtrl", VK_LCONTROL }, { "RightCtrl", VK_RCONTROL }, { "LeftAlt", VK_LMENU }, { "RightAlt", VK_RMENU }, { "CapsLock", VK_CAPITAL },
    { "Insert", VK_INSERT }, { "Delete", VK_DELETE }, { "Home", VK_HOME }, { "End", VK_END }, { "PageUp", VK_PRIOR }, { "PageDown", VK_NEXT }, { "Mouse1", VK_LBUTTON }, { "Mouse2", VK_RBUTTON }, { "Mouse3", VK_MBUTTON }, { "Mouse4", VK_XBUTTON1 }, { "Mouse5", VK_XBUTTON2 }, { "Comma", VK_OEM_COMMA }, { "Period", VK_OEM_PERIOD }, { "Minus", VK_OEM_MINUS }, { "Plus", VK_OEM_PLUS }, { "NumPlus", VK_ADD }, { "NumMinus", VK_SUBTRACT }, { "NumMultiply", VK_MULTIPLY }, { "NumDivide", VK_DIVIDE }, { "NumPeriod", VK_DECIMAL } };
#endif
const std::vector<std::string>& pad_names() {
    static const std::vector<std::string> v{ "Pad bottom", "Pad right", "Pad left", "Pad top", "Pad select", "Pad home", "Pad start", "Pad left stick press", "Pad right stick press", "Pad L1", "Pad R1", "Pad d-pad up", "Pad d-pad down", "Pad d-pad left", "Pad d-pad right", "Pad share", "Pad paddle right 1", "Pad paddle left 1", "Pad paddle right 2", "Pad paddle left 2", "Pad touchpad", "Pad extra 2", "Pad extra 3", "Pad extra 4", "Pad extra 5", "Pad extra 6", "Pad L2", "Pad R2" }; return v;
}
std::string key_from_vk(int k) { if ((k >= 'A' && k <= 'Z') || (k >= '0' && k <= '9')) return std::string(1, (char)k); for (auto& x : kKeys) if (x.key == k) return x.name; if (k == VK_SHIFT) return key_from_vk(VK_LSHIFT); if (k == VK_CONTROL) return key_from_vk(VK_LCONTROL); if (k == VK_MENU) return key_from_vk(VK_LMENU); if (k >= VK_F1 && k <= VK_F24) return "F" + std::to_string(k - VK_F1 + 1); if (k >= VK_NUMPAD0 && k <= VK_NUMPAD9) return "Num" + std::to_string(k - VK_NUMPAD0); return ""; }
int vk_from_key(std::string n) { n = lower(n); if (n.size() == 1 && ((n[0] >= 'a' && n[0] <= 'z') || (n[0] >= '0' && n[0] <= '9'))) return n[0] >= 'a' ? n[0] - 32 : n[0]; for (auto& x : kKeys) if (lower(x.name) == n) return x.key; for (int i = 1; i < 256; i++) if (lower(key_from_vk(i)) == n) return i; return 0; }
// ---- the model
Settings::Settings(std::wstring f) : file(std::move(f)) { load(); }
bool Settings::load() { std::string t; bool ok = read_file(file, t); ini = read(ok ? t : default_text()); return ok; }
Ini Settings::read(const std::string& t) { Ini ini; ini.parse(t); if (std::string d; ini.find("picture", "draw_distance", d) && (d == "300" || d == "maximum")) ini.set("picture", "draw_distance", "200");         /* more than 200 is not there any more */ if (std::string v, n; ini.find("controls", "triggers", v) && !ini.find("controls", "adaptive_triggers", n) && !ini.find("controls", "trigger_motors", n)) { const bool shakes = same(v, "vibration"); ini.set("controls", "adaptive_triggers", shakes || same(v, "resistance") ? "medium" : "off"); ini.set("controls", "trigger_motors", shakes ? "on" : "off"); }         /* one row for both until 25 December 2026; the input layer takes it over in the same way */ if (std::string v; ini.find("picture", "dlss_preset", v)) { bool there = false; for (auto& c : find("dlss_preset")->values) there |= same(c.value, v); if (!there) ini.set("picture", "dlss_preset", "default"); }         /* a preset that NVIDIA has taken away, or a slip of the pen */ if (std::string v; ini.find("picture", "scale", v)) if (double x = atof(v.c_str()); x > 0) for (auto& c : find("supersampling")->values) if (double y = atof(c.value.c_str()); y == x || (y == 4 && x > 4)) { if (c.value != v) ini.set("picture", "scale", c.value); break; } return ini; }       // More than there is: the most, 400%. And 2.0 is 2
bool Settings::save() { std::error_code e; if (auto up = std::filesystem::path(file).parent_path(); !up.empty()) std::filesystem::create_directories(up, e); return write_file(file, ini.text()); }
std::string Settings::value(const Option& o) const { if (auto w = waiting.find(o.key); w != waiting.end()) return w->second; std::string v; return ini.find(o.part, o.name, v) ? v : o.otherwise; }
std::vector<Settings::Row> Settings::rows() const {
    std::vector<Row> r; for (auto& o : options()) if (o.ready || show_unready) { Row x{ &o, o.values, 0 }; std::string v = value(o); if (o.is_key) x.values = { { v, v, "" } }; else { x.index = -1; for (size_t i = 0; i < x.values.size(); i++) if (same(x.values[i].value, v)) x.index = (int)i; if (x.index < 0) { x.index = (int)x.values.size(); x.values.push_back({ v + "  (from the settings file)", v, "Set by hand in settings.ini." }); } } r.push_back(std::move(x)); } return r;
}
void Settings::choose_value(std::string_view key, const std::string& v) {
    Option* o = find(key); if (!o || (!o->ready && !show_unready)) return; if (holding) { std::string now; if (!ini.find(o->part, o->name, now)) now = o->otherwise; if (same(now, v)) waiting.erase(o->key); else waiting[o->key] = v; return; } ini.set(o->part, o->name, v); if (applied) applied(*o, v);
}
void Settings::choose(std::string_view key, int i) { for (auto& r : rows()) if (r.option->key == key && i >= 0 && i < (int)r.values.size() && r.values[i].unavailable.empty()) { choose_value(key, r.values[i].value); return; } }
void Settings::restore_defaults() { for (auto& o : options()) if ((o.ready || show_unready) && o.key != "monitor") choose_value(o.key, o.otherwise); }
void Settings::hold(bool h) { holding = h; waiting.clear(); } bool Settings::pending() const { return !waiting.empty(); } void Settings::revert() { waiting.clear(); }
void Settings::apply() { auto w = waiting; waiting.clear(); bool h = holding; holding = false; for (auto& [k, v] : w) choose_value(k, v); holding = h; if (!w.empty()) save(); }
std::string Settings::default_text() {                                // the same file the game writes for itself, with an explanation behind every entry
    std::string o = "; " + game_file().title + ": the settings of this PC version, read when the game starts. Everything behind ; is explanation.\n; The game's menus change this file; it can also be changed by hand. Without it a new one is made.\n", part;
    std::vector<std::string> parts; for (auto& x : options()) if (x.ready && std::find(parts.begin(), parts.end(), x.part) == parts.end()) parts.push_back(x.part);      // the table goes by the pages of the menu; in the file each part stands once, for other programs that read only the first
    for (auto& of : parts) for (auto& x : options()) if (x.ready && x.part == of) {
        if (part != x.part) { o += "\n[" + (part = x.part) + "]\n"; if (x.is_key) o += x.page == "Buttons" ? "; Button of the console's controller = buttons of this one, by their place\n" : TMX_INPUT_LAYER ? "; Action = keys, separated by commas, at most four; none: no key\n" : "; Button of the controller = keys, separated by commas; nothing behind = : no key.\n; Keys: A to Z, 0 to 9, F1 to F24, Num0 to Num9, Mouse1 to Mouse5 and names like Space, Enter, LeftShift, PageUp, Comma, NumPlus\n"; }
        std::string l = x.name + " = " + x.otherwise, t; l.resize(std::max<size_t>(l.size() + 1, 28), ' '); if (x.is_key) t = x.label + ". " + x.help; else { t = x.label + ":"; if (x.key == "window_size") t += " width x height"; else for (size_t i = 0; i < x.values.size(); i++) t += (i ? ", " : " ") + x.values[i].value + " = " + x.values[i].label; } for (char& c : t) if (c == ';') c = ','; o += l + "; " + t + "\n";
    }
    return o;
}
}
namespace rex::ui { std::string VirtualKeyToString(VirtualKey k) { int v = (int)k; return v == VK_ESCAPE || v == VK_DELETE ? "" : tmx::ui::key_from_vk(v); } }
