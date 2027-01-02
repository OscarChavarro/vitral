package interiors.catalog;

import java.util.ArrayList;
import java.util.List;

import interiors.planar.Point;

/** Makes the blocks of a piece */
final class BlockList
{
    private final List<Block> blocks = new ArrayList<>();

    List<Block> getBlocks()
    {
        return blocks;
    }

    BlockList box(String slot, double left, double front, double bottom, double right, double back, double top)
    {
        return slab(slot, slot, left, front, bottom, right, back, top);
    }

    /** A box whose top and bottom have another slot than its sides */
    BlockList slab(String ends, String sides,
        double left, double front, double bottom, double right, double back, double top)
    {
        return column(ends, sides, List.of(new Point(left, front), new Point(right, front),
            new Point(right, back), new Point(left, back)), bottom, top);
    }

    BlockList column(String ends, String sides, List<Point> outline, double bottom, double top)
    {
        blocks.add(new Block(outline, true, bottom, top, ends, sides));
        return this;
    }

    /** A regular polygon around the vertical axis of the piece */
    BlockList disk(String ends, String sides, int count, double radius, double bottom, double top)
    {
        List<Point> outline = new ArrayList<>();
        for ( int i = 0; i < count; i++ ) {
            double angle = 2.0 * Math.PI * (i + 0.5) / count;
            outline.add(new Point(radius * Math.cos(angle), radius * Math.sin(angle)));
        }
        return column(ends, sides, outline, bottom, top);
    }

    /** Four equal square legs in the corners of a rectangle with its center in the origin */
    BlockList legs(String slot, double width, double depth, double side, double top)
    {
        for ( double left : new double[] {-width / 2.0, width / 2.0 - side} ) {
            for ( double front : new double[] {-depth / 2.0, depth / 2.0 - side} ) {
                box(slot, left, front, 0.0, left + side, front + side, top);
            }
        }
        return this;
    }

    /** The back of a seat, which is inclined: its lower end is `lean` before its upper one, which ends in `back` */
    BlockList leaning(String slot, double width, double thickness, double back, double lean, double bottom, double top)
    {
        blocks.add(new Block(List.of(
            new Point(back - lean - thickness, bottom), new Point(back - lean, bottom),
            new Point(back, top), new Point(back - thickness, top)),
            false, -width / 2.0, width / 2.0, slot, slot));
        return this;
    }

    /** Fronts of the same height with a slit between them, one over another, which stand out of a box */
    BlockList fronts(String slot, double left, double right, double front, double bottom, double top, double height)
    {
        int count = Math.max(1, (int)Math.round((top - bottom) / height));
        double step = (top - bottom) / count;
        for ( int i = 0; i < count; i++ ) {
            box(slot, left + SLIT, front, bottom + i * step + SLIT, right - SLIT, front + FRONT,
                bottom + (i + 1) * step - SLIT);
        }
        return this;
    }

    /** Thickness of the doors and the fronts of the drawers */
    static final double FRONT = 0.02;
    private static final double SLIT = 0.01;
}
