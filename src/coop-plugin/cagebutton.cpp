// cagebutton.cpp - gz-cage (2026-12-07): THE CAGE WINDOW ON A TEAMMATE'S CAGE. See cagebutton.h and src/common/cagebtn.h.
//
// WHAT THE PLAYER SEES. A left click on a cage a current teammate built (the selection the engine makes; policy.cpp's select detour
// calls CageBtnOnSelect after the engine's own select) opens a small window titled CAGE near the top of the screen: "<Name>'s cage.
// Locked." (or Unlocked., or why it cannot be changed now), a LOCK or UNLOCK button and CLOSE. The press sets the lock on this game
// and sends the change on the cage record's road at the next safe point (spawn.cpp CageBtnSafePointDrain); the line then reads
// "... Waiting for the world to confirm..." until the record holds it (at once when this game holds the place). Selecting any other
// building closes the window, as does CLOSE, a load, or the cage no longer being a teammate's. This player's own cages, a stranger's
// and a town's never open it.
//
// HOW. Built as the mod's other windows are (fallentab.cpp OpenBox, tradewin.cpp Build): the game's own skins, made in code -
// Kenshi_WindowC on the Info layer (Popup when Info is not there), a Kenshi_WordWrapEmpty status box and two Kenshi_Button2 buttons
// lit by hand. Not modal: the world stays playable under it. Widget names carry no '_' (ui.cpp's rule). MyGUI's destroy notice drops
// each pointer before its widget is freed (as fallentab.cpp's Unlinker). THE CLICK HANDLERS DO NO WORK (ui.cpp's rule): each raises a
// flag the tick takes. The window keeps no building pointer: the cage is its position key, read through the character sitting in it
// (spawn.cpp CageBtnRead). Every MyGUI call runs behind SEH and a C++ catch; a memory fault turns the window off for the process.
#include "cagebutton.h"
#include "coop_log.h"
#include "store.h"        /* EngineWritesBlocked, StoreMainThreadId */
#include "soak.h"         /* GameplayRunning */
#include "team.h"         /* TeamPlayerName */
#include "../common/cagebtn.h"
#include "../common/playerstab.h"    /* EscapeHash: a '#' in a name is shown as itself, never a colour code */
#include <mygui/MyGUI_Gui.h>
#include <mygui/MyGUI_Widget.h>
#include <mygui/MyGUI_Button.h>
#include <mygui/MyGUI_TextBox.h>
#include <mygui/MyGUI_EditBox.h>
#include <mygui/MyGUI_Window.h>
#include <mygui/MyGUI_RenderManager.h>
#include <mygui/MyGUI_WidgetManager.h>
#include <mygui/MyGUI_IUnlinkWidget.h>
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <sstream>
#include <string>

namespace {

const char* const kWinName   = "SWCageWin";
const char* const kTextName  = "SWCageText";
const char* const kBtnName   = "SWCageLockBtn";
const char* const kCloseName = "SWCageCloseBtn";
const unsigned long kReadEveryMs = 250;   /* the cage read again four times a second while the window is up */
const int kBuildTriesMax = 5;             /* builds that fail in a row before the window is given up for this selection */
const long long kSayCap = 40;             /* [CAGEBTN] lines per process (the counters keep counting on the REPORT line) */

/* the selection (main thread) */
bool g_open = false;          /* a teammate's cage is selected and the window is wanted */
std::string g_key;            /* the cage's position key */
std::string g_owner;          /* the teammate's name, "" unknown */
/* the window's widgets (dropped by the destroy notice) */
MyGUI::Widget* g_win = 0;
MyGUI::EditBox* g_text = 0;
MyGUI::Button* g_btn = 0;
MyGUI::Button* g_close = 0;
bool g_unlinkerOn = false;
bool g_uiDead = false;
int g_buildFails = 0;
/* the clicks, taken by the tick */
volatile LONG g_clickBtn = 0, g_clickClose = 0;
/* the last view drawn */
cagebtn::View g_view;
std::string g_shownStatus, g_shownBtn;
int g_shownEnabled = -1;
unsigned long g_readAt = 0;
long long g_said = 0, g_opened = 0, g_closed = 0, g_pressSent = 0, g_pressGreyed = 0, g_faults = 0, g_throws = 0;

template <class T> std::string S(const T& v) { std::ostringstream o; o.imbue(std::locale::classic()); o << v; return o.str(); }
MyGUI::UString U(const std::string& s) { return MyGUI::UString(playerstab::EscapeHash(s).c_str()); }
MyGUI::Colour Lit() { return MyGUI::Colour(0.871f, 0.845f, 0.810f, 1.0f); }      /* Kenshi's light caption colour, as the mod's boxes */
MyGUI::Colour Greyed() { return MyGUI::Colour(0.50f, 0.49f, 0.47f, 1.0f); }
void Say(const std::string& line)
{
    if (g_said >= kSayCap) return;
    ++g_said;
    DebugLog("[CAGEBTN] " + line + (g_said == kSayCap ? " (the last [CAGEBTN] line of this run; the REPORT line keeps counting)" : ""));
}
bool Inside(MyGUI::Widget* mine, MyGUI::Widget* gone)
{
    for (MyGUI::Widget* p = mine; p != 0; p = p->getParent()) if (p == gone) return true;
    return false;
}
void ForgetWidgets()
{
    g_win = 0; g_text = 0; g_btn = 0; g_close = 0;
    g_shownStatus.clear(); g_shownBtn.clear(); g_shownEnabled = -1;
}
class Unlinker : public MyGUI::IUnlinkWidget
{
public:
    void _unlinkWidget(MyGUI::Widget* w)
    {
        if (w == 0) return;
        if (g_win != 0 && Inside(g_win, w)) { ForgetWidgets(); return; }
        if (g_text != 0 && Inside(g_text, w)) g_text = 0;
        if (g_btn != 0 && Inside(g_btn, w)) g_btn = 0;
        if (g_close != 0 && Inside(g_close, w)) g_close = 0;
    }
};
bool UnlinkerOn()
{
    if (g_unlinkerOn) return true;
    MyGUI::WidgetManager* wm = MyGUI::WidgetManager::getInstancePtr();
    if (wm == 0) return false;
    wm->registerUnlinker(new Unlinker());   /* made once, never freed: it outlives every call WidgetManager makes to it */
    g_unlinkerOn = true;
    return true;
}
MyGUI::Widget* Mk(MyGUI::Widget* parent, const char* type, const char* skin, int l, int t, int w, int h, const char* name)
{
    if (parent == 0) return 0;
    return parent->createWidgetT(std::string(type), std::string(skin), MyGUI::IntCoord(l, t, w > 1 ? w : 1, h > 1 ? h : 1), MyGUI::Align::Default, std::string(name));
}
void DropWindow()
{
    MyGUI::Gui* gui = MyGUI::Gui::getInstancePtr();
    MyGUI::Widget* w = g_win;
    ForgetWidgets();
    if (gui != 0 && w != 0) gui->destroyWidget(w);
}

void OnBtn(MyGUI::Widget*) { ::InterlockedExchange(&g_clickBtn, 1); }
void OnClose(MyGUI::Widget*) { ::InterlockedExchange(&g_clickClose, 1); }

/* the window: Kenshi_WindowC, the status box over the two buttons (UNLOCK / LOCK left, CLOSE right) */
bool Build()
{
    MyGUI::Gui* gui = MyGUI::Gui::getInstancePtr();
    if (gui == 0) return false;
    int vw = 1280, vh = 720;
    MyGUI::RenderManager* rm = MyGUI::RenderManager::getInstancePtr();
    if (rm != 0) { const MyGUI::IntSize& s = rm->getViewSize(); if (s.width > 0 && s.height > 0) { vw = s.width; vh = s.height; } }
    int w = vw * 30 / 100;
    if (w < 360) w = 360;
    if (w > vw - 16) w = vw - 16;
    const int h = 170;
    MyGUI::Widget* raw = 0;
    static const char* const kLayers[2] = { "Info", "Popup" };
    for (int k = 0; k < 2 && raw == 0; ++k)
    {
        raw = gui->createWidgetT(std::string("Window"), std::string("Kenshi_WindowC"), MyGUI::IntCoord((vw - w) / 2, vh / 8, w, h),
                                 MyGUI::Align::Default, std::string(kLayers[k]), std::string(kWinName));
        if (raw != 0 && raw->getLayer() == 0) { gui->destroyWidget(raw); raw = 0; }
    }
    MyGUI::Window* win = raw != 0 ? raw->castType<MyGUI::Window>(false) : 0;
    MyGUI::Widget* cl = win != 0 ? win->getClientWidget() : 0;
    if (cl == 0) { if (raw != 0) gui->destroyWidget(raw); return false; }
    win->setMovable(false);
    win->setCaption(MyGUI::UString(cagebtn::kTitle));
    const int W = cl->getWidth(), H = cl->getHeight();
    const int pad = 8, btnH = 30;
    int btnW = W / 3;
    if (btnW < 110) btnW = 110;
    if (btnW > W / 2 - pad - 4) btnW = W / 2 - pad - 4;
    const int btnY = H - pad - btnH;
    MyGUI::Widget* ew = Mk(cl, "EditBox", "Kenshi_WordWrapEmpty", pad, pad, W - 2 * pad, btnY - 2 * pad, kTextName);
    MyGUI::Widget* bw = Mk(cl, "Button", "Kenshi_Button2", pad, btnY, btnW, btnH, kBtnName);
    MyGUI::Widget* cw = Mk(cl, "Button", "Kenshi_Button2", W - pad - btnW, btnY, btnW, btnH, kCloseName);
    MyGUI::EditBox* e = ew != 0 ? ew->castType<MyGUI::EditBox>(false) : 0;
    MyGUI::Button* b = bw != 0 ? bw->castType<MyGUI::Button>(false) : 0;
    MyGUI::Button* c = cw != 0 ? cw->castType<MyGUI::Button>(false) : 0;
    if (e == 0 || b == 0 || c == 0) { gui->destroyWidget(raw); return false; }
    e->setEditStatic(true); e->setEditReadOnly(true); e->setEditMultiLine(true); e->setEditWordWrap(true);
    e->setTextAlign(MyGUI::Align::Left | MyGUI::Align::Top);
    e->setTextColour(Lit());
    c->setCaption(MyGUI::UString(cagebtn::kClose)); c->setTextColour(Lit());
    b->setCaption(MyGUI::UString(cagebtn::kUnlock)); b->setTextColour(Greyed()); b->setEnabled(false);   /* lit by the first read */
    b->eventMouseButtonClick += MyGUI::newDelegate(OnBtn);
    c->eventMouseButtonClick += MyGUI::newDelegate(OnClose);
    /* EXISTS MUST IMPLY WIRED (ui.cpp): the pointers are kept only once every delegate is attached */
    g_win = raw; g_text = e; g_btn = b; g_close = c;
    g_shownStatus.clear(); g_shownBtn.clear(); g_shownEnabled = -1;
    return true;
}

void Close(const char* why)
{
    const bool had = g_open || g_win != 0;
    g_open = false;
    ::InterlockedExchange(&g_clickBtn, 0); ::InterlockedExchange(&g_clickClose, 0);
    DropWindow();
    if (had) { ++g_closed; Say(std::string("window closed: ") + why + " (key='" + g_key + "')"); }
}

/* the view drawn from the facts read now */
void Apply(const cagebtn::View& v)
{
    if (g_text != 0 && v.status != g_shownStatus) { g_shownStatus = v.status; g_text->setCaption(U(v.status)); }
    if (g_btn != 0 && v.button != g_shownBtn) { g_shownBtn = v.button; g_btn->setCaption(MyGUI::UString(v.button.c_str())); }
    if (g_btn != 0 && v.enabled != g_shownEnabled)
    {
        g_shownEnabled = v.enabled;
        g_btn->setEnabled(v.enabled != 0);
        g_btn->setTextColour(v.enabled != 0 ? Lit() : Greyed());
    }
}

void TickBody()
{
    if (!g_open)
    {
        if (g_win != 0) DropWindow();
        return;
    }
    if (!coop::GameplayRunning() || coop::EngineWritesBlocked()) { Close("a load or no world"); return; }
    if (!UnlinkerOn()) return;
    if (::InterlockedExchange(&g_clickClose, 0) != 0) { Close("the CLOSE button"); return; }
    if (g_win == 0)
    {
        if (!Build())
        {
            if (++g_buildFails >= kBuildTriesMax) { Say("the window could NOT be made " + S(g_buildFails) + " times - given up for this cage"); Close("not made"); }
            return;
        }
        g_buildFails = 0;
        g_readAt = 0;
        g_view = cagebtn::View();
    }
    const unsigned long now = ::GetTickCount();
    if (::InterlockedExchange(&g_clickBtn, 0) != 0)
    {
        if (g_view.enabled != 0)
        {   /* what the button said is what is asked: a lock that changed since it was drawn is not flipped back (cagebtn::PressDecide) */
            coop::CageBtnPressQueue(g_key, g_view.wantLocked);
            ++g_pressSent;
            Say(std::string(g_view.wantLocked != 0 ? "LOCK" : "UNLOCK") + " pressed on '" + g_key + "' (" + cagebtn::StateTag(g_view.state) + ") - acted on at the next safe point");
        }
        else ++g_pressGreyed;
        g_readAt = now - kReadEveryMs + 50;   /* read again soon: the safe point's answer shows on the next reads */
    }
    if (g_readAt != 0 && now - g_readAt < kReadEveryMs) return;
    g_readAt = now | 1u;
    cagebtn::Facts f;
    coop::CageBtnRead(g_key, 1, &f);
    const cagebtn::View v = cagebtn::ViewFor(f, g_owner);
    if (v.show == 0) { Close("the cage is no longer a teammate's"); return; }
    g_view = v;
    Apply(v);
}
void TickCatching() { try { TickBody(); } catch (...) { ++g_throws; try { DropWindow(); } catch (...) {} g_open = false; } }
void TickSeh()
{
    __try { TickCatching(); }
    __except (EXCEPTION_EXECUTE_HANDLER) { ++g_faults; g_uiDead = true; ForgetWidgets(); g_open = false; ErrorLog("[CAGEBTN] a memory fault in the CAGE window's frame work - the window is off for the rest of this run"); }
}

void SelectBody(void* b)
{
    int slot = -1, isCage = -1;
    std::string key;
    coop::CageBtnSelectRead(b, &slot, &isCage, &key);
    if (cagebtn::SelectOpens(slot, isCage, key.empty() ? 0 : 1) == 0)
    {
        if (g_open) Close("another building was selected");
        return;
    }
    const bool same = g_open && key == g_key;
    g_key = key;
    g_owner = coop::TeamPlayerName(slot);
    g_open = true;
    g_buildFails = 0;
    g_readAt = 0;
    if (!same) { ++g_opened; Say("teammate's cage selected (slot " + S(slot) + " '" + g_owner + "') key='" + key + "' - the CAGE window opens"); }
}
void SelectCatching(void* b) { try { SelectBody(b); } catch (...) { ++g_throws; } }
void SelectSeh(void* b) { __try { SelectCatching(b); } __except (EXCEPTION_EXECUTE_HANDLER) { ++g_faults; } }

void TitleCatching() { try { g_open = false; DropWindow(); } catch (...) { ++g_throws; } }
void TitleSeh() { __try { TitleCatching(); } __except (EXCEPTION_EXECUTE_HANDLER) { ++g_faults; g_uiDead = true; ForgetWidgets(); } }

}   /* namespace */

namespace coop {

void CageBtnOnSelect(void* building)
{
    if (g_uiDead || building == 0) return;
    const unsigned long m = StoreMainThreadId();
    if (m == 0 || ::GetCurrentThreadId() != (DWORD)m) return;   /* the selection road is the main thread's; any other call is left alone */
    SelectSeh(building);
}

void CageBtnTick()
{
    if (g_uiDead) return;
    if (!g_open && g_win == 0) return;   /* nothing up: no work */
    TickSeh();
}

void CageBtnTitleTick()
{
    if (!g_open && g_win == 0) return;
    TitleSeh();
}

}
