import { ArrayList } from "../../../../java/util/ArrayList.js";
import { ColorRgb } from "../../common/color/ColorRgb.js";
import { Vector2Dd } from "../../mathCore/linealAlgebra/Vector2Dd.js";
import { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import type { Camera } from "../../environment/camera/Camera.js";
import { CameraRaySampler } from "../../environment/camera/CameraRaySampler.js";
import type { DoomBspLeafBoundary } from "../../environment/geometry/doom/DoomBspLeafBoundary.js";
import { DoomBspTree } from "../../environment/geometry/doom/DoomBspTree.js";
import type { DoomMap } from "../../environment/geometry/doom/DoomMap.js";
import { Gizmo2DDrawList } from "../gizmo/Gizmo2DDrawList.js";
import type { Gizmo3DDrawList } from "../gizmo/Gizmo3DDrawList.js";
import { DoomBspNodePainter } from "./DoomBspNodePainter.js";

/**
Port of `vsdk.toolkit.render.doom.DoomBspLeafPainter`.

Presents a leaf of the BSP of a map of the Doom engine (DoomBspLeaf, a sub
sector) as a figure of the XY plane at a height of the map, from its boundary
(DoomBspLeafBoundary):

- its openings, the edges of its convex polygon on the partition lines of the
  nodes above it, where no wall is, as cyan dashes;
- its walls, its line segments from their start to their end vertex, in
  yellow, each one with a short mark from its middle into the leaf, which is
  at the right of the line segment.

A leaf alone has wide strokes, the number of each line segment inside it near
the line segment, in yellow, the node of each opening inside it near the
opening (`node 56`), in cyan, and its name (`s59`) at its center, in white.
Among the other leaves of a map (`alone` false) the strokes are thin, without
marks, and the name is written only when the leaf is wide enough on the
screen.

paintHud writes the boundary of a leaf alone in the upper left corner of the
view: its name and its sector, a row for each line segment (its vertices, its
line and the side of the line it runs along) and a row for each opening (its
node).

Every stroke is made of triangles of the plane z = height, as wide in pixels at
any distance as its constant says, and the openings go before the walls, so
that a backend that draws them without the depth test, in their order, puts
the walls over the openings. The backends that draw the lists are the
`DoomBspLeafRenderer`s of each adapter (`WebGLDoomBspLeafRenderer`...).
*/
export class DoomBspLeafPainter {
    /** The thickness of the walls, of the openings and of the marks of a leaf alone, in pixels */
    public static readonly WALL_WIDTH = 5.0;
    public static readonly OPENING_WIDTH = 3.0;
    public static readonly MARK_WIDTH = 3.0;
    /** The thickness of the strokes among the other leaves, in pixels */
    public static readonly THIN_WIDTH = 1.5;
    /** The length of the marks, in pixels, and the longest one, as a part of its line segment */
    public static readonly MARK_LENGTH = 12.0;
    public static readonly MARK_PROPORTION = 0.4;
    /** The length of a dash of an opening and of the gap after it, in pixels */
    public static readonly DASH_LENGTH = 10.0;
    /** The most dashes of an opening: longer ones when it would have more */
    public static readonly MAXIMUM_DASHES = 256;
    public static readonly FONT_SIZE = 20;
    /** The distance from a stroke to its number, in pixels */
    public static readonly LABEL_GAP = 8.0;
    /** The smallest side of the box of a leaf on the screen, in pixels, to write its name among the other leaves */
    public static readonly MINIMUM_NAMED_SIZE = 48.0;
    /** The corner of the table of the HUD, the height of its rows and the size of its letters, in pixels */
    public static readonly HUD_MARGIN = 24;
    public static readonly HUD_TOP = 56;
    public static readonly HUD_ROW_HEIGHT = 24;
    public static readonly HUD_FONT_SIZE = 18;
    private static readonly YELLOW = new ColorRgb(1.0, 1.0, 0.0);
    private static readonly CYAN = new ColorRgb(0.0, 1.0, 1.0);
    private static readonly WHITE = new ColorRgb(1.0, 1.0, 1.0);

    private constructor() {}

    /**
    Adds the openings and then the walls of a leaf.
    @param outRef list that receives the triangles, in map units
    @param map the map of the leaf
    @param boundary the boundary of the leaf
    @param height the height of the plane of the figure, in map units
    @param cameraRef the camera that shows the map, with its vectors updated
    @param alone whether the leaf is drawn alone, with wide strokes and marks, or among the other leaves
    */
    /// BORROW: `outRef`, `cameraRef`: valid during the call
    public static paintLeaf(
        outRef: Gizmo3DDrawList,
        map: DoomMap,
        boundary: DoomBspLeafBoundary,
        height: number,
        cameraRef: Camera,
        alone: boolean,
    ): void {
        const self = DoomBspLeafPainter;
        const view = new CameraRaySampler(cameraRef);
        const near = cameraRef.getNearPlaneDistance();
        const triangles = new ArrayList<Vector3Dd>();

        for (let i = 0; i < boundary.getEdgeCount(); i++) {
            if (!boundary.isWall(i)) {
                self.addDashes(
                    triangles,
                    boundary.getEdgeStart(i),
                    boundary.getEdgeEnd(i),
                    height,
                    alone ? self.OPENING_WIDTH : self.THIN_WIDTH,
                    view,
                    near,
                );
            }
        }
        self.addAll(outRef, triangles, self.CYAN);

        const leaf = map.getLeaves().get(boundary.getLeaf());
        for (let i = 0; i < leaf.getLineSegmentCount(); i++) {
            const index = leaf.getFirstLineSegment() + i;
            if (index >= map.getLineSegments().size()) {
                break;
            }
            const start = self.startOf(map, index);
            const end = self.endOf(map, index);
            DoomBspNodePainter.addBand(
                triangles,
                start,
                end,
                height,
                alone ? self.WALL_WIDTH : self.THIN_WIDTH,
                true,
                view,
                near,
            );
            if (alone) {
                self.addMark(triangles, start, end, height, view, near);
            }
        }
        self.addAll(outRef, triangles, self.YELLOW);
    }

    /**
    Adds the name of a leaf at its center, and for a leaf alone the numbers of its line segments and the nodes of its
    openings, or nothing for what is out of the view.
    @param outRef list that receives the labels, in pixels of the viewport from its upper left corner
    @param map the map of the leaf
    @param boundary the boundary of the leaf
    @param height the height of the plane of the figure, in map units
    @param cameraRef the camera that shows the map, with its vectors updated
    @param alone whether the leaf is drawn alone, or among the other leaves, where only a wide one has its name
    */
    /// BORROW: `outRef`, `cameraRef`: valid during the call
    public static paintLabels(
        outRef: Gizmo2DDrawList,
        map: DoomMap,
        boundary: DoomBspLeafBoundary,
        height: number,
        cameraRef: Camera,
        alone: boolean,
    ): void {
        const self = DoomBspLeafPainter;
        if (boundary.getEdgeCount() === 0 || (!alone && !self.isWideOnTheScreen(boundary, height, cameraRef))) {
            return;
        }
        self.addLabel(outRef, boundary.getCenter(), height, cameraRef, self.getName(boundary.getLeaf()), self.WHITE);
        if (!alone) {
            return;
        }
        const view = new CameraRaySampler(cameraRef);
        const near = cameraRef.getNearPlaneDistance();
        const leaf = map.getLeaves().get(boundary.getLeaf());
        for (let i = 0; i < leaf.getLineSegmentCount(); i++) {
            const index = leaf.getFirstLineSegment() + i;
            if (index >= map.getLineSegments().size()) {
                break;
            }
            const start = self.startOf(map, index);
            const end = self.endOf(map, index);
            const middle = start.add(end).multiply(0.5);
            const distance =
                (self.MARK_LENGTH + self.LABEL_GAP + self.FONT_SIZE / 2.0) *
                DoomBspNodePainter.unitsPerPixel(middle, height, view, near);
            self.addLabel(
                outRef,
                middle.add(self.rightOf(start, end).multiply(distance)),
                height,
                cameraRef,
                String(index),
                self.YELLOW,
            );
        }
        for (let i = 0; i < boundary.getEdgeCount(); i++) {
            if (boundary.isWall(i) || boundary.getEdgePartitionNode(i) === DoomBspTree.NO_NODE) {
                continue;
            }
            const start = boundary.getEdgeStart(i);
            const end = boundary.getEdgeEnd(i);
            const middle = start.add(end).multiply(0.5);
            const distance =
                (self.LABEL_GAP + self.FONT_SIZE / 2.0) * DoomBspNodePainter.unitsPerPixel(middle, height, view, near);
            // The polygon goes counterclockwise, so the inside of an edge is at its left
            self.addLabel(
                outRef,
                middle.subtract(self.rightOf(start, end).multiply(distance)),
                height,
                cameraRef,
                "node " + String(boundary.getEdgePartitionNode(i)),
                self.CYAN,
            );
        }
    }

    /**
    Writes the boundary of a leaf in the upper left corner of the view, a row under the other: the rows of getHudRows,
    the first one in white, those of its line segments in yellow and those of its openings in cyan. The row of a line
    segment of the leaf may be white too, as the first one, which the viewer of the line segments uses to point to the
    selected one.
    @param outRef list that receives the labels, in pixels of the viewport from its upper left corner
    @param selectedLineSegment the index of that line segment in DoomMap.getLineSegments(), or -1 for none
    */
    /// BORROW: `outRef`: valid during the call
    public static paintHud(
        outRef: Gizmo2DDrawList,
        map: DoomMap,
        boundary: DoomBspLeafBoundary,
        selectedLineSegment = -1,
    ): void {
        const self = DoomBspLeafPainter;
        const rows = self.getHudRows(map, boundary);
        const walls = self.countLineSegments(map, boundary.getLeaf());
        const selectedRow = selectedLineSegment - map.getLeaves().get(boundary.getLeaf()).getFirstLineSegment() + 1;
        for (let i = 0; i < rows.size(); i++) {
            const white = i === 0 || (i === selectedRow && i <= walls);
            const color = white ? self.WHITE : i <= walls ? self.YELLOW : self.CYAN;
            outRef.addOverlayLabel(
                self.HUD_MARGIN,
                self.HUD_TOP + (i + 1) * self.HUD_ROW_HEIGHT,
                rows.get(i),
                color,
                self.HUD_FONT_SIZE,
                Gizmo2DDrawList.Alignment.LOWER_LEFT,
            );
        }
    }

    /**
    The rows of the table of a leaf: its name and its sector (`Sub sector s59, sector 29`), a row for each line segment
    (`seg 202: vertex 19 to 13, lineDef 50, back`), and a row for each opening (`opening: partition of node 56`, or
    `opening: box of the map`)
    */
    public static getHudRows(map: DoomMap, boundary: DoomBspLeafBoundary): ArrayList<string> {
        const self = DoomBspLeafPainter;
        const rows = new ArrayList<string>();
        const leafIndex = boundary.getLeaf();
        const leaf = map.getLeaves().get(leafIndex);
        const count = self.countLineSegments(map, leafIndex);
        rows.add(
            "Sub sector " +
                self.getName(leafIndex) +
                (count > 0 ? ", sector " + String(map.getLeafSector(leafIndex)) : ""),
        );
        for (let i = 0; i < count; i++) {
            const index = leaf.getFirstLineSegment() + i;
            const seg = map.getLineSegments().get(index);
            rows.add(
                "seg " +
                    String(index) +
                    ": vertex " +
                    String(seg.getStartVertex()) +
                    " to " +
                    String(seg.getEndVertex()) +
                    ", lineDef " +
                    String(seg.getLine()) +
                    ", " +
                    (seg.getSide() === 0 ? "front" : "back"),
            );
        }
        for (let i = 0; i < boundary.getEdgeCount(); i++) {
            if (!boundary.isWall(i)) {
                const node = boundary.getEdgePartitionNode(i);
                rows.add(
                    node === DoomBspTree.NO_NODE
                        ? "opening: box of the map"
                        : "opening: partition of node " + String(node),
                );
            }
        }
        return rows;
    }

    /**
    The height where the figure of a leaf is drawn: the floor of its sector, so that it is seen on the floor from the
    eyes of the player; 0 for a leaf without line segments
    */
    public static getFigureHeight(map: DoomMap, leaf: number): number {
        if (map.getLeaves().get(leaf).getLineSegmentCount() === 0) {
            return 0.0;
        }
        return map.getSectors().get(map.getLeafSector(leaf)).getFloorHeight();
    }

    /**
    The name of a leaf, as the drawing of the tree shows it (DoomBspNodePainter.getChildName): `s` and its index
    */
    public static getName(leaf: number): string {
        return "s" + String(leaf);
    }

    private static countLineSegments(map: DoomMap, leafIndex: number): number {
        const leaf = map.getLeaves().get(leafIndex);
        const available = map.getLineSegments().size() - leaf.getFirstLineSegment();
        return Math.max(0, Math.min(leaf.getLineSegmentCount(), available));
    }

    /// BORROW: `cameraRef`: valid during the call
    private static isWideOnTheScreen(boundary: DoomBspLeafBoundary, height: number, cameraRef: Camera): boolean {
        let minimumX = Number.MAX_VALUE;
        let minimumY = Number.MAX_VALUE;
        let maximumX = -Number.MAX_VALUE;
        let maximumY = -Number.MAX_VALUE;
        for (let i = 0; i < boundary.getEdgeCount(); i++) {
            const corner = boundary.getEdgeStart(i);
            const pixel = cameraRef.projectPoint(new Vector3Dd(corner.x(), corner.y(), height));
            if (pixel === null) {
                return false;
            }
            minimumX = Math.min(minimumX, pixel.x());
            minimumY = Math.min(minimumY, pixel.y());
            maximumX = Math.max(maximumX, pixel.x());
            maximumY = Math.max(maximumY, pixel.y());
        }
        const minimum = DoomBspLeafPainter.MINIMUM_NAMED_SIZE;
        return maximumX - minimumX >= minimum && maximumY - minimumY >= minimum;
    }

    /// BORROW: `outRef`, `cameraRef`: valid during the call
    private static addLabel(
        outRef: Gizmo2DDrawList,
        point: Vector2Dd,
        height: number,
        cameraRef: Camera,
        text: string,
        color: ColorRgb,
    ): void {
        const pixel = cameraRef.projectPoint(new Vector3Dd(point.x(), point.y(), height));
        if (pixel !== null) {
            outRef.addOverlayLabel(
                pixel.x(),
                pixel.y(),
                text,
                color,
                DoomBspLeafPainter.FONT_SIZE,
                Gizmo2DDrawList.Alignment.CENTER,
            );
        }
    }

    /// BORROW: `outRef`, `trianglesRef`: valid during the call
    private static addAll(outRef: Gizmo3DDrawList, trianglesRef: ArrayList<Vector3Dd>, color: ColorRgb): void {
        if (!trianglesRef.isEmpty()) {
            outRef.addTriangles(trianglesRef.toArray(), color, 1.0);
            trianglesRef.clear();
        }
    }

    /**
    The dashes of an edge, from its start, each one as long as the gap after it
    */
    /// BORROW: `trianglesRef`: valid during the call
    private static addDashes(
        trianglesRef: ArrayList<Vector3Dd>,
        start: Vector2Dd,
        end: Vector2Dd,
        height: number,
        width: number,
        view: CameraRaySampler,
        near: number,
    ): void {
        const self = DoomBspLeafPainter;
        const length = end.subtract(start).length();
        if (length === 0.0) {
            return;
        }
        const middle = start.add(end).multiply(0.5);
        const dash = Math.max(
            self.DASH_LENGTH * DoomBspNodePainter.unitsPerPixel(middle, height, view, near),
            length / (2.0 * self.MAXIMUM_DASHES),
        );
        const along = end.subtract(start).multiply(1.0 / length);
        for (let from = 0.0; from < length; from += 2.0 * dash) {
            DoomBspNodePainter.addBand(
                trianglesRef,
                start.add(along.multiply(from)),
                start.add(along.multiply(Math.min(length, from + dash))),
                height,
                width,
                false,
                view,
                near,
            );
        }
    }

    /**
    The mark of a line segment, from its middle into the leaf at its right
    */
    /// BORROW: `trianglesRef`: valid during the call
    private static addMark(
        trianglesRef: ArrayList<Vector3Dd>,
        start: Vector2Dd,
        end: Vector2Dd,
        height: number,
        view: CameraRaySampler,
        near: number,
    ): void {
        const self = DoomBspLeafPainter;
        const length = end.subtract(start).length();
        if (length === 0.0) {
            return;
        }
        const middle = start.add(end).multiply(0.5);
        const markLength = Math.min(
            self.MARK_LENGTH * DoomBspNodePainter.unitsPerPixel(middle, height, view, near),
            self.MARK_PROPORTION * length,
        );
        DoomBspNodePainter.addBand(
            trianglesRef,
            middle,
            middle.add(self.rightOf(start, end).multiply(markLength)),
            height,
            self.MARK_WIDTH,
            false,
            view,
            near,
        );
    }

    /**
    The unit vector at the right of the direction from one point to another, where the leaf of a line segment is
    */
    private static rightOf(start: Vector2Dd, end: Vector2Dd): Vector2Dd {
        const direction = end.subtract(start);
        const length = direction.length();
        return length === 0.0
            ? new Vector2Dd(0.0, 0.0)
            : new Vector2Dd(direction.y() / length, -direction.x() / length);
    }

    private static startOf(map: DoomMap, lineSegment: number): Vector2Dd {
        const vertex = map.getVertices().get(map.getLineSegments().get(lineSegment).getStartVertex());
        return new Vector2Dd(vertex.x(), vertex.y());
    }

    private static endOf(map: DoomMap, lineSegment: number): Vector2Dd {
        const vertex = map.getVertices().get(map.getLineSegments().get(lineSegment).getEndVertex());
        return new Vector2Dd(vertex.x(), vertex.y());
    }
}
