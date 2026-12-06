package animation;

import java.awt.Component;
import java.util.concurrent.atomic.AtomicBoolean;

import vsdk.toolkit.animation.AnimationEvent;
import vsdk.toolkit.animation.AnimationEventGenerator;
import vsdk.toolkit.animation.AnimationListener;
import vsdk.toolkit.animation.Md2AnimationListener;
import vsdk.toolkit.environment.geometry.surface.Md2Mesh;

/**
Advances the animation of an MD2 mesh and repaints the component that shows
it, 24 times per second, until it is stopped.
*/
public class DebuggerAnimationController {
    private AtomicBoolean running;
    private Md2Mesh animatedMesh;

    /** Animates the mesh, stopping the animation of a previous one. */
    public void start(Md2Mesh md2Mesh, Component panel) {
        stop();
        AtomicBoolean active = new AtomicBoolean(true);
        AnimationEventGenerator animator = new AnimationEventGenerator();
        Md2AnimationListener md2AniListener = new Md2AnimationListener(md2Mesh);
        AnimationListener repainterListener = new AnimationListener() {
            @Override
            public void tick(AnimationEvent e)
            {
                if ( active.get() ) {
                    md2AniListener.tick(e);
                    panel.repaint();
                }
            }
        };
        animator.addAnimationListener(repainterListener);
        running = active;
        animatedMesh = md2Mesh;

        Thread t = new Thread(animator);
        t.setDaemon(true);
        t.start();
    }

    /** The mesh being animated, or null. */
    public Md2Mesh getAnimatedMesh() {
        return animatedMesh;
    }

    /**
    Stops the animation. `AnimationEventGenerator` cannot be stopped, so its
    thread (a daemon) keeps ticking, and the ticks are ignored.
    */
    public void stop() {
        if ( running != null ) {
            running.set(false);
        }
        running = null;
        animatedMesh = null;
    }
}
