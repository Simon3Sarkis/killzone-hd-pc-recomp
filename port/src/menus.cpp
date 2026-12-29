// The game's own menus are Lua 4.0 scripts (menu/frontend, menu/pause ... menu_script.lua), and its program still holds Lua's reader of texts. So lines of ours are Lua too: 70348 (lua_call) starts a script once, called from 69534 or 69610; right behind that ours runs in the same state.
// Ours asks for something of the PC by dostring("PC word"): 7043C (lua_dobuffer: state, text, length, name) is looked at for that.
#include "game.h"
#include "input.h"
#if defined TMX_SPLIT && !defined __linux__
#include "../parts/setup/menu_extras.h"
#endif
#include "menu_book.h"
#include "upscale_menu.h"
#include "trophies_page.h"
#include "new_version_menu.h"
namespace tmx::rt {
namespace pace { bool just_now(); } const char* own_case(const std::string& loud, int language); }      // words.cpp
#include "menu_texts.h"
#include "pads.h"
#include "rt.h"
#include "../../launcher/src/pc_settings.h"
#include <atomic>
#include <string>
#include <windows.h>
namespace tmx::rt {
int pointer_row();                                                    // pointer.cpp
std::atomic<u32> language_known{ 0 };                                // 1 to 6: English, French, German, Italian, Spanish, Dutch, as the page OPTIONS, LANGUAGE says; 0: not known yet. Also for letters.cpp
extern std::atomic<bool> main_menu_there;                              // skip_start.cpp
std::string photo_why_not(); void photo_from_menu(); bool photo_there(); // photo_game.cpp
namespace {
Fn *run_was, *text_was;
#ifdef _WIN32
void leave() { EnumWindows([](HWND w, LPARAM) -> BOOL { DWORD of = 0; GetWindowThreadProcessId(w, &of); if (of == GetCurrentProcessId() && !GetWindow(w, GW_OWNER) && GetWindowTextLengthW(w)) PostMessageW(w, WM_CLOSE, 0, 0); return TRUE; }, 0); }      // as if the player had closed the window: what is being saved is finished first
#else
void leave() { pc::quit(); }
#endif
u64 lua(Ppu& c, u8* m, u32 state, const std::string& text) {          // on the game's own stack, below what is in use
    const Ppu was = c; const u32 room = (u32)(text.size() + 0x120) & ~15u, at = (u32)c.r[1] - room; memcpy(m + at + 0x80, text.c_str(), text.size() + 1); memcpy(m + at + 0x80 + ((text.size() + 16) & ~15ull), "PC", 3);
    c.r[1] = at - 0x100; c.r[3] = state; c.r[4] = at + 0x80; c.r[5] = text.size(); c.r[6] = at + 0x80 + ((text.size() + 16) & ~15ull); c.pad0 = 1; text_was(c, m); const u64 r = c.r[3]; c = was; return r;
}
const char kLook[] = R"(
if gPauseMenu then _ERRORMESSAGE = function(e) dostring("PC log " .. e) end end if gMainMenu then _ERRORMESSAGE = function(e) dostring("PC log " .. e) end end local s, n = "", 0 for k, v in globals() do local t = type(v) if (strfind(k, "Screen") or strfind(k, "SG_") or strfind(k, "MAIN_") or strfind(k, "Main")) then s = s .. k .. ":" .. t .. (t == "number" and tostring(v) or "") .. " " n = n + 1 if n == 25 then dostring("PC log " .. s) s = "" n = 0 end end end dostring("PC log " .. s)
if ScreenGame and type(ScreenGame) == "table" then local x = "" for k, v in ScreenGame do x = x .. tostring(k) .. ":" .. type(v) .. " " end dostring("PC log ScreenGame " .. x) end
if gMainMenu then _ERRORMESSAGE = function(e) dostring("PC log " .. e) end end
)";
// The language is the one of the game's own page OPTIONS, LANGUAGE. PC_T(1): the line, 2: the title of the question, 3: the question in a mission, 4: in the main menu, 5: PC SETTINGS, 6 to 8: what the footer says
const char kStart[] = R"(
if gPauseMenu or ScreenGameInit then      -- gMenu and gLocalizer come later than this line: only asked for inside the functions
  PC_TEXT = {
    English = { "Exit to desktop", "EXIT TO DESKTOP", "Do you want to go back to the desktop? What you did since the last checkpoint is lost.", "Do you want to leave the game and go back to the desktop?", "PC settings", "Choose", "Back", "Defaults" },
    French = { "Retour au bureau", "RETOUR AU BUREAU", "Revenir au bureau ? Ce que vous avez fait depuis le dernier point de contrôle sera perdu.", "Voulez-vous quitter le jeu et revenir au bureau ?", "Réglages PC", "Choisir", "Retour", "Par défaut" },
    German = { "Zum Desktop", "ZUM DESKTOP", "Zurück zum Desktop? Alles seit dem letzten Kontrollpunkt geht verloren.", "Das Spiel beenden und zum Desktop zurückkehren?", "PC-Einstellungen", "Wählen", "Zurück", "Standard" },
    Italian = { "Esci al desktop", "ESCI AL DESKTOP", "Tornare al desktop? I progressi dopo l'ultimo punto di controllo andranno persi.", "Vuoi uscire dal gioco e tornare al desktop?", "Impostazioni PC", "Scegli", "Indietro", "Predefiniti" },
    Spanish = { "Salir al escritorio", "SALIR AL ESCRITORIO", "¿Volver al escritorio? Se perderá lo hecho desde el último punto de control.", "¿Quieres salir del juego y volver al escritorio?", "Ajustes de PC", "Elegir", "Volver", "Por defecto" },
    Dutch = { "Naar bureaublad", "NAAR BUREAUBLAD", "Terug naar het bureaublad? Alles sinds het laatste controlepunt gaat verloren.", "Wil je het spel afsluiten en teruggaan naar het bureaublad?", "PC-instellingen", "Kiezen", "Terug", "Standaard" },
  }
  PC_T = function(n) local l = gLocalizer:GetLanguageName() dostring("PC language " .. l) local t = PC_TEXT[l] or PC_TEXT.English return t[n] end
  PC_ASK = function(n) gMenu:PlaySound(SOUND_SELECT) if gMenu:DialogBox(PC_T(2), PC_T(n), "JOY_SELECT;" .. PC_T(1) .. "|JOY_CANCEL;$Conditions.Cancel") == JOY_SELECT then dostring("PC exit") end end
end
-- PC SETTINGS: a menu of the game (its functions are found by their names). "PC page ..." has the program write PC_V, what is to be seen; PC_NEW: it is another view
if PC_T then
  PC_SHOW = function()
    PC_NEW = nil local v = PC_V if v == nil then return end gMenu:SetTextFormat(gTypefaces.ItemList, LEFT, TOP)      -- a line takes the format of the moment, and the game forgets it when a page closes: opened a second time the lines had no letters, and the game stopped (issue 4)
    gHeaderFooter:SetTitleCentered(v.title, "") gHeaderFooter:SetControlsText(v.foot)
    PC_LIST:Clear() PC_LIST:SetColumn(0, 0, LEFT, "", "") PC_LIST:SetColumn(1, 175, LEFT, "", "")      -- Clear forgets them
    for i = 1, v.n do PC_LIST:SetAlignedTextItem(i - 1, 0, v[i][1], 0) PC_LIST:SetAlignedTextItem(i - 1, 1, v[i][2], 0) if v[i][3] then PC_LIST:SetItemEnabled(i - 1, FALSE) end end
    if v.n > 0 then PC_LIST:SelectItemByIndex(v.focus) end PC_HINT:SetText(v.hint)
  end
  PC_FOOT = function(d) local t = "<buttonimage name=circle> " .. PC_T(7) .. "  <buttonimage name=cross> " .. PC_T(6) if d then t = t .. "  <buttonimage name=square> " .. PC_T(8) end return t end
  PC_OPEN = function(how) gMenu:PlaySound(SOUND_SELECT) PC_V = nil PC_T(5) dostring("PC page open" .. how) gMenu:SwitchToMenu("PCSettings", TRUE) end
  PCSettingsInit = function()
    gMenu:SetAdjust(ADJUST_TO_TOP) gMenu:SetSelectionIndent(0) gMenu:SetTextFormat(gTypefaces.ItemList, LEFT, CENTER)
    PC_LIST = gMenu:AddListBox(B.B2.item_x, PC_TOP, B.B2.item_width, 250) PC_LIST:SetBackgroundImagesHD(PC_ROW, PC_BAR, "", B.B2.background_x_offset, B.B2.background_y_offset - 7) PC_LIST:SetItemHeight(PC_HIGH)
    gMenu:SetTextFormat(gTypefaces.ItemList, LEFT, TOP) PC_HINT = gMenu:AddAlignedText(B.B2.item_x, 334, 470, 44, " ", 0)
  end
  PCSettingsEntry = function() gHeaderFooter:Show() PC_SHOW() end
  PCSettingsUpdate = function()
    local w = "tick"
    if gMenu:IsPressed(JOY_CANCEL) then w = "back" elseif gMenu:IsPressed(JOY_SELECT) then w = "ok" elseif gMenu:IsPressed(JOY_UP) then w = "up" elseif gMenu:IsPressed(JOY_DOWN) then w = "down" elseif gMenu:IsPressed(JOY_LEFT) then w = "left" elseif gMenu:IsPressed(JOY_RIGHT) then w = "right" elseif gMenu:IsPressed(JOY_SQUARE) then w = "defaults" elseif gMenu:IsPressed(JOY_TRIANGLE) then w = "apply" end
    dostring("PC page " .. w)
    if PC_GONE then PC_GONE = nil gMenu:PlaySound(SOUND_BACK) gMenu:ReturnToPreviousSafeMenu() return end
    if PC_NEW then PC_SHOW() elseif PC_V and PC_V.n > 0 and PC_LIST:GetSelectedItemIndex() ~= PC_V.focus then PC_LIST:SelectItemByIndex(PC_V.focus) end      -- the list also moves by itself, and turns round at its ends
    if PC_SOUND then gMenu:PlaySound(PC_SOUND == 1 and SOUND_SELECT or SOUND_BACK) PC_SOUND = nil end
  end
end
-- the pause menu starts its script anew each time it opens. 77: the mark of our line, the game's own are 1 to 6
if PC_T and gPauseMenu and gPauseMenu.InitMenuItems and gPauseMenu.SelectPressed then
  PC_ROW = "Ingame_background" PC_BAR = "Ingame_background_selected" PC_HIGH = 30 PC_TOP = 122 gPauseMenu.PCItems = gPauseMenu.InitMenuItems
  gPauseMenu.InitMenuItems = function(self)
    self:PCItems() local l = self.ListBox local n = l:GetNumItems()
    if n == 5 then l:Clear() l:AddTextItem("$PauseMenu.Resume") l:AddTextItem("$PauseMenu.Audio") l:SetItemCookie(1, 2) l:AddTextItem("$PauseMenu.Controls") l:SetItemCookie(2, 3) l:AddTextItem(PC_T(5)) l:SetItemCookie(3, 78) l:AddTextItem("$PauseMenu.Restart") l:SetItemCookie(4, 4) l:AddTextItem("$PauseMenu.Quit") l:SetItemCookie(5, 5) n = 6
    else l:AddTextItem(PC_T(5)) l:SetItemCookie(n, 78) n = n + 1 end
    l:AddTextItem(PC_T(1)) l:SetItemCookie(n, 77)
  end
  gPauseMenu.PCSelect = gPauseMenu.SelectPressed
  gPauseMenu.SelectPressed = function(self) local k = self.ListBox:GetSelectedItemCookie() if k == 77 then return PC_ASK(3) elseif k == 78 then return PC_OPEN(" paused") end return self:PCSelect() end
end
if gPauseMenu then      -- the pause menu is there: said in every picture, for the pause by itself (pause_self.cpp of the kit)
  if Update then PCUpdateA = Update Update = function(a, b, c) dostring("PC paused") return PCUpdateA(a, b, c) end end
  if IsFinished then PCFinishedA = IsFinished IsFinished = function(a, b, c) dostring("PC paused") return PCFinishedA(a, b, c) end end
end
if ScreenGameInit then if gLocalizer then dostring("PC language " .. gLocalizer:GetLanguageName()) end dostring("PC main") end
if UpdateTime and CorrectTime and InitTime then      -- the intro: with "Skip intro" it is finished in its very first picture, with its own word and without a button (a player may end it from the sixth second on; until 28 December 2026 we waited for that too, and the notice about health stood there: issue 14)
  dostring("PC skip") if PC_SKIP then PCUpdateTime = UpdateTime UpdateTime = function() PCUpdateTime() if CURRENT_TIME_TICK > 0 then gIsFinished = TRUE end end end
end
-- the main menu: the game's two lines of GAME one place higher, ours under them, made as the game makes its own
if PC_T and ScreenGameInit and ScreenGameUpdate then
  PCGameInit = ScreenGameInit PCGameUpdate = ScreenGameUpdate PCGameEntry = ScreenGameEntry
  ScreenGameEntry = function(a, b) PC_T(1) return PCGameEntry(a, b) end      -- the language may be another one now
  ScreenGameInit = function(a, b)
    MAIN_ITEMS_Y = MAIN_ITEMS_Y - SUBITEM_VSPACING PCGameInit(a, b) MAIN_ITEMS_Y = MAIN_ITEMS_Y + SUBITEM_VSPACING
    SG_EXIT = gMenu:AddText(MAIN_COLUMN2_X, MAIN_ITEMS_Y, MAIN_COLUMN_WIDTH, SUBITEM_VSPACING, PC_T(1))
    SG_EXIT:SetHiddenRect(MAIN_COLUMN2_X, MAIN_HEADER_Y, MAIN_COLUMN_WIDTH, 40) SG_EXIT:SetBackgroundImageHD("", "SubMenuList_C", (MAIN_COLUMN_WIDTH - 283) / 2, 0) SG_SELECTION:AddItem(SG_EXIT)
  end
  ScreenGameUpdate = function(a, b) if gMenu:IsPressed(JOY_SELECT) and SG_SELECTION:GetSelectionIndex() == 2 then return PC_ASK(4) end return PCGameUpdate(a, b) end
end
if PC_T and ScreenSettingsInit and ScreenSettingsUpdate then      -- the same under OPTIONS
  PC_ROW = B.B2.get_background_image() PC_BAR = B.B2.get_background_img_selected() PC_HIGH = B.B2.get_item_height() PC_TOP = 84 PCSetInit = ScreenSettingsInit PCSetUpdate = ScreenSettingsUpdate PCSetEntry = ScreenSettingsEntry
  PC_UP = function(f, a, b)      -- the game's lines one place higher; it places them anew when their left edge moves (another language), so ours follows
    MAIN_ITEMS_Y = MAIN_ITEMS_Y - SUBITEM_VSPACING f(a, b) MAIN_ITEMS_Y = MAIN_ITEMS_Y + SUBITEM_VSPACING
    local x, t = gScreenSettings.mTextLeft, gScreenSettings.PC if t and x ~= PC_X then PC_X = x t:MoveTo(x, MAIN_ITEMS_Y, 0) end
  end
  ScreenSettingsInit = function(a, b)
    gScreenSettings.PC = nil PC_UP(PCSetInit, a, b) PC_X = gScreenSettings.mTextLeft
    gMenu:SetTextFormat(gTypefaces.SubMenuList, LEFT, CENTER) local t = gMenu:AddAlignedText(PC_X, MAIN_ITEMS_Y, 512, SUBITEM_VSPACING, PC_T(5), 0)
    t:SetBackgroundImageHD("", "SubMenuList_C", -100, 0) gScreenSettings.PC = t gScreenSettings.Selection:AddItem(t)
  end
  ScreenSettingsEntry = function(a, b) PC_UP(PCSetEntry, a, b) end
  ScreenSettingsUpdate = function(a, b) if gMenu:IsPressed(JOY_SELECT) and gScreenSettings.Selection:GetSelectionIndex() == 3 then return PC_OPEN("") end PC_UP(PCSetUpdate, a, b) end
end
)";
std::string narrow(const char* t) { std::string o; for (; *t; t++) { const u8 a = (u8)*t; if (a >= 0xC2 && a <= 0xC3 && t[1]) o += (char)((a & 3) << 6 | ((u8)*++t & 63)); else if (a < 128) o += (char)a; } return o; }      // the game keeps one byte a letter
// ---- PC SETTINGS. What a page shows and does is the kit's (menu_book.h); here it becomes a table for the script above
constexpr int kRows = 7; menus::Book* book; menus::Shown shown; bool gone, in_pause, photo_goes;      // in_pause: PC settings were opened out of the pause menu; photo_goes: PHOTO MODE was chosen there
void book_start() {
    menus::Outside o; o.key_name = [](int k) { return pc::key_name(k); }; o.key_label = [](const std::string& n) { const int k = input::key_code(n); const std::string s = k ? input::key_name(k) : ""; return s.empty() ? n : s; }; o.pad_label = [](const std::string& n, bool row) {      // a row is called by what it does in this game, its button by what stands on the player's controller; while the keyboard leads, on the one that is there
        if (row) { pc::Row r; return pc::row("pad_" + n, r) ? r.label : n; } auto set = input::pictures(); if (set == input::KEYBOARD) { set = input::PLAYSTATION; for (auto& d : input::devices()) if (d.kind != input::KEYS) { set = d.pictures; break; } }
        static const std::pair<const char*, input::Input> k[] = { { "Pad bottom", input::CROSS }, { "Pad right", input::CIRCLE }, { "Pad left", input::SQUARE }, { "Pad top", input::TRIANGLE }, { "Pad L1", input::L1 }, { "Pad R1", input::R1 }, { "Pad L2", input::L2 }, { "Pad R2", input::R2 }, { "Pad left stick press", input::L3 }, { "Pad right stick press", input::R3 }, { "Pad select", input::SELECT }, { "Pad start", input::START }, { "Pad d-pad up", input::UP }, { "Pad d-pad down", input::DOWN }, { "Pad d-pad left", input::LEFT }, { "Pad d-pad right", input::RIGHT } };
        for (auto& [p, i] : k) if (n == p) return std::string(input::label(set, i)); return n.rfind("Pad ", 0) ? n : n.substr(4);
    };
    static bool pads; static u32 held; o.capture = [](bool x) { if (!x) pads_let_go();      /* the press that was the answer is none for the menu */ pads = false; held = ~0u; input::capture(x); }; o.capture_pad = [](bool x) { pads = x; input::capture(x); };
    o.captured = [] { int k = input::captured(); if (pads) { if (k && k < input::PAD_CODE && k != VK_ESCAPE) { input::capture(true); return 0; } return k; } if (k >= input::PAD_CODE) { input::capture(true); return 0; } const u32 now = pads_held() & (1u << PAD_CIRCLE | 1u << PAD_START), first = held == ~0u ? 0 : now & ~held; held = now; if (k || !first) return k; pads_let_go(); return menus::CANCELLED; };
    o.quit = [] { pc::quit(); }; o.restart = [] { pc::restart(); }; o.text_lines = 2;
#if defined TMX_SPLIT && !defined __linux__
    menus::extras_into(o, getenv("TMX_USER") ? getenv("TMX_USER") : "user", true);      // saved games out of RPCS3 and SAVE A REPORT: only the packed program has them. Before the others, which add to it
#endif
    menus::upscale_into(o); menus::trophies_into(o); menus::updates_into(o);
    static auto top = o.more_on_top; o.more_on_top = [] { std::vector<menus::MoreLine> all; if (top) all = top();      /* the trophies */ if (!in_pause) return all; const std::string w = photo_why_not(); all.insert(all.begin(), { "photo:go", "PHOTO MODE", "", !w.empty(), w.empty() ? menus::tr("The game stands still. Fly anywhere with the camera, change colours and sharpness, and take pictures. In play the key F3 opens it.") : menus::tr(w) }); return all; };
    static auto ok = o.more_ok; o.more_ok = [](const std::string& id) { if (id != "photo:go") return ok ? ok(id) : std::string(); photo_from_menu(); photo_goes = true; return std::string(); }; static menus::Book b(std::move(o)); book = &b;      // the reasons for grey rows, and "Upscaling downloads": the maker's licence first, then its files from its own page
}
std::string quoted(const std::string& t) {                            // for the script, and nothing in it that the game takes for a sign of its own: <tag>, $name$
    std::string o = "\""; for (char c : narrow(t.c_str())) { if (c == '\\' || c == '"') o += '\\'; o += c == '<' ? '(' : c == '>' ? ')' : c == '$' || c == '\n' || c == '\r' || c == '\t' ? ' ' : c; } return o + "\"";
}
std::string soft(const std::string& t) {                             // the kit's names are in capitals, the lines of this game are not: "FRAME RATE" -> "Frame rate"
    if (menus::language() > menus::ENGLISH) if (const char* w = own_case(t, menus::language())) return w;
    std::string o; size_t i = 0; while (i < t.size()) { size_t e = t.find(' ', i); if (e == t.npos) e = t.size(); std::string w = t.substr(i, e - i); size_t letters = 0; bool loud = true; for (char x : w) { const u8 c = (u8)x; letters += (c & 0xC0) != 0x80; loud &= !(c >= 'a' && c <= 'z') && !(c >= '0' && c <= '9'); }
        static const char* const kStay[] = { "PC", "FPS", "HUD", "HDR", "FSR", "DLSS", "NVIDIA", "AMD", "XESS", "SMAA", "MLAA", "TAB", "ESC", "DEL", "INS", "LB", "RB", "LT", "RT", "LS", "RS" }; const bool other = menus::language() > menus::ENGLISH && i; for (auto* k : kStay) loud &= w != k || (other && w == "DEL");      // "del" is a word in Spanish and Italian
        if (loud && letters == 1 && i && (w == "A" || (other && e < t.size() && (w == "Y" || w == "E" || w == "O" || w == "U")))) w[0] += 32; if (loud && letters > 1) for (size_t k = i ? 0 : ((u8)w[0] == 0xC3 ? 2 : 1); k < w.size(); k++) { const u8 c = (u8)w[k]; if (c >= 'A' && c <= 'Z') w[k] = (char)(c + 32); else if (c == 0xC3 && k + 1 < w.size()) { const u8 d = (u8)w[k + 1]; if (d >= 0x80 && d <= 0x9E) w[k + 1] = (char)(d + 32); k++; } } o += w; if (e < t.size()) o += ' '; i = e + 1; }
    return o;
}
const char* held_press() {                                            // a direction that is held goes on after a while, as the lists of settings are long
    using I = PadInput; static constexpr std::pair<I, const char*> k[] = { { PAD_UP, "up" }, { PAD_DOWN, "down" }, { PAD_LEFT, "left" }, { PAD_RIGHT, "right" } }; static u32 was; static double next; const u32 h = pads_held(true) & (1u << PAD_UP | 1u << PAD_DOWN | 1u << PAD_LEFT | 1u << PAD_RIGHT); const double t = seconds();
    if (h != was) { was = h; next = t + 0.45; return nullptr; } if (!h || t < next) return nullptr; next = t + 0.07; for (auto& [i, n] : k) if (h >> i & 1) return n; return nullptr;
}
void speak_as_the_game() {                                             // our texts in the language of the game: before a page of ours opens, and before a notice in the main menu
    if (static u32 spoken; spoken != language_known) { spoken = language_known; static constexpr int k[] = { menus::ENGLISH, menus::ENGLISH, menus::FRENCH, menus::GERMAN, menus::ITALIAN, menus::SPANISH, menus::DUTCH }; static const char* const test = getenv("TMX_MENUS_SPEAK"); menus::speak(k[test ? (u32)atoi(test) % 7 : spoken < 7 ? spoken : 0]); }      // German, Italian and Dutch: words.cpp
}
std::string page(const std::string& what) {                           // -> steps in Lua that put it into PC_V
    if (!book) { if (!pc::started()) return "PC_GONE = 1"; book_start(); } using D = menus::Did; using P = menus::Press; D d = D::NOTHING; static std::string seen; std::string w = what;
    speak_as_the_game();
    if (w.rfind("open", 0) == 0) { shown.first = 0; gone = false; seen.clear(); pointer_row(); in_pause = w.find(" paused") != w.npos; photo_goes = false; book->open(in_pause); }
    else if (gone) return ""; else { if (const int row = pointer_row(); row >= 0 && row < shown.places && !book->capturing()) book->point(shown.line(row)); if (w == "tick" && !book->capturing()) if (const char* h = held_press()) w = h; }
    if (book->tick(seconds()) && !book->depth()) d = D::LEFT; if (!book->capturing() && d != D::LEFT) { static const std::pair<const char*, P> k[] = { { "up", P::UP }, { "down", P::DOWN }, { "left", P::LEFT }, { "right", P::RIGHT }, { "ok", P::OK }, { "back", P::BACK }, { "apply", P::APPLY }, { "defaults", P::DEFAULTS } }; for (auto& [n, p] : k) if (w == n) d = book->press(p); }
    if (photo_goes) { photo_goes = false; d = book->leave_all(); }
    if (d == D::LEFT) { gone = true; return "PC_GONE = 1"; } if (d == D::OPENED || d == D::WENT_BACK) shown.first = 0; const menus::View& v = book->view(); shown.fit(v, kRows);
    std::string s = "PC_V = { "; const std::string rest = "; title = " + quoted(menus::upper(v.title)) + ", hint = " + quoted(v.hint.empty() ? " " : v.hint) + ", focus = " + std::to_string(std::max(0, shown.place(v.focus))) + ", n = " + std::to_string(shown.places) + ", foot = PC_FOOT(" + (v.defaults ? "1" : "nil") + ") }";      // Lua 4: the list first, then ; and the names
    for (int i = 0; i < shown.places; i++) { const menus::Line& l = v.lines[(size_t)shown.line(i)]; const bool here = shown.line(i) == v.focus; std::string x = l.fixed && v.defaults && !l.value.empty() ? "-" : menus::brief(l.value, 30); if (here && l.chooses) x = "\xC2\xAB " + x + " \xC2\xBB"; const bool more = (i == 0 && shown.above()) || (i == shown.places - 1 - shown.last && shown.below()); s += (i ? ", { " : "{ ") + quoted(soft(l.label)) + ", " + quoted(x + (more ? "   ..." : "")) + (l.fixed && !here ? ", 1 }" : " }"); }      // a setting that cannot be used now has no value (on pages with "Defaults"); elsewhere the value says why: "Not on Linux". A row that cannot be used now is grey, as the game has it; while one stands on it, it can be read, and the reason stands below
    s += rest; std::string r; if (s != seen) { seen = s; r = s + " PC_NEW = 1"; } if (d == D::OPENED || (d == D::CHANGED && w == "ok")) r += " PC_SOUND = 1"; if (d == D::WENT_BACK) r += " PC_SOUND = 2"; return r;
}
std::atomic<u64> paused_at;                                           // micros() of the last picture in which the pause menu of the game ran
void run(Ppu& c, u8* m) {
    const u32 state = (u32)c.r[3], from = (u32)c.lr;  const bool first = c.r[4] == 0 && c.r[5] == 0 && (from == 0x6958C || from == 0x696B4); c.pad0 = 1; run_was(c, m); if (!first || c.r[3]) return;
    static const std::string start = narrow(kStart); if (const u64 r = lua(c, m, state, start)) log("menus: our lines were not taken, %llu", (unsigned long long)r); static const std::string more = [] { std::string x; if (const char* f = getenv("TMX_MENUS_LUA")) if (FILE* o = fopen(f, "rb")) { char b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, o)) > 0) x.append(b, n); fclose(o); } return x; }(); if (!more.empty()) if (const u64 r = lua(c, m, state, more)) log("menus: the test's lines were not taken, %llu", (unsigned long long)r); static const bool see = getenv("TMX_MENUS_LOOK") != nullptr; if (see) { const u64 r = lua(c, m, state, kLook); log("menus: a script has started (%08X), %llu", state, (unsigned long long)r); }
}
void text(Ppu& c, u8* m) {
    const char* t = (const char*)m + (u32)c.r[4]; if (memcmp(t, "PC ", 3)) { c.pad0 = 1; return text_was(c, m); }
    if (!strncmp(t + 3, "log ", 4)) log("menus: %.900s", t + 7);
    if (!strncmp(t + 3, "dump ", 5)) {                                 // tests: "PC dump NAME userdata: ADDRESS": the words of an object of the menus
        char name[40] = {}; u32 at = 0; const char* x = strrchr(t, ':'); sscanf(t + 8, "%39s", name); if (x) sscanf(x + 1, "%x", &at); const u32 to = at > 0x10000 && at < 0xE0000000 ? (u32)ld32(m + at) : 0; log("DUMP %s %08X -> %08X", name, at, to);
        for (u32 p : { at, to }) if (p > 0x10000 && p < 0xE0000000) for (u32 r = 0; r < 24; r++) { char l[400]; int n = 0; for (u32 i = 0; i < 8; i++) { const u32 w = (u32)ld32(m + p + r * 32 + i * 4); const float f = (float)ldf(m + p + r * 32 + i * 4); n += f > 0.01f && f < 5000 ? snprintf(l + n, sizeof l - n, " %.6g", f) : snprintf(l + n, sizeof l - n, " %X", w); } log("DUMP %s %08X +%03X:%s", name, p, r * 32, l); }
        c.r[3] = 0; return; }
    if (!strncmp(t + 3, "page ", 5)) { const std::string steps = page(t + 8); if (!steps.empty()) if (const u64 r = lua(c, m, (u32)c.r[3], steps)) log("menus: a page was not taken, %llu: %.300s", (unsigned long long)r, steps.c_str()); c.r[3] = 0; return; }
    if (!strncmp(t + 3, "language ", 9)) { static const char* const kAll[] = { "English", "French", "German", "Italian", "Spanish", "Dutch" }; for (u32 i = 0; i < 6; i++) if (!strcmp(t + 12, kAll[i]) && language_known != i + 1) { language_known = i + 1; log("menus: the game speaks %s", kAll[i]); } }
    if (!strncmp(t + 3, "main", 4)) main_menu_there = true;
    if (!strncmp(t + 3, "skip", 4)) { static const char* const e = getenv("TMX_SKIP_INTRO"); if (e && !strcmp(e, "1") && !main_menu_there) lua(c, m, (u32)c.r[3], "PC_SKIP = 1"); }
    if (!strncmp(t + 3, "paused", 6)) { static bool told; if (!told) { told = true; log("menus: the pause menu says that it is there"); } paused_at = micros(); }
    if (!strncmp(t + 3, "exit", 4)) { log("menus: exit to desktop"); leave(); } c.r[3] = 0;
}
// after game.cpp in the alphabet, as letters.cpp
void (*ready_was)(); void ready() { if (ready_was) ready_was(); game.paused = [] { return paused_at && micros() - paused_at < 300000; }; game.in_play = [] { return pace::just_now() && !photo_there(); };      /* the photo mode stands still by itself, and START would end it */ auto hook = [](u32 at, Fn* f, Fn*& was) { Fn*& x = g_code[(at - g_code_begin) / 4]; was = x; x = f; }; hook(0x70348, run, run_was); hook(0x7043C, text, text_was); }
[[maybe_unused]] const bool on = [] { ready_was = game.code_ready; game.code_ready = ready; return true; }();
}
void our_texts_speak() { speak_as_the_game(); }
}
