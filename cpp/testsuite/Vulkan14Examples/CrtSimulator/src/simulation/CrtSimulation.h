#ifndef __CRT_SIMULATION__
#define __CRT_SIMULATION__

#include <cstdint>

#include "java/util/ArrayList.h"

#include "calligraphic/BeamScheduler.h"
#include "calligraphic/HiddenLineDisplayFileBuilder.h"
#include "calligraphic/DisplayProcessor.h"
#include "model/BeamLine.h"
#include "model/CrtSettings.h"
#include "model/PhosphorModel.h"

class Camera;
class CrtFrame;
class PolyhedralScene;

/**
The simulated system, host and display:

- Host: when the camera moves (or on request) it runs Appel's algorithm over
  the scene and compiles the picture into a display file
  (`HiddenLineDisplayFileBuilder`, `BeamScheduler`), which it submits to the
  display processor.
- Display: a simulated clock (real time times the time scale: slow motion
  is just a smaller scale) drives the `DisplayProcessor`; each frame it
  turns the processor output and the phosphor model into a `CrtFrame` for
  the renderer.

Erase requests follow the tube: Space erases everything (display file,
phosphor, burn-in); key 0 simulates a picture left on for days and then
erased: what was shown is burnt into the phosphor as a ghost. On a storage
tube a new picture is written after a page erase, with its flash.
*/
class CrtSimulation {
  public:
    CrtSimulation();

    void init(PolyhedralScene *scene, Camera *camera);
    CrtSettings &getSettings();

    /** The host has to send the picture again (camera, options changed) */
    void requestRedraw();
    void eraseAll();
    void burnInAndErase();
    void toggleSlowMotion();
    void changeSlowMotionFactor(double multiplier);
    void toggleDisplayModel();
    void nextPhosphor();
    void toggleHiddenLines();
    void onTubeResized(uint32_t width, uint32_t height);

    /**
    Advances the simulation by `realSeconds` and fills the frame.
    @param cameraMoving the camera changed in this frame; a storage tube
    waits until it stops before erasing and writing again
    */
    void update(double realSeconds, bool cameraMoving, CrtFrame &outFrame);

    /** One line summary for the window title */
    void describe(char *buffer, int size) const;
    void printUsage() const;

  private:
    void sendPicture();
    void fillFrame(double simulatedSeconds, double realSeconds, CrtFrame &frame);
    double energyScale() const;
    double beamSigmaPixels() const;
    const PhosphorModel &phosphor() const;

    PolyhedralScene *scene;
    Camera *camera;
    CrtSettings settings;
    PhosphorModel currentPhosphor;
    HiddenLineDisplayFileBuilder lineBuilder;
    BeamScheduler scheduler;
    DisplayProcessor processor;

    uint32_t tubeWidth;
    uint32_t tubeHeight;
    double simulatedTime;
    double realTime;
    bool redrawRequested;
    double quietTime;
    uint32_t pendingFlags;
    double flash;
    /** Phosphor to restore when leaving the storage tube */
    int refreshPhosphorIndex;
    double lastAppelMilliseconds;
    long int lastLineCount;
};

#endif
