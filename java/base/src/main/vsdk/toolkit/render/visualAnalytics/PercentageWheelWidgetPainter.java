package vsdk.toolkit.render.visualAnalytics;

// Java basic classes
import java.util.ArrayList;
import java.util.StringTokenizer;

// VSDK classes
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.gui.visualAnalytics.PercentageWheelWidget;
import vsdk.toolkit.gui.visualAnalytics.VisualDoubleVariable;
import vsdk.toolkit.render.gizmo.GizmoPrimitiveSink;
import vsdk.toolkit.render.gizmo.InputGizmo2DPainter;

/**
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
public final class PercentageWheelWidgetPainter
{
    /// Size, in pixels, of the font whose glyphs give the proportions of the
    /// characters of the sector texts
    public static final int SECTOR_TEXT_FONT_SIZE = 20;
    public static final ColorRgb SECTOR_TEXT_COLOR = new ColorRgb(0, 0, 0);
    public static final ColorRgb TITLE_COLOR = new ColorRgb(1, 1, 1);

    /**
    A text, drawn with its baseline starting at a position of the space of
    the widget, turned and scaled.
    */
    public static final class TextPlacement
    {
        private final String text;
        private final double x;
        private final double y;
        private final double rotation;
        private final double scale;
        private final boolean big;
        private final ColorRgb color;

        public TextPlacement(String text, double x, double y, double rotation,
                             double scale, boolean big, ColorRgb color)
        {
            this.text = text;
            this.x = x;
            this.y = y;
            this.rotation = rotation;
            this.scale = scale;
            this.big = big;
            this.color = color;
        }

        public String getText()
        {
            return text;
        }

        public double getX()
        {
            return x;
        }

        public double getY()
        {
            return y;
        }

        /**
        @return angle, in degrees, of the rotation of the text around the
        z axis, clockwise
        */
        public double getRotation()
        {
            return rotation;
        }

        public double getScale()
        {
            return scale;
        }

        /**
        @return true for the texts drawn with the big font (the value or the
        default title at the center), false for the small one
        */
        public boolean isBig()
        {
            return big;
        }

        public ColorRgb getColor()
        {
            return color;
        }
    }

    private PercentageWheelWidgetPainter()
    {
    }

    private static ColorRgb sectorColor(PercentageWheelWidget widget, int i,
                                        ColorRgb normal, ColorRgb selected,
                                        ColorRgb highlighted)
    {
        if ( i == widget.getSelectedSector() ) {
            return selected;
        }
        else if ( i == widget.getHighligtedSector() ) {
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
    public static void paintWheel(GizmoPrimitiveSink out,
                                  PercentageWheelWidget widget)
    {
        if ( out == null || widget == null ) {
            return;
        }
        ArrayList<VisualDoubleVariable> dataset = widget.getDataset().getDoubles();
        double delta = 360.0 / (widget.getAproximationSteps());
        double da = 360.0 / ((double)dataset.size());
        double angle;
        int i;

        // Layer 1: border
        for ( i = 0, angle = 0.0; i < dataset.size(); i++, angle += da ) {
            addSector(out, angle, angle + da, widget.getOuterRadius(),
                widget.getOuterRadius() + widget.getBorderWidth(), 1.0, delta,
                sectorColor(widget, i, widget.getBorderBackgroundColor(),
                    widget.getBorderSelectedColor(),
                    widget.getBorderHighlightedColor()));
        }
        // Layer 2: background
        for ( i = 0, angle = 0.0; i < dataset.size(); i++, angle += da ) {
            addSector(out, angle, angle + da, 0.0, widget.getOuterRadius(),
                1.0, delta, widget.getWheelBackgroundColor());
        }
        // Layer 3: data
        for ( i = 0, angle = 0.0; i < dataset.size(); i++, angle += da ) {
            addSector(out, angle, angle + da, widget.getInnerRadius(),
                widget.getOuterRadius(), dataset.get(i).getCurrentValue(),
                delta, sectorColor(widget, i, widget.getSectorForegroundColor(),
                    widget.getSelectedSectorColor(),
                    widget.getHighlightedSectorColor()));
        }
        // Layer 4: scale lines
        double p;
        double r;
        for ( p = 0; p < 1.0 - VSDK.EPSILON; p += 0.1 ) {
            r = widget.getInnerRadius() +
                p * (widget.getOuterRadius() - widget.getInnerRadius());
            addCircle(out, delta, r, widget.getTrackLineColor());
        }
        // Layer 5: external border and sector separators
        addSector(out, 0.0, 360.0, widget.getOuterRadius(),
            widget.getOuterRadius() + widget.getBorderWidth() / 5.0, 1.0,
            delta, widget.getSectorLineColor());
        double r1 = widget.getInnerRadius();
        double r2 = widget.getOuterRadius() + widget.getBorderWidth();
        for ( i = 0, angle = 0.0; i < dataset.size(); i++, angle += da ) {
            out.addSegment(pointAt(r1, angle), pointAt(r2, angle),
                widget.getSectorLineColor(), 1.0, 0.0);
        }
    }

    private static Vector3Dd pointAt(double r, double angle)
    {
        return new Vector3Dd(r*Math.cos(Math.toRadians(angle)),
            r*Math.sin(Math.toRadians(angle)), 0.0);
    }

    private static void addCircle(GizmoPrimitiveSink out, double delta,
                                  double r, ColorRgb lineColor)
    {
        ArrayList<Vector3Dd> points = new ArrayList<Vector3Dd>();
        double angle;

        for ( angle = 0.0; angle < 360.0 - VSDK.EPSILON; angle += delta ) {
            points.add(pointAt(r, angle));
        }
        for ( int i = 0; i < points.size(); i++ ) {
            out.addSegment(points.get(i), points.get((i + 1) % points.size()),
                lineColor, 1.0, 0.0);
        }
    }

    /**
    Adds the part of a ring between two angles, from the inner radius to the
    fraction (clamped to [0, 1]) of the ring given by a value.
    */
    private static void addSector(GizmoPrimitiveSink out, double startAngle,
                                  double endAngle, double innerRadius,
                                  double outerRadius, double currentValue,
                                  double delta, ColorRgb color)
    {
        ArrayList<Vector3Dd> strip = new ArrayList<Vector3Dd>();
        double angle;
        double dataRadius;

        if ( currentValue < 0.0 ) {
            currentValue = 0.0;
        }
        if ( currentValue > 1.0 ) {
            currentValue = 1.0;
        }
        dataRadius = innerRadius + currentValue*(outerRadius-innerRadius);
        for ( angle = startAngle; angle < endAngle + VSDK.EPSILON; angle += delta ) {
            strip.add(pointAt(innerRadius, angle));
            strip.add(pointAt(dataRadius, angle));
        }
        out.addStrip(strip.toArray(new Vector3Dd[0]), color, 1.0);
    }

    /**
    Lays out the names of the variables, one character at a time, along the
    border of their sectors, from the end angle of each sector backwards,
    each character taking a part of the sector proportional to its width.
    @param widget widget to present
    @param measurer measures the characters, with `SECTOR_TEXT_FONT_SIZE`
    @return the characters, in `SECTOR_TEXT_COLOR` and the small font
    */
    public static ArrayList<TextPlacement> layoutSectorTexts(
        PercentageWheelWidget widget, InputGizmo2DPainter.TextMeasurer measurer)
    {
        ArrayList<TextPlacement> placements = new ArrayList<TextPlacement>();

        if ( widget == null || measurer == null ) {
            return placements;
        }
        ArrayList<VisualDoubleVariable> dataset = widget.getDataset().getDoubles();
        double da = 360.0 / ((double)dataset.size());
        double angle;
        int i;

        for ( i = 0, angle = 0.0; i < dataset.size(); i++, angle += da ) {
            layoutSectorText(placements, dataset.get(i).getName(), angle,
                angle + da, widget.getOuterRadius(), widget.getBorderWidth(),
                measurer);
        }
        return placements;
    }

    private static void layoutSectorText(ArrayList<TextPlacement> placements,
                                         String msg, double startAngle,
                                         double endAngle, double outerRadius,
                                         double borderWidth,
                                         InputGizmo2DPainter.TextMeasurer measurer)
    {
        double scale = borderWidth * 0.8;
        double r = outerRadius + borderWidth/3;
        double da = endAngle - startAngle;
        double[] widthProportions = new double[msg.length()];
        double totalWidth = 0;
        double angle;
        int i;

        // Relative width proportions of the glyphs
        for ( i = 0; i < msg.length(); i++ ) {
            widthProportions[i] = (double)measurer.getTextWidth(
                "" + msg.charAt(i), SECTOR_TEXT_FONT_SIZE) /
                (double)measurer.getTextHeight(SECTOR_TEXT_FONT_SIZE);
            totalWidth = totalWidth + widthProportions[i];
        }
        for ( i = 0; i < msg.length(); i++ ) {
            widthProportions[i] /= totalWidth;
        }
        for ( i = 0, angle = endAngle; i < msg.length(); i++ ) {
            Vector3Dd p = pointAt(r, angle);
            placements.add(new TextPlacement("" + msg.charAt(i), p.x(), p.y(),
                90 - angle, scale, false, SECTOR_TEXT_COLOR));
            angle -= da*widthProportions[i];
        }
    }

    /**
    Lays out the title at the center of the wheel: the default title of the
    widget when no sector is selected, or else the value, in percent, of the
    selected variable and, under it, the lines of its description.
    @param widget widget to present
    @return the texts, in `TITLE_COLOR`, without rotation
    */
    public static ArrayList<TextPlacement> layoutTitle(
        PercentageWheelWidget widget)
    {
        ArrayList<TextPlacement> placements = new ArrayList<TextPlacement>();

        if ( widget == null ) {
            return placements;
        }
        double scale = 0.1 * widget.getInnerRadius();
        double xx;
        double yy;

        if ( widget.getSelectedSector() == -1 ) {
            xx = -widget.getInnerRadius() + 0.05;
            yy = -0.025;
            placements.add(new TextPlacement(widget.getDefaultTitle(), xx, yy,
                0, scale, true, TITLE_COLOR));
            return placements;
        }
        VisualDoubleVariable variable =
            widget.getDataset().getDoubles().get(widget.getSelectedSector());
        double val = variable.getCurrentValue()*100.0;
        double x0 = -widget.getInnerRadius() + 0.13;
        double y0 = 0.065;

        placements.add(new TextPlacement(VSDK.formatDouble(val, 1) + "%", x0,
            y0, 0, scale, true, TITLE_COLOR));

        // The lines of the description are placed relative to the value
        xx = -widget.getInnerRadius() + 0.05;
        yy = 0.02;
        double lineScale = 0.1 * widget.getInnerRadius() * 2;
        StringTokenizer parser = new StringTokenizer(variable.getDescription(), "\n");
        while ( parser.hasMoreElements() ) {
            String token = parser.nextToken();

            placements.add(new TextPlacement(token, x0 + scale*xx,
                y0 + scale*yy, 0, scale*lineScale, false, TITLE_COLOR));
            yy -= 0.05;
        }
        return placements;
    }
}
