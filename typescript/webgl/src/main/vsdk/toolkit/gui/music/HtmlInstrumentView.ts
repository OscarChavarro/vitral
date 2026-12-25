import { Gizmo2DDrawList, type InputGizmo2DPainter, type InstrumentViewController, KeyEvent } from "@vitral/base";
import { HtmlGizmo2DDrawListRenderer } from "../../render/html/HtmlGizmo2DDrawListRenderer.js";
import { WebSystem } from "../WebSystem.js";

/**
An `InstrumentView` in a page: a 2D canvas that covers an element, gives its events to the `InstrumentViewController`
and draws what the painter of the view says, in pixels of the page, when the view changes and while a note is heard.
What the view shows and what the events do is decided in `@vitral/base`.
*/
export class HtmlInstrumentView {
    private readonly canvas = document.createElement("canvas");
    private readonly controller: InstrumentViewController;
    private readonly resizeObserver: ResizeObserver;
    private readonly releaseKeys = () => this.drawIf(this.controller.releaseKeys());
    private animationFrame: number | null = null;

    /**
    @param host the element that the canvas covers, whose position is not `static`
    @param paintView adds what the view of the controller shows to a list
    @param label says what the canvas is
    */
    public constructor(
        host: HTMLElement,
        controller: InstrumentViewController,
        private readonly paintView: (list: Gizmo2DDrawList, measurer: InputGizmo2DPainter.TextMeasurer) => void,
        label: string,
    ) {
        this.controller = controller;
        const canvas = this.canvas;
        canvas.tabIndex = 0;
        canvas.setAttribute("aria-label", label);
        canvas.style.cssText =
            "position:absolute;inset:0;width:100%;height:100%;display:block;outline:none;touch-action:none";
        host.appendChild(canvas);
        canvas.addEventListener("pointerdown", (e) => {
            canvas.focus({ preventScroll: true });
            canvas.setPointerCapture(e.pointerId);
            this.drawIf(controller.processMousePressedEvent(WebSystem.toVitralMouseEvent(e, canvas)));
        });
        canvas.addEventListener("pointermove", (e) => {
            const event = WebSystem.toVitralMouseEvent(e, canvas);
            this.drawIf(
                e.buttons !== 0 ? controller.processMouseDraggedEvent(event) : controller.processMouseMovedEvent(event),
            );
        });
        canvas.addEventListener("pointerup", (e) =>
            this.drawIf(controller.processMouseReleasedEvent(WebSystem.toVitralMouseEvent(e, canvas))),
        );
        canvas.addEventListener("pointercancel", this.releaseKeys);
        canvas.addEventListener(
            "wheel",
            (e) => {
                e.preventDefault();
                this.drawIf(controller.processMouseWheelEvent(WebSystem.toVitralWheelEvent(e, canvas)));
            },
            { passive: false },
        );
        canvas.addEventListener("keydown", (e) => this.onKeyDown(e));
        canvas.addEventListener("keyup", (e) =>
            this.drawIf(controller.processKeyReleasedEvent(WebSystem.toVitralKeyEvent(e))),
        );
        // The release of a key that is pressed does not come when the keyboard goes to another element or program
        canvas.addEventListener("blur", this.releaseKeys);
        this.resizeObserver = new ResizeObserver(() => this.paint());
        this.resizeObserver.observe(canvas);
    }

    public getCanvas(): HTMLCanvasElement {
        return this.canvas;
    }

    /** Asks for a frame; while a note is heard, the frames go on. */
    public draw(): void {
        this.animationFrame ??= requestAnimationFrame(() => {
            this.animationFrame = null;
            this.paint();
            if (this.controller.isAnimated()) {
                this.draw();
            }
        });
    }

    /** Removes the canvas and stops the sound. */
    public dispose(): void {
        if (this.animationFrame !== null) {
            cancelAnimationFrame(this.animationFrame);
            this.animationFrame = null;
        }
        this.resizeObserver.disconnect();
        this.canvas.removeEventListener("blur", this.releaseKeys);
        this.canvas.remove();
        this.controller.dispose();
    }

    private drawIf(changed: boolean): void {
        if (changed) {
            this.draw();
        }
    }

    private onKeyDown(event: KeyboardEvent): void {
        const keyEvent = WebSystem.toVitralKeyEvent(event);
        if (event.ctrlKey || event.metaKey || event.altKey || keyEvent.getKeycode() === KeyEvent.KEY_ESC) {
            return;
        }
        if (this.controller.processKeyPressedEvent(keyEvent)) {
            event.preventDefault();
            this.draw();
        }
    }

    private paint(): void {
        const canvas = this.canvas;
        const g = canvas.getContext("2d");
        if (g === null || canvas.clientWidth === 0 || canvas.clientHeight === 0) {
            return;
        }
        const width = Math.floor(canvas.clientWidth * window.devicePixelRatio);
        const height = Math.floor(canvas.clientHeight * window.devicePixelRatio);
        if (canvas.width !== width || canvas.height !== height) {
            canvas.width = width;
            canvas.height = height;
        }
        g.setTransform(window.devicePixelRatio, 0, 0, window.devicePixelRatio, 0, 0);
        this.controller.getView().reshape(canvas.clientWidth, canvas.clientHeight);
        this.controller.update(performance.now() / 1000.0);
        const list = new Gizmo2DDrawList();
        this.paintView(list, HtmlGizmo2DDrawListRenderer.TEXT_MEASURER);
        HtmlGizmo2DDrawListRenderer.draw(g, list, 0, 0);
    }
}
