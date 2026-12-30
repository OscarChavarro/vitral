import { Component, ElementRef, computed, inject, input, linkedSignal } from "@angular/core";

export type FixedPane = "start" | "end";

const DIVIDER_WIDTH_PX = 5;
const KEYBOARD_STEP_PX = 16;

@Component({
    selector: "app-split-pane",
    templateUrl: "./split-pane.html",
    styleUrl: "./split-pane.sass",
})
export class SplitPane {
    readonly fixedPane = input<FixedPane>("start");
    readonly initialSize = input.required<number>();
    readonly minSize = input(80);
    readonly minOtherSize = input(80);
    readonly hiddenPane = input<FixedPane | null>(null);

    private readonly host = inject<ElementRef<HTMLElement>>(ElementRef);
    private drag: { pointerX: number; size: number } | null = null;

    protected readonly size = linkedSignal(() => this.initialSize());
    protected readonly startSize = computed(() =>
        this.fixedPane() === "start" && this.hiddenPane() === null ? this.size() : null,
    );
    protected readonly endSize = computed(() =>
        this.fixedPane() === "end" && this.hiddenPane() === null ? this.size() : null,
    );

    protected startDrag(event: PointerEvent): void {
        event.preventDefault();
        (event.target as HTMLElement).setPointerCapture(event.pointerId);
        this.drag = { pointerX: event.clientX, size: this.size() };
    }

    protected moveDrag(event: PointerEvent): void {
        if (this.drag === null) {
            return;
        }
        const delta = event.clientX - this.drag.pointerX;
        this.resize(this.drag.size + (this.fixedPane() === "start" ? delta : -delta));
    }

    protected endDrag(): void {
        this.drag = null;
    }

    protected onKeydown(event: KeyboardEvent): void {
        const direction = event.key === "ArrowLeft" ? -1 : event.key === "ArrowRight" ? 1 : 0;
        if (direction !== 0) {
            event.preventDefault();
            this.resize(this.size() + (this.fixedPane() === "start" ? direction : -direction) * KEYBOARD_STEP_PX);
        }
    }

    private resize(size: number): void {
        const available = this.host.nativeElement.clientWidth - DIVIDER_WIDTH_PX - this.minOtherSize();
        this.size.set(Math.round(Math.max(this.minSize(), Math.min(available, size))));
    }
}
