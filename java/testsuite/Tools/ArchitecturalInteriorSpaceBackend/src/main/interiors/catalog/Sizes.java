package interiors.catalog;

import java.util.Map;

/** The sizes of one piece, by their names */
record Sizes(Map<String, Double> values)
{
    double width()
    {
        return values.get(FurnitureKind.WIDTH);
    }

    double depth()
    {
        return values.get(FurnitureKind.DEPTH);
    }

    double height()
    {
        return values.get(FurnitureKind.HEIGHT);
    }

    double diameter()
    {
        return values.get(FurnitureKind.DIAMETER);
    }
}
