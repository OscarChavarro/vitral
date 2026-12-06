import {
    AnimationEventGenerator,
    AnimationListener,
    Md2AnimationListener,
    type AnimationEvent,
    type Md2Mesh,
} from "@vitral/base";

/** An `AnimationListener` that asks for a frame on each tick. */
class RepaintAnimationListener extends AnimationListener {
    public constructor(private readonly repaintCallback: () => void) {
        super();
    }

    public override tick(_e: AnimationEvent): void {
        this.repaintCallback();
    }
}

/**
Plays the animations of an MD2 mesh: an `AnimationEventGenerator` drives an
`Md2AnimationListener`, which interpolates the frames, and asks for a frame
on each tick. It comes from the `DebuggerAnimationController` of
`java/testsuite/Jogl4Examples/MD2Example`, where the generator runs in a
thread; here `run()` arms the timer of the page.
*/
export class Md2ViewerAnimationController {
    private animator: AnimationEventGenerator | null = null;

    public start(md2Mesh: Md2Mesh, repaintCallback: () => void): void {
        if (this.animator !== null) {
            return;
        }
        const animator = new AnimationEventGenerator();
        animator.addAnimationListener(new Md2AnimationListener(md2Mesh));
        animator.addAnimationListener(new RepaintAnimationListener(repaintCallback));
        animator.run();
        this.animator = animator;
    }

    public stop(): void {
        this.animator?.stop();
        this.animator = null;
    }
}
