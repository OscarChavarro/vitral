import { RGBAImageUncompressed, Vector3Dd } from "@vitral/base";
import type { CatalogPiece } from "./InteriorTypes";
import { LightColor } from "./LightColor";

interface ImagePoint {
    readonly x: number;
    readonly y: number;
    readonly depth: number;
}

/** Draws the picture of a piece of furniture for the catalog, from its model: as it is seen from its front and above */
export class FurnitureIcon {
    public static readonly SIZE = 48;
    /** Samples of each pixel, in each direction */
    private static readonly SAMPLES = 3;
    private static readonly MARGIN = 2;
    /** To the eye */
    private static readonly VIEW = new Vector3Dd(-0.55, -1.0, 0.65).normalized();
    private static readonly LIGHT = new Vector3Dd(-0.2, -0.55, 0.8).normalized();
    private static readonly SHADE = 0.55;

    private constructor() {}

    public static draw(piece: CatalogPiece): RGBAImageUncompressed {
        const { SIZE, SAMPLES, VIEW, LIGHT, SHADE } = FurnitureIcon;
        const count = SIZE * SAMPLES;
        const right = new Vector3Dd(0.0, 0.0, 1.0).crossProduct(VIEW).normalized();
        const up = VIEW.crossProduct(right);
        const faces = piece.faces.map(({ slot, corners }) => ({
            slot,
            points: corners.map(([x, y, z]) => new Vector3Dd(x, y, z)),
        }));
        const project = FurnitureIcon.fit(
            faces.flatMap(({ points }) => points),
            right,
            up,
            count,
        );

        const depths = new Float64Array(count * count).fill(Number.NEGATIVE_INFINITY);
        const colors = new Float64Array(3 * count * count);
        for (const { slot, points } of faces) {
            const normal = points[1].subtract(points[0]).crossProduct(points[2].subtract(points[0])).normalized();
            if (normal.dotProduct(VIEW) <= 0.0) {
                continue;
            }
            const light = 1.0 - SHADE * (0.5 - 0.5 * normal.dotProduct(LIGHT));
            const reflectance = piece.slots.find(({ name }) => name === slot)!.reflectance;
            const color = [reflectance.red, reflectance.green, reflectance.blue].map(
                (value) => 255.0 * light * LightColor.toScreen(value),
            );
            const corners = points.map(project);
            for (let i = 1; i + 1 < corners.length; i++) {
                FurnitureIcon.fill([corners[0], corners[i], corners[i + 1]], color, count, depths, colors);
            }
        }
        return FurnitureIcon.average(depths, colors, count);
    }

    /** @returns what gives the place of a point in an image where all of them are seen */
    private static fit(
        points: readonly Vector3Dd[],
        right: Vector3Dd,
        up: Vector3Dd,
        count: number,
    ): (point: Vector3Dd) => ImagePoint {
        const across = points.map((point) => point.dotProduct(right));
        const along = points.map((point) => point.dotProduct(up));
        const [left, low] = [Math.min(...across), Math.min(...along)];
        const [width, height] = [Math.max(...across) - left, Math.max(...along) - low];
        const room = count - 2.0 * FurnitureIcon.MARGIN * FurnitureIcon.SAMPLES;
        const scale = room / Math.max(width, height);
        return (point) => ({
            x: count / 2.0 + (point.dotProduct(right) - left - width / 2.0) * scale,
            y: count / 2.0 - (point.dotProduct(up) - low - height / 2.0) * scale,
            depth: point.dotProduct(FurnitureIcon.VIEW),
        });
    }

    /** The nearest piece stays in each sample */
    private static fill(
        [first, second, third]: readonly ImagePoint[],
        color: readonly number[],
        count: number,
        depths: Float64Array,
        colors: Float64Array,
    ): void {
        const area = (second.x - first.x) * (third.y - first.y) - (second.y - first.y) * (third.x - first.x);
        if (area === 0.0) {
            return;
        }
        const clamp = (value: number): number => Math.max(0, Math.min(count - 1, value));
        const xValues = [first.x, second.x, third.x];
        const yValues = [first.y, second.y, third.y];
        for (let row = clamp(Math.floor(Math.min(...yValues))); row <= clamp(Math.ceil(Math.max(...yValues))); row++) {
            const y = row + 0.5;
            for (let k = clamp(Math.floor(Math.min(...xValues))); k <= clamp(Math.ceil(Math.max(...xValues))); k++) {
                const x = k + 0.5;
                const ofSecond = ((x - first.x) * (third.y - first.y) - (y - first.y) * (third.x - first.x)) / area;
                const ofThird = ((second.x - first.x) * (y - first.y) - (second.y - first.y) * (x - first.x)) / area;
                const ofFirst = 1.0 - ofSecond - ofThird;
                const depth = ofFirst * first.depth + ofSecond * second.depth + ofThird * third.depth;
                const index = row * count + k;
                if (ofFirst >= 0.0 && ofSecond >= 0.0 && ofThird >= 0.0 && depth > depths[index]) {
                    depths[index] = depth;
                    colors.set(color, 3 * index);
                }
            }
        }
    }

    private static average(depths: Float64Array, colors: Float64Array, count: number): RGBAImageUncompressed {
        const { SIZE, SAMPLES } = FurnitureIcon;
        const image = new RGBAImageUncompressed();
        image.init(SIZE, SIZE);
        for (let y = 0; y < SIZE; y++) {
            for (let x = 0; x < SIZE; x++) {
                const sum = [0.0, 0.0, 0.0];
                let covered = 0;
                for (let i = 0; i < SAMPLES * SAMPLES; i++) {
                    const index = (y * SAMPLES + Math.floor(i / SAMPLES)) * count + x * SAMPLES + (i % SAMPLES);
                    if (depths[index] !== Number.NEGATIVE_INFINITY) {
                        covered++;
                        sum.forEach((_, channel) => (sum[channel] += colors[3 * index + channel]));
                    }
                }
                const [red, green, blue] = sum.map((value) => Math.round(value / Math.max(covered, 1)));
                image.putPixel(x, y, red, green, blue, Math.round((255.0 * covered) / (SAMPLES * SAMPLES)));
            }
        }
        return image;
    }
}
