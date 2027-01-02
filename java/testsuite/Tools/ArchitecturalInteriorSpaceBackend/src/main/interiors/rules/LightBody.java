package interiors.rules;

import java.util.Comparator;
import java.util.List;
import java.util.Optional;

import interiors.model.Environment;
import interiors.model.Furniture;
import interiors.model.Light;
import interiors.model.LightKind;
import interiors.model.Position;
import interiors.model.Space;
import interiors.planar.Grid;
import interiors.planar.Point;
import interiors.planar.Polygons;

/**
The box of a light, which gives its light from below. A panel goes up to the ceiling.

@param outline seen from above, counterclockwise
@param bottom height over the floor of what gives the light
@param fittings what holds the box: the cord of a hanging lamp, or the arm and the foot of a desk lamp
*/
public record LightBody(List<Point> outline, double bottom, double top, List<PlanOutline> fittings)
{
    /** Nothing is nearer than this to a light */
    static final double GAP = 0.01;
    private static final double THICKNESS = 0.05;
    private static final double SHADE_HEIGHT = 0.15;
    private static final double CORD_WIDTH = 0.015;
    private static final double ARM_WIDTH = 0.02;
    private static final double FOOT_WIDTH = 0.14;
    private static final double FOOT_HEIGHT = 0.02;
    /** From what a desk lamp stands on to its light */
    private static final double DESK_LAMP_HEIGHT = 0.35;

    /**
    What a desk lamp stands on.

    @param element the piece of furniture; null for the floor
    */
    public record Support(String element, double height)
    {
    }

    /** @return none for the light of a window, or when it is not under a ceiling */
    public static Optional<LightBody> of(Environment environment, Light light)
    {
        if ( light.kind() == LightKind.DAYLIGHT ) {
            return Optional.empty();
        }
        double bottom = light.position().z();
        List<Point> outline = outlineOf(light, 0.0);
        if ( light.kind() == LightKind.CEILING_PANEL ) {
            return findSpace(environment, light.position())
                .filter(space -> bottom < space.height() - GAP + Grid.TOLERANCE)
                .map(space -> new LightBody(outline, bottom, space.height(), List.of()));
        }
        double top = bottom + (light.kind() == LightKind.HANGING_LAMP ? SHADE_HEIGHT : THICKNESS);
        return findSpace(environment, light.position())
            .filter(space -> top < space.height() - GAP + Grid.TOLERANCE)
            .map(space -> new LightBody(outline, bottom, top, fittingsOf(environment, light, top, space.height())));
    }

    private static List<PlanOutline> fittingsOf(Environment environment, Light light, double top, double ceiling)
    {
        if ( light.kind() == LightKind.HANGING_LAMP ) {
            return List.of(new PlanOutline(light.id(),
                rectangleOf(light, 0.0, CORD_WIDTH / 2.0, CORD_WIDTH / 2.0), top, ceiling));
        }
        if ( light.kind() == LightKind.DESK_LAMP ) {
            double floor = light.position().z() - DESK_LAMP_HEIGHT;
            return List.of(
                new PlanOutline(light.id(), footOf(light), floor, floor + FOOT_HEIGHT),
                new PlanOutline(light.id(), rectangleOf(light, armOf(light), ARM_WIDTH / 2.0, ARM_WIDTH / 2.0),
                    floor + FOOT_HEIGHT, top));
        }
        return List.of();
    }

    /** @return the height where a light is under its ceiling or over its support, or the one that it has */
    public static double heightFor(Environment environment, Light light)
    {
        if ( light.kind() == LightKind.CEILING_PANEL ) {
            return findSpace(environment, light.position())
                .map(space -> Grid.cleaned(space.height() - THICKNESS)).orElse(light.position().z());
        }
        return light.kind() == LightKind.DESK_LAMP ?
            Grid.cleaned(supportOf(environment, light).height() + DESK_LAMP_HEIGHT) : light.position().z();
    }

    /** @return the highest part that has the whole foot of a desk lamp, or the floor */
    public static Support supportOf(Environment environment, Light light)
    {
        List<Point> foot = footOf(light);
        return environment.list(Furniture.class).stream()
            .filter(piece -> piece.findKind().isPresent() && piece.findKind().get().support())
            .flatMap(piece -> FurnitureBody.of(piece).parts().stream())
            .filter(part -> foot.stream().allMatch(corner -> Polygons.contains(part.outline(), corner)))
            .map(part -> new Support(part.element(), part.top()))
            .max(Comparator.comparingDouble(Support::height)).orElse(new Support(null, 0.0));
    }

    static Optional<Space> findSpace(Environment environment, Position position)
    {
        return environment.list(Space.class).stream()
            .filter(space -> Polygons.contains(space.outline(), position.overFloor())).findFirst();
    }

    /** @param margin added at each side */
    static List<Point> outlineOf(Light light, double margin)
    {
        return rectangleOf(light, 0.0, light.sizeX() / 2.0 + margin, light.sizeY() / 2.0 + margin);
    }

    /** @return from the center of a desk lamp to its arm, which touches the back of its box */
    private static double armOf(Light light)
    {
        return light.sizeY() / 2.0 + ARM_WIDTH / 2.0;
    }

    private static List<Point> footOf(Light light)
    {
        return rectangleOf(light, armOf(light), FOOT_WIDTH / 2.0, FOOT_WIDTH / 2.0);
    }

    /** @param behind from the center of the light to the one of the rectangle, along its own Y axis */
    private static List<Point> rectangleOf(Light light, double behind, double halfX, double halfY)
    {
        double angle = Math.toRadians(light.yaw());
        Point alongX = new Point(Math.cos(angle), Math.sin(angle));
        Point alongY = new Point(-Math.sin(angle), Math.cos(angle));
        Point center = light.position().overFloor().plus(alongY, behind);
        return List.of(
            center.plus(alongX, -halfX).plus(alongY, -halfY), center.plus(alongX, halfX).plus(alongY, -halfY),
            center.plus(alongX, halfX).plus(alongY, halfY), center.plus(alongX, -halfX).plus(alongY, halfY));
    }
}
