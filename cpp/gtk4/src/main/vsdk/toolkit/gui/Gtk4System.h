#ifndef __GTK4_SYSTEM__
#define __GTK4_SYSTEM__

#include <gtk/gtk.h>

#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"

class WindowSystemOptions;

class Gtk4System {
public:
    /**
    Applies the options that act before `gtk_init`: `-display` sets the
    `DISPLAY` variable and restricts GDK to its X11 backend.
    */
    static void prepareInitialization(const WindowSystemOptions &options);

    /**
    Gives the window the default size, title and minimized state of the
    options. GTK 4 cannot place a window: an offset in `-geometry` is
    reported as ignored.
    */
    static void applyToWindow(GtkWindow *window, const WindowSystemOptions &options);

    static MouseEvent mouseEvent(double x, double y, guint button,
                                 GdkModifierType state);
    static KeyEvent keyEvent(guint keyval, GdkModifierType state);

private:
    Gtk4System();
};

#endif
