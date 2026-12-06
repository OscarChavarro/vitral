#include "java/lang/Thread.h"
#include "vsdk/toolkit/animation/AnimationEventGenerator.h"
#include "vsdk/toolkit/animation/AnimationListener.h"
#include "vsdk/toolkit/animation/Md2AnimationListener.h"
#include "animation/DebuggerAnimationController.h"

/// Java: the anonymous `AnimationListener` that ticks the mesh and repaints
class DebuggerAnimationController::RepainterListener : public AnimationListener {
public:
    RepainterListener(Md2AnimationListener* md2AniListener, const java::Runnable& repaint)
        : md2AniListener(md2AniListener), repaint(repaint)
    {
    }

    virtual void tick(const AnimationEvent& e) override
    {
        md2AniListener->tick(e);
        repaint.run();
    }

private:
    Md2AnimationListener* md2AniListener;
    java::Runnable repaint;
};

DebuggerAnimationController::DebuggerAnimationController()
    : animator(nullptr), md2AniListener(nullptr), repainterListener(nullptr),
      thread(nullptr), animatedMesh(nullptr)
{
}

DebuggerAnimationController::~DebuggerAnimationController()
{
    stop();
}

void DebuggerAnimationController::start(Md2Mesh* md2Mesh, const java::Runnable& repaint)
{
    stop();
    animator = new AnimationEventGenerator();
    md2AniListener = new Md2AnimationListener(md2Mesh);
    repainterListener = new RepainterListener(md2AniListener, repaint);
    animator->addAnimationListener(repainterListener);
    animatedMesh = md2Mesh;

    thread = new java::Thread(animator);
    thread->start();
}

Md2Mesh* DebuggerAnimationController::getAnimatedMesh() const
{
    return animatedMesh;
}

void DebuggerAnimationController::stop()
{
    if ( animator != nullptr ) {
        animator->stop();
    }
    if ( thread != nullptr ) {
        thread->join();
    }
    delete thread;
    thread = nullptr;
    delete repainterListener;
    repainterListener = nullptr;
    delete md2AniListener;
    md2AniListener = nullptr;
    delete animator;
    animator = nullptr;
    animatedMesh = nullptr;
}
