#ifndef __XT_SYSTEM__
#define __XT_SYSTEM__

#include <X11/Xlib.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

class ColorRgb;
class RGBAImageUncompressed;
class WindowSystemOptions;

/**
Services of the X Toolkit Intrinsics (Xt) for vitral applications: the window
system options that Xt reads and the rasterization of text labels, as
`AwtSystem` offers the AWT ones in the Java toolkit. The input events are the
ones of Xlib: `XlibSystem` converts them to vitral ones.
*/
class XtSystem {
public:
    /**
    Marks the window system options of the program as read by Xt: the
    parser validates them and keeps them, with the other Xt options
    (`-xrm`, `-bg`...), in the arguments it writes back for
    `XtOpenDisplay` (`CommandLineParseResult::writeRemainingArguments`).
    The parser must keep the unknown options
    (`CommandLineParser::KEEP_UNKNOWN_OPTIONS`).
    */
    static void passWindowSystemOptions(WindowSystemOptions &options);

    /**
    Rasterizes a text with the UTF-8 font sets of Xlib (Helvetica, or the
    closest font of that size), as `AwtSystem.calculateLabelImage`.
    @param display connection whose fonts are used
    @param label text of the label
    @param color color of the text
    @param fontSize size of the font, in pixels
    @return a new image of the size of the text: the color with the text
    coverage as opacity (a transparent pixel for an empty text)
    */
    static RGBAImageUncompressed* calculateLabelImage(
        Display* display, const String& label, const ColorRgb& color,
        int fontSize);

    /**
    Frees the font sets created for a display by `calculateLabelImage`.
    Call it before closing the display.
    */
    static void releaseResources(Display* display);

private:
    XtSystem() {}
};

#endif
