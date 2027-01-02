package interiors.catalog;

import java.util.List;

import interiors.planar.Point;

/** The blocks of what has a top to work on */
final class TableShapes
{
    private static final String TOP = "top";
    private static final String EDGE = "edge";
    private static final String LEGS = "legs";
    private static final String BODY = "body";
    private static final String DRAWERS = "drawers";
    private static final double THICKNESS = 0.04;
    private static final double PANEL = 0.03;
    private static final double PEDESTAL = 0.4;
    private static final double DRAWER_HEIGHT = 0.24;

    private TableShapes()
    {
    }

    static BlockList classroomTable(Sizes sizes)
    {
        double half = sizes.width() / 2.0;
        double front = sizes.depth() / 2.0;
        double under = sizes.height() - THICKNESS;
        double side = 0.04;
        BlockList blocks = new BlockList()
            .slab(TOP, EDGE, -half, -front, under, half, front, sizes.height())
            .legs(LEGS, sizes.width() - 0.02, sizes.depth() - 0.02, side, under);
        for ( double rail : new double[] {-front + 0.02, front - 0.04} ) {
            blocks.box(LEGS, -half + 0.01 + side, rail, under - 0.08, half - 0.01 - side, rail + 0.02, under);
        }
        return blocks;
    }

    static BlockList desk(Sizes sizes)
    {
        double half = sizes.width() / 2.0;
        double front = sizes.depth() / 2.0;
        double under = sizes.height() - THICKNESS;
        BlockList blocks = new BlockList()
            .slab(TOP, EDGE, -half, -front, under, half, front, sizes.height())
            .box(BODY, -half, -front + 0.03, 0.0, -half + PANEL, front, under)
            .box(BODY, -half + PANEL, front - PANEL, 0.25, half - PEDESTAL, front, under);
        return pedestal(blocks, half - PEDESTAL, half, -front + 0.03, front, under);
    }

    /** Its free corner is the one at the front and at the right */
    static BlockList cornerDesk(Sizes sizes)
    {
        double half = sizes.width() / 2.0;
        double front = sizes.depth() / 2.0;
        double under = sizes.height() - THICKNESS;
        double arm = 0.6;
        double cut = 0.25;
        double right = -half + arm;
        double inner = front - arm;
        BlockList blocks = new BlockList()
            .slab(TOP, EDGE, -half, inner, under, half, front, sizes.height())
            .slab(TOP, EDGE, -half, -front, under, right, inner, sizes.height())
            .column(TOP, EDGE, List.of(new Point(right, inner - cut), new Point(right + cut, inner),
                new Point(right, inner)), under, sizes.height())
            .box(BODY, half - PANEL, inner + 0.03, 0.0, half, front, under)
            .box(BODY, -half + PANEL, front - PANEL, 0.0, half - PANEL, front, under)
            .box(BODY, -half, -front + PEDESTAL, 0.0, -half + PANEL, front, under);
        // Its drawers open to the right, to who sits in the corner
        blocks.box(BODY, -half, -front, 0.0, right - 0.05, -front + PEDESTAL, under);
        int count = 3;
        for ( int i = 0; i < count; i++ ) {
            blocks.box(DRAWERS, right - 0.05, -front + 0.01, under * i / count + 0.01,
                right - 0.03, -front + PEDESTAL - 0.01, under * (i + 1) / count - 0.01);
        }
        return blocks;
    }

    static BlockList roundTable(Sizes sizes)
    {
        double radius = sizes.diameter() / 2.0;
        double under = sizes.height() - THICKNESS;
        // The corners of a polygon are in its circle, and its sides inside
        return new BlockList()
            .disk(TOP, EDGE, 16, radius, under, sizes.height())
            .disk(LEGS, LEGS, 8, 0.05, 0.03, under)
            .disk(LEGS, LEGS, 8, radius * 0.5, 0.0, 0.03);
    }

    static BlockList counter(Sizes sizes)
    {
        double half = sizes.width() / 2.0;
        double front = sizes.depth() / 2.0;
        double under = sizes.height() - THICKNESS;
        return new BlockList()
            .slab(TOP, EDGE, -half, -front, under, half, front, sizes.height())
            .box(BODY, -half, -front + 0.1, 0.0, half, front, under);
    }

    private static BlockList pedestal(
        BlockList blocks, double left, double right, double front, double back, double top)
    {
        return blocks.box(BODY, left, front + BlockList.FRONT, 0.0, right, back, top)
            .fronts(DRAWERS, left, right, front, 0.0, top, DRAWER_HEIGHT);
    }
}
