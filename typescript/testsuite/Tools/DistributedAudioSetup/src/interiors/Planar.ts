import { Vector3Dd, type Ray } from "@vitral/base";
import type { PlanPoint, PlanWall } from "./InteriorTypes";

/** Measures over the plan of the building */
export class Planar {
    /** The grid of the backend, in meters */
    public static readonly FINEST_STEP = 0.05;

    private constructor() {}

    public static distance(from: PlanPoint, to: PlanPoint): number {
        return Math.hypot(to.x - from.x, to.y - from.y);
    }

    /** @returns the value in a grid, without the noise of its last digits */
    public static snapped(value: number, step: number): number {
        return Number((Math.round(value / step) * step).toFixed(6));
    }

    public static lengthOf(wall: PlanWall): number {
        return Planar.distance(wall.start, wall.end);
    }

    /** @returns distance along a wall of the nearest point of its line */
    public static positionAlong(wall: PlanWall, point: PlanPoint): number {
        const direction = Planar.directionOf(wall);
        return (point.x - wall.start.x) * direction.x + (point.y - wall.start.y) * direction.y;
    }

    /** @returns how far into the wall a point is, negative in the air */
    public static depthInto(wall: PlanWall, point: PlanPoint): number {
        const direction = Planar.directionOf(wall);
        return (point.x - wall.start.x) * direction.y - (point.y - wall.start.y) * direction.x;
    }

    public static pointAt(wall: PlanWall, distance: number, depth = 0.0): PlanPoint {
        const direction = Planar.directionOf(wall);
        return {
            x: wall.start.x + direction.x * distance + direction.y * depth,
            y: wall.start.y + direction.y * distance - direction.x * depth,
        };
    }

    /** @returns distance from a point to a wall, which is not longer than its ends */
    public static distanceTo(wall: PlanWall, point: PlanPoint): number {
        const along = Math.max(0.0, Math.min(Planar.lengthOf(wall), Planar.positionAlong(wall, point)));
        return Planar.distance(point, Planar.pointAt(wall, along));
    }

    /** @returns the point of a horizontal plane where a ray arrives, or null */
    public static crossPlane(ray: Ray, height: number): PlanPoint | null {
        const origin = ray.getOrigin();
        const direction = ray.getDirection();
        const distance = (height - origin.z()) / direction.z();
        return Number.isFinite(distance) && distance > 0.0
            ? { x: origin.x() + distance * direction.x(), y: origin.y() + distance * direction.y() }
            : null;
    }

    public static lifted(point: PlanPoint, height: number): Vector3Dd {
        return new Vector3Dd(point.x, point.y, height);
    }

    /** Whether a point is in a convex polygon, or this near to it. The corners go in any of the two ways */
    public static isInside(corners: readonly PlanPoint[], point: PlanPoint, reach: number): boolean {
        const depths = corners.map((start, i) => {
            const end = corners[(i + 1) % corners.length];
            const side = (end.x - start.x) * (point.y - start.y) - (end.y - start.y) * (point.x - start.x);
            return side / Planar.distance(start, end);
        });
        return depths.every((depth) => depth > -reach) || depths.every((depth) => depth < reach);
    }

    private static directionOf(wall: PlanWall): PlanPoint {
        const length = Planar.lengthOf(wall);
        return { x: (wall.end.x - wall.start.x) / length, y: (wall.end.y - wall.start.y) / length };
    }
}
