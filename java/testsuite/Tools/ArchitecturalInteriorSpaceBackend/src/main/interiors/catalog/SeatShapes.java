package interiors.catalog;

/** The blocks of what is for sitting */
final class SeatShapes
{
    private static final String SEAT = "seat";
    private static final String LEGS = "legs";
    private static final String FRAME = "frame";
    /** Height of a seat, when the back is not too low for it */
    private static final double SEAT_HEIGHT = 0.45;
    private static final double SEAT_PART = 0.6;

    private SeatShapes()
    {
    }

    static BlockList classroomChair(Sizes sizes)
    {
        double side = 0.025;
        double lean = 0.08;
        double seat = Math.min(SEAT_HEIGHT, sizes.height() * SEAT_PART);
        double back = sizes.depth() / 2.0;
        return new BlockList()
            .legs(LEGS, sizes.width() - 0.04, sizes.depth() - 0.1, side, seat - 0.03)
            .box(SEAT, -sizes.width() / 2.0, -back, seat - 0.03, sizes.width() / 2.0, back - lean, seat)
            .leaning(SEAT, sizes.width(), side, back, lean, seat, sizes.height());
    }

    static BlockList officeChair(Sizes sizes)
    {
        double seat = Math.min(0.5, sizes.height() * SEAT_PART);
        double half = sizes.width() / 2.0;
        double reach = sizes.depth() / 2.0;
        double back = reach - 0.03;
        BlockList blocks = new BlockList()
            .box(FRAME, -0.03, -0.03, 0.06, 0.03, 0.03, seat - 0.08)
            .box(SEAT, -half + 0.05, -reach + 0.03, seat - 0.08, half - 0.05, back - 0.05, seat)
            .box(FRAME, -0.03, back - 0.05, seat - 0.08, 0.03, back - 0.02, seat + 0.2)
            .leaning(SEAT, sizes.width() - 0.15, 0.06, back, 0.05, seat + 0.12, sizes.height());
        double caster = 0.05;
        for ( int sign : new int[] {-1, 1} ) {
            double innerX = sign > 0 ? 0.03 : -half;
            double innerY = sign > 0 ? 0.03 : -reach;
            double casterX = sign > 0 ? half - caster : -half;
            double casterY = sign > 0 ? reach - caster : -reach;
            blocks.box(FRAME, innerX, -0.02, 0.06, innerX + half - 0.03, 0.02, 0.1)
                .box(FRAME, -0.02, innerY, 0.06, 0.02, innerY + reach - 0.03, 0.1)
                .box(FRAME, casterX, -caster / 2.0, 0.0, casterX + caster, caster / 2.0, 0.06)
                .box(FRAME, -caster / 2.0, casterY, 0.0, caster / 2.0, casterY + caster, 0.06);
        }
        return blocks;
    }

    static BlockList armchair(Sizes sizes)
    {
        double side = 0.04;
        double half = sizes.width() / 2.0;
        double back = sizes.depth() / 2.0;
        double arm = Math.min(0.65, sizes.height() - 0.1);
        double seat = Math.min(SEAT_HEIGHT, arm - 0.1);
        BlockList blocks = new BlockList()
            .legs(FRAME, sizes.width(), sizes.depth(), side, arm - 0.03)
            .box(SEAT, -half + side, -back, seat - 0.1, half - side, back - 0.1, seat)
            .leaning(SEAT, sizes.width() - 2.0 * side, 0.07, back, 0.1, seat, sizes.height());
        for ( double left : new double[] {-half, half - side} ) {
            blocks.box(FRAME, left, -back, arm - 0.03, left + side, back, arm);
        }
        return blocks;
    }

    static BlockList bench(Sizes sizes)
    {
        double half = sizes.width() / 2.0;
        double front = sizes.depth() / 2.0;
        double under = sizes.height() - 0.05;
        double inset = 0.1;
        return new BlockList()
            .box(SEAT, -half, -front, under, half, front, sizes.height())
            .box(LEGS, -half + inset, -front + 0.03, 0.0, -half + inset + 0.05, front - 0.03, under)
            .box(LEGS, half - inset - 0.05, -front + 0.03, 0.0, half - inset, front - 0.03, under);
    }
}
