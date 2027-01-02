import type { Vector3Dd } from "@vitral/base";
import type { PlanOutline } from "./InteriorTypes";
import { Planar } from "./Planar";

/** What a shape over the building tells: a thing that can be, one that can not, or one that is chosen */
export type FeedbackKind = "valid" | "invalid" | "pending" | "selected" | "hint";

export interface FeedbackShape {
    readonly kind: FeedbackKind;
    /** Flat convex or simple polygons, drawn without hiding what is behind */
    readonly areas: readonly (readonly Vector3Dd[])[];
    /** Pairs of points */
    readonly lines: readonly Vector3Dd[];
}

/** The pieces of some surfaces that get another color */
export interface FeedbackHighlight {
    readonly element: string;
    /** Null for all the ones of the element */
    readonly surface: string | null;
    readonly kind: FeedbackKind;
}

export interface FeedbackLabel {
    readonly place: Vector3Dd;
    readonly text: string;
}

/** What is drawn over the building while it is edited */
export interface EditorFeedback {
    readonly shapes: readonly FeedbackShape[];
    readonly highlights: readonly FeedbackHighlight[];
    readonly labels: readonly FeedbackLabel[];
}

export class FeedbackShapes {
    private constructor() {}

    /** The edges of a volume, and the floor that it takes */
    public static ofOutline(volume: PlanOutline, kind: FeedbackKind): FeedbackShape {
        const { outline, bottom, top } = volume;
        const lines: Vector3Dd[] = [];
        outline.forEach((point, i) => {
            const next = outline[(i + 1) % outline.length];
            lines.push(Planar.lifted(point, bottom), Planar.lifted(next, bottom));
            lines.push(Planar.lifted(point, top), Planar.lifted(next, top));
            lines.push(Planar.lifted(point, bottom), Planar.lifted(point, top));
        });
        return { kind, areas: [outline.map((point) => Planar.lifted(point, bottom))], lines };
    }

    public static ofLoop(points: readonly Vector3Dd[], kind: FeedbackKind): FeedbackShape {
        return { kind, areas: [points], lines: points.flatMap((point, i) => [point, points[(i + 1) % points.length]]) };
    }

    public static ofPath(points: readonly Vector3Dd[], kind: FeedbackKind): FeedbackShape {
        return { kind, areas: [], lines: points.slice(1).flatMap((point, i) => [points[i], point]) };
    }
}
