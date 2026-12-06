#ifndef __MD2_EXAMPLE_DEBUGGER_ANIMATION_CONTROLLER__
#define __MD2_EXAMPLE_DEBUGGER_ANIMATION_CONTROLLER__

#include "java/lang/Runnable.h"

class AnimationEventGenerator;
class Md2AnimationListener;
class Md2Mesh;
namespace java {
class Thread;
}

/**
Advances the animation of an MD2 mesh and asks its host to repaint, 24 times
per second, until it is stopped.

C++ port of Java's `animation.DebuggerAnimationController`. C++ port notes:
the component to repaint is a callback of the host; and, as the C++
`AnimationEventGenerator` can be stopped, `stop` ends its thread and waits
for it (Java leaves a daemon thread whose ticks are ignored).
*/
class DebuggerAnimationController {
public:
    DebuggerAnimationController();
    ~DebuggerAnimationController();

    /// Animates the mesh, stopping the animation of a previous one
    void start(Md2Mesh* md2Mesh, const java::Runnable& repaint);

    /// The mesh being animated, or null
    Md2Mesh* getAnimatedMesh() const;

    /// Stops the animation and waits for the end of its thread
    void stop();

private:
    class RepainterListener;

    AnimationEventGenerator* animator;
    Md2AnimationListener* md2AniListener;
    RepainterListener* repainterListener;
    java::Thread* thread;
    Md2Mesh* animatedMesh;

    DebuggerAnimationController(const DebuggerAnimationController& other);
    DebuggerAnimationController& operator=(const DebuggerAnimationController& other);
};

#endif
