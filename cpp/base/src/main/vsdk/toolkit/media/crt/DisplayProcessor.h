#ifndef __DISPLAY_PROCESSOR__
#define __DISPLAY_PROCESSOR__

#include "java/util/ArrayList.h"

#include "vsdk/toolkit/media/crt/BeamDraw.h"
#include "vsdk/toolkit/media/crt/DisplayModel.h"

class BeamDisplayFile;

/**
Simulated display processor: executes display files over simulated time and
reports, for each frame, which strokes the beam traced (`BeamDraw`).

- Refresh display: the active file is traced over and over; a pass lasts the
  file duration, but never less than `1 / maxRefreshRate` (the refresh
  clock). A new file submitted by the host waits for the end of the current
  pass (double buffered display file), so a picture is never torn.
- Storage tube: a submitted file is written once, starting right away; the
  host erases the page before (see `CrtDisplay`). An appended file is written
  after those that are not finished, without an erase.

Display files are owned by the processor. One replaced during `execute` is
kept until the next call, since the draws of that frame refer to it.
*/
class DisplayProcessor {
  private:
    DisplayModel::Value model;
    double minimumPeriod;
    double stolenShare;
    /// OWN: deleted in `execute` (after it is retired) and in the destructor.
    BeamDisplayFile *activeFile;
    /// OWN: deleted in `execute` (after it is retired) and in the destructor.
    BeamDisplayFile *pending;
    double passStart;
    /// OWN: elements: storage tube, files to write after the active one;
    /// deleted in `execute` (after they are retired) and in the destructor.
    java::ArrayList<BeamDisplayFile *> appended;
    /// OWN: elements: deleted in `execute` and in the destructor.
    java::ArrayList<BeamDisplayFile *> retired;

    DisplayProcessor(const DisplayProcessor &);
    DisplayProcessor &operator=(const DisplayProcessor &);

    /// BORROW: `fileRef`: valid during the call; never deleted here.
    double periodOf(const BeamDisplayFile *fileRef) const;
    /// OWN: `file`: taken by list `retired`.
    void retire(BeamDisplayFile *file);
    void deleteRetired();
    void executeStorage(double windowStart, double windowEnd,
        java::ArrayList<BeamDraw> &outDraws);
    /// BORROW: `fileRef`: kept by `outDraws`; owned by this processor.
    void addDraws(const BeamDisplayFile *fileRef, double passStart, double from,
        double to, double frameEnd, java::ArrayList<BeamDraw> &outDraws) const;

  public:
    DisplayProcessor();
    ~DisplayProcessor();

    void setModel(DisplayModel::Value model);
    DisplayModel::Value getModel() const;
    void setMaxRefreshRate(double rate);
    /**
    Part of the time (0..1) that the beam spends on something else: the passes
    of a refresh display last longer, and are repeated less often.
    */
    void setStolenShare(double share);

    /** An empty file clears the display */
    /// OWN: `file`: taken by the processor, which deletes it.
    void submit(BeamDisplayFile *file, double now);
    /** Storage tube only: writes one more file on the same page */
    /// OWN: `file`: taken by the processor, which deletes it.
    void append(BeamDisplayFile *file, double now);
    /** No display file: the beam stops */
    void clear();

    /** @param outDraws they are valid until the next call */
    void execute(double windowStart, double windowEnd,
        java::ArrayList<BeamDraw> &outDraws);

    /// BORROW (return): file of the processor, valid until the next `execute`,
    /// or null; never deleted by the caller.
    const BeamDisplayFile *getActiveFile() const;
    /** The last one submitted: it may still wait for its turn */
    /// BORROW (return): file of the processor, valid until the next `execute`,
    /// or null; never deleted by the caller.
    const BeamDisplayFile *getNewestFile() const;
    bool hasPendingFile() const;
    /** Simulated seconds of a pass of the active file (0 without one) */
    double getPassPeriod() const;
    /** The same for the newest file */
    double getNewestPassPeriod() const;
    /** 0..1: how much of the current pass (or of the storage write) is done */
    double getPassProgress(double now) const;
};

#endif
