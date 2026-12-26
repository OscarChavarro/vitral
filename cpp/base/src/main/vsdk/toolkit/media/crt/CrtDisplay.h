#ifndef __CRT_DISPLAY__
#define __CRT_DISPLAY__

#include "java/util/ArrayList.h"

#include "vsdk/toolkit/media/crt/BeamLine.h"
#include "vsdk/toolkit/media/crt/BeamScheduler.h"
#include "vsdk/toolkit/media/crt/CrtFace.h"
#include "vsdk/toolkit/media/crt/CrtSettings.h"
#include "vsdk/toolkit/media/crt/DisplayProcessor.h"
#include "vsdk/toolkit/media/crt/PhosphorModel.h"

class CrtFrame;

/**
A calligraphic display: the program submits lines, and each frame gives the
strokes that the beam traced and the parameters of the phosphor and of the
tube, as a `CrtFrame` for a renderer (`VulkanCrtRenderer`). It needs no
graphics library.

A simulated clock (real time times the time scale: slow motion is just a
smaller scale) drives the display processor.

- `submit` gives the whole picture: `BeamScheduler` orders it and
  `DisplayProcessor` repeats it (refresh display), or writes it once after a
  page erase with its flash (storage tube).
- `submitMovingPart` gives a few strokes that change often, such as a
  tracking cross. They are traced about 100 times per second, whatever the
  length of the picture, with time of the beam that the picture loses: its
  refresh rate goes down. A storage tube shows them without storing them.

The settings may change at any time; they are used from the next submit or
frame on. After a change of the model of the display or of the size of the
face the display is empty, and `needsPicture` is true until the next submit.

Coordinates of the lines: -1..1 over the width and the height of the face, y up.
*/
class CrtDisplay {
  private:
    CrtSettings settings;
    PhosphorModel phosphor;
    int loadedPhosphorIndex;
    BeamScheduler scheduler;
    DisplayProcessor processor;
    DisplayProcessor movingProcessor;

    int windowWidth;
    int windowHeight;
    int faceWidth;
    int faceHeight;
    double simulatedTime;
    double realTime;
    bool pictureNeeded;
    unsigned int pendingFlags;
    double flash;
    /** Phosphor to restore when leaving the storage tube */
    int refreshPhosphorIndex;

    void losePicture();
    void followSettings();
    void updateStolenShare();
    void eraseWithFlags(unsigned int flags);
    void fillFrame(double simulatedSeconds, double realSeconds, CrtFrame &frame);
    double getEnergyScale() const;
    double getBeamSigmaPixels() const;

  public:
    CrtDisplay();

    CrtSettings &getSettings();
    const CrtSettings &getSettings() const;
    /** The phosphor of the last frame */
    const PhosphorModel &getPhosphor() const;
    /** @param name "P4", "P31", "P7", "P1" or "P7-GRAY", in any case
    @return false when there is no such phosphor: nothing changes */
    bool setPhosphor(const java::String &name);
    void nextPhosphor();
    /** Changes also the phosphor: that of the storage tube, and back */
    void setDisplayModel(DisplayModel::Value model);
    void toggleSlowMotion();
    void changeSlowMotionFactor(double multiplier);

    /** Size of the window in pixels, also when the renderer lost its images */
    void setWindowSize(int width, int height);
    /** Place of the face in the window, and map of the pointer to the
    coordinates of the lines, with the curvature of the settings */
    CrtFace getFace() const;

    /** @return true when the program has to submit its lines (again) */
    bool needsPicture() const;
    /** Replaces the picture; without lines, the beam stops */
    void submit(const java::ArrayList<BeamLine> &lines);
    /**
    Storage tube: writes more lines on the same page, without an erase.
    @return false on a refresh display, where the whole picture is submitted
    */
    bool append(const java::ArrayList<BeamLine> &lines);
    /** Replaces the moving part; without lines, there is none */
    void submitMovingPart(const java::ArrayList<BeamLine> &lines);

    /** Everything: display files, phosphor and burn-in */
    void eraseAll();
    /** As if what was shown had been left on for days, then erased: it stays
    as a ghost */
    void burnInAndErase();

    /** Real seconds that `advance` uses for a frame: long stalls drop time */
    static double clampFrameTime(double realSeconds);
    /** Advances the clock and fills the frame, valid until the next call */
    void advance(double realSeconds, CrtFrame &outFrame);

    /**
    Refreshes per second of the last submitted picture, from the times of its
    schedule, the moving part and the refresh clock. 0 without a picture and
    on a storage tube.
    */
    double getRefreshEstimate() const;
    /** Spots of the last submitted picture, `CrtSettings::getSpotSpacing` apart */
    long int getSpotCount() const;
    /** Simulated seconds of a pass of the picture shown (0 without one) */
    double getPassPeriod() const;
    /** 0..1: how much of the current pass (or of the storage write) is done */
    double getPassProgress() const;
    /** The picture shown */
    /// BORROW (return): file of the display, valid until the next `advance`,
    /// or null; never deleted by the caller.
    const BeamDisplayFile *getActiveFile() const;
};

#endif
