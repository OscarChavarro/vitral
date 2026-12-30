#ifndef __MD2_ASSET_VIEWER__
#define __MD2_ASSET_VIEWER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/gui/camera/CameraControllerOrbiter.h"
#include "vsdk/toolkit/gui/RendererConfigurationController.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommandQueue.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerController.h"
#include "gui/KeyboardInteractionTechniques.h"
#include "model/DebuggerModel.h"
#include "render/OpenGL1DebuggerRenderer.h"

class Image;
class KeyEvent;
class LabelImageProvider;
class MouseEvent;
class PersistenceElement;

/**
Shows a Quake II MD2 model with OpenGL 1: the mesh lit by the first light,
the three lights as billboards, and a HUD with the animation and the object
the XYZ keys move. It is a component without a window: its host (as
`Md2MeshExample` with GLUT) owns the OpenGL context and calls `init`,
`display`, `reshape`, `dispose` and the key and mouse methods from the
thread of that context.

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
and centers the camera on the model again. A command that arrives before a
model is loaded is applied when it is loaded.

Hosts push their commands into `getCommandQueue()`, which `display` applies
once per frame.

OpenGL 1 counterpart of Java's `Md2AssetViewer` (jogl4 MD2Example). C++ port
notes: `load` answers FALSE with `getLoadProblem` (Java throws an
IOException); there are no animation threads: `display` sets the elapsed
time of the animation from the clock, and the host repaints 24 times per
second (Java's `DebuggerAnimationController`); the mouse goes only to the
orbiter (the mouse techniques of the Java example do nothing).
*/
class Md2AssetViewer : public GuiViewerController {
private:
    DebuggerModel model;
    CameraControllerOrbiter orbiter;
    RendererConfigurationController qualityController;
    KeyboardInteractionTechniques keyboardInteractionTechniques;
    OpenGL1DebuggerRenderer renderer;
    GuiViewerCommandQueue commandQueue;
    String loadProblem;

    BOOLEAN glInitialized;
    BOOLEAN disposed;
    BOOLEAN loaded;
    double animationStartMilliseconds;

    /** An element the host asked for */
    BOOLEAN requested;
    String requestedElementName;
    String requestedType;

    /** A move of the camera toward a selection, in progress */
    BOOLEAN moving;
    double moveStartMilliseconds;
    Vector3Dd moveFromFocus;
    Vector3Dd moveShift;
    Vector3Dd moveFromDirection;
    Vector3Dd moveTurn;
    double moveAngle;
    double moveDistance;

    void applyRequest();
    void moveCameraTo(const Vector3Dd &target, const Vector3Dd *facing);
    BOOLEAN stepCameraMove();
    static Vector3Dd turnAxis(const Vector3Dd &from, const Vector3Dd &to);
    static Image *loadSkin(const String &folder, const String &primaryName,
                           const ArrayList<String> &skinNames);

    Md2AssetViewer(const Md2AssetViewer &other);
    Md2AssetViewer &operator=(const Md2AssetViewer &other);

public:
    /** The milliseconds a move of the camera to a selection takes */
    static const double CAMERA_MOVE_MILLISECONDS;

    /**
    @param provider the rasterizer of the texts of the HUD (not owned)
    */
    Md2AssetViewer(LabelImageProvider *provider);
    virtual ~Md2AssetViewer();

    /** The queue whose commands `display` applies once per frame */
    GuiViewerCommandQueue *getCommandQueue();
    DebuggerModel *getModel();

    /**
    Reads a model.
    @param primary the model, read from its start; the caller closes it
    @param primaryName the file name of the model, without folders
    @param folder the folder of the model, where its skin is looked for;
    empty for none
    @return FALSE when the model cannot be read or is not a Quake II MD2
    model of version 8 (`getLoadProblem` tells why)
    */
    BOOLEAN load(PersistenceElement *primary, const String &primaryName,
                 const String &folder);
    const String &getLoadProblem() const;

    virtual void selectElement(const String &elementName, const String &type);
    virtual void unselectAllElements();

    /**
    The candidate names of the skin: the names of the model, then the files
    named as the model, without repetitions.
    */
    static ArrayList<String> skinCandidates(const String &primaryName,
                                            const ArrayList<String> &skinNames);

    /** The OpenGL context of the host is ready */
    void init();
    /**
    @return TRUE while the camera moves, so the host repaints again
    */
    BOOLEAN display();
    void reshape(int width, int height);
    void dispose();

    // Each event method answers TRUE when the view must be repainted
    BOOLEAN keyPressed(const KeyEvent &keyEvent);
    BOOLEAN keyReleased(const KeyEvent &keyEvent);
    BOOLEAN mousePressed(const MouseEvent &mouseEvent);
    BOOLEAN mouseReleased(const MouseEvent &mouseEvent);
    BOOLEAN mouseMoved(const MouseEvent &mouseEvent);
    BOOLEAN mouseDragged(const MouseEvent &mouseEvent);
    BOOLEAN mouseWheelMoved(const MouseEvent &mouseEvent);
};

#endif
