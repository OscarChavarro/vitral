import { Gizmo2DDrawList, KeyEvent, PianoRollPainter, type PianoRollController } from "@vitral/base";
import { HtmlGizmo2DDrawListRenderer } from "../../../render/html/HtmlGizmo2DDrawListRenderer.js";
import { WebSystem } from "../../WebSystem.js";

/**
A `PianoRoll` in a page: a 2D canvas that covers an element, gives its events to the `PianoRollController` and draws what
`PianoRollPainter` says, in pixels of the page, when the roll changes and while the music plays. What the roll shows and
what the events do is decided in `@vitral/base`.
*/
export class HtmlPianoRollView {
    /** The distance of a wheel event that is a click of the wheel; the shorter ones of a touchpad add up to it. */
    private static readonly WHEEL_CLICK = 50;

    private readonly canvas = document.createElement("canvas");
    private readonly controller: PianoRollController;
    private readonly resizeObserver: ResizeObserver;
    private animationFrame: number | null = null;
    private wheelDistance = 0;

    /**
    @param host the element that the canvas covers, whose position is not `static`
    */
    public constructor(host: HTMLElement, controller: PianoRollController) {
        this.controller = controller;
        const canvas = this.canvas;
        canvas.tabIndex = 0;
        canvas.setAttribute("aria-label", "Piano roll of " + controller.getRoll().getTitle());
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
        canvas.addEventListener("wheel", (e) => this.onWheel(e), { passive: false });
        canvas.addEventListener("keydown", (e) => this.onKeyDown(e));
        this.resizeObserver = new ResizeObserver(() => this.paint());
        this.resizeObserver.observe(canvas);
    }

    public getCanvas(): HTMLCanvasElement {
        return this.canvas;
    }

    /** Asks for a frame; while the music plays, the frames go on. */
    public draw(): void {
        this.animationFrame ??= requestAnimationFrame(() => {
            this.animationFrame = null;
            this.paint();
            if (this.controller.isAnimated()) {
                this.draw();
            }
        });
    }

    /** Removes the canvas and stops the music. */
    public dispose(): void {
        if (this.animationFrame !== null) {
            cancelAnimationFrame(this.animationFrame);
            this.animationFrame = null;
        }
        this.resizeObserver.disconnect();
        this.canvas.remove();
        this.controller.dispose();
    }

    private drawIf(changed: boolean): void {
        if (changed) {
            this.draw();
        }
    }

    private onWheel(event: WheelEvent): void {
        event.preventDefault();
        const wheelEvent = WebSystem.toVitralWheelEvent(event, this.canvas);
        if (Math.abs(event.deltaX) > Math.abs(event.deltaY)) {
            this.drawIf(this.controller.processSidewaysWheel(wheelEvent.getY(), event.deltaX));
            return;
        }
        this.wheelDistance +=
            event.deltaMode === WheelEvent.DOM_DELTA_PIXEL
                ? event.deltaY
                : HtmlPianoRollView.WHEEL_CLICK * wheelEvent.getClicks();
        if (Math.abs(this.wheelDistance) >= HtmlPianoRollView.WHEEL_CLICK) {
            this.wheelDistance = 0;
            this.drawIf(this.controller.processMouseWheelEvent(wheelEvent));
        }
    }

    private onKeyDown(event: KeyboardEvent): void {
        const keyEvent = WebSystem.toVitralKeyEvent(event);
        if (event.ctrlKey || event.metaKey || keyEvent.keycode === KeyEvent.KEY_ESC) {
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
        const roll = this.controller.getRoll();
        roll.reshape(canvas.clientWidth, canvas.clientHeight);
        this.controller.update();
        const list = new Gizmo2DDrawList();
        PianoRollPainter.paint(list, roll, HtmlGizmo2DDrawListRenderer.TEXT_MEASURER);
        HtmlGizmo2DDrawListRenderer.draw(g, list, 0, 0);
    }
}
