// The front-end menus: CBaseMenu, a tree of widgets read from menus.bin, and the classes on top of it.
// Virtual functions are in vtable order.
#ifndef MATCHING_MENU_H
#define MATCHING_MENU_H
#include "level.h"
struct MenuClip { s32 v[4]; };
struct InStream;
s16 SDKInputStream_readShort(InStream *in);
s32 SDKInputStream_read(InStream *in);
s32 SDKInputStream_readInt(InStream *in);
struct GLES;
void SDKGraphics_color(GLES *gl, s32 r, s32 g, s32 b, s32 a);
MenuClip SDKGraphics_getClip(GLES *gl);
void SpriteBatch_SetClipRect(GLES *gl, s32 x, s32 y, s32 w, s32 h);
void SDKGraphics_setClip(GLES *gl, const MenuClip *clip);
s32 Math_SinTenthDeg(GLES *gl, s32 angle);
s32 SDKGraphics__cos2(GLES *gl, s32 angle);
void SDKGraphics_fillTriangle(GLES *gl, s32 x0, s32 y0, s32 x1, s32 y1, s32 x2, s32 y2);

extern u8 g_PanelAnimDisabled;
extern s32 g_FrameMs;

class cSprite;
extern cSprite **g_SpriteTable;
void XSprite_DrawFrame(cSprite *sprite, s32 frame, s32 x, s32 y, s32 flags);

class CBaseMenu;
struct MenuRect {
    MenuRect() : x0(0), x1(0), y0(0), y1(0) {}
    MenuRect(s32 left, s32 right, s32 top, s32 bottom) : x0(left), x1(right), y0(top), y1(bottom) {}
    s32 x0, x1, y0, y1;
    s32 Width() const { return x1 - x0; }
    s32 Height() const { return y1 - y0; }
    void Place(s32 left, s32 right, s32 top, s32 bottom)
    {
        x0 = left;
        x1 = right;
        y0 = top;
        y1 = bottom;
    }
    void Set(const MenuRect &from)
    {
        y1 = from.y1;
        y0 = from.y0;
        x1 = from.x1;
        x0 = from.x0;
    }
    void CopyFromParticle(const MenuRect &from)
    {
        y0 = from.y0;
        y1 = from.y1;
        x1 = from.x1;
        x0 = from.x0;
    }
    void Offset(s32 dx, s32 dy)
    {
        x0 += dx;
        x1 += dx;
        y0 += dy;
        y1 += dy;
    }
};
// The last bounds RectFrame worked out are left here as well.
extern MenuRect g_FrameBounds;
#define TAKE_FRAME_BOUNDS(r) do { \
        s32 top = g_FrameBounds.y0, bottom = g_FrameBounds.y1, right = g_FrameBounds.x1, left = g_FrameBounds.x0; \
        (r).y0 = top; \
        (r).y1 = bottom; \
        (r).x1 = right; \
        (r).x0 = left; \
    } while (0)
// A touch counts two pixels around a widget's rectangle.
static inline bool TouchInRect(MenuRect r, const s32 &x, const s32 &y)
{
    return r.x0 - 2 <= x && x <= r.x1 + 2 && r.y0 - 2 <= y && y <= r.y1 + 2;
}
MenuRect XSprite_RectFrame(cSprite *sprite, s32 frame, s32 x, s32 y, s32 flags);
void Rect_UnionInPlace(MenuRect *rect, const MenuRect *other);
void CTextManager_GetText(s32 id, struct TextStr *to);
struct TextStr *CTextManager_FetchText(s32 id, struct TextStr *to);    // CTextManager_GetText, its result used
void SDKGraphics_flush(GLES *gl);
void Menu_OptionsEvent(MenuManager *menus, CBaseMenu *item, s32 value);
s32 Menu_FrontEndEvent(MenuManager *menus, CBaseMenu *item);
bool isIPad();

struct TextStr {                        // a string of the game's text system
    TextStr();
    TextStr(s32 capacity, s32 charset);
    TextStr(const char *from);
    ~TextStr();
    s32 length();
    s32 getEncoding();
    void setLength(s32 to);
    void Append(const TextStr *other);
    void append(const char *other);
    TextStr *substring(s32 from, s32 to);
    TextStr *replaceFirst(const char *insert);
    void toString(char *to, s32 size);
    void *rep;
};

enum MenuFlag { MENU_ENABLED = 1, MENU_VISIBLE = 2, MENU_PANEL_SLIDES = 4 };

class CBaseMenu {
public:
    CBaseMenu(MenuManager *menus);
    virtual ~CBaseMenu();                                                           // vt+0x00
    virtual CBaseMenu *Clone();// vt+0x08
    virtual s32 Update(u32 state, s32 x, s32 y);                                     // vt+0x0c
    virtual void Draw(GLES *gl, s32 dx, s32 dy);                                    // vt+0x10
    virtual void DrawChildren(GLES *gl, s32 dx, s32 dy);
    virtual void DrawMinimized();                                                          // vt+0x18
    virtual void SetupLayout(InStream *in);
    virtual void SetupCommonLayout(InStream *in);                                            // vt+0x20
    virtual void OnSelectComponent();
    virtual void OnLeaveComponent();                                                          // vt+0x28
    virtual void OnGotFocus(bool on);
    virtual void AddChild(CBaseMenu *child);                                        // vt+0x30
    virtual void LoadMenu(InStream *in);
    virtual void LoadChildren(InStream *in);                                        // vt+0x38
    virtual void PrepareComponent();
    virtual void RemoveChilds();                                                   // vt+0x40
    virtual MenuRect GetBBox();
    virtual s32 GetSnappingPosX();// vt+0x48
    virtual s32 GetSnappingPosY();
    virtual bool IsVisible();// vt+0x50
    virtual bool IsEnabled();
    virtual void Show();// vt+0x58
    virtual void Hide();
    virtual void Enable();// vt+0x60
    virtual void Disable();
    virtual s32 GetWidth();// vt+0x68
    virtual s32 GetHeight();
    virtual CBaseMenu *NextEnabledComponent();                                        // vt+0x70
    virtual CBaseMenu *PrevEnabledComponent();
    virtual CBaseMenu *NextActiveComponent();                                        // vt+0x78
    virtual CBaseMenu *PrevActiveComponent();
    virtual bool CanBeSelected();// vt+0x80
    virtual void SetSelectedChild(CBaseMenu *child);
    virtual void Select();                                                         // vt+0x88
    virtual void ChangePosition(s32 to_x, s32 to_y);
    virtual s32 GotoPrevious();// vt+0x90
    virtual s32 SelectComponent(CBaseMenu *item);

    static CBaseMenu *Create(MenuManager *menus);
    CBaseMenu *CopyBaseFields(const CBaseMenu *from);
    CBaseMenu *FindFirstChild(s32 type, s32 id);
    CBaseMenu *FindComponent(s32 id);
    void ClearContainer1006();
    bool IsSelected();
    s32 GetIndex(s32 type);
    void BuildMissionObjectives(s32 side, s32 level);
    const s32 *GetLevelObjectiveStrings(s32 side, s32 level);

    u8 template_id;                     // 0x04: the widget type
    u16 child_count;                    // 0x06
    s16 x, y, w, h;                     // 0x08
    u16 menu_id;                        // 0x10
    u8 flags;                           // 0x12: MenuFlag
    MenuRect rect;                      // 0x14: where a touch counts
    s16 text_id;                        // 0x24, -1: none
    CBaseMenu *cursor;                  // 0x28
    CBaseMenu *next, *prev;             // 0x2c
    CBaseMenu *first_child, *focused;   // 0x34
    CBaseMenu *parent;                  // 0x3c
    MenuManager *menu_manager;          // 0x40
};

struct MenuFactory {
    u32 type;
    CBaseMenu *(*create)(MenuManager *menus);
};
extern MenuFactory g_MenuFactoryTable[];

struct MenuPoint {
    s16 y, x;
};

class MenuButton : public CBaseMenu {
public:
    MenuButton(MenuManager *menus);
    virtual ~MenuButton();
    virtual CBaseMenu *Clone();
    virtual s32 Update(u32 state, s32 x, s32 y);
    virtual void Draw(GLES *gl, s32 dx, s32 dy);
    virtual void SetupLayout(InStream *in);
    virtual void PrepareComponent();
    virtual bool CanBeSelected();
    virtual void ChangePosition(s32 to_x, s32 to_y);
    virtual s32 SelectComponent(CBaseMenu *item);
    static MenuButton *Create(MenuManager *menus);

    s8 sprite, frame;                   // 0x44
    s32 font;                           // 0x48
    s8 label_align;                     // 0x4c: 1 centred on the picture, 4 beside it, 16 below
    AnimPlayer anim, anim_2, anim_3;    // 0x4e
    MenuPoint drag_total;               // 0x66
    MenuPoint last_touch;               // 0x6a
    s16 label_x, label_y;               // 0x6e
    u16 text_flags;                     // 0x72
    bool pressed_over, pressed;         // 0x74
    bool drag_new;                      // 0x76
    s32 wrap[4];                        // 0x78: SDKUtils_wrapString's result
    MenuRect bounds;                    // 0x88
    s8 click_anim;                      // 0x98, -1: none
    TextStr *text;                      // 0x9c
};

class Panel : public CBaseMenu {
public:
    Panel(MenuManager *menus);
    virtual ~Panel();
    virtual s32 Update(u32 state, s32 x, s32 y);
    virtual void Draw(GLES *gl, s32 dx, s32 dy);
    virtual void SetupLayout(InStream *in);
    virtual void PrepareComponent();
    virtual void Enable();
    virtual void Disable();
    static Panel *Create(MenuManager *menus);
    u8 open_percent;                    // 0x44
    u8 expand_from;                     // 0x45: 1 left, 2 right, 4 top, 8 bottom, 0x10 centre
};

class Container : public CBaseMenu {
public:
    Container(MenuManager *menus);
    virtual CBaseMenu *Clone();
    virtual s32 Update(u32 state, s32 x, s32 y);
    virtual void Draw(GLES *gl, s32 dx, s32 dy);
    virtual void SetupLayout(InStream *in);
    virtual void PrepareComponent();
    static Container *Create(MenuManager *menus);
};

class CMenuFrame : public CBaseMenu {
public:
    CMenuFrame(MenuManager *menus);
    virtual ~CMenuFrame();
    virtual s32 Update(u32 state, s32 x, s32 y);
    virtual void Draw(GLES *gl, s32 dx, s32 dy);
    virtual void SetupLayout(InStream *in);
    static CMenuFrame *Create(MenuManager *menus);
};

class ComboBox : public CBaseMenu {
public:
    ComboBox(MenuManager *menus);
    virtual ~ComboBox();
    virtual void Draw(GLES *gl, s32 dx, s32 dy);
    virtual void SetupLayout(InStream *in);
    virtual void PrepareComponent();
    void SelectItem(s32 which);
    static ComboBox *Create(MenuManager *menus);
    s32 active_child;                   // 0x44
};

class ScrollTextDecorator : public CBaseMenu {
public:
    ScrollTextDecorator(MenuManager *menus);
    virtual ~ScrollTextDecorator();
    virtual s32 Update(u32 state, s32 x, s32 y);
    virtual void Draw(GLES *gl, s32 dx, s32 dy);
    virtual void SetupLayout(InStream *in);
    virtual void SetupCommonLayout(InStream *in);
    virtual void PrepareComponent();
    virtual MenuRect GetBBox();
    static ScrollTextDecorator *Create(MenuManager *menus);
    u8 v44;                             // 0x44
    s8 sprite;                          // 0x45
    u8 frame;                           // 0x46
};

class SpriteFrame : public CBaseMenu {
public:
    SpriteFrame(MenuManager *menus);
    virtual CBaseMenu *Clone();
    virtual s32 Update(u32 state, s32 x, s32 y);
    virtual void Draw(GLES *gl, s32 dx, s32 dy);
    virtual void SetupLayout(InStream *in);
    virtual void PrepareComponent();
    static SpriteFrame *Create(MenuManager *menus);
    s8 sprite, frame;                   // 0x44
};

class Label : public CBaseMenu {
public:
    Label(MenuManager *menus);
    virtual CBaseMenu *Clone();
    virtual s32 Update(u32 state, s32 x, s32 y);
    virtual void Draw(GLES *gl, s32 dx, s32 dy);
    virtual void SetupLayout(InStream *in);
    virtual void PrepareComponent();
    static Label *Create(MenuManager *menus);
    s16 label_id;                       // 0x44, -1: none
    s16 font;                           // 0x46
    s8 align;                           // 0x48
    TextStr text;                       // 0x4c
};

class SunRays : public CBaseMenu {
public:
    SunRays(MenuManager *menus);
    virtual ~SunRays();
    virtual s32 Update(u32 state, s32 x, s32 y);
    virtual void Draw(GLES *gl, s32 dx, s32 dy);
    virtual void SetupLayout(InStream *in);
    virtual void PrepareComponent();
    static SunRays *Create(MenuManager *menus);
    u16 angle;                          // 0x44: tenths of a degree
    u16 frame_ms;                       // 0x46
};
class ListButton : public MenuButton {
public:
    ListButton(MenuManager *menus);
    virtual ~ListButton();
    virtual CBaseMenu *Clone();
    virtual void SetupLayout(InStream *in);
    virtual void PrepareComponent();
    virtual s32 SelectComponent(CBaseMenu *item);
    static ListButton *Create(MenuManager *menus);
};

class GameButton : public ListButton {        // picks a level or a map
public:
    GameButton(MenuManager *menus);
    virtual ~GameButton();
    virtual CBaseMenu *Clone();
    virtual void Draw(GLES *gl, s32 dx, s32 dy);
    virtual void SetupLayout(InStream *in);
    virtual void PrepareComponent();
    virtual s32 SelectComponent(CBaseMenu *item);
    static GameButton *Create(MenuManager *menus);
    s32 game_id;                        // 0xa0
    s16 game_flags, credits;            // 0xa4
};

class GameButtonCustom : public GameButton {  // a downloaded map
public:
    GameButtonCustom(MenuManager *menus);
    virtual ~GameButtonCustom();
    virtual CBaseMenu *Clone();
    virtual void Draw(GLES *gl, s32 dx, s32 dy);
    virtual void SetupLayout(InStream *in);
    virtual void LoadMenu(InStream *in);
    virtual void PrepareComponent();
    virtual s32 SelectComponent(CBaseMenu *item);
    static GameButtonCustom *Create(MenuManager *menus, s32 index);
    void InitLayout();
    s32 index;                          // 0xa8
};

extern bool g_MainMenuFlag, g_MapIndexCount;
extern s32 g_IsIOS4Plus;
extern u32 g_CustomMapCount;
extern u32 *g_CustomMapIds;

#include "wifi.h"
void SDKUtils_drawString(const TextStr *text, s32 x, s32 y, s32 align);
void CTextManager_SetCurrentFont(struct CTextManager *manager, s32 font);
s32 SDKUtils_getStringSize(const TextStr *text);
s32 SDKUtils_getLineSize();
extern struct CTextManager *g_TextManager;

class CMenuMarker : public CBaseMenu {        // a picture, an animation or a text
public:
    CMenuMarker(MenuManager *menus);
    virtual ~CMenuMarker();
    virtual s32 Update(u32 state, s32 x, s32 y);
    virtual void Draw(GLES *gl, s32 dx, s32 dy);
    virtual void SetupLayout(InStream *in);
    virtual void PrepareComponent();
    static CMenuMarker *Create(MenuManager *menus);
    void DrawPermanentMarker(GLES *gl, s32 dx, s32 dy);
    void ApplyIdRules(GLES *gl, s32 dx, s32 dy);

    AnimPlayer *anim_player;            // 0x44
    s32 label_font;                     // 0x48
    s8 anchor, sprite, frame, anim;     // 0x4c
};

class Counter : public CMenuMarker {          // the money of a skirmish
public:
    Counter(MenuManager *menus);
    virtual ~Counter();
    virtual s32 Update(u32 state, s32 x, s32 y);
    virtual void Draw(GLES *gl, s32 dx, s32 dy);
    virtual void SetupLayout(InStream *in);
    virtual void PrepareComponent();
    virtual s32 SelectComponent(CBaseMenu *item);
    static Counter *Create(MenuManager *menus);

    s16 minimum, maximum, value;        // 0x50
    TextStr *value_text;                // 0x58
};

class CMenuScrollText : public CBaseMenu {    // a text that moves by whole lines
public:
    CMenuScrollText(MenuManager *menus);
    virtual ~CMenuScrollText();
    virtual s32 Update(u32 state, s32 x, s32 y);
    virtual void Draw(GLES *gl, s32 dx, s32 dy);
    virtual void SetupLayout(InStream *in);
    virtual void PrepareComponent();
    virtual bool CanBeSelected();
    static CMenuScrollText *Create(MenuManager *menus);

    TextStr *text;                      // 0x44
    s16 label_id;                       // 0x48
    s8 line_spacing;                    // 0x4a
    s16 first_line;                     // 0x4c
    s16 lines[257];                     // 0x4e: SDKUtils_wrapString's result, the count first
    s32 font;                           // 0x250
};

class ScrollBar {
public:
    ScrollBar(s32 x, s32 y, s32 w, s32 h);
    void Draw(GLES *gl, s32 dx, s32 dy);
    s32 Touch(u32 state, s32 x, s32 y);
    void PrepareComponent(s32 height);

    s16 x, y, w, h;
    s32 drag_start;                     // 0x08: the offset when the drag began
    s32 offset;                         // 0x0c: 0 at the top, negative below
    s32 content_height;                 // 0x10
    MenuRect track;                     // 0x14
    MenuRect knob;                      // 0x24
    MenuRect cap;                       // 0x34
    s8 pieces, piece_h;                 // 0x44
    bool dragging;                      // 0x46
    s16 knob_y;                         // 0x48
    s16 last_y;                         // 0x4a
    s16 drag;                           // 0x4c
};

class ScrollText : public CBaseMenu {         // a column of widgets that is dragged and thrown
public:
    ScrollText(MenuManager *menus);
    virtual ~ScrollText();
    virtual s32 Update(u32 state, s32 x, s32 y);
    virtual void Draw(GLES *gl, s32 dx, s32 dy);
    virtual void SetupLayout(InStream *in);
    virtual void PrepareComponent();
    virtual MenuRect GetBBox();
    virtual bool CanBeSelected();
    static ScrollText *Create(MenuManager *menus);

    ScrollBar *bar;                     // 0x44
    s32 content_height;                 // 0x48
    s16 fling;                          // 0x4c
    s16 total;                          // 0x4e
    s16 drag;                           // 0x50
    s16 drag_frames;                    // 0x52
    s16 last_y;                         // 0x54
    s32 offset;                         // 0x58
    bool dragging;                      // 0x5c
};

class ScrollTextLine : public CBaseMenu {     // a paragraph, with a picture beside its first lines
public:
    ScrollTextLine(MenuManager *menus);
    virtual ~ScrollTextLine();
    virtual CBaseMenu *Clone();
    virtual s32 Update(u32 state, s32 x, s32 y);
    virtual void Draw(GLES *gl, s32 dx, s32 dy);
    virtual void SetupLayout(InStream *in);
    virtual void SetupCommonLayout(InStream *in);
    virtual void LoadMenu(InStream *in);
    virtual void PrepareComponent();
    virtual MenuRect GetBBox();
    virtual void ChangePosition(s32 to_x, s32 to_y);
    static CBaseMenu *Create(MenuManager *menus);

    s8 align;                           // 0x44: 0 left, 1 right, 2 centred
    s32 font;                           // 0x48
    s8 line_spacing;                    // 0x4c
    TextStr *text;                      // 0x50
    TextStr *beside_text;               // 0x54
    s16 lines[64];                      // 0x58
    s16 beside[8];                      // 0xd8: the lines beside the picture
    s32 ve8;                            // 0xe8
    ScrollTextDecorator *decorator;     // 0xec
};

struct Point {                          // 16.16
    s32 x, y;
    void Set(s32 to_x, s32 to_y)
    {
        x = to_x;
        y = to_y;
    }
};

class MenuZepelin : public CMenuMarker {      // a marker that flies along a path
public:
    MenuZepelin(MenuManager *menus);
    virtual ~MenuZepelin();
    virtual s32 Update(u32 state, s32 x, s32 y);
    virtual void SetupLayout(InStream *in);
    virtual void PrepareComponent();
    static MenuZepelin *Create(MenuManager *menus);

    s16 path_id;                        // 0x50, -1: stays where it is
    s8 start_step;                      // 0x52
    struct FlightPath *path;            // 0x54
    s8 step;                            // 0x58
    s32 speed;                          // 0x5c
    Point move;                         // 0x60: this frame
    Point at;                           // 0x68
    Point direction;                    // 0x70
};

class MenuBriefing : public CBaseMenu {
public:
    MenuBriefing(MenuManager *menus);
    virtual ~MenuBriefing();
    virtual s32 Update(u32 state, s32 x, s32 y);
    virtual void Draw(GLES *gl, s32 dx, s32 dy);
    virtual void SetupLayout(InStream *in);
    virtual void PrepareComponent();
    void PrevMessage();
    void NextMessage();
    static MenuBriefing *Create(MenuManager *menus);

    InStream *script;                   // 0x44
    u8 page_count;                      // 0x48
    s8 page;                            // 0x49
    s32 last_x, drag;                   // 0x4c
    u8 width;                           // 0x54: of the row of dots
    MenuRect v58;                       // 0x58
    MenuRect cap;                       // 0x68
    s8 pieces, piece_w, dot_w;          // 0x78
};

class ListBox : public ScrollText {           // a list of games
public:
    ListBox(MenuManager *menus);
    virtual ~ListBox();
    virtual s32 Update(u32 state, s32 x, s32 y);
    virtual void SetupLayout(InStream *in);
    virtual void PrepareComponent();
    static ListBox *Create(MenuManager *menus);

    MenuRect v60;                       // 0x60, only zeroed
};

class RadioButton : public CBaseMenu {        // a choice of two
public:
    RadioButton(MenuManager *menus);
    virtual s32 Update(u32 state, s32 x, s32 y);
    virtual void Draw(GLES *gl, s32 dx, s32 dy);
    virtual void SetupLayout(InStream *in);
    virtual void PrepareComponent();
    virtual bool CanBeSelected();
    static RadioButton *Create(MenuManager *menus);

    s8 sprite, frame;                   // 0x44
    s16 label_id;                       // 0x46
    TextStr label;                      // 0x48
    s8 chosen_frame;                    // 0x4c
    s16 chosen_label_id;                // 0x4e
    TextStr chosen_label;               // 0x50
};

class Slider : public CBaseMenu {
public:
    Slider(MenuManager *menus);
    virtual s32 Update(u32 state, s32 x, s32 y);
    virtual void Draw(GLES *gl, s32 dx, s32 dy);
    virtual void SetupLayout(InStream *in);
    virtual void PrepareComponent();
    static Slider *Create(MenuManager *menus);

    s8 sprite, back_frame, fill_frame, knob_frame;      // 0x44
    s8 horizontal;                      // 0x48
    u8 margin;                          // 0x49
    s32 value;                          // 0x4c: 0 to 0x10000
    s32 dragging;                       // 0x50
};

class Scroller : public CBaseMenu {           // its children can be dragged about
public:
    Scroller(MenuManager *menus);
    virtual s32 Update(u32 state, s32 x, s32 y);
    virtual void Draw(GLES *gl, s32 dx, s32 dy);
    virtual void SetupLayout(InStream *in);
    virtual void PrepareComponent();
    static Scroller *Create(MenuManager *menus);

    s32 scroll_x, scroll_y;             // 0x44
    MenuRect content;                   // 0x4c
    s32 last_x, last_y;                 // 0x5c
    s32 dragging;                       // 0x64
};

class MTFScrollText : public ScrollText {     // a test page: every string of the game
public:
    MTFScrollText(MenuManager *menus);
    virtual ~MTFScrollText();
    virtual void SetupLayout(InStream *in);
    virtual void PrepareComponent();
    static MTFScrollText *Create(MenuManager *menus);
};
// The settings MenuManager::params holds, by number.
enum MenuParam {
    PARAM_LEVEL = 3, PARAM_PLAYER_MONEY = 10, PARAM_PLAYER_FACTION = 11, PARAM_AI_FACTION = 12, PARAM_SOUND_VOLUME = 13,
    PARAM_MUSIC_VOLUME = 14, PARAM_SCROLL_SPEED = 15, PARAM_18 = 18, PARAM_SHARE_USAGE = 19, PARAM_20 = 20,
    PARAM_DOWNLOADED_MAP = 21, PARAM_DIFFICULTY = 22
};

struct MenuPath {                       // a line drawn on a map; Path in path.h
    MenuPath();
    virtual ~MenuPath();
    void Load(InStream *in);
    u8 pad_4[0x20 - 4];
    s16 id;
    u8 pad_22[0x34 - 0x22];
};
class CLevelStore { public: bool IsSaveValid(); void SaveToLevelStore(); };
extern CLevelStore *g_LevelStoreObject;
extern s32 g_InvalidateSaves, g_MenuThemeFlag, g_ScreenWidth, g_ScreenHeight;
extern s32 g_PlayerMoney, g_PlayerFaction, g_AiFaction;
void CRedAlert3_UnloadBriefingSprite(CRedAlert3 *app);
s32 SDKInputStream_available(InStream *in);
CBaseMenu *CMenu_PopMenuScreen(MenuManager *menus);
void MenuManager_RefreshContinue(MenuManager *menus);
__attribute__((visibility("hidden"))) extern MenuFactory g_MenuFactoryTable2[];
#endif
