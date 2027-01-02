package interiors.rules;

import java.util.List;

import interiors.catalog.Block;
import interiors.catalog.FurnitureKind;
import interiors.catalog.FurniturePlace;
import interiors.model.Furniture;
import interiors.planar.Point;

/**
What a piece of a known kind takes of its space.

@param parts its blocks, as convex prisms
@param outline the rectangle around all of them, counterclockwise
*/
public record FurnitureBody(FurnitureKind kind, List<PlanOutline> parts, List<Point> outline, double bottom, double top)
{
    public static FurnitureBody of(Furniture furniture)
    {
        FurnitureKind kind = furniture.findKind().orElseThrow();
        List<Block> blocks = kind.listBlocks(furniture.parameters());
        double base = furniture.position().z();
        List<PlanOutline> parts = blocks.stream().map(block -> new PlanOutline(furniture.id(),
            block.footprint().stream().map(furniture::placed).toList(),
            base + block.bottom(), base + block.top())).toList();
        double half = kind.widthOf(furniture.parameters()) / 2.0;
        double front = frontOf(blocks);
        double back = kind.place() == FurniturePlace.WALL ? 0.0 : -front;
        List<Point> outline = List.of(new Point(-half, front), new Point(half, front),
            new Point(half, back), new Point(-half, back)).stream().map(furniture::placed).toList();
        return new FurnitureBody(kind, parts, outline, base,
            parts.stream().mapToDouble(PlanOutline::top).max().orElseThrow());
    }

    private static double frontOf(List<Block> blocks)
    {
        return blocks.stream().flatMap(block -> block.footprint().stream()).mapToDouble(Point::y).min().orElseThrow();
    }
}
