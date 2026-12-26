#ifndef __SKETCHPAD_VISIBILITY_WORKER__
#define __SKETCHPAD_VISIBILITY_WORKER__

#include "java/lang/Runnable.h"
#include "java/util/concurrent/locks/ReentrantLock.h"

#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidDrawing.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidScene.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadView3.h"

namespace java {
class Thread;
}

/**
Hidden lines made in other thread, for scenes that take longer than a frame.
The thread of the program asks for the drawing of a revision and continues; in
each frame it calls `update` and draws `getFront`, that is always complete:
the last drawing that was finished, or an empty one before the first.

Only the last request waits: a view that moves faster than the algorithm does
not make a queue. The scene is copied in the request, so the thread never
reads the drawing of the user. All the methods are for one thread.
*/
class SketchpadVisibilityWorker : public java::Runnable {
  private:
    java::ReentrantLock lock;
    /// OWN: deleted in the destructor.
    java::Condition *changed;
    /// OWN: started by the first request; ended and deleted in the destructor.
    java::Thread *thread;
    int numberOfThreads;

    // Guarded by `lock`
    bool stopped;
    bool requested;
    bool working;
    bool finished;
    SketchpadSolidScene nextScene;
    SketchpadView3 nextView;
    long nextRevision;
    bool nextHidden;
    SketchpadSolidDrawing back;

    // Only of the thread of the program
    SketchpadSolidDrawing front;
    long lastRevision;

    SketchpadVisibilityWorker(const SketchpadVisibilityWorker &);
    SketchpadVisibilityWorker &operator=(const SketchpadVisibilityWorker &);

  public:
    /** @param inNumberOfThreads those of Appel's algorithm: see `SketchpadAppelBackend` */
    explicit SketchpadVisibilityWorker(int inNumberOfThreads = 0);
    /** Waits for the end of the drawing in course */
    ~SketchpadVisibilityWorker() override;

    /**
    @param revision any number that changes when the scene, the view or the
    options do; to ask again for the last one does nothing
    */
    void request(const SketchpadSolidScene &scene, const SketchpadView3 &view, bool hiddenIncluded, long revision);
    /** Takes what was finished. @return true if `getFront` is a new drawing */
    bool update();
    /** @return the last drawing taken by `update`; it says its revision */
    const SketchpadSolidDrawing &getFront() const { return front; }
    /** @return true while there is something that `update` will give later */
    bool isBusy();
    /** Waits until the last request is finished, and takes it */
    void finish();

    /** Work of the thread: not for the program */
    void run() override;
};

#endif
