package interiors.catalog;

import java.util.List;
import java.util.Map;
import java.util.TreeMap;
import java.util.function.Function;

/**
A kind of furniture, whose pieces differ in their sizes.

The origin of a piece of the floor is the center of its rectangle; the one of a piece of a wall is the middle of the
lower side of its back.

@param elevation height where a piece of a wall begins, when nothing else is asked; 0 for the others
@param support whether a lamp can be on it
@param shape makes its blocks
*/
public record FurnitureKind(
    String id,
    String name,
    FurnitureCategory category,
    FurniturePlace place,
    double elevation,
    boolean support,
    List<FurnitureParameter> parameters,
    List<FurnitureSlot> slots,
    Function<Sizes, BlockList> shape)
{
    public static final String WIDTH = "width";
    public static final String DEPTH = "depth";
    public static final String HEIGHT = "height";
    public static final String DIAMETER = "diameter";

    /** @return all its sizes: the given ones, and the usual ones for the rest */
    public Map<String, Double> sizesOf(Map<String, Double> given)
    {
        Map<String, Double> sizes = new TreeMap<>();
        parameters.forEach(parameter -> sizes.put(parameter.name(),
            given.getOrDefault(parameter.name(), parameter.value())));
        return sizes;
    }

    /** @param given the sizes that are not the usual ones, inside their limits */
    public List<Block> listBlocks(Map<String, Double> given)
    {
        return List.copyOf(shape.apply(new Sizes(sizesOf(given))).getBlocks());
    }

    public double widthOf(Map<String, Double> given)
    {
        Map<String, Double> sizes = sizesOf(given);
        return sizes.getOrDefault(WIDTH, sizes.get(DIAMETER));
    }

    public double depthOf(Map<String, Double> given)
    {
        Map<String, Double> sizes = sizesOf(given);
        return sizes.getOrDefault(DEPTH, sizes.get(DIAMETER));
    }
}
