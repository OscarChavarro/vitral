import { Vector3Dd } from "@vitral/base";
import { BuildingScene, type ScenePolygon } from "./BuildingScene";
import { LightColor } from "./LightColor";

type Color = readonly [number, number, number];

/** A small part of a surface, with the light that the screen shows at each corner, from 0 to 1 */
export interface LitPiece {
    readonly points: readonly Vector3Dd[];
    readonly lights: readonly Color[];
}

interface Lamp {
    readonly center: Vector3Dd;
    readonly normal: Vector3Dd;
    readonly area: number;
    /** W / m^2 in each channel, over pi */
    readonly radiance: Color;
}

/**
The light that arrives directly from the lamps of a building to its surfaces, as an idea of how the rooms will look: what
the surfaces give back to each other is of the radiosity. The walls stop it, as they are seen from above, so it goes
through the doors but it does not know of their height. The furniture does not stop it.

Each surface is divided, and its pieces are kept while the building does not change.
*/
export class LampShading {
    private static readonly PIECE_SIZE = 0.5;
    /** W / m^2 that the screen shows at 63 % */
    private static readonly EXPOSURE = 1.0;
    /** A lamp that gives less than this, in W / m^2, is not counted */
    private static readonly SMALLEST_LIGHT = 0.02;
    /** The ends of a ray are moved this much from their surfaces */
    private static readonly GAP = 0.02;
    /** What is seen without any lamp */
    private static readonly AMBIENT = 0.5;

    private readonly lamps: readonly Lamp[];
    /** X and Y of the two ends of each one */
    private readonly obstacles: Float64Array;
    private readonly pieces = new WeakMap<ScenePolygon, readonly LitPiece[]>();

    public constructor(scene: BuildingScene) {
        this.lamps = scene.listGlowing().map(({ points, normal, emittance }) => ({
            center: points
                .reduce((sum, point) => sum.add(point), new Vector3Dd())
                .multiply(1.0 / points.length)
                .add(normal.multiply(LampShading.GAP)),
            normal,
            area: LampShading.areaOf(points),
            radiance: emittance!.map((value) => value / Math.PI) as unknown as Color,
        }));
        const walls = this.lamps.length === 0 ? [] : scene.listObstacles(false);
        this.obstacles = new Float64Array(walls.flatMap(({ start, end }) => [start.x, start.y, end.x, end.y]));
    }

    public hasLamps(): boolean {
        return this.lamps.length > 0;
    }

    public getPieces(polygon: ScenePolygon): readonly LitPiece[] {
        let pieces = this.pieces.get(polygon);
        if (pieces === undefined) {
            // The neighbor pieces have the same corners
            const known = new Map<string, Color>();
            const lightOf = (point: Vector3Dd): Color => {
                const key = [point.x(), point.y(), point.z()].map((value) => Math.round(value * 1.0e4)).join();
                const light = known.get(key) ?? this.lightAt(point, polygon.normal);
                known.set(key, light);
                return light;
            };
            pieces = LampShading.divide(polygon.points).map((points) => ({ points, lights: points.map(lightOf) }));
            this.pieces.set(polygon, pieces);
        }
        return pieces;
    }

    private lightAt(point: Vector3Dd, normal: Vector3Dd): Color {
        const place = point.add(normal.multiply(LampShading.GAP));
        const [x, y, z] = [place.x(), place.y(), place.z()];
        const [normalX, normalY, normalZ] = [normal.x(), normal.y(), normal.z()];
        const sum = [0.0, 0.0, 0.0];
        for (const { center, normal: lampNormal, area, radiance } of this.lamps) {
            const [rayX, rayY, rayZ] = [center.x() - x, center.y() - y, center.z() - z];
            const squared = rayX * rayX + rayY * rayY + rayZ * rayZ;
            const atPlace = rayX * normalX + rayY * normalY + rayZ * normalZ;
            const atLamp = -(rayX * lampNormal.x() + rayY * lampNormal.y() + rayZ * lampNormal.z());
            if (atPlace <= 0.0 || atLamp <= 0.0) {
                continue;
            }
            // The area keeps it finite beside the lamp
            const factor = (area * atPlace * atLamp) / (squared * (squared + area / Math.PI));
            if (factor * Math.max(...radiance) < LampShading.SMALLEST_LIGHT || this.isHidden(place, center)) {
                continue;
            }
            radiance.forEach((value, i) => (sum[i] += value * factor));
        }
        const { AMBIENT, EXPOSURE } = LampShading;
        return sum.map(
            (value) => AMBIENT + (1.0 - AMBIENT) * LightColor.toScreen(1.0 - Math.exp(-value / EXPOSURE)),
        ) as unknown as Color;
    }

    private isHidden(from: Vector3Dd, to: Vector3Dd): boolean {
        const fromX = from.x();
        const fromY = from.y();
        const directionX = to.x() - fromX;
        const directionY = to.y() - fromY;
        const { obstacles } = this;
        for (let i = 0; i < obstacles.length; i += 4) {
            const startX = obstacles[i] - fromX;
            const startY = obstacles[i + 1] - fromY;
            const endX = obstacles[i + 2] - fromX;
            const endY = obstacles[i + 3] - fromY;
            const sideOfStart = directionX * startY - directionY * startX;
            const sideOfEnd = directionX * endY - directionY * endX;
            if (sideOfStart * sideOfEnd >= 0.0) {
                continue;
            }
            const alongX = endX - startX;
            const alongY = endY - startY;
            const sideOfFrom = alongY * startX - alongX * startY;
            const sideOfTo = sideOfFrom + alongX * directionY - alongY * directionX;
            if (sideOfFrom * sideOfTo < 0.0) {
                return true;
            }
        }
        return false;
    }

    /** The parts of a polygon in the cells of a grid of the space, so that the neighbors have the same corners */
    private static divide(polygon: readonly Vector3Dd[]): readonly (readonly Vector3Dd[])[] {
        const size = LampShading.PIECE_SIZE;
        let parts: (readonly Vector3Dd[])[] = [polygon];
        for (const axis of [new Vector3Dd(1.0, 0.0, 0.0), new Vector3Dd(0.0, 1.0, 0.0), new Vector3Dd(0.0, 0.0, 1.0)]) {
            parts = parts.flatMap((part) => {
                const places = part.map((point) => point.dotProduct(axis));
                const last = Math.max(...places);
                const slices: (readonly Vector3Dd[])[] = [];
                let rest = part;
                for (
                    let cut = (Math.floor(Math.min(...places) / size + 1.0e-6) + 1.0) * size;
                    cut < last - 1.0e-6;
                    cut += size
                ) {
                    slices.push(BuildingScene.cutWithPlane(rest, (point) => cut - point.dotProduct(axis)));
                    rest = BuildingScene.cutWithPlane(rest, (point) => point.dotProduct(axis) - cut);
                }
                return [...slices, rest].filter((slice) => slice.length >= 3);
            });
        }
        return parts;
    }

    private static areaOf(points: readonly Vector3Dd[]): number {
        let sum = new Vector3Dd();
        for (let i = 1; i + 1 < points.length; i++) {
            sum = sum.add(points[i].subtract(points[0]).crossProduct(points[i + 1].subtract(points[0])));
        }
        return sum.length() / 2.0;
    }
}
