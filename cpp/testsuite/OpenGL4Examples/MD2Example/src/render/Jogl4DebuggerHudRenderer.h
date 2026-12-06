#ifndef __MD2_EXAMPLE_JOGL4_DEBUGGER_HUD_RENDERER__
#define __MD2_EXAMPLE_JOGL4_DEBUGGER_HUD_RENDERER__

#include <map>
#include <string>

#include "java/lang/String.h"

class DebuggerModel;
class LabelImageProvider;
class Md2ViewerSelectionGeometry;
class OpenGL4LabelCanvas;
class Vector3Dd;

/**
The HUD of `Md2AssetViewer`: a black strip across the top of the viewport
with the selected animation on the left and the object the XYZ keys move on
the right and, when an element of the model is selected, a strip across the
bottom that describes it and a label at each of its vertices (red for the
emphasized one). Each text is painted on an `OpenGL4LabelCanvas` of its
size, drawn in a viewport of its own. A text is painted again only when it
or its size changes.

C++ port of Java's `render.Jogl4DebuggerHudRenderer` (the Java name is
kept, as in the other OpenGL4 examples). C++ port notes: the texts are
written by a `LabelImageProvider`, which stands for the AWT fonts; there are
no bold fonts, so the "SansSerif" bold fonts are fonts of the same size; and
`fillRect` writes the pixels of the canvas directly.
*/
class Jogl4DebuggerHudRenderer {
public:
    /**
    @param model the state the HUD shows
    @param labels the rasterizer of the texts (referenced, not owned)
    */
    Jogl4DebuggerHudRenderer(DebuggerModel* model, LabelImageProvider* labels);
    ~Jogl4DebuggerHudRenderer();

    void init();
    void updateViewportSize(int width, int height);
    /// @param selection the geometry of the selected element, or null
    void draw(const Md2ViewerSelectionGeometry* selection);
    void dispose();

private:
    static const int HUD_HEIGHT;
    static const int HUD_LEFT;
    static const int HUD_BASELINE;
    static const int LABEL_HEIGHT;
    static const int LABEL_PADDING;
    static const int LABEL_BASELINE;
    static const int LABEL_OFFSET;
    static const int MAX_LABELS;
    static const int HUD_FONT_SIZE;
    static const int LABEL_FONT_SIZE;

    /// A text painted on a canvas, with the key of what was painted
    class HudText {
    public:
        java::String key;
        OpenGL4LabelCanvas* image;

        HudText(const java::String& key, OpenGL4LabelCanvas* image);
        ~HudText();

    private:
        HudText(const HudText& other);
        HudText& operator=(const HudText& other);
    };

    DebuggerModel* model;
    LabelImageProvider* labelProvider;
    HudText* top;
    HudText* bottom;
    std::map<std::string, HudText*> labels;

    java::String animationMessage() const;
    java::String selectedObjectMessage() const;
    HudText* strip(HudText* current, int width, int height,
                   const java::String& left, const java::String& right);
    void drawLabel(int x, int y, int width, int height,
                   const Vector3Dd& position, const java::String& text,
                   bool emphasized);
    HudText* label(const java::String& text, bool emphasized);
    void clearLabels();
    static void drawImage(OpenGL4LabelCanvas* image, int x, int y);
    static void unload(HudText* text);
    static void fillRect(OpenGL4LabelCanvas* g, int x, int y, int width,
                         int height, int r, int gr, int b);

    Jogl4DebuggerHudRenderer(const Jogl4DebuggerHudRenderer& other);
    Jogl4DebuggerHudRenderer& operator=(const Jogl4DebuggerHudRenderer& other);
};

#endif
