import { Ray, Vector3Dd } from "@vitral/base";
import type {
    Interior,
    InteriorElement,
    InteriorMesh,
    LightElement,
    PlanOutline,
    PlanPoint,
    PlanWall,
} from "./InteriorTypes";
import { LightColor } from "./LightColor";
import { Planar } from "./Planar";

/** How the walls are shown: the near ones cut, all of them whole, all of them cut; or all, for who is inside */
export type WallView = "cutaway" | "up" | "down" | "inside";

/** How the surfaces are colored: with their materials, as the red view, or with the light that was computed */
export type SurfaceColor = "materials" | "red" | "radiosity";

/** A flat convex piece of the building, counterclockwise from the air */
export interface ScenePolygon {
    /** Null for the outside of the building */
    readonly element: string | null;
    readonly surface: string;
    /** From 0 to 1, in red, green and blue */
    readonly color: readonly [number, number, number];
    readonly normal: Vector3Dd;
    readonly points: readonly Vector3Dd[];
    /**
    The direction to the outside of the building, for a piece of an opening of an outer wall; null for the others. Over
    the cut it is seen only when its wall is: from behind, it would float without it.
    */
    readonly outward: Vector3Dd | null;
    /** The light that it is part of: the pane of a window with daylight is also of its window */
    readonly light: string | null;
    /** Whether it is of a lamp or of a piece of furniture, which are not cut with the walls */
    readonly isLoose: boolean;
    /** W / m^2 in each channel, for what gives light; null for the others */
    readonly emittance: readonly [number, number, number] | null;
}

/** What is under the pointer */
export interface PickedSurface {
    readonly element: string;
    readonly surface: string;
    readonly point: Vector3Dd;
}

/** A wall for who walks: a segment over the floor */
export interface Obstacle {
    readonly start: PlanPoint;
    readonly end: PlanPoint;
}

/** What a ray finds besides the building; it goes through the rest */
export interface PickedKinds {
    readonly lamps: boolean;
    readonly furniture: boolean;
}

/** The pieces that a view draws */
export interface SceneView {
    /** They are seen from the air only */
    readonly shown: readonly ScenePolygon[];
    /** The ones of the solid that is cut: seen from behind they are the inside of a wall, so they close the cut */
    readonly cut: readonly ScenePolygon[];
}

/**
The building as the page draws it and touches it, made from a mesh of the backend. It does not change.

From above there are no ceilings. A wall that is cut shows what it has inside, as in a plan: each ray that enters the
solid by the cut arrives to a surface from behind, and there the color of the cut is drawn. So the walls look full
without more geometry.
*/
export class BuildingScene {
    /** Height of the walls that are cut */
    public static readonly CUT_HEIGHT = 0.3;
    /** What is between these heights stops who walks */
    private static readonly LOWEST_OBSTACLE = 0.15;
    private static readonly HIGHEST_OBSTACLE = 1.6;
    /** An opening is picked when it is this much behind what is seen through it, as the jamb of a door */
    private static readonly PLAN_SLOPE = 0.999;
    private static readonly OPENING_REACH = 0.3;
    /** As in the backend: walls of this many thicknesses, or less, between two rooms are one */
    private static readonly LARGEST_COMMON_WALL = 2.001;
    private static readonly TOLERANCE = 1.0e-6;
    private static readonly LAMP_COLOR: readonly [number, number, number] = [0.9, 0.9, 0.9];
    private static readonly PANE = "leaf-inner";
    private static readonly UNKNOWN_COLOR: readonly [number, number, number] = [0.6, 0.6, 0.6];

    private readonly polygons: ScenePolygon[] = [];
    private readonly views = new Map<WallView, SceneView>();

    public constructor(
        private readonly interior: Interior,
        private readonly mesh: InteriorMesh,
    ) {
        const colors = new Map(
            interior.materials.map(({ id, reflectance }) => [
                id,
                // The screen shows more light than a diffuse surface gives back
                [reflectance.red, reflectance.green, reflectance.blue].map((value) => LightColor.toScreen(value)),
            ]),
        );
        const pointAt = (index: number): Vector3Dd =>
            new Vector3Dd(mesh.points[3 * index], mesh.points[3 * index + 1], mesh.points[3 * index + 2]);
        for (const surface of mesh.surfaces) {
            const element = surface.element ?? null;
            const outward = this.findOutward(element);
            const lamp = this.findElement(element);
            const isLamp = lamp?.type === "light";
            const light = isLamp ? lamp : surface.surface === BuildingScene.PANE ? this.findDaylight(element) : null;
            const isBright = light !== null && light.emittance > 0.0;
            const isGlowing = isBright && (!isLamp || surface.surface === "emission");
            const own = isLamp ? BuildingScene.LAMP_COLOR : colors.get(surface.material ?? "");
            const glow = light === null ? [] : [light.color.red, light.color.green, light.color.blue];
            // All the box of a lamp has the color of its light, so that it is known from above
            const color = (isBright ? glow.map((value) => LightColor.toScreen(value)) : own) as ScenePolygon["color"];
            const emittance = glow.map((value) => value * light!.emittance) as unknown as ScenePolygon["color"];
            for (const patch of surface.patches) {
                const points = patch.map(pointAt);
                this.polygons.push({
                    element,
                    surface: surface.surface,
                    color: color ?? BuildingScene.UNKNOWN_COLOR,
                    normal: BuildingScene.normalOf(points),
                    points,
                    outward,
                    light: light?.id ?? null,
                    isLoose: isLamp || lamp?.type === "furniture",
                    emittance: isGlowing ? emittance : null,
                });
            }
        }
    }

    /** Whether a piece that is shown over the cut is seen from a direction */
    public static isSeenFrom(polygon: ScenePolygon, viewDirection: Vector3Dd): boolean {
        return polygon.outward === null || polygon.outward.dotProduct(viewDirection) > 0.0;
    }

    /** Whether it is a part of the box of a lamp or of a ceiling panel */
    public static isLamp({ element, light }: ScenePolygon): boolean {
        return element !== null && element === light;
    }

    public getRevision(): number {
        return this.mesh.revision;
    }

    public getInterior(): Interior {
        return this.interior;
    }

    public getWalls(): readonly PlanWall[] {
        return this.mesh.walls;
    }

    public getOpenings(): readonly PlanOutline[] {
        return this.mesh.openings;
    }

    /** The openings of the outer walls, with the direction to the outside */
    public listOuterOpenings(): readonly (PlanOutline & { readonly outward: Vector3Dd })[] {
        return this.mesh.openings.flatMap((opening) => {
            const outward = this.findOutward(opening.element);
            return outward === null ? [] : [{ ...opening, outward }];
        });
    }

    /** The light of the day that comes in by a window, or null */
    public findDaylight(window: string | null): LightElement | null {
        const light = this.interior.elements.find((each) => each.type === "light" && each.window === window);
        return window !== null && light?.type === "light" ? light : null;
    }

    /** What gives light */
    public listGlowing(): readonly ScenePolygon[] {
        return this.polygons.filter((polygon) => polygon.emittance !== null);
    }

    /** The boxes around the pieces of furniture: their lowest and their highest corners */
    public listFurnitureBoxes(): readonly { readonly lowest: Vector3Dd; readonly highest: Vector3Dd }[] {
        const points = new Map<string, Vector3Dd[]>();
        for (const polygon of this.polygons) {
            if (polygon.isLoose && !BuildingScene.isLamp(polygon)) {
                points.set(polygon.element!, [...(points.get(polygon.element!) ?? []), ...polygon.points]);
            }
        }
        return [...points.values()].map((corners) => {
            const limit = (choose: (...values: number[]) => number): Vector3Dd =>
                new Vector3Dd(
                    choose(...corners.map((corner) => corner.x())),
                    choose(...corners.map((corner) => corner.y())),
                    choose(...corners.map((corner) => corner.z())),
                );
            return { lowest: limit(Math.min), highest: limit(Math.max) };
        });
    }

    public getView(walls: WallView): SceneView {
        let view = this.views.get(walls);
        if (view === undefined) {
            view = this.buildView(walls);
            this.views.set(walls, view);
        }
        return view;
    }

    /** The wall where the openings of a surface are measured: in a partition, it is the same one for both sides */
    public findWall(element: string, surface: string): PlanWall | null {
        const walls = this.mesh.walls.filter((wall) => wall.element === element);
        return walls.find((wall) => wall.surface === surface) ?? walls.find((wall) => wall.surface === "left") ?? null;
    }

    /** The nearest wall to a point of the plan, or null when none is that near */
    public findNearestWall(point: PlanPoint, reach: number, element: string | null = null): PlanWall | null {
        let nearest: PlanWall | null = null;
        let smallest = reach;
        for (const wall of this.mesh.walls) {
            const distance = Planar.distanceTo(wall, point);
            if ((element === null || wall.element === element) && distance <= smallest) {
                smallest = distance;
                nearest = wall;
            }
        }
        return nearest;
    }

    /** What a ray finds first in what a view shows. An opening is found in its hole */
    public pick(
        ray: Ray,
        walls: WallView,
        kinds: PickedKinds = { lamps: false, furniture: false },
    ): PickedSurface | null {
        let nearest = Number.POSITIVE_INFINITY;
        let picked: ScenePolygon | null = null;
        const view = this.getView(walls);
        const isCut = walls === "cutaway";
        const shown = view.shown.filter((polygon) => !isCut || BuildingScene.isSeenFrom(polygon, ray.getDirection()));
        for (const polygon of [...shown, ...view.cut]) {
            if (polygon.isLoose && !(BuildingScene.isLamp(polygon) ? kinds.lamps : kinds.furniture)) {
                continue;
            }
            const distance = BuildingScene.intersect(polygon.points, polygon.normal, ray, true);
            if (distance !== null && distance < nearest) {
                nearest = distance;
                picked = polygon;
            }
        }
        if (picked?.isLoose === true) {
            return { element: picked.element!, surface: picked.surface, point: BuildingScene.along(ray, nearest) };
        }
        const opening = this.pickOpening(ray, walls, nearest + BuildingScene.OPENING_REACH);
        if (opening !== null) {
            return opening;
        }
        return picked === null || picked.element === null
            ? null
            : { element: picked.element, surface: picked.surface, point: BuildingScene.along(ray, nearest) };
    }

    /** The pieces of a surface, of a group of surfaces when `surface` is null, as all the ones of an element */
    public listPolygons(element: string, surface: string | null): readonly ScenePolygon[] {
        return this.polygons.filter(
            (polygon) => polygon.element === element && (surface === null || polygon.surface === surface),
        );
    }

    public hasFloorAt(place: PlanPoint): boolean {
        const ray = new Ray(new Vector3Dd(place.x, place.y, 1.0), new Vector3Dd(0.0, 0.0, -1.0));
        return this.polygons.some(
            ({ surface, points, normal }) =>
                surface === "floor" && BuildingScene.intersect(points, normal, ray, true) !== null,
        );
    }

    /** @param withLoose whether the lamps and the furniture count */
    public listObstacles(withLoose = true): readonly Obstacle[] {
        const obstacles: Obstacle[] = [];
        for (const { points, normal, isLoose } of this.polygons) {
            const heights = points.map((point) => point.z());
            const isInTheWay =
                Math.min(...heights) < BuildingScene.HIGHEST_OBSTACLE &&
                Math.max(...heights) > BuildingScene.LOWEST_OBSTACLE;
            if (Math.abs(normal.z()) < 0.5 && isInTheWay && (withLoose || !isLoose)) {
                // A vertical polygon, seen from above, is the segment between its two farthest points
                const along = (point: Vector3Dd): number => point.y() * normal.x() - point.x() * normal.y();
                const sorted = [...points].sort((first, second) => along(first) - along(second));
                const last = sorted[sorted.length - 1];
                obstacles.push({
                    start: { x: sorted[0].x(), y: sorted[0].y() },
                    end: { x: last.x(), y: last.y() },
                });
            }
        }
        return obstacles;
    }

    /** The lines of the grid that are over the floors, from two to two points */
    public listFloorLines(step: number): readonly Vector3Dd[] {
        const lines: Vector3Dd[] = [];
        for (const { points, surface, normal } of this.polygons) {
            if (surface !== "floor" || normal.z() < 0.5) {
                continue;
            }
            for (const isAlongX of [true, false]) {
                const across = points.map((point) => (isAlongX ? point.y() : point.x()));
                const first = Math.ceil(Math.min(...across) / step) * step;
                for (let value = first; value <= Math.max(...across); value += step) {
                    lines.push(...BuildingScene.cutWithLine(points, isAlongX, value));
                }
            }
        }
        return lines;
    }

    /** The rectangle of the plan that has all the building, or null when it has no rooms */
    public getBounds(): { readonly lowest: PlanPoint; readonly highest: PlanPoint } | null {
        const points = this.mesh.walls.flatMap((wall) => [wall.start, wall.end]);
        if (points.length === 0) {
            return null;
        }
        const xValues = points.map((point) => point.x);
        const yValues = points.map((point) => point.y);
        return {
            lowest: { x: Math.min(...xValues), y: Math.min(...yValues) },
            highest: { x: Math.max(...xValues), y: Math.max(...yValues) },
        };
    }

    /** @returns the part of a convex polygon that is under a height; it has no points when all of it is over */
    public static cutAbove(points: readonly Vector3Dd[], height: number): readonly Vector3Dd[] {
        return BuildingScene.cutWithPlane(points, (point) => height - point.z());
    }

    /** The direction to the outside of an opening, or null when it joins two rooms or the element is not one */
    private findOutward(element: string | null): Vector3Dd | null {
        const opening = this.interior.elements.find((candidate) => candidate.id === element);
        const wall = opening?.type === "opening" ? this.findWall(opening.host, opening.surface) : null;
        if (opening?.type !== "opening" || wall === null || wall.surface === "left") {
            return null;
        }
        const middle = opening.distance + opening.width / 2.0;
        const inner = Planar.pointAt(wall, middle);
        const outer = Planar.pointAt(wall, middle, 1.0);
        const reach = BuildingScene.LARGEST_COMMON_WALL * this.interior.wallThickness;
        const isCommon = this.mesh.walls.some((other) => {
            const depth = Planar.depthInto(wall, Planar.pointAt(other, Planar.positionAlong(other, inner)));
            const position = Planar.positionAlong(other, inner);
            return (
                other.element !== wall.element &&
                depth > 0.0 &&
                depth < reach &&
                position > 0.0 &&
                position < Planar.lengthOf(other)
            );
        });
        return isCommon ? null : new Vector3Dd(outer.x - inner.x, outer.y - inner.y, 0.0);
    }

    private findElement(id: string | null): InteriorElement | null {
        return id === null ? null : (this.interior.elements.find((element) => element.id === id) ?? null);
    }

    private buildView(walls: WallView): SceneView {
        if (walls === "inside") {
            return { shown: this.polygons, cut: [] };
        }
        // The inside is seen without the ceilings nor the roofs
        const open = this.polygons.filter(({ element, surface, normal }) =>
            element === null ? normal.z() < 0.5 : surface !== "ceiling",
        );
        if (walls === "up") {
            return { shown: open.filter(({ isLoose }) => isLoose), cut: open.filter(({ isLoose }) => !isLoose) };
        }
        const low = open.flatMap((polygon) => {
            const points = BuildingScene.cutAbove(polygon.points, BuildingScene.CUT_HEIGHT);
            return points.length < 3 ? [] : [{ ...polygon, points }];
        });
        const isShown = (polygon: ScenePolygon): boolean =>
            walls === "down" ? polygon.isLoose : polygon.element !== null;
        return { shown: open.filter(isShown), cut: low.filter((polygon) => !polygon.isLoose) };
    }

    private pickOpening(ray: Ray, walls: WallView, farthest: number): PickedSurface | null {
        const highest = walls === "down" ? BuildingScene.CUT_HEIGHT : Number.POSITIVE_INFINITY;
        // In a plan the middle of the wall is a line, and the hole is its whole thickness
        const isFromAbove = Math.abs(ray.getDirection().z()) > BuildingScene.PLAN_SLOPE;
        let nearest = farthest;
        let picked: PickedSurface | null = null;
        for (const { element, outline, bottom, top } of this.mesh.openings) {
            // The middle of the wall, from one jamb to the other
            const middle = (first: PlanPoint, second: PlanPoint): PlanPoint => ({
                x: (first.x + second.x) / 2.0,
                y: (first.y + second.y) / 2.0,
            });
            const start = middle(outline[0], outline[1]);
            const end = middle(outline[2], outline[3]);
            const height = Math.min(top, highest);
            if (height <= bottom) {
                continue;
            }
            const points = isFromAbove
                ? outline.map((point) => Planar.lifted(point, height))
                : [
                      Planar.lifted(start, bottom),
                      Planar.lifted(end, bottom),
                      Planar.lifted(end, height),
                      Planar.lifted(start, height),
                  ];
            const distance = BuildingScene.intersect(points, BuildingScene.normalOf(points), ray, false);
            if (distance !== null && distance < nearest) {
                nearest = distance;
                picked = { element, surface: "opening", point: BuildingScene.along(ray, distance) };
            }
        }
        return picked;
    }

    private static along(ray: Ray, distance: number): Vector3Dd {
        return ray.getOrigin().add(ray.getDirection().multiply(distance));
    }

    private static intersect(
        points: readonly Vector3Dd[],
        normal: Vector3Dd,
        ray: Ray,
        isOneSided: boolean,
    ): number | null {
        const slope = normal.dotProduct(ray.getDirection());
        if (isOneSided ? slope > -BuildingScene.TOLERANCE : Math.abs(slope) < BuildingScene.TOLERANCE) {
            return null;
        }
        const distance = normal.dotProduct(points[0].subtract(ray.getOrigin())) / slope;
        if (distance <= 0.0) {
            return null;
        }
        const point = BuildingScene.along(ray, distance);
        const isInside = points.every((corner, i) => {
            const side = points[(i + 1) % points.length].subtract(corner);
            return side.crossProduct(point.subtract(corner)).dotProduct(normal) >= -BuildingScene.TOLERANCE;
        });
        return isInside ? distance : null;
    }

    /** The sum of the triangles, which does not fail with three points in a line */
    private static normalOf(points: readonly Vector3Dd[]): Vector3Dd {
        let sum = new Vector3Dd();
        for (let i = 1; i + 1 < points.length; i++) {
            sum = sum.add(points[i].subtract(points[0]).crossProduct(points[i + 1].subtract(points[0])));
        }
        return sum.normalized();
    }

    /** @returns the part of a convex polygon where the depth is not negative */
    public static cutWithPlane(
        points: readonly Vector3Dd[],
        depthOf: (point: Vector3Dd) => number,
    ): readonly Vector3Dd[] {
        const inside: Vector3Dd[] = [];
        points.forEach((point, i) => {
            const next = points[(i + 1) % points.length];
            const depth = depthOf(point);
            const nextDepth = depthOf(next);
            if (depth >= 0.0) {
                inside.push(point);
            }
            if ((depth > 0.0 && nextDepth < 0.0) || (depth < 0.0 && nextDepth > 0.0)) {
                inside.push(point.add(next.subtract(point).multiply(depth / (depth - nextDepth))));
            }
        });
        return inside;
    }

    private static cutWithLine(points: readonly Vector3Dd[], isAlongX: boolean, value: number): readonly Vector3Dd[] {
        const offsetOf = (point: Vector3Dd): number => (isAlongX ? point.y() : point.x()) - value;
        const crossings: Vector3Dd[] = [];
        points.forEach((point, i) => {
            const next = points[(i + 1) % points.length];
            const offset = offsetOf(point);
            const nextOffset = offsetOf(next);
            // Half open, so that a corner in the line counts once
            if (offset < 0.0 !== nextOffset < 0.0) {
                crossings.push(point.add(next.subtract(point).multiply(offset / (offset - nextOffset))));
            }
        });
        return crossings.length === 2 ? crossings : [];
    }
}
