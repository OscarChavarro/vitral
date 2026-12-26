#include "java/lang/Thread.h"

#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadAppelBackend.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadVisibilityWorker.h"

SketchpadVisibilityWorker::SketchpadVisibilityWorker(int inNumberOfThreads)
    : changed(lock.newCondition()), thread(nullptr), numberOfThreads(inNumberOfThreads), stopped(false),
      requested(false), working(false), finished(false), nextRevision(-1), nextHidden(false), lastRevision(-1)
{
}

SketchpadVisibilityWorker::~SketchpadVisibilityWorker()
{
    lock.lock();
    stopped = true;
    changed->signalAll();
    lock.unlock();
    if ( thread != nullptr ) {
        thread->join();
        delete thread;
    }
    delete changed;
}

void
SketchpadVisibilityWorker::request(const SketchpadSolidScene &scene, const SketchpadView3 &view,
    bool hiddenIncluded, long revision)
{
    if ( thread != nullptr && revision == lastRevision ) {
        return;
    }
    lastRevision = revision;
    lock.lock();
    nextScene = scene;
    nextView = view;
    nextHidden = hiddenIncluded;
    nextRevision = revision;
    requested = true;
    changed->signalAll();
    lock.unlock();
    if ( thread == nullptr ) {
        thread = new java::Thread(this);
        thread->start();
    }
}

bool
SketchpadVisibilityWorker::update()
{
    lock.lock();
    const bool isNew = finished;
    if ( finished ) {
        front = back;
        finished = false;
    }
    lock.unlock();
    return isNew;
}

bool
SketchpadVisibilityWorker::isBusy()
{
    lock.lock();
    const bool busy = requested || working || finished;
    lock.unlock();
    return busy;
}

void
SketchpadVisibilityWorker::finish()
{
    lock.lock();
    while ( requested || working ) {
        changed->await();
    }
    lock.unlock();
    update();
}

void
SketchpadVisibilityWorker::run()
{
    SketchpadAppelBackend backend;
    backend.setNumberOfThreads(numberOfThreads);
    SketchpadSolidScene scene;
    SketchpadView3 view;
    SketchpadSolidDrawing drawing;
    lock.lock();
    while ( !stopped ) {
        if ( !requested ) {
            changed->await();
            continue;
        }
        scene = nextScene;
        view = nextView;
        const bool hiddenIncluded = nextHidden;
        const long revision = nextRevision;
        requested = false;
        working = true;
        lock.unlock();

        drawing.build(scene, view, backend, hiddenIncluded);
        drawing.setRevision(revision);

        lock.lock();
        back = drawing;
        working = false;
        finished = true;
        changed->signalAll();
    }
    lock.unlock();
}
