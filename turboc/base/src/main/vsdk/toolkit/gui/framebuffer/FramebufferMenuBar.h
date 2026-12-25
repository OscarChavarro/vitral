#ifndef __VITRAL_FRAMEBUFFER_MENU_BAR__
#define __VITRAL_FRAMEBUFFER_MENU_BAR__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferSnapshot.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferTheme.h"

class Framebuffer;
class FramebufferEvent;
class KeyEvent;
class WidgetMenu;
class WidgetMenuElement;
class WidgetMenuItem;

// A Motif style menu bar for a Widget menu tree: cascade buttons that post pull-down menus, nested cascades,
// separators, mnemonics, accelerators (shown, not bound), check marks and grayed items.
//
// Keyboard: F10 posts the first menu; arrows move between entries and menus; Enter or Space opens a cascade or
// chooses an item; a mnemonic letter does the same for its entry; Escape closes the innermost menu, and the bar when
// only one menu is open. Every key is consumed while the bar is active. Mouse: pressing a cascade button posts its
// menu (pressing it again closes it); moving over the bar or the menus while one is posted arms entries and posts
// cascades; releasing button 1 on an item chooses it; pressing outside closes everything.
//
// Choosing an item only records it for takeChosen(): the bar never runs commands. Pull-down menus save the pixels
// they cover and put them back when they close.
// turboc port note: Entry and Popup are public, as Turbo C++ 3.0 instantiates ArrayList<Entry> outside the class.
class FramebufferMenuBar {
public:
    FramebufferMenuBar();
    ~FramebufferMenuBar();

    /// BORROW: `menuRef`: kept in attribute `menubarRef` (see its owner); never deleted here.
    void setMenu(WidgetMenu *menuRef);
    // Lays the bar out along the top of an area, wrapping to more rows when it is too narrow, and forgets any posted
    // menu (the surface is about to be redrawn). Returns the height of the bar.
    int layout(Framebuffer &surface, const FramebufferTheme &theme, int x, int y, int width);
    // Draws the bar and the posted menus.
    void draw();
    BOOLEAN isActive() const { return active; }
    // Closes every menu and disarms the bar.
    void deactivate();
    // Posts a menu as a Motif popup menu with its top-left corner at (x, y), moved to fit on the surface. It is not
    // attached to the bar: keyPressed() and mouseEvent() drive it as the bar's menus (Left and Right do not move to
    // other menus) and takeChosen() returns its chosen item. The menu must live while it is posted.
    /// BORROW: `menuRef`: kept in attribute `menuRef` (see its owner); never deleted here.
    void popup(WidgetMenu *menuRef, int x, int y);
    // Return true when the event was for the menus.
    BOOLEAN keyPressed(const KeyEvent &event);
    BOOLEAN mouseEvent(const FramebufferEvent &event);
    // The item chosen since the last call, or null.
    /// BORROW (return): item of the shown menus, or null; owned by the `Widget` of the application;
    /// never deleted by the caller.
    WidgetMenuItem *takeChosen();

    class Entry {
    private:
        /// BORROW: menu element of the application, owned by its `Widget`; valid while the menu is
        /// shown; never deleted here.
        WidgetMenuElement *elementRef;
        String label;
        String accelerator;
        char mnemonic;
        BOOLEAN submenu;
        BOOLEAN separator;
        BOOLEAN enabled;
        BOOLEAN checkable;
        BOOLEAN checked;
        int x;
        int y;
        int width;
        int height;

    public:
        /// BORROW (return): attribute `elementRef`; never deleted by the caller.
        WidgetMenuElement *getElement() const { return elementRef; }
        /// BORROW: `valueRef`: kept in attribute `elementRef` (see its owner); never deleted here.
        void setElement(WidgetMenuElement *valueRef) { elementRef = valueRef; }
        const String &getLabel() const { return label; }
        void setLabel(const String &value) { label = value; }
        const String &getAccelerator() const { return accelerator; }
        void setAccelerator(const String &value) { accelerator = value; }
        char getMnemonic() const { return mnemonic; }
        void setMnemonic(char value) { mnemonic = value; }
        BOOLEAN isSubmenu() const { return submenu; }
        void setSubmenu(BOOLEAN value) { submenu = value; }
        BOOLEAN isSeparator() const { return separator; }
        void setSeparator(BOOLEAN value) { separator = value; }
        BOOLEAN isEnabled() const { return enabled; }
        void setEnabled(BOOLEAN value) { enabled = value; }
        BOOLEAN isCheckable() const { return checkable; }
        void setCheckable(BOOLEAN value) { checkable = value; }
        BOOLEAN isChecked() const { return checked; }
        void setChecked(BOOLEAN value) { checked = value; }
        int getX() const { return x; }
        void setX(int value) { x = value; }
        int getY() const { return y; }
        void setY(int value) { y = value; }
        int getWidth() const { return width; }
        void setWidth(int value) { width = value; }
        int getHeight() const { return height; }
        void setHeight(int value) { height = value; }
    };

    class Popup {
    private:
        /// BORROW: menu of the application, owned by its `Widget`; must live while it is posted;
        /// never deleted here.
        WidgetMenu *menuRef;
        ArrayList<Entry> entries;
        int x;
        int y;
        int width;
        int height;
        int armed;
        FramebufferSnapshot saved;

    public:
        /// BORROW (return): attribute `menuRef`; never deleted by the caller.
        WidgetMenu *getMenu() const { return menuRef; }
        /// BORROW: `valueRef`: kept in attribute `menuRef` (see its owner); never deleted here.
        void setMenu(WidgetMenu *valueRef) { menuRef = valueRef; }
        const ArrayList<Entry> &getEntries() const { return entries; }
        ArrayList<Entry> &getEntries() { return entries; }
        FramebufferSnapshot &getSaved() { return saved; }
        int getX() const { return x; }
        void setX(int value) { x = value; }
        int getY() const { return y; }
        void setY(int value) { y = value; }
        int getWidth() const { return width; }
        void setWidth(int value) { width = value; }
        int getHeight() const { return height; }
        void setHeight(int value) { height = value; }
        int getArmed() const { return armed; }
        void setArmed(int value) { armed = value; }
    };

private:
    /// BORROW: surface given to `layout`, of the application; must outlive the use of this bar;
    /// never deleted here.
    Framebuffer *surfaceRef;
    FramebufferTheme theme;
    /// BORROW: menu given to `setMenu`, owned by its `Widget`; must outlive the use of this bar;
    /// never deleted here.
    WidgetMenu *menubarRef;
    ArrayList<Entry> bar;
    /// OWN: elements deleted in `FramebufferMenuBar::closeFrom`, `FramebufferMenuBar::layout`,
    /// `FramebufferMenuBar::~FramebufferMenuBar`.
    ArrayList<Popup *> popups;
    int barX;
    int barY;
    int barWidth;
    int barHeight;
    int barArmed;
    BOOLEAN active;
    BOOLEAN popupMode;
    BOOLEAN pressed;
    /// BORROW: item of the shown menus, or null; owned by the `Widget` of the application; never
    /// deleted here.
    WidgetMenuItem *chosenRef;

    FramebufferMenuBar(const FramebufferMenuBar &other);
    FramebufferMenuBar &operator=(const FramebufferMenuBar &other);

    /// BORROW: `elementRef`: kept in attribute `elementRef` (see its owner); never deleted here.
    static Entry describe(WidgetMenuElement *elementRef);
    static BOOLEAN selectable(const Entry &entry);
    int margin() const;
    int padding() const;
    int entryHeight() const;
    int separatorHeight() const;

    void drawBar();
    void drawBarEntry(int index);
    void drawPopup(const Popup &popup);
    void drawEntry(const Popup &popup, int index);

    void post(int barIndex, BOOLEAN armFirst);
    void postSubmenu(int level, BOOLEAN armFirst);
    /// BORROW: `menuRef`: kept in attribute `menuRef` (see its owner); never deleted here.
    /// BORROW (return): new popup owned by `popups`; deleted in `FramebufferMenuBar::closeFrom`;
    /// never deleted by the caller.
    Popup *openPopup(WidgetMenu *menuRef, int anchorX, int anchorY, int anchorWidth, int anchorHeight, BOOLEAN beside);
    void closeFrom(int level);
    void armBar(int index);
    void arm(int level, int index);
    void armAt(int level, int index);
    void step(int level, int direction);
    void choose(int level, int index);
    BOOLEAN mnemonic(char key);
    void locate(int x, int y, int &level, int &index) const;
};

/** Equality of the elements of ArrayList (see vsdkEquals in Objects.h) */
inline BOOLEAN
vsdkEquals(const FramebufferMenuBar::Entry &a, const FramebufferMenuBar::Entry &b)
{
    return a.getElement() == b.getElement() && a.getX() == b.getX() && a.getY() == b.getY() && a.getWidth() == b.getWidth() &&
        a.getHeight() == b.getHeight();
}

#endif
