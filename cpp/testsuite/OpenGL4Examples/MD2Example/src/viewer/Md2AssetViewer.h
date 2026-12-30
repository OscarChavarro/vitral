#ifndef __MD2_EXAMPLE_MD2_ASSET_VIEWER__
#define __MD2_EXAMPLE_MD2_ASSET_VIEWER__

#include "java/lang/Runnable.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/gui/camera/CameraControllerOrbiter.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"
#include "vsdk/toolkit/gui/RendererConfigurationController.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommandQueue.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerController.h"
#include "animation/DebuggerAnimationController.h"
#include "gui/KeyboardInteractionTechniques.h"
#include "gui/MouseInteractionTechniques.h"
#include "model/DebuggerModel.h"
#include "render/Jogl4DebuggerRenderer.h"

class Image;
class LabelImageProvider;
class PersistenceElement;

/**
Shows a Quake II MD2 model with OpenGL 4: the mesh lit by the first light,
the three lights as billboards, and a HUD with the animation and the object
the XYZ keys move. It is a component without a window: its host makes an
OpenGL context current and calls its lifecycle (`init`, `display`,
`reshape`, `dispose`) and its key and mouse methods, and gives it, with
`attachTo`, the way to ask for a new frame; `main` (`Md2MeshExample.cpp`) is
a host of it, with GLFW.

The host reads the model with `load`, from any `PersistenceElement` (a file,
or a `MonitoredPersistenceElement` that reports what is read). The skin is
the first of the candidate files (`skinCandidates`) that exists in the folder
of the model, corrected with a gamma of 2; a skin that cannot be decoded
becomes a test pattern, and a model without a skin found is drawn without
one.

The escape key is left to the host.

As a `GuiViewerController`, it shows the element of the model its host
selects (the paths of `Md2ViewerElementPath`): a triangle or an OpenGL command
is highlighted in red, the HUD describes it and labels its vertices, and the
camera moves to center it, keeping its direction and distance; the orbit then
turns around it. Selecting the whole model, or nothing, removes the highlight
and centers the camera on the model again. A command that arrives while a
file loads is applied when it is loaded.

Hosts in other threads or processes push their commands into
`getCommandQueue()`, which `display` applies once per frame; the methods of
`GuiViewerController` are meant for the thread that draws.

C++ port of Java's `viewer.Md2AssetViewer`, which mirrors `Md2AssetViewer` of
the TypeScript port. C++ port notes: the host forwards the events of its
window already converted to `KeyEvent` and `MouseEvent` (Java listens to an
AWT component); `load` throws a `java::IOException`, as Java does; and the
folder of the model is a path, empty for none (Java: a null `File`).
*/
class Md2AssetViewer : public GuiViewerController {
public:
    /// @param labels the rasterizer of the texts of the HUD (not owned)
    explicit Md2AssetViewer(LabelImageProvider* labels);
    virtual ~Md2AssetViewer();

    /**
    Plugs the viewer into a host: `repaint` asks the host for a new frame,
    from any thread.
    */
    void attachTo(const java::Runnable& repaint);

    /// The queue whose commands `display` applies once per frame
    GuiViewerCommandQueue* getCommandQueue();

    DebuggerModel* getModel();

    /**
    Reads a model. Call it before the viewer is shown, or from the thread
    that draws.
    @param primary the model, read from its start; the caller closes it
    @param primaryName the file name of the model, without folders
    @param folder the folder of the model, where its skin is looked for;
    empty for none
    @throws java::IOException when the model cannot be read or is not a
    Quake II MD2 model of version 8
    */
    void load(PersistenceElement* primary, const java::String& primaryName,
              const java::String& folder);

    virtual void selectElement(const java::String& elementName,
                               const java::String& type) override;
    virtual void unselectAllElements() override;

    /// The candidate names of the skin: the names of the model, then the files named as the model
    static java::ArrayList<java::String> skinCandidates(
        const java::String& primaryName,
        const java::ArrayList<java::String>& skinNames);

    //= Lifecycle, with the OpenGL context of the host current ==============

    /// @throws java::IllegalStateException without OpenGL 4.1 or later
    void init();
    void display();
    void reshape(int width, int height);
    void dispose();

    //= Mouse ===============================================================

    void mouseEntered(const MouseEvent& mouseEvent);
    void mouseExited(const MouseEvent& mouseEvent);
    void mousePressed(const MouseEvent& mouseEvent);
    void mouseReleased(const MouseEvent& mouseEvent);
    void mouseClicked(const MouseEvent& mouseEvent);
    void mouseMoved(const MouseEvent& mouseEvent);
    void mouseDragged(const MouseEvent& mouseEvent);
    void mouseWheelMoved(const MouseEvent& mouseEvent);

    //= Keys ================================================================

    void keyPressed(const KeyEvent& keyEvent);
    void keyReleased(const KeyEvent& keyEvent);
    void keyTyped(const KeyEvent& keyEvent);

private:
    static const double TEXTURE_GAMMA_CORRECTION;
    static const char* const SKIN_EXTENSIONS[];
    static const int SKIN_EXTENSION_COUNT;
    static const double CAMERA_MOVE_MILLISECONDS;
    static const double CAMERA_MOVE_EPSILON;
    /// The vertical of MD2 models, which the camera keeps upright while it moves to a selection
    static const Vector3Dd MODEL_UP;

    /// An element the host asked for
    class Request {
    public:
        java::String elementName;
        java::String type;

        Request(const java::String& elementName, const java::String& type);
    };

    /// A move of the camera toward a selection, in progress
    class CameraMove {
    public:
        long long startNanoseconds;
        Vector3Dd fromFocus;
        Vector3Dd shift;
        Vector3Dd fromDirection;
        Vector3Dd turn;
        double angle;
        double distance;

        CameraMove(long long startNanoseconds, const Vector3Dd& fromFocus,
            const Vector3Dd& shift, const Vector3Dd& fromDirection,
            const Vector3Dd& turn, double angle, double distance);
    };

    DebuggerModel model;
    CameraControllerOrbiter orbiter;
    RendererConfigurationController qualityController;
    KeyboardInteractionTechniques keyboardInteractionTechniques;
    MouseInteractionTechniques mouseInteractionTechniques;
    Jogl4DebuggerRenderer renderer;
    DebuggerAnimationController animationController;
    GuiViewerCommandQueue commandQueue;

    /// Java: `glComponent`
    java::Runnable repaintRequest;
    bool attached;
    bool glInitialized;
    bool rendererReset;
    bool disposed;
    bool loaded;
    Request* request;
    CameraMove* cameraMove;

    static Image* loadSkin(const java::String& folder,
        const java::String& primaryName,
        const java::ArrayList<java::String>& skinNames);
    static void addCandidate(java::ArrayList<java::String>& candidates,
        const java::String& candidate);

    void applyRequest();
    void moveCameraTo(const Vector3Dd& target, const Vector3Dd* facing);
    void stepCameraMove();
    static Vector3Dd turnAxis(const Vector3Dd& from, const Vector3Dd& to);
    void repaint();

    Md2AssetViewer(const Md2AssetViewer& other);
    Md2AssetViewer& operator=(const Md2AssetViewer& other);
};

#endif
