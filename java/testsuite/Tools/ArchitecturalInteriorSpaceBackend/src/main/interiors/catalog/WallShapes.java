package interiors.catalog;

/** The blocks of what hangs from a wall. Their back is in y = 0 */
final class WallShapes
{
    private static final String FRAME = "frame";

    private WallShapes()
    {
    }

    static BlockList blackboard(Sizes sizes)
    {
        double half = sizes.width() / 2.0;
        return new BlockList()
            .box("board", -half, -0.03, 0.04, half, 0.0, sizes.height())
            .box(FRAME, -half, -0.08, 0.0, half, 0.0, 0.04);
    }

    static BlockList screen(Sizes sizes)
    {
        double half = sizes.width() / 2.0;
        double rail = sizes.height() - 0.1;
        return new BlockList()
            .box(FRAME, -half, -0.1, rail, half, 0.0, sizes.height())
            .box("screen", -half + 0.05, -0.06, 0.0, half - 0.05, -0.05, rail);
    }

    static BlockList panel(Sizes sizes)
    {
        double half = sizes.width() / 2.0;
        return new BlockList().box("panel", -half, -sizes.depth(), 0.0, half, 0.0, sizes.height());
    }

    static BlockList coatRack(Sizes sizes)
    {
        double half = sizes.width() / 2.0;
        double side = 0.02;
        BlockList blocks = new BlockList().box("board", -half, -side, 0.0, half, 0.0, 0.1);
        int count = Math.max(2, (int)Math.round(sizes.width() / 0.2));
        for ( int i = 0; i < count; i++ ) {
            double center = -half + sizes.width() * (i + 0.5) / count;
            blocks.box("hooks", center - side / 2.0, -0.1, 0.04, center + side / 2.0, -side, 0.04 + side);
        }
        return blocks;
    }
}
