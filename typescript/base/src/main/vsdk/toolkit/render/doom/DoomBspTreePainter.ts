import { ColorRgb } from "../../common/color/ColorRgb.js";
import { DoomBspNode } from "../../environment/geometry/doom/DoomBspNode.js";
import { Gizmo2DDrawList } from "../gizmo/Gizmo2DDrawList.js";
import { DoomBspNodePainter } from "./DoomBspNodePainter.js";
import type { DoomBspTreeLayout } from "./DoomBspTreeLayout.js";

/**
Port of `vsdk.toolkit.render.doom.DoomBspTreePainter`.

Presents the BSP of a map of the Doom engine as a binary tree (the drawing of
DoomBspTreeLayout) in a view of pixels: the arcs from each node to its two
children as gray lines, and each box filled with its color, framed in dark
gray, with the index of its node (`12`) or of its sub sector (`s12`) in
black. The boxes of the selected nodes and of the selected leaves have a
thick frame of the color of their selection.

The view shows the drawing at a scale (pixels by unit of the drawing) with a
point of the drawing at its center; what is out of the view is left out, and
the indexes are left out when their font would be smaller than
MINIMUM_FONT_SIZE pixels.

The backends that draw the list are those of Gizmo2DDrawList
(`WebGLGizmo2DDrawListRenderer`...).
*/
export class DoomBspTreePainter {
    /** The size of the font of the indexes of the nodes and of the leaves, in units of the drawing */
    public static readonly NODE_FONT_SIZE = 13.0;
    public static readonly LEAF_FONT_SIZE = 10.0;
    public static readonly MINIMUM_FONT_SIZE = 7;
    /** The thickness of the frame of a selected node, in pixels */
    public static readonly SELECTION_WIDTH = 4.0;
    private static readonly ARC_COLOR = new ColorRgb(0.55, 0.57, 0.6);
    private static readonly FRAME_COLOR = new ColorRgb(0.25, 0.27, 0.3);
    private static readonly TEXT_COLOR = new ColorRgb(0.0, 0.0, 0.0);

    private constructor() {}

    /**
    @param outRef list that receives the drawing, in pixels of the view from its upper left corner
    @param selectionsRef the color of the selection of each node (by its index among the nodes of the map), or null for a
    node that is not selected; the array may be shorter than the nodes
    @param leafSelectionsRef the same for the leaves (by their index among the sub sectors of the map), or null for none
    @param centerX the point of the drawing at the center of the view
    @param scale pixels by unit of the drawing
    */
    /// BORROW: `outRef`, `selectionsRef`, `leafSelectionsRef`: valid during the call
    public static paintTree(
        outRef: Gizmo2DDrawList,
        layout: DoomBspTreeLayout,
        selectionsRef: readonly (ColorRgb | null)[] | null,
        leafSelectionsRef: readonly (ColorRgb | null)[] | null,
        centerX: number,
        centerY: number,
        scale: number,
        viewWidth: number,
        viewHeight: number,
    ): void {
        const view = new DoomBspTreePainterView(centerX, centerY, scale, viewWidth, viewHeight);
        for (let box = 1; box < layout.getNumberOfBoxes(); box++) {
            const parent = layout.getParent(box);
            const x0 = view.x(layout.getX(parent));
            const y0 = view.y(layout.getY(parent) + layout.getHeight(parent) / 2.0);
            const x1 = view.x(layout.getX(box));
            const y1 = view.y(layout.getY(box) - layout.getHeight(box) / 2.0);
            if (view.sees(Math.min(x0, x1), Math.min(y0, y1), Math.max(x0, x1), Math.max(y0, y1))) {
                outRef.addOverlayLine(x0, y0, x1, y1, DoomBspTreePainter.ARC_COLOR, 1.0);
            }
        }
        for (let box = 0; box < layout.getNumberOfBoxes(); box++) {
            DoomBspTreePainter.paintBox(
                outRef,
                layout,
                box,
                DoomBspTreePainter.selectionOf(layout, box, layout.isLeaf(box) ? leafSelectionsRef : selectionsRef),
                view,
            );
        }
    }

    /**
    The point of the drawing under a pixel of the view: [x, y]
    */
    public static toDrawing(
        pixelX: number,
        pixelY: number,
        centerX: number,
        centerY: number,
        scale: number,
        viewWidth: number,
        viewHeight: number,
    ): number[] {
        return [centerX + (pixelX - viewWidth / 2.0) / scale, centerY + (pixelY - viewHeight / 2.0) / scale];
    }

    /// BORROW: `selectionsRef`: valid during the call
    private static selectionOf(
        layout: DoomBspTreeLayout,
        box: number,
        selectionsRef: readonly (ColorRgb | null)[] | null,
    ): ColorRgb | null {
        if (selectionsRef === null || layout.getElement(box) >= selectionsRef.length) {
            return null;
        }
        return selectionsRef[layout.getElement(box)] ?? null;
    }

    /// BORROW: `outRef`: valid during the call
    private static paintBox(
        outRef: Gizmo2DDrawList,
        layout: DoomBspTreeLayout,
        box: number,
        selection: ColorRgb | null,
        view: DoomBspTreePainterView,
    ): void {
        const self = DoomBspTreePainter;
        const width = layout.getWidth(box) * view.getScale();
        const height = layout.getHeight(box) * view.getScale();
        const left = view.x(layout.getX(box)) - width / 2.0;
        const top = view.y(layout.getY(box)) - height / 2.0;
        const border = selection === null ? 1.0 : self.SELECTION_WIDTH;
        if (!view.sees(left - border, top - border, left + width + border, top + height + border)) {
            return;
        }
        outRef.addOverlayRectangle(
            left - border,
            top - border,
            width + 2.0 * border,
            height + 2.0 * border,
            selection ?? self.FRAME_COLOR,
        );
        outRef.addOverlayRectangle(left, top, width, height, layout.getColor(box));
        const fontSize = Math.round((layout.isLeaf(box) ? self.LEAF_FONT_SIZE : self.NODE_FONT_SIZE) * view.getScale());
        if (fontSize >= self.MINIMUM_FONT_SIZE) {
            const text = DoomBspNodePainter.getChildName(
                layout.isLeaf(box) ? layout.getElement(box) | DoomBspNode.LEAF_FLAG : layout.getElement(box),
            );
            outRef.addOverlayLabel(
                left + width / 2.0,
                top + height / 2.0,
                text,
                self.TEXT_COLOR,
                fontSize,
                Gizmo2DDrawList.Alignment.CENTER,
            );
        }
    }
}

/**
The place of the drawing in the view
*/
class DoomBspTreePainterView {
    public constructor(
        private readonly centerX: number,
        private readonly centerY: number,
        private readonly scale: number,
        private readonly width: number,
        private readonly height: number,
    ) {}

    public getScale(): number {
        return this.scale;
    }

    public x(drawingX: number): number {
        return (drawingX - this.centerX) * this.scale + this.width / 2.0;
    }

    public y(drawingY: number): number {
        return (drawingY - this.centerY) * this.scale + this.height / 2.0;
    }

    public sees(left: number, top: number, right: number, bottom: number): boolean {
        return right >= 0.0 && bottom >= 0.0 && left <= this.width && top <= this.height;
    }
}
