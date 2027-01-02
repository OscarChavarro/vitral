package interiors.catalog;

/** The blocks of what keeps things */
final class StorageShapes
{
    private static final String BODY = "body";
    private static final String SHELVES = "shelves";
    private static final String DRAWERS = "drawers";
    private static final String DOORS = "doors";
    private static final double PANEL = 0.02;
    private static final double SHELF_DISTANCE = 0.35;

    private StorageShapes()
    {
    }

    static BlockList bookcase(Sizes sizes)
    {
        return openBox(sizes, -sizes.depth() / 2.0, SHELF_DISTANCE);
    }

    /** With its back in the wall */
    static BlockList wallShelf(Sizes sizes)
    {
        return openBox(sizes, -sizes.depth(), SHELF_DISTANCE);
    }

    private static BlockList openBox(Sizes sizes, double front, double distance)
    {
        double half = sizes.width() / 2.0;
        double back = front + sizes.depth();
        double height = sizes.height();
        BlockList blocks = new BlockList()
            .box(BODY, -half, front, 0.0, -half + PANEL, back, height)
            .box(BODY, half - PANEL, front, 0.0, half, back, height)
            .box(BODY, -half + PANEL, back - PANEL, 0.0, half - PANEL, back, height);
        int count = Math.max(1, (int)Math.round((height - PANEL) / distance));
        for ( int i = 0; i <= count; i++ ) {
            double bottom = (height - PANEL) * i / count;
            blocks.box(SHELVES, -half + PANEL, front, bottom, half - PANEL, back - PANEL, bottom + PANEL);
        }
        return blocks;
    }

    static BlockList drawers(Sizes sizes)
    {
        double half = sizes.width() / 2.0;
        double front = -sizes.depth() / 2.0;
        return new BlockList()
            .box(BODY, -half, front + BlockList.FRONT, 0.0, half, -front, sizes.height())
            .fronts(DRAWERS, -half, half, front, 0.0, sizes.height(), 0.22);
    }

    static BlockList cabinet(Sizes sizes)
    {
        double half = sizes.width() / 2.0;
        double front = -sizes.depth() / 2.0;
        return new BlockList()
            .box(BODY, -half, front + BlockList.FRONT, 0.0, half, -front, sizes.height())
            .fronts(DOORS, -half, 0.0, front, 0.0, sizes.height(), sizes.height())
            .fronts(DOORS, 0.0, half, front, 0.0, sizes.height(), sizes.height());
    }
}
