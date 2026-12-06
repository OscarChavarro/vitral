import { Math as JavaMath } from "../../../../java/lang/Math.js";
import { StringTokenizer } from "../../../../java/util/StringTokenizer.js";
import { VSDK } from "../../common/VSDK.js";
import { ColorRgb } from "../../common/color/ColorRgb.js";
import { Vector3Dd } from "../../common/linealAlgebra/Vector3Dd.js";
import type { PercentageWheelWidget } from "../../gui/visualAnalytics/PercentageWheelWidget.js";
import type { GizmoPrimitiveSink } from "../gizmo/GizmoPrimitiveSink.js";
import type { InputGizmo2DPainter } from "../gizmo/InputGizmo2DPainter.js";

/**
Port of `PercentageWheelWidgetPainter.TextPlacement`: a text, drawn with its
baseline starting at a position of the space of the widget, turned and
scaled.
*/
class PercentageWheelWidgetPainterTextPlacement {
    public constructor(
        private readonly text: string,
        private readonly x: number,
        private readonly y: number,
        private readonly rotation: number,
        private readonly scale: number,
        private readonly big: boolean,
        private readonly color: ColorRgb,
    ) {}

    public getText(): string {
        return this.text;
    }

    public getX(): number {
        return this.x;
    }

    public getY(): number {
        return this.y;
    }

    /**
    @return angle, in degrees, of the rotation of the text around the z axis,
    clockwise
    */
    public getRotation(): number {
        return this.rotation;
    }

    public getScale(): number {
        return this.scale;
    }

    /**
    @return true for the texts drawn with the big font (the value or the
    default title at the center), false for the small one
    */
    public isBig(): boolean {
        return this.big;
    }

    public getColor(): ColorRgb {
        return this.color;
    }
}

/**
Port of `vsdk.toolkit.render.visualAnalytics.PercentageWheelWidgetPainter`.

Presentation of a `PercentageWheelWidget`, shared by every adapter that
draws it. The wheel has one sector for each variable of its dataset, and is
given in the space of the widget (centered at the origin, before its
position and scale are applied), over the plane z = 0, in layers that must
be drawn in order without the depth test (`paintWheel`):

1. The border of each sector, from the outer radius, in the border color
   (or the one of the selected or highlighted sector).
2. The background of each sector, from the center to the outer radius.
3. The value of each sector, from the inner radius to the fraction of the
   ring the value of its variable gives, in the foreground color (or the
   one of the selected or highlighted sector).
4. The scale: circles at each tenth of the ring.
5. The external track and the lines that separate the sectors.

The texts are given as placements of single line texts (`TextPlacement`):
the name of each variable, one character at a time, along the border of its
sector (`layoutSectorTexts`), and the title at the center (`layoutTitle`):
the default title of the widget, or the value of the selected variable and
the lines of its description. Each adapter draws them with its own fonts.
*/
export class PercentageWheelWidgetPainter {
    /// Size, in pixels, of the font whose glyphs give the proportions of the
    /// characters of the sector texts
    public static readonly SECTOR_TEXT_FONT_SIZE = 20;
    public static readonly SECTOR_TEXT_COLOR = new ColorRgb(0, 0, 0);
    public static readonly TITLE_COLOR = new ColorRgb(1, 1, 1);

    private constructor() {}

    private static sectorColor(
        widget: PercentageWheelWidget,
        i: number,
        normal: ColorRgb,
        selected: ColorRgb,
        highlighted: ColorRgb,
    ): ColorRgb {
        if (i === widget.getSelectedSector()) {
            return selected;
        } else if (i === widget.getHighligtedSector()) {
            return highlighted;
        }
        return normal;
    }

    /**
    Adds the layers of the wheel, in drawing order (see the class
    description).
    @param out sink receiving the primitives, one pixel wide lines and
    triangle strips
    @param widget widget to present
    */
    public static paintWheel(out: GizmoPrimitiveSink | null, widget: PercentageWheelWidget | null): void {
        if (out === null || widget === null) {
            return;
        }
        const P = PercentageWheelWidgetPainter;
        const dataset = widget.getDataset().getDoubles();
        const delta = 360.0 / widget.getAproximationSteps();
        const da = 360.0 / dataset.size();
        let angle: number;
        let i: number;

        // Layer 1: border
        for (i = 0, angle = 0.0; i < dataset.size(); i++, angle += da) {
            P.addSector(
                out,
                angle,
                angle + da,
                widget.getOuterRadius(),
                widget.getOuterRadius() + widget.getBorderWidth(),
                1.0,
                delta,
                P.sectorColor(
                    widget,
                    i,
                    widget.getBorderBackgroundColor(),
                    widget.getBorderSelectedColor(),
                    widget.getBorderHighlightedColor(),
                ),
            );
        }
        // Layer 2: background
        for (i = 0, angle = 0.0; i < dataset.size(); i++, angle += da) {
            P.addSector(
                out,
                angle,
                angle + da,
                0.0,
                widget.getOuterRadius(),
                1.0,
                delta,
                widget.getWheelBackgroundColor(),
            );
        }
        // Layer 3: data
        for (i = 0, angle = 0.0; i < dataset.size(); i++, angle += da) {
            P.addSector(
                out,
                angle,
                angle + da,
                widget.getInnerRadius(),
                widget.getOuterRadius(),
                dataset.get(i)!.getCurrentValue(),
                delta,
                P.sectorColor(
                    widget,
                    i,
                    widget.getSectorForegroundColor(),
                    widget.getSelectedSectorColor(),
                    widget.getHighlightedSectorColor(),
                ),
            );
        }
        // Layer 4: scale lines
        let p: number;
        let r: number;
        for (p = 0; p < 1.0 - VSDK.EPSILON; p += 0.1) {
            r = widget.getInnerRadius() + p * (widget.getOuterRadius() - widget.getInnerRadius());
            P.addCircle(out, delta, r, widget.getTrackLineColor());
        }
        // Layer 5: external border and sector separators
        P.addSector(
            out,
            0.0,
            360.0,
            widget.getOuterRadius(),
            widget.getOuterRadius() + widget.getBorderWidth() / 5.0,
            1.0,
            delta,
            widget.getSectorLineColor(),
        );
        const r1 = widget.getInnerRadius();
        const r2 = widget.getOuterRadius() + widget.getBorderWidth();
        for (i = 0, angle = 0.0; i < dataset.size(); i++, angle += da) {
            out.addSegment(P.pointAt(r1, angle), P.pointAt(r2, angle), widget.getSectorLineColor(), 1.0, 0.0);
        }
    }

    private static pointAt(r: number, angle: number): Vector3Dd {
        return new Vector3Dd(r * Math.cos(JavaMath.toRadians(angle)), r * Math.sin(JavaMath.toRadians(angle)), 0.0);
    }

    private static addCircle(out: GizmoPrimitiveSink, delta: number, r: number, lineColor: ColorRgb): void {
        const points: Vector3Dd[] = [];
        let angle: number;

        for (angle = 0.0; angle < 360.0 - VSDK.EPSILON; angle += delta) {
            points.push(PercentageWheelWidgetPainter.pointAt(r, angle));
        }
        for (let i = 0; i < points.length; i++) {
            out.addSegment(points[i]!, points[(i + 1) % points.length]!, lineColor, 1.0, 0.0);
        }
    }

    /**
    Adds the part of a ring between two angles, from the inner radius to the
    fraction (clamped to [0, 1]) of the ring given by a value.
    */
    private static addSector(
        out: GizmoPrimitiveSink,
        startAngle: number,
        endAngle: number,
        innerRadius: number,
        outerRadius: number,
        currentValue: number,
        delta: number,
        color: ColorRgb,
    ): void {
        const strip: Vector3Dd[] = [];
        let angle: number;

        if (currentValue < 0.0) {
            currentValue = 0.0;
        }
        if (currentValue > 1.0) {
            currentValue = 1.0;
        }
        const dataRadius = innerRadius + currentValue * (outerRadius - innerRadius);
        for (angle = startAngle; angle < endAngle + VSDK.EPSILON; angle += delta) {
            strip.push(PercentageWheelWidgetPainter.pointAt(innerRadius, angle));
            strip.push(PercentageWheelWidgetPainter.pointAt(dataRadius, angle));
        }
        out.addStrip(strip, color, 1.0);
    }

    /**
    Lays out the names of the variables, one character at a time, along the
    border of their sectors, from the end angle of each sector backwards,
    each character taking a part of the sector proportional to its width.
    @param widget widget to present
    @param measurer measures the characters, with `SECTOR_TEXT_FONT_SIZE`
    @return the characters, in `SECTOR_TEXT_COLOR` and the small font
    */
    public static layoutSectorTexts(
        widget: PercentageWheelWidget | null,
        measurer: InputGizmo2DPainter.TextMeasurer | null,
    ): PercentageWheelWidgetPainter.TextPlacement[] {
        const placements: PercentageWheelWidgetPainter.TextPlacement[] = [];

        if (widget === null || measurer === null) {
            return placements;
        }
        const dataset = widget.getDataset().getDoubles();
        const da = 360.0 / dataset.size();
        let angle: number;
        let i: number;

        for (i = 0, angle = 0.0; i < dataset.size(); i++, angle += da) {
            PercentageWheelWidgetPainter.layoutSectorText(
                placements,
                dataset.get(i)!.getName()!,
                angle,
                angle + da,
                widget.getOuterRadius(),
                widget.getBorderWidth(),
                measurer,
            );
        }
        return placements;
    }

    private static layoutSectorText(
        placements: PercentageWheelWidgetPainter.TextPlacement[],
        msg: string,
        startAngle: number,
        endAngle: number,
        outerRadius: number,
        borderWidth: number,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        const fontSize = PercentageWheelWidgetPainter.SECTOR_TEXT_FONT_SIZE;
        const scale = borderWidth * 0.8;
        const r = outerRadius + borderWidth / 3;
        const da = endAngle - startAngle;
        const widthProportions: number[] = new Array<number>(msg.length).fill(0);
        let totalWidth = 0;
        let angle: number;
        let i: number;

        // Relative width proportions of the glyphs
        for (i = 0; i < msg.length; i++) {
            widthProportions[i] = measurer.getTextWidth(msg.charAt(i), fontSize) / measurer.getTextHeight(fontSize);
            totalWidth = totalWidth + widthProportions[i]!;
        }
        for (i = 0; i < msg.length; i++) {
            widthProportions[i]! /= totalWidth;
        }
        for (i = 0, angle = endAngle; i < msg.length; i++) {
            const p = PercentageWheelWidgetPainter.pointAt(r, angle);
            placements.push(
                new PercentageWheelWidgetPainter.TextPlacement(
                    msg.charAt(i),
                    p.x(),
                    p.y(),
                    90 - angle,
                    scale,
                    false,
                    PercentageWheelWidgetPainter.SECTOR_TEXT_COLOR,
                ),
            );
            angle -= da * widthProportions[i]!;
        }
    }

    /**
    Lays out the title at the center of the wheel: the default title of the
    widget when no sector is selected, or else the value, in percent, of the
    selected variable and, under it, the lines of its description.
    @param widget widget to present
    @return the texts, in `TITLE_COLOR`, without rotation
    */
    public static layoutTitle(widget: PercentageWheelWidget | null): PercentageWheelWidgetPainter.TextPlacement[] {
        const placements: PercentageWheelWidgetPainter.TextPlacement[] = [];

        if (widget === null) {
            return placements;
        }
        const TITLE_COLOR = PercentageWheelWidgetPainter.TITLE_COLOR;
        const scale = 0.1 * widget.getInnerRadius();
        let xx: number;
        let yy: number;

        if (widget.getSelectedSector() === -1) {
            xx = -widget.getInnerRadius() + 0.05;
            yy = -0.025;
            placements.push(
                new PercentageWheelWidgetPainter.TextPlacement(
                    widget.getDefaultTitle(),
                    xx,
                    yy,
                    0,
                    scale,
                    true,
                    TITLE_COLOR,
                ),
            );
            return placements;
        }
        const variable = widget.getDataset().getDoubles().get(widget.getSelectedSector())!;
        const val = variable.getCurrentValue() * 100.0;
        const x0 = -widget.getInnerRadius() + 0.13;
        const y0 = 0.065;

        placements.push(
            new PercentageWheelWidgetPainter.TextPlacement(
                VSDK.formatDouble(val, 1) + "%",
                x0,
                y0,
                0,
                scale,
                true,
                TITLE_COLOR,
            ),
        );

        // The lines of the description are placed relative to the value
        xx = -widget.getInnerRadius() + 0.05;
        yy = 0.02;
        const lineScale = 0.1 * widget.getInnerRadius() * 2;
        const parser = new StringTokenizer(variable.getDescription()!, "\n");
        while (parser.hasMoreTokens()) {
            const token = parser.nextToken().toString();

            placements.push(
                new PercentageWheelWidgetPainter.TextPlacement(
                    token,
                    x0 + scale * xx,
                    y0 + scale * yy,
                    0,
                    scale * lineScale,
                    false,
                    TITLE_COLOR,
                ),
            );
            yy -= 0.05;
        }
        return placements;
    }
}

export namespace PercentageWheelWidgetPainter {
    export const TextPlacement = PercentageWheelWidgetPainterTextPlacement;
    export type TextPlacement = PercentageWheelWidgetPainterTextPlacement;
}
