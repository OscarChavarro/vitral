#ifndef __VITRAL_FRAMEBUFFER_DIALOG__
#define __VITRAL_FRAMEBUFFER_DIALOG__

#include "java/util/ArrayList.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferControl.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferSnapshot.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferTheme.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferWindowFrame.h"

class Framebuffer;
class FramebufferButton;
class FramebufferDialog;
class FramebufferEvent;
class FramebufferInput;

// What the application does for a modal dialog while it runs.
class FramebufferDialogListener {
public:
    virtual ~FramebufferDialogListener() {}
    // The surface changed its size, or the dialog asked for it with refreshBehind(): lay the application out again
    // and redraw it. The dialog draws itself again afterwards.
    virtual void redrawBehind() {}
    // A control of the dialog changed or was activated. Return true when the application handled it (it may close
    // the dialog with FramebufferDialog::close()); otherwise an activated button closes the dialog, and other
    // activated controls activate the default button.
    virtual bool controlResponded(FramebufferDialog &, FramebufferControl *, FramebufferResponse) { return false; }
};

// A modal dialog drawn on the surface itself, in a Motif window frame centered on it: no second native window.
// The body controls are stacked from the top and stretched to the dialog's width; the buttons are a row of equal
// buttons at the bottom, below a separator. While run() is waiting, the dialog takes every event of the input,
// as a Motif application modal dialog grabs the input of its application.
//
// Keyboard: Tab and Shift+Tab move the focus between the controls, Escape closes the dialog with its cancel button,
// Enter activates the default button when the focused control does not use it. Mouse: a press goes to the control
// under the pointer and focuses it; the moves and the release that follow go to that control; the wheel goes to the
// control under the pointer.
//
// The dialog saves the pixels it covers and puts them back when it closes; when the surface is resized, the
// listener redraws the application first. The dialog owns its controls.
class FramebufferDialog {
public:
    explicit FramebufferDialog(const java::String &title);
    ~FramebufferDialog();
    FramebufferDialog(const FramebufferDialog &) = delete;
    FramebufferDialog &operator=(const FramebufferDialog &) = delete;

    void setTitle(const java::String &text) { title = text; }
    // Adds a control below the previous ones; the dialog owns it.
    /// OWN: `control`: ownership passes to `controls`; deleted in the destructor of this dialog.
    /// BORROW (return): the control added, owned by this dialog; never deleted by the caller.
    FramebufferControl *add(FramebufferControl *control);
    // Adds a button to the row at the bottom; the dialog owns it. The default button answers Enter, the cancel
    // button answers Escape and the window manager's close.
    /// OWN: `button`: ownership passes to `buttons`; deleted in the destructor of this dialog.
    /// BORROW (return): the button added, owned by this dialog; never deleted by the caller.
    FramebufferButton *addButton(FramebufferButton *button, bool isDefault = false, bool isCancel = false);
    /// BORROW (return): attribute `cancelButtonRef`; never deleted by the caller.
    FramebufferButton *getCancelButton() const { return cancelButtonRef; }
    // Gives the keyboard focus to a control of the dialog.
    /// BORROW: `controlRef`: kept in attribute `focusRef` (see its owner); never deleted here.
    void setFocus(FramebufferControl *controlRef);
    // Asks for a size in characters and lines of the surface's font, as a minimum; 0 for the controls' own.
    void setMinimumSize(int columns, int lines);

    // Shows the dialog and handles the events until it closes. Returns the button that closed it, or null when the
    // cancel button is missing and Escape closed it, or when the input ended.
    /// BORROW: `listenerRef`: kept in attribute `listenerRef` (see its owner); never deleted here.
    /// BORROW (return): button of this dialog that closed it, or null; valid while the dialog
    /// lives; never deleted by the caller.
    FramebufferButton *run(Framebuffer &surface, FramebufferInput &input, const FramebufferTheme &theme,
                           FramebufferDialogListener *listenerRef);
    // Closes the dialog from a listener, with the button run() returns.
    /// BORROW: `resultRef`: kept in attribute `resultRef` (see its owner); never deleted here.
    void close(FramebufferButton *resultRef);
    // Draws one control again, from a listener that changed it.
    /// BORROW: `controlRef`: valid during the call; never deleted here.
    void redraw(FramebufferControl *controlRef);
    // Lets the listener redraw the application behind the dialog (to show the effect of a control) and draws the
    // dialog over it again.
    void refreshBehind();

    // Shows a message with one button. Returns false when the input ended.
    /// BORROW: `listenerRef`: kept in attribute `listenerRef` (see its owner); never deleted here.
    static bool message(Framebuffer &surface, FramebufferInput &input, const FramebufferTheme &theme,
                        FramebufferDialogListener *listenerRef, const java::String &title, const java::String &text,
                        const java::String &button);

private:
    java::String title;
    /// OWN: elements deleted in `FramebufferDialog::~FramebufferDialog`.
    java::ArrayList<FramebufferControl *> controls;
    /// OWN: elements deleted in `FramebufferDialog::~FramebufferDialog`.
    java::ArrayList<FramebufferButton *> buttons;
    /// BORROW: button of `buttons`, or null; deleted with this dialog.
    FramebufferButton *defaultButtonRef;
    /// BORROW: button of `buttons`, or null; deleted with this dialog.
    FramebufferButton *cancelButtonRef;
    /// BORROW: control of `controls` or button of `buttons`, or null; deleted with this dialog.
    FramebufferControl *focusRef;
    /// BORROW: control that gets the mouse, of `controls` or `buttons`, or null; deleted with this
    /// dialog.
    FramebufferControl *grabRef;
    FramebufferWindowFrame frame;
    FramebufferSnapshot saved;
    /// BORROW: surface given to `run`; valid during that call; never deleted here.
    Framebuffer *surfaceRef;
    FramebufferTheme theme;
    /// BORROW: listener given to `run`, may be null; valid during that call; never deleted here.
    FramebufferDialogListener *listenerRef;
    int minimumColumns;
    int minimumLines;
    int left;
    int top;
    int width;
    int height;
    int buttonsY;
    bool running;
    /// BORROW: button of `buttons` that closed the dialog, or null; deleted with this dialog.
    FramebufferButton *resultRef;

    void layout();
    void show();
    void drawAll();
    /// BORROW: `controlRef`: valid during the call; never deleted here.
    void drawControl(FramebufferControl *controlRef);
    int margin() const;
    int spacing() const;
    void focusable(java::ArrayList<FramebufferControl *> &out) const;
    void moveFocus(int direction);
    /// BORROW (return): control or button of this dialog, or null; never deleted by the caller.
    FramebufferControl *controlAt(int x, int y) const;
    /// BORROW: `controlRef`: valid during the call; never deleted here.
    bool isButton(const FramebufferControl *controlRef) const;
    /// BORROW: `controlRef`: control or button of this dialog that got the event; never deleted
    /// here.
    void respond(FramebufferControl *controlRef, FramebufferResponse response);
    void handle(const FramebufferEvent &event);
};

#endif
