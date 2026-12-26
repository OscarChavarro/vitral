#ifndef __CRT_SIMULATION__
#define __CRT_SIMULATION__

#include "calligraphic/HiddenLineDisplayFileBuilder.h"
#include "vsdk/toolkit/media/crt/CrtDisplay.h"

class Camera;
class CrtFrame;
class PolyhedralScene;

/**
The simulated system, host and display. The display is a `CrtDisplay` of
Vitral. This class is the host: when the camera moves (or on request) it runs
Appel's algorithm over the scene (`HiddenLineDisplayFileBuilder`) and submits
the lines to the display.

Erase requests follow the tube: Space erases everything (display file,
phosphor, burn-in); key 0 simulates a picture left on for days and then
erased: what was shown is burnt into the phosphor as a ghost. On a storage
tube a new picture is written after a page erase, with its flash.
*/
class CrtSimulation {
  private:
    /** Dashes of the hidden lines, in half face heights */
    static constexpr double HIDDEN_LINE_DASH_LENGTH = 0.025;

    /// BORROW: scene of the program; must outlive the simulation; never deleted here.
    PolyhedralScene *scene;
    /// BORROW: camera of the program; must outlive the simulation; never deleted here.
    Camera *camera;
    CrtDisplay display;
    HiddenLineDisplayFileBuilder lineBuilder;
    bool hiddenLinesShown;
    bool redrawRequested;
    double quietTime;
    double lastAppelMilliseconds;

    void requestImmediateRedraw();
    void sendPicture();

  public:
    CrtSimulation();

    /// BORROW: `sceneRef`, `cameraRef`: kept by the simulation; must outlive it.
    void init(PolyhedralScene *sceneRef, Camera *cameraRef);
    CrtDisplay &getDisplay();
    void setHiddenLinesShown(bool value);
    /** Threads of Appel's algorithm: 0 one per processor, 1 serial */
    void setAppelThreads(int numberOfThreads);

    /** The host has to send the picture again (camera, options changed) */
    void requestRedraw();
    void eraseAll();
    void burnInAndErase();
    void toggleDisplayModel();
    void toggleHiddenLines();
    void onTubeResized(int width, int height);

    /**
    Advances the simulation by `realSeconds` and fills the frame.
    @param cameraMoving the camera changed in this frame; a storage tube
    waits until it stops before erasing and writing again
    */
    void update(double realSeconds, bool cameraMoving, CrtFrame &outFrame);

    /** One line summary for the window title */
    void describe(char *buffer, int size) const;
    void printUsage() const;
};

#endif
