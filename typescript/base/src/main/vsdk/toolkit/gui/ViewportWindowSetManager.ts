//=   previous "ViewportOrganizer" class at SceneEditorApplication example).=

// Basic Java classes
import { ArrayList } from "../../../java/util/ArrayList.js";

// VitralSDK classes
import { VSDK } from "../common/VSDK.js";
import { Logger } from "../common/logging/Logger.js";
import { PresentationElement } from "./PresentationElement.js";
import type { ViewportWindow } from "./ViewportWindow.js";

const THIRD: number = 1.0 / 3.0;
const TWO_THIRDS: number = 2.0 / 3.0;

/**
Arrangements of two views: for each style, the start x, start y, size x and
size y of each view
*/
const LAYOUTS_2: readonly (readonly (readonly number[])[])[] = [
    [
        [0, 0, 0.5, 1],
        [0.5, 0, 0.5, 1],
    ],
    [
        [0, 0.5, 1, 0.5],
        [0, 0, 1, 0.5],
    ],
];

/** Arrangements of three views, as `LAYOUTS_2` */
const LAYOUTS_3: readonly (readonly (readonly number[])[])[] = [
    [
        [0, 0, 0.5, 0.5],
        [0, 0.5, 0.5, 0.5],
        [0.5, 0, 0.5, 1],
    ],
    [
        [0, 0, 0.5, 1],
        [0.5, 0, 0.5, 0.5],
        [0.5, 0.5, 0.5, 0.5],
    ],
    [
        [0, 0, 0.5, 0.5],
        [0.5, 0, 0.5, 0.5],
        [0, 0.5, 1, 0.5],
    ],
    [
        [0, 0, 1, 0.5],
        [0, 0.5, 0.5, 0.5],
        [0.5, 0.5, 0.5, 0.5],
    ],
    [
        [0, 0, THIRD, 1],
        [THIRD, 0, THIRD, 1],
        [TWO_THIRDS, 0, THIRD, 1],
    ],
    [
        [0, 0, 1, THIRD],
        [0, THIRD, 1, THIRD],
        [0, TWO_THIRDS, 1, THIRD],
    ],
];

/** Arrangements of four views, as `LAYOUTS_2` */
const LAYOUTS_4: readonly (readonly (readonly number[])[])[] = [
    [
        [0, 0, THIRD, THIRD],
        [THIRD, 0, TWO_THIRDS, 1],
        [0, TWO_THIRDS, THIRD, THIRD],
        [0, THIRD, THIRD, THIRD],
    ],
    [
        [0, 0, 0.5, 0.5],
        [0.5, 0, 0.5, 0.5],
        [0, 0.5, 0.5, 0.5],
        [0.5, 0.5, 0.5, 0.5],
    ],
    [
        [0, 0, 0.5, 1],
        [0.5, 0, 0.5, THIRD],
        [0.5, THIRD, 0.5, THIRD],
        [0.5, TWO_THIRDS, 0.5, THIRD],
    ],
    [
        [0, 0, THIRD, 0.5],
        [THIRD, 0, THIRD, 0.5],
        [TWO_THIRDS, 0, THIRD, 0.5],
        [0, 0.5, 1, 0.5],
    ],
    [
        [0, 0, 1, 0.5],
        [0, 0.5, THIRD, 0.5],
        [THIRD, 0.5, THIRD, 0.5],
        [TWO_THIRDS, 0.5, THIRD, 0.5],
    ],
];

const FULL: readonly number[] = [0, 0, 1, 1];

/**
Arranges a set of `ViewportWindow`s over a canvas, and tracks which of them
is selected.

The layout depends on the number of views (1 to 4) and on the view order
style, which chooses among the arrangements for that number: 2 for two
views, 6 for three and 5 for four (the style wraps around). In full
viewport mode only the selected view is active, covering the canvas.

Positions are fractions of the canvas, with y growing upwards; pointer
positions are pixels with y growing downwards.
*/
export class ViewportWindowSetManager extends PresentationElement {
    private selectedViewIndex: number;
    private globalViewportXSize: number;
    private globalViewportYSize: number;
    private viewOrderStyle: number;
    private fullViewport: boolean;
    /// OWN: elements are part of this object; released with it
    private readonly views: ArrayList<ViewportWindow>;

    public constructor() {
        super();
        this.globalViewportXSize = 0;
        this.globalViewportYSize = 0;
        this.fullViewport = false;
        this.viewOrderStyle = 0;
        this.selectedViewIndex = 0;
        this.views = new ArrayList<ViewportWindow>();
    }

    public getViews(): ArrayList<ViewportWindow> {
        return this.views;
    }

    public getViewOrderStyle(): number {
        return this.viewOrderStyle;
    }

    public setViewOrderStyle(o: number): void {
        this.viewOrderStyle = o;
    }

    public isFullViewportScreen(): boolean {
        return this.fullViewport;
    }

    public setFullViewportScreen(val: boolean): void {
        this.fullViewport = val;
    }

    public toogleFullViewportScreen(): void {
        this.fullViewport = !this.fullViewport;
    }

    public getSelectedViewIndex(): number {
        return this.selectedViewIndex;
    }

    public setSelectedViewIndex(i: number): void {
        this.selectedViewIndex = i;
    }

    public setGlobalViewportXSize(x: number): void {
        this.globalViewportXSize = x;
    }

    public setGlobalViewportYSize(y: number): void {
        this.globalViewportYSize = y;
    }

    public getGlobalViewportXSize(): number {
        return this.globalViewportXSize;
    }

    public getGlobalViewportYSize(): number {
        return this.globalViewportYSize;
    }

    /**
    Finds the active view under a pointer position.
    @param x horizontal pixel, from the left border of the canvas
    @param y vertical pixel, from the top border of the canvas
    @param changeSelection if true, the view found (the last one, when
    several overlap) becomes the selected one and the others are deselected
    @return the view under the position, or null if no active view is there
    */
    /// BORROW (return): view of `views` under the reference, or null; owned by this manager
    public getSelectedViewFromPointerPosition(x: number, y: number, changeSelection: boolean): ViewportWindow | null {
        /// BORROW: `viewRef`; valid in this function
        let theViewRef: ViewportWindow | null = null;
        const xpercent: number = x / this.getGlobalViewportXSize();
        const ypercent: number = 1 - y / this.getGlobalViewportYSize();

        for (let i = 0; i < this.views.size(); i++) {
            /// BORROW: element of `views`; valid in this function
            const viewRef: ViewportWindow = this.views.get(i);
            const under: boolean = viewRef.isActive() && viewRef.inside(xpercent, ypercent);
            if (under) {
                theViewRef = viewRef;
            }
            if (changeSelection) {
                viewRef.setSelected(under);
                if (under) {
                    this.setSelectedViewIndex(i);
                }
            }
        }
        return theViewRef;
    }

    /// BORROW: `viewRef`, `rectangleRef`: valid during the call
    private static place(viewRef: ViewportWindow, rectangleRef: readonly number[]): void {
        viewRef.setActive(true);
        viewRef.setViewportStartXPercent(rectangleRef[0]!);
        viewRef.setViewportStartYPercent(rectangleRef[1]!);
        viewRef.setViewportSizeXPercent(rectangleRef[2]!);
        viewRef.setViewportSizeYPercent(rectangleRef[3]!);
    }

    /// BORROW: `layoutsRef`: valid during the call
    private static placeAll(
        views: ArrayList<ViewportWindow>,
        layoutsRef: readonly (readonly (readonly number[])[])[],
        style: number,
    ): void {
        // Java's Math.floorMod
        const layout = layoutsRef[((style % layoutsRef.length) + layoutsRef.length) % layoutsRef.length]!;
        for (let i = 0; i < layout.length; i++) {
            ViewportWindowSetManager.place(views.get(i), layout[i]!);
        }
    }

    /**
    Leaves selected only the first selected view, or the first view if none
    is.
    @return the index of the selected view
    */
    private static keepOneSelected(views: ArrayList<ViewportWindow>): number {
        let selected = -1;
        for (let i = 0; i < views.size(); i++) {
            /// BORROW: element of `views`; valid in this function
            const viewRef: ViewportWindow = views.get(i);
            if (selected < 0 && viewRef.getSelected()) {
                selected = i;
            } else {
                viewRef.setSelected(false);
            }
        }
        if (selected < 0 && !views.isEmpty()) {
            views.get(0).setSelected(true);
            selected = 0;
        }
        return Math.max(selected, 0);
    }

    private static doLayout(views: ArrayList<ViewportWindow>, selectedForFullScreen: number, style: number): number {
        if (selectedForFullScreen >= 0 && selectedForFullScreen < views.size()) {
            for (let i = 0; i < views.size(); i++) {
                /// BORROW: element of `views`; valid in this function
                const viewRef: ViewportWindow = views.get(i);
                const full: boolean = i === selectedForFullScreen;
                viewRef.setActive(full);
                viewRef.setSelected(full);
                if (full) {
                    ViewportWindowSetManager.place(viewRef, FULL);
                }
            }
            return selectedForFullScreen;
        }

        const selected: number = ViewportWindowSetManager.keepOneSelected(views);
        switch (views.size()) {
            case 0:
                Logger.reportMessage(null, VSDK.WARNING, "ViewportWindowSetManager.updateLayout", "No views to order.");
                break;
            case 1:
                ViewportWindowSetManager.place(views.get(0), FULL);
                break;
            case 2:
                ViewportWindowSetManager.placeAll(views, LAYOUTS_2, style);
                break;
            case 3:
                ViewportWindowSetManager.placeAll(views, LAYOUTS_3, style);
                break;
            case 4:
                ViewportWindowSetManager.placeAll(views, LAYOUTS_4, style);
                break;
            default:
                Logger.reportMessage(
                    null,
                    VSDK.WARNING,
                    "ViewportWindowSetManager.updateLayout",
                    "No layout for " + views.size() + " views, the first one covers the canvas.",
                );
                ViewportWindowSetManager.place(views.get(0), FULL);
                break;
        }
        return selected;
    }

    /**
    Arranges the views for their number and the view order style, or only
    the selected one in full viewport mode, and updates the selected view
    index.
    */
    public updateLayout(): void {
        this.setSelectedViewIndex(
            ViewportWindowSetManager.doLayout(
                this.views,
                this.fullViewport ? this.selectedViewIndex : -1,
                this.viewOrderStyle,
            ),
        );
    }

    /**
    @return the number of active views
    */
    public countActiveViews(): number {
        let n = 0;
        for (let i = 0; i < this.views.size(); i++) {
            if (this.views.get(i).isActive()) {
                n++;
            }
        }
        return n;
    }
}
