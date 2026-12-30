import { ArrayList } from "../../../../java/util/ArrayList.js";
import { ColorRgb } from "../../common/color/ColorRgb.js";
import type { Bounds2Di } from "../../mathCore/linealAlgebra/Bounds2Di.js";
import { Vector2Dd } from "../../mathCore/linealAlgebra/Vector2Dd.js";
import type { Vector2Di } from "../../mathCore/linealAlgebra/Vector2Di.js";
import { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import { Camera } from "../../environment/camera/Camera.js";
import { CameraRaySampler } from "../../environment/camera/CameraRaySampler.js";
import { DoomBspNode } from "../../environment/geometry/doom/DoomBspNode.js";
import type { DoomBspPartitionLine } from "../../environment/geometry/doom/DoomBspPartitionLine.js";
import { Gizmo2DDrawList } from "../gizmo/Gizmo2DDrawList.js";
import type { Gizmo3DDrawList } from "../gizmo/Gizmo3DDrawList.js";

/**
Port of `vsdk.toolkit.render.doom.DoomBspNodePainter`.

Presents a node of the BSP of a map of the Doom engine (DoomBspNode) as a
figure of the XY plane at a height of the map:

- a frame around each of the boxes of its children (`rightBounds` and
  `leftBounds`), with its side and its child inside its upper left corner
  (`right: 258`, `left: s59`, named as getChildName names them),
  of the color of the box of that child in the drawing of the tree
  (DoomBspTreeLayout.getChildColor), or yellow without it;
- its partition line in cyan, clipped to a window (DoomBspPartitionLine);
- a magenta arrow from `partitionOrigin` to `partitionOrigin +
  partitionDirection`, with a flat triangular head;
- a magenta square at `partitionOrigin`, with the number of the node beside it
  in white, followed by `(root)` for the root of the tree.

Every part is made of triangles of the plane z = height, as wide in pixels at
any distance as its constant says, and they are added in that order, so that
a backend that draws them without the depth test, in their order, puts each
one over the ones before it.

The backends that draw the lists are the `DoomBspNodeRenderer`s of each
adapter (`WebGLDoomBspNodeRenderer`...).
*/
export class DoomBspNodePainter {
    /** The side of the square of the origin, in pixels */
    public static readonly ORIGIN_SIZE = 14.0;
    /** The thickness of the arrow, of the partition line and of the frames, in pixels */
    public static readonly ARROW_WIDTH = 4.0;
    public static readonly PARTITION_WIDTH = 2.0;
    public static readonly FRAME_WIDTH = 2.0;
    /** The length and the width of the head of the arrow, in pixels */
    public static readonly HEAD_LENGTH = 28.0;
    public static readonly HEAD_WIDTH = 20.0;
    /** The longest head, as a part of the length of the arrow, so that a short arrow keeps a shaft */
    public static readonly HEAD_PROPORTION = 0.5;
    public static readonly FONT_SIZE = 22;
    /** The distance from the square to the number of the node, and from a corner of a frame to its word, in pixels */
    public static readonly LABEL_GAP = 8.0;
    private static readonly YELLOW = new ColorRgb(1.0, 1.0, 0.0);
    private static readonly CYAN = new ColorRgb(0.0, 1.0, 1.0);
    private static readonly MAGENTA = new ColorRgb(1.0, 0.0, 1.0);
    private static readonly WHITE = new ColorRgb(1.0, 1.0, 1.0);

    private constructor() {}

    /**
    Adds the frames, the partition line, the arrow and the square of a node, in that order.
    @param outRef list that receives the triangles, in map units
    @param partitionRef the part of the partition line to draw, or null for none
    @param height the height of the plane of the figure, in map units
    @param cameraRef the camera that shows the map, with its vectors updated
    @param rightColor the color of the frame of the right child, or null for yellow
    @param leftColor the color of the frame of the left child, or null for yellow
    */
    /// BORROW: `outRef`, `partitionRef`, `cameraRef`: valid during the call
    public static paintNode(
        outRef: Gizmo3DDrawList,
        node: DoomBspNode,
        partitionRef: DoomBspPartitionLine | null,
        height: number,
        cameraRef: Camera,
        rightColor: ColorRgb | null,
        leftColor: ColorRgb | null,
    ): void {
        const self = DoomBspNodePainter;
        const view = new CameraRaySampler(cameraRef);
        const near = cameraRef.getNearPlaneDistance();
        const triangles = new ArrayList<Vector3Dd>();

        self.addFrame(triangles, node.getRightBounds(), height, view, near);
        self.addAll(outRef, triangles, self.orYellow(rightColor));
        self.addFrame(triangles, node.getLeftBounds(), height, view, near);
        self.addAll(outRef, triangles, self.orYellow(leftColor));

        if (partitionRef !== null) {
            self.addBand(
                triangles,
                partitionRef.getStart(),
                partitionRef.getEnd(),
                height,
                self.PARTITION_WIDTH,
                false,
                view,
                near,
            );
            self.addAll(outRef, triangles, self.CYAN);
        }

        self.addArrow(triangles, node, height, view, near);
        const origin = self.toPoint(node.getPartitionOrigin());
        const half = (self.ORIGIN_SIZE / 2.0) * self.unitsPerPixel(origin, height, view, near);
        self.addQuadrilateral(
            triangles,
            height,
            new Vector2Dd(origin.x() - half, origin.y() - half),
            new Vector2Dd(origin.x() + half, origin.y() - half),
            new Vector2Dd(origin.x() + half, origin.y() + half),
            new Vector2Dd(origin.x() - half, origin.y() + half),
        );
        self.addAll(outRef, triangles, self.MAGENTA);
    }

    /**
    Adds the number of the node beside its square and the words of its frames, or nothing for what is out of the view.
    @param outRef list that receives the labels, in pixels of the viewport from its upper left corner
    @param index the index of the node among the nodes of its map
    @param root whether the node is the root of the tree of its map (DoomBspTree)
    @param height the height of the plane of the figure, in map units
    @param cameraRef the camera that shows the map, with its vectors updated
    @param rightColor the color of the word of the right child, or null for yellow
    @param leftColor the color of the word of the left child, or null for yellow
    */
    /// BORROW: `outRef`, `cameraRef`: valid during the call
    public static paintLabels(
        outRef: Gizmo2DDrawList,
        index: number,
        root: boolean,
        node: DoomBspNode,
        height: number,
        cameraRef: Camera,
        rightColor: ColorRgb | null,
        leftColor: ColorRgb | null,
    ): void {
        const self = DoomBspNodePainter;
        const origin = node.getPartitionOrigin();
        const pixel = cameraRef.projectPoint(new Vector3Dd(origin.x(), origin.y(), height));
        if (pixel !== null) {
            outRef.addOverlayLabel(
                pixel.x() + self.ORIGIN_SIZE / 2.0 + self.LABEL_GAP,
                pixel.y() + self.FONT_SIZE / 2.0,
                self.getName(index, root),
                self.WHITE,
                self.FONT_SIZE,
                Gizmo2DDrawList.Alignment.LOWER_LEFT,
            );
        }
        self.addFrameLabel(
            outRef,
            node.getRightBounds(),
            "right: " + self.getChildName(node.getRightChild()),
            self.orYellow(rightColor),
            height,
            cameraRef,
        );
        self.addFrameLabel(
            outRef,
            node.getLeftBounds(),
            "left: " + self.getChildName(node.getLeftChild()),
            self.orYellow(leftColor),
            height,
            cameraRef,
        );
    }

    /**
    The number of a node, with `(root)` after it for the root
    */
    public static getName(index: number, root: boolean): string {
        return root ? String(index) + " (root)" : String(index);
    }

    /**
    The name of a child of a node, as the drawing of the tree shows it (DoomBspTreePainter): the index of a node
    (`258`), or `s` and the index of a sub sector (`s59`)
    @param child the value of `rightChild` or `leftChild`
    */
    public static getChildName(child: number): string {
        return DoomBspNode.isLeaf(child) ? "s" + String(DoomBspNode.indexOf(child)) : String(child);
    }

    private static orYellow(color: ColorRgb | null): ColorRgb {
        return color ?? DoomBspNodePainter.YELLOW;
    }

    /// BORROW: `outRef`, `cameraRef`: valid during the call
    private static addFrameLabel(
        outRef: Gizmo2DDrawList,
        bounds: Bounds2Di,
        text: string,
        color: ColorRgb,
        height: number,
        cameraRef: Camera,
    ): void {
        const self = DoomBspNodePainter;
        const corner = cameraRef.projectPoint(new Vector3Dd(bounds.getMinimum().x(), bounds.getMaximum().y(), height));
        if (corner !== null) {
            outRef.addOverlayLabel(
                corner.x() + self.LABEL_GAP,
                corner.y() + self.LABEL_GAP + self.FONT_SIZE,
                text,
                color,
                self.FONT_SIZE,
                Gizmo2DDrawList.Alignment.LOWER_LEFT,
            );
        }
    }

    /// BORROW: `outRef`, `trianglesRef`: valid during the call
    private static addAll(outRef: Gizmo3DDrawList, trianglesRef: ArrayList<Vector3Dd>, color: ColorRgb): void {
        outRef.addTriangles(trianglesRef.toArray(), color, 1.0);
        trianglesRef.clear();
    }

    /**
    The four sides of a box, each one longer by half its width at both ends, so that the corners are closed
    */
    /// BORROW: `trianglesRef`: valid during the call
    private static addFrame(
        trianglesRef: ArrayList<Vector3Dd>,
        bounds: Bounds2Di,
        height: number,
        view: CameraRaySampler,
        near: number,
    ): void {
        const corners = [
            new Vector2Dd(bounds.getMinimum().x(), bounds.getMinimum().y()),
            new Vector2Dd(bounds.getMaximum().x(), bounds.getMinimum().y()),
            new Vector2Dd(bounds.getMaximum().x(), bounds.getMaximum().y()),
            new Vector2Dd(bounds.getMinimum().x(), bounds.getMaximum().y()),
        ];
        for (let i = 0; i < 4; i++) {
            DoomBspNodePainter.addBand(
                trianglesRef,
                corners[i]!,
                corners[(i + 1) % 4]!,
                height,
                DoomBspNodePainter.FRAME_WIDTH,
                true,
                view,
                near,
            );
        }
    }

    /**
    The shaft and the flat head of the arrow, which ends at the end of the direction
    */
    /// BORROW: `trianglesRef`: valid during the call
    private static addArrow(
        trianglesRef: ArrayList<Vector3Dd>,
        node: DoomBspNode,
        height: number,
        view: CameraRaySampler,
        near: number,
    ): void {
        const self = DoomBspNodePainter;
        const origin = self.toPoint(node.getPartitionOrigin());
        const tip = origin.add(self.toPoint(node.getPartitionDirection()));
        const length = tip.subtract(origin).length();
        if (length === 0.0) {
            return;
        }
        const along = tip.subtract(origin).multiply(1.0 / length);
        const across = new Vector2Dd(-along.y(), along.x());
        const headLength = Math.min(
            self.HEAD_LENGTH * self.unitsPerPixel(tip, height, view, near),
            self.HEAD_PROPORTION * length,
        );
        const headHalfWidth = (headLength * self.HEAD_WIDTH) / self.HEAD_LENGTH / 2.0;
        const base = tip.subtract(along.multiply(headLength));

        self.addBand(trianglesRef, origin, base, height, self.ARROW_WIDTH, false, view, near);
        trianglesRef.add(self.at(tip, height));
        trianglesRef.add(self.at(base.add(across.multiply(headHalfWidth)), height));
        trianglesRef.add(self.at(base.subtract(across.multiply(headHalfWidth)), height));
    }

    /**
    The two triangles of a band of the plane from one point to another, as wide in pixels at both ends as it is given
    @param capped whether the band goes beyond each point by half its width
    */
    /// BORROW: `trianglesRef`: valid during the call
    public static addBand(
        trianglesRef: ArrayList<Vector3Dd>,
        from: Vector2Dd,
        to: Vector2Dd,
        height: number,
        width: number,
        capped: boolean,
        view: CameraRaySampler,
        near: number,
    ): void {
        const self = DoomBspNodePainter;
        const length = to.subtract(from).length();
        if (length === 0.0) {
            return;
        }
        const along = to.subtract(from).multiply(1.0 / length);
        const across = new Vector2Dd(-along.y(), along.x());
        const fromHalf = (width / 2.0) * self.unitsPerPixel(from, height, view, near);
        const toHalf = (width / 2.0) * self.unitsPerPixel(to, height, view, near);
        const start = capped ? from.subtract(along.multiply(fromHalf)) : from;
        const end = capped ? to.add(along.multiply(toHalf)) : to;

        self.addQuadrilateral(
            trianglesRef,
            height,
            start.subtract(across.multiply(fromHalf)),
            end.subtract(across.multiply(toHalf)),
            end.add(across.multiply(toHalf)),
            start.add(across.multiply(fromHalf)),
        );
    }

    /// BORROW: `trianglesRef`: valid during the call
    private static addQuadrilateral(
        trianglesRef: ArrayList<Vector3Dd>,
        height: number,
        a: Vector2Dd,
        b: Vector2Dd,
        c: Vector2Dd,
        d: Vector2Dd,
    ): void {
        const self = DoomBspNodePainter;
        trianglesRef.add(self.at(a, height));
        trianglesRef.add(self.at(b, height));
        trianglesRef.add(self.at(c, height));
        trianglesRef.add(self.at(a, height));
        trianglesRef.add(self.at(c, height));
        trianglesRef.add(self.at(d, height));
    }

    /**
    The map units of a pixel at a point of the plane: the same everywhere in an orthogonal view, and growing with the
    distance in a perspective one, never nearer than the near plane
    */
    public static unitsPerPixel(point: Vector2Dd, height: number, view: CameraRaySampler, near: number): number {
        const pixel = view.getViewPlaneHeight() / Math.max(1.0, view.getViewportYSize());
        if (view.getProjectionMode() === Camera.PROJECTION_MODE_ORTHOGONAL) {
            return pixel;
        }
        const depth = DoomBspNodePainter.at(point, height).subtract(view.getEyePosition()).dotProduct(view.getFront());
        return pixel * Math.max(near, depth);
    }

    private static toPoint(vector: Vector2Di): Vector2Dd {
        return new Vector2Dd(vector.x(), vector.y());
    }

    private static at(point: Vector2Dd, height: number): Vector3Dd {
        return new Vector3Dd(point.x(), point.y(), height);
    }
}
