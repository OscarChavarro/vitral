import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";
import { Camera } from "../../../environment/camera/Camera.js";
import { CameraRaySampler } from "../../../environment/camera/CameraRaySampler.js";
import type { DoomMapLineFrame } from "../../../environment/geometry/doom/DoomMapLineFrame.js";
import type { DoomMapVertexColumn } from "../../../environment/geometry/doom/DoomMapVertexColumn.js";
import type { Ray } from "../../../environment/geometry/element/Ray.js";
import type { DoomSurface } from "../../../environment/scene/doom/DoomSurface.js";
import { DoomMapLinePick } from "./DoomMapLinePick.js";

/**
Port of `vsdk.toolkit.gui.viewer.doom.DoomMapLinePicker`.

The horizontal lines of the 3D model of a map of the Doom engine, to find the one the user points to in a view of the
map: the ones that come from a line of its LINEDEFS lump (DoomMapLineFrame) at each of its heights, and the ones that
only the model has, which are the edges of the polygons of the leaves of the BSP that its partition lines make, and the
edges between the triangles those polygons are drawn with.

pick casts the ray of the pointer against a cylinder around each line, with round ends and a radius of GRAVITY pixels:
the ray meets the cylinder when its least distance to the line is less than the radius. Of all the lines it meets it
gives the one whose axis is the nearest to the ray, in pixels, and not the first one along the ray, so that a line is
picked as it is seen and lines that are near each other do not hide one another. A line of the lump wins an edge of the
model unless that edge is nearer by more than PREFERENCE pixels. The side of the line where the pointer is tells which of
its two oriented edges the user points to; pickSide is for a view of those edges, where the user points beside the line,
so there a line of the lump wins every edge of the model.
*/
export class DoomMapLinePicker {
    /** The radius of the cylinder around each line, in pixels */
    public static readonly GRAVITY = 12.0;
    /** How much nearer an edge of the model has to be to be picked instead of a line of the map, in pixels */
    public static readonly PREFERENCE = 6.0;
    /** The distance in the plan under which a point is on a line, in map units */
    public static readonly SAME_PLACE = 0.5;

    private readonly frames: ArrayList<DoomMapLineFrame>;
    private readonly edgeStarts: ArrayList<Vector3Dd>;
    private readonly edgeEnds: ArrayList<Vector3Dd>;
    private readonly edgeKinds: ArrayList<number>;

    /**
    @param inFrames the frames of all the lines of the map
    */
    public constructor(inFrames: ArrayList<DoomMapLineFrame>) {
        this.frames = inFrames;
        this.edgeStarts = new ArrayList<Vector3Dd>();
        this.edgeEnds = new ArrayList<Vector3Dd>();
        this.edgeKinds = new ArrayList<number>();
    }

    /**
    Adds the edges of a floor or a ceiling of the map that only the model has: the sides of its polygon that are not on
    a line of the map, and the diagonals of the triangle fan of its first vertex. The edges of a wall are on its line.
    */
    public addSurface(surface: DoomSurface): void {
        if (!surface.isFlat()) {
            return;
        }
        const vertices = surface.getVertices();
        const count = vertices.size();
        for (let i = 0; i < count; i++) {
            this.addEdge(DoomMapLinePick.BSP_EDGE, vertices.get(i), vertices.get((i + 1) % count));
        }
        for (let i = 2; i + 1 < count; i++) {
            this.addEdge(DoomMapLinePick.TRIANGULATION_EDGE, vertices.get(0), vertices.get(i));
        }
    }

    private addEdge(kind: number, start: Vector3Dd, end: Vector3Dd): void {
        for (let i = 0; i < this.frames.size(); i++) {
            if (
                DoomMapLinePicker.isOnLine(this.frames.get(i), start) &&
                DoomMapLinePicker.isOnLine(this.frames.get(i), end)
            ) {
                return;
            }
        }
        this.edgeStarts.add(start);
        this.edgeEnds.add(end);
        this.edgeKinds.add(kind);
    }

    private static isOnLine(frame: DoomMapLineFrame, point: Vector3Dd): boolean {
        const startX = frame.getStart().getPosition().x();
        const startY = frame.getStart().getPosition().y();
        const alongX = frame.getEnd().getPosition().x() - startX;
        const alongY = frame.getEnd().getPosition().y() - startY;
        const squaredLength = alongX * alongX + alongY * alongY;
        let t = 0.0;
        if (squaredLength > 0.0) {
            t = ((point.x() - startX) * alongX + (point.y() - startY) * alongY) / squaredLength;
            t = Math.max(0.0, Math.min(1.0, t));
        }
        const dx = startX + t * alongX - point.x();
        const dy = startY + t * alongY - point.y();
        return dx * dx + dy * dy < DoomMapLinePicker.SAME_PLACE * DoomMapLinePicker.SAME_PLACE;
    }

    /**
    @param cameraRef the camera that shows the map
    @param x the pointer in the viewport of the camera, in pixels from its left
    @param y the pointer in the viewport of the camera, in pixels from its top
    @return the nearest line to the pointer, or null when none is near
    */
    /// BORROW: `cameraRef`: valid during the call
    public pick(cameraRef: Camera, x: number, y: number): DoomMapLinePick | null {
        return this.pickWith(cameraRef, x, y, DoomMapLinePicker.PREFERENCE);
    }

    /**
    As pick, but an edge of the model is picked only where no line of the map is near
    */
    /// BORROW: `cameraRef`: valid during the call
    public pickSide(cameraRef: Camera, x: number, y: number): DoomMapLinePick | null {
        return this.pickWith(cameraRef, x, y, DoomMapLinePicker.GRAVITY);
    }

    /// BORROW: `cameraRef`: valid during the call
    private pickWith(cameraRef: Camera, x: number, y: number, preference: number): DoomMapLinePick | null {
        cameraRef.updateVectors();
        const sampler = new CameraRaySampler(cameraRef);
        const ray = sampler.generateRay(x, y);
        let picked: DoomMapLinePick | null = null;
        let nearest: number = DoomMapLinePicker.GRAVITY;

        for (let i = 0; i < this.frames.size(); i++) {
            const frame = this.frames.get(i);
            for (let j = frame.getHeightCount() - 1; j >= 0; j--) {
                const position = DoomMapLinePicker.nearestPointOfSegment(
                    ray,
                    DoomMapLinePicker.pointOf(frame.getStart(), j),
                    DoomMapLinePicker.pointOf(frame.getEnd(), j),
                );
                const distance = DoomMapLinePicker.distanceInPixels(sampler, ray, position);
                if (distance < nearest) {
                    nearest = distance;
                    picked = new DoomMapLinePick(
                        DoomMapLinePick.MAP_LINE,
                        frame.getIndex(),
                        DoomMapLinePicker.sideOf(frame, position, ray),
                        position,
                    );
                }
            }
        }
        if (picked !== null) {
            nearest -= preference;
        }
        for (let i = 0; i < this.edgeKinds.size(); i++) {
            const position = DoomMapLinePicker.nearestPointOfSegment(ray, this.edgeStarts.get(i), this.edgeEnds.get(i));
            const distance = DoomMapLinePicker.distanceInPixels(sampler, ray, position);
            if (distance < nearest) {
                nearest = distance;
                picked = new DoomMapLinePick(this.edgeKinds.get(i), -1, -1, position);
            }
        }
        return picked;
    }

    /**
    The side of a line where a ray goes through the horizontal plane of a point of it: 0 at its right, 1 at its left
    */
    private static sideOf(frame: DoomMapLineFrame, position: Vector3Dd, ray: Ray): number {
        const alongX = frame.getEnd().getPosition().x() - frame.getStart().getPosition().x();
        const alongY = frame.getEnd().getPosition().y() - frame.getStart().getPosition().y();
        const fromRay = position.subtract(ray.getOrigin());
        const direction = ray.getDirection();
        let t = fromRay.dotProduct(direction);
        if (Math.abs(direction.z()) > 1.0e-6) {
            t = fromRay.z() / direction.z();
        }
        const away = direction.multiply(t).subtract(fromRay);
        return alongX * away.y() - alongY * away.x() <= 0.0 ? 0 : 1;
    }

    private static pointOf(column: DoomMapVertexColumn, height: number): Vector3Dd {
        return new Vector3Dd(column.getPosition().x(), column.getPosition().y(), column.getHeight(height));
    }

    /**
    The point of a segment that is the nearest to the infinite line of a ray
    */
    private static nearestPointOfSegment(ray: Ray, start: Vector3Dd, end: Vector3Dd): Vector3Dd {
        const along = end.subtract(start);
        const fromRay = start.subtract(ray.getOrigin());
        // What the segment moves away from the ray, without its part along the ray
        const across = along.subtract(ray.getDirection().multiply(along.dotProduct(ray.getDirection())));
        const squaredLength = across.dotProduct(across);
        if (squaredLength < 1.0e-12) {
            return start;
        }
        const t = Math.max(0.0, Math.min(1.0, -fromRay.dotProduct(across) / squaredLength));
        return start.add(along.multiply(t));
    }

    /**
    The distance from a point to the ray, in the pixels of the view at the depth of the point; a point that is not in
    front of the camera is far from every ray
    */
    private static distanceInPixels(sampler: CameraRaySampler, ray: Ray, point: Vector3Dd): number {
        const depth = point.subtract(sampler.getEyePosition()).dotProduct(sampler.getFront());
        if (depth <= 0.0) {
            return Number.MAX_VALUE;
        }
        let unitsPerPixel = sampler.getViewPlaneHeight() / Math.max(1.0, sampler.getViewportYSize());
        if (sampler.getProjectionMode() !== Camera.PROJECTION_MODE_ORTHOGONAL) {
            unitsPerPixel *= depth;
        }
        const fromRay = point.subtract(ray.getOrigin());
        const alongRay = fromRay.dotProduct(ray.getDirection());
        return fromRay.subtract(ray.getDirection().multiply(alongRay)).length() / unitsPerPixel;
    }
}
