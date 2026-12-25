#ifndef __DISPLAY_PROCESSOR__
#define __DISPLAY_PROCESSOR__

#include "java/util/ArrayList.h"

#include "calligraphic/BeamDraw.h"
#include "model/DisplayModel.h"

class DisplayFile;

/**
Simulated display processor: executes display files over simulated time and
reports, for each frame, which strokes the beam traced (`BeamDraw`).

- Refresh display: the active file is traced over and over; a pass lasts the
  file duration, but never less than `1 / maxRefreshRate` (the refresh
  clock). A new file submitted by the host waits for the end of the current
  pass (double buffered display file), so a picture is never torn.
- Storage tube: a submitted file is written once, starting right away; the
  host erases the page before (see `CrtSimulation`).

Display files are owned by the processor. One replaced during `execute` is
kept until the next call, since the draws of that frame refer to it.
*/
class DisplayProcessor {
  public:
    DisplayProcessor();
    ~DisplayProcessor();

    void setModel(DisplayModel::Value model);
    DisplayModel::Value getModel() const;
    void setMaxRefreshRate(double rate);

    /** @param file taken by the processor; an empty file clears the display */
    void submit(DisplayFile *file, double now);
    /** No display file: the beam stops */
    void clear();

    void execute(double windowStart, double windowEnd,
        java::ArrayList<BeamDraw> &outDraws);

    const DisplayFile *getActiveFile() const;
    bool hasPendingFile() const;
    /** Simulated seconds of a pass of the active file (0 without one) */
    double getPassPeriod() const;
    /** 0..1: how much of the current pass (or of the storage write) is done */
    double getPassProgress(double now) const;

  private:
    DisplayProcessor(const DisplayProcessor &);
    DisplayProcessor &operator=(const DisplayProcessor &);

    double periodOf(const DisplayFile *file) const;
    void retire(DisplayFile *file);
    void addDraws(const DisplayFile *file, double passStart, double from,
        double to, double frameEnd, java::ArrayList<BeamDraw> &outDraws) const;

    DisplayModel::Value model;
    double minimumPeriod;
    DisplayFile *activeFile;
    DisplayFile *pending;
    double passStart;
    java::ArrayList<DisplayFile *> retired;
};

#endif
