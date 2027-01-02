import {
    Component,
    DestroyRef,
    ElementRef,
    afterNextRender,
    computed,
    effect,
    inject,
    input,
    signal,
    viewChild,
} from "@angular/core";
import { BinaryTreeLayout, BinaryTreePainter, ColorRgb, Gizmo2DDrawList } from "@vitral/base";
import { WebGLGizmo2DDrawListRenderer, WebSystem } from "@vitral/webgl";
import type { CellView, TreeElement } from "../../interiors/CellView";

/** The tree of a divided space: the front of each plane is at the right of its node. A click selects a node or a cell */
@Component({
    selector: "app-cell-tree",
    templateUrl: "./cell-tree.html",
    styleUrl: "./cell-tree.sass",
})
export class CellTree {
    private static readonly SELECTED = new ColorRgb(0.95, 0.6, 0.0);
    private static readonly BACKGROUND = [0.985, 0.988, 0.992] as const;
    private static readonly CLICK_TOLERANCE = 4;
    private static readonly MARGIN = 16;
    private static readonly LARGEST_SCALE = 3;
    private static readonly SMALLEST_SCALE = 0.01;
    private static readonly ZOOM_BY_WHEEL = 0.0015;
    /** The scale that lets the numbers be read, for what was selected in other place */
    private static readonly READABLE_SCALE = 0.8;

    readonly cells = input.required<CellView>();
    /** Changes when the cells do, because they are not signals */
    readonly revision = input.required<number>();

    private readonly destroyed = inject(DestroyRef);
    private readonly canvas = viewChild.required<ElementRef<HTMLCanvasElement>>("canvas");
    private readonly renderer = new WebGLGizmo2DDrawListRenderer({
        createLabelImage: (text: string, color: ColorRgb, fontSize: number) =>
            WebSystem.calculateLabelImage(text, color, fontSize),
    });
    private readonly list = new Gizmo2DDrawList();
    private gl: WebGL2RenderingContext | null = null;
    private layout: BinaryTreeLayout | null = null;
    private selected: TreeElement | null = null;
    private centerX = 0;
    private centerY = 0;
    private scale = 1;
    private isFitNeeded = true;
    private isDrawAsked = false;
    private isDrawing = false;
    private isDisposed = false;
    private press: { x: number; y: number; centerX: number; centerY: number; isMoved: boolean } | null = null;

    protected readonly error = signal<string | null>(null);
    protected readonly title = signal("");
    protected readonly summary = computed(() => (this.revision() >= 0 ? this.cells().getSummary() : ""));

    constructor() {
        afterNextRender(() => {
            const canvas = this.canvas().nativeElement;
            this.gl = canvas.getContext("webgl2", { antialias: true });
            if (this.gl === null) {
                this.error.set("The tree needs WebGL2");
                return;
            }
            const observer = new ResizeObserver(() => this.askDraw());
            observer.observe(canvas);
            this.destroyed.onDestroy(() => observer.disconnect());
            this.askDraw();
        });
        effect(() => {
            this.revision();
            this.follow(this.cells());
        });
        this.destroyed.onDestroy(() => {
            this.isDisposed = true;
            if (this.gl !== null) {
                this.renderer.disposeGlResources(this.gl);
                // A page has few contexts, and this one is made each time that the cells are shown
                this.gl.getExtension("WEBGL_lose_context")?.loseContext();
            }
        });
    }

    protected fit(): void {
        this.isFitNeeded = true;
        this.askDraw();
    }

    protected onPointerDown(event: PointerEvent): void {
        this.canvas().nativeElement.setPointerCapture(event.pointerId);
        const { clientX, clientY } = event;
        this.press = { x: clientX, y: clientY, centerX: this.centerX, centerY: this.centerY, isMoved: false };
    }

    protected onPointerMove(event: PointerEvent): void {
        const { press } = this;
        if (press === null) {
            const element = this.pick(event);
            this.title.set(element === null ? "" : this.cells().describe(element));
            return;
        }
        const [x, y] = [event.clientX - press.x, event.clientY - press.y];
        press.isMoved ||= Math.hypot(x, y) > CellTree.CLICK_TOLERANCE;
        if (press.isMoved) {
            this.centerX = press.centerX - (x * window.devicePixelRatio) / this.scale;
            this.centerY = press.centerY - (y * window.devicePixelRatio) / this.scale;
            this.askDraw();
        }
    }

    protected onPointerUp(event: PointerEvent): void {
        const { press } = this;
        this.press = null;
        if (press !== null && !press.isMoved) {
            this.choose(this.pick(event));
        }
    }

    protected onPointerCancel(): void {
        this.press = null;
    }

    protected onWheel(event: WheelEvent): void {
        event.preventDefault();
        const before = this.pointOf(event);
        const ratio = window.devicePixelRatio;
        const scale = this.scale * Math.exp(-event.deltaY * CellTree.ZOOM_BY_WHEEL);
        this.scale = Math.min(CellTree.LARGEST_SCALE * ratio, Math.max(CellTree.SMALLEST_SCALE, scale));
        const after = this.pointOf(event);
        this.centerX += before[0] - after[0];
        this.centerY += before[1] - after[1];
        this.askDraw();
    }

    /** Up goes to the node above, and left and right to the two sides of a node */
    protected onKeyDown(event: KeyboardEvent): void {
        const { layout } = this;
        if (layout === null || !["ArrowUp", "ArrowLeft", "ArrowRight"].includes(event.key)) {
            return;
        }
        event.preventDefault();
        event.stopPropagation();
        const box = this.selected === null ? BinaryTreeLayout.NO_BOX : CellTree.boxOf(layout, this.selected);
        const next =
            box === BinaryTreeLayout.NO_BOX
                ? 0
                : event.key === "ArrowUp"
                  ? layout.getParent(box)
                  : layout.isLeaf(box)
                    ? BinaryTreeLayout.NO_BOX
                    : layout.getChildBox(box, event.key === "ArrowRight" ? 0 : 1);
        if (next !== BinaryTreeLayout.NO_BOX) {
            this.cells().select(CellTree.elementOf(layout, next));
        }
    }

    /** Shows what is selected now, here or over the building */
    private follow(cells: CellView): void {
        const layout = cells.getLayout();
        const selected = cells.getSelected();
        if (layout !== this.layout) {
            this.layout = layout;
            this.isFitNeeded = true;
        }
        if (selected !== this.selected) {
            this.selected = selected;
            if (selected !== null && layout !== null) {
                this.reveal(layout, CellTree.boxOf(layout, selected));
            }
        }
        this.askDraw();
    }

    private choose(element: TreeElement | null): void {
        const isSame = element?.isLeaf === this.selected?.isLeaf && element?.index === this.selected?.index;
        // What was clicked is seen already
        this.selected = isSame ? null : element;
        this.cells().select(this.selected);
    }

    /** Moves the view only when the box is out of it, or is too small */
    private reveal(layout: BinaryTreeLayout, box: number): void {
        const [width, height] = this.sizeOf();
        const isSeen =
            Math.abs(layout.getX(box) - this.centerX) * this.scale < width / 2 - CellTree.MARGIN &&
            Math.abs(layout.getY(box) - this.centerY) * this.scale < height / 2 - CellTree.MARGIN;
        const readable = CellTree.READABLE_SCALE * window.devicePixelRatio;
        if (this.isFitNeeded || !isSeen || this.scale < readable) {
            this.isFitNeeded = false;
            this.scale = Math.max(this.scale, readable);
            this.centerX = layout.getX(box);
            this.centerY = layout.getY(box);
        }
    }

    private pick(event: MouseEvent): TreeElement | null {
        const [x, y] = this.pointOf(event);
        const box = this.layout?.pickBox(x, y) ?? BinaryTreeLayout.NO_BOX;
        return box === BinaryTreeLayout.NO_BOX ? null : CellTree.elementOf(this.layout!, box);
    }

    /** The point of the drawing under the pointer */
    private pointOf(event: MouseEvent): number[] {
        const box = this.canvas().nativeElement.getBoundingClientRect();
        const ratio = window.devicePixelRatio;
        const [x, y] = [(event.clientX - box.left) * ratio, (event.clientY - box.top) * ratio];
        const [width, height] = this.sizeOf();
        return BinaryTreePainter.toDrawing(x, y, this.centerX, this.centerY, this.scale, width, height);
    }

    private sizeOf(): readonly [number, number] {
        const { clientWidth, clientHeight } = this.canvas().nativeElement;
        const ratio = window.devicePixelRatio;
        return [Math.max(1, Math.round(clientWidth * ratio)), Math.max(1, Math.round(clientHeight * ratio))];
    }

    private askDraw(): void {
        if (!this.isDrawAsked) {
            this.isDrawAsked = true;
            requestAnimationFrame(() => void this.draw());
        }
    }

    private async draw(): Promise<void> {
        const { gl } = this;
        // One that is asked while other is made is for its end
        if (gl === null || this.isDisposed || this.isDrawing) {
            return;
        }
        this.isDrawing = true;
        this.isDrawAsked = false;
        try {
            await this.paint(gl);
        } catch (error) {
            if (!this.isDisposed) {
                this.error.set(error instanceof Error ? error.message : String(error));
            }
        }
        this.isDrawing = false;
        if (this.isDrawAsked) {
            requestAnimationFrame(() => void this.draw());
        }
    }

    private async paint(gl: WebGL2RenderingContext): Promise<void> {
        const canvas = this.canvas().nativeElement;
        const [width, height] = this.sizeOf();
        if (canvas.width !== width || canvas.height !== height) {
            canvas.width = width;
            canvas.height = height;
        }
        gl.viewport(0, 0, width, height);
        gl.clearColor(...CellTree.BACKGROUND, 1);
        gl.clear(gl.COLOR_BUFFER_BIT);
        const { layout, list, selected } = this;
        if (layout === null) {
            return;
        }
        if (this.isFitNeeded && canvas.clientWidth > 0) {
            this.fitTo(layout, width, height);
        }
        list.clear();
        const marks: (ColorRgb | null)[] = [];
        if (selected !== null) {
            marks.length = selected.index;
            marks.fill(null);
            marks.push(CellTree.SELECTED);
        }
        const [nodes, leaves] = selected?.isLeaf === true ? [null, marks] : [marks, null];
        const { centerX, centerY, scale } = this;
        BinaryTreePainter.paintTree(list, layout, nodes, leaves, centerX, centerY, scale, width, height);
        await this.renderer.draw(gl, list, 0, 0, width, height, width, height);
    }

    private fitTo(layout: BinaryTreeLayout, width: number, height: number): void {
        const [lowestX, lowestY, highestX, highestY] = layout.calculateBounds();
        const margin = 2 * CellTree.MARGIN * window.devicePixelRatio;
        const scale = Math.min(
            (width - margin) / Math.max(1, highestX - lowestX),
            (height - margin) / Math.max(1, highestY - lowestY),
        );
        this.scale = Math.min(window.devicePixelRatio, Math.max(CellTree.SMALLEST_SCALE, scale));
        this.centerX = (lowestX + highestX) / 2;
        this.centerY = (lowestY + highestY) / 2;
        this.isFitNeeded = false;
    }

    private static boxOf(layout: BinaryTreeLayout, { isLeaf, index }: TreeElement): number {
        return isLeaf ? layout.getBoxOfLeaf(index) : layout.getBoxOfNode(index);
    }

    private static elementOf(layout: BinaryTreeLayout, box: number): TreeElement {
        return { isLeaf: layout.isLeaf(box), index: layout.getElement(box) };
    }
}
