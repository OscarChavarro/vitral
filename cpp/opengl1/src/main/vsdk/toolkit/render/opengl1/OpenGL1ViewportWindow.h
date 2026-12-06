#ifndef __OPEN_GL_1_VIEWPORT_WINDOW__
#define __OPEN_GL_1_VIEWPORT_WINDOW__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/gui/gizmo/ReferenceFrameGizmo.h"

class Camera;
class CameraControlGizmo;
class Gizmo2DDrawList;
class InputGizmo;
class LabelImageProvider;
class OpenGL1Gizmo2DDrawListRenderer;
class RendererConfiguration;
class RGBAImageUncompressed;
class RotateGizmo;
class TranslateGizmo;
class Viewport;
class ViewportSet;

/**
OpenGL 1 presentation of one `Viewport` of a `ViewportSet`: grid, reference
base, title and gizmo labels. It holds the OpenGL/image resources needed for
that drawing, and reads everything else (cameras, areas, selection) from the
injected model. Label images are provided by the injected
`LabelImageProvider`; the labels of the gizmos are drawn as the
`Gizmo2DDrawList` that the painters of `vsdk/toolkit/render/gizmo` build.

C++ port note: counterpart, for the fixed function pipeline, of Java's
`Jogl4ViewportWindow` (Java has no JOGL 2 viewport window).
*/
class OpenGL1ViewportWindow {
private:
    // Sizes, in pixels, designed for legacy resolutions
    static const int BASE_TITLE_FONT_SIZE = 14;
    static const int BASE_TITLE_BORDER_X = 4;
    static const int BASE_TITLE_BORDER_Y = 1;

    ViewportSet* set;
    Viewport* viewport;
    LabelImageProvider* labels;
    ReferenceFrameGizmo referenceFrameGizmo;

    RGBAImageUncompressed* titleImage;
    java::String title;
    ColorRgb titleColor;
    int titleFontSize;

    OpenGL1Gizmo2DDrawListRenderer* referenceFrameOverlay;
    OpenGL1Gizmo2DDrawListRenderer* translateGizmoOverlay;
    OpenGL1Gizmo2DDrawListRenderer* rotateGizmoOverlay;
    OpenGL1Gizmo2DDrawListRenderer* inputGizmoOverlay;
    OpenGL1Gizmo2DDrawListRenderer* cameraControlGizmoOverlay;

    void drawOverlay(OpenGL1Gizmo2DDrawListRenderer* overlay,
                     const Gizmo2DDrawList& list);
    void drawLabelImage(RGBAImageUncompressed* image, double windowX,
                        double windowY);
    void updateTitleImage();

    OpenGL1ViewportWindow(const OpenGL1ViewportWindow& other);
    OpenGL1ViewportWindow& operator=(const OpenGL1ViewportWindow& other);

public:
    static const int RENDER_MODE_ZBUFFER = 1;
    static const int RENDER_MODE_RAYTRACING = 2;

    /**
    @param set viewport set the viewport belongs to
    @param viewport viewport presented
    @param labels rasterizer of the texts of the labels (not owned); with
    null no labels nor title are drawn
    */
    OpenGL1ViewportWindow(ViewportSet* set, Viewport* viewport,
                          LabelImageProvider* labels);
    ~OpenGL1ViewportWindow();

    Viewport* getViewport() const;
    int getRenderMode() const;
    int getViewportStartX() const;
    int getViewportStartY() const;
    int getViewportSizeX() const;
    int getViewportSizeY() const;
    bool isSelected() const;
    bool isActive() const;
    Camera* getCamera() const;
    RendererConfiguration* getRendererConfiguration() const;
    void toggleGrid();

    void drawReferenceBase();
    void drawGrid();
    void drawTitle();
    void drawLabelsForTranslateGizmo(TranslateGizmo* gizmo);
    void drawLabelForRotateGizmoArc(RotateGizmo* gizmo);
    void drawInputGizmo(InputGizmo* gizmo);

    /**
    Draws a camera control gizmo (ViewCube) as a HUD over this viewport,
    with the labels of its faces. The gizmo must be already placed in this
    viewport (see `CameraControlGizmo::placeInViewport`).
    */
    void drawCameraControlGizmo(CameraControlGizmo* gizmo);

    /**
    Deletes the OpenGL resources (label textures) of this window.
    PRE: the OpenGL context that created them is current, i.e. when it is
    about to be destroyed.
    */
    void disposeGlResources();

    /**
    Forgets the textures of the labels, because the context that owned them
    is gone; they are created again when needed.
    */
    void invalidateGlResources();
};

#endif
