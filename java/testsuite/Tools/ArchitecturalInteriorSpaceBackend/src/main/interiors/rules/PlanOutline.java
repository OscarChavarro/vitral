package interiors.rules;

import interiors.model.Element;
import interiors.model.Environment;
import interiors.model.Furniture;
import interiors.model.Light;
import interiors.model.LightKind;
import interiors.model.Opening;
import interiors.model.Partition;
import interiors.model.Space;
import interiors.planar.Point;
import java.util.List;
import java.util.Optional;
import java.util.stream.Stream;

/**
The volume that an element takes, which is what a page draws of it while it is edited.

@param element its id
@param outline seen from above, counterclockwise
@param bottom height over the floor where it begins
*/
public record PlanOutline(String element, List<Point> outline, double bottom, double top)
{
    /** @return the one of an element of a valid environment; none when it has no walls, as a sound */
    public static Optional<PlanOutline> of(Environment environment, Element element)
    {
        if ( element instanceof Space space ) {
            return Optional.of(new PlanOutline(space.id(), space.outline(), 0.0, space.height()));
        }
        if ( element instanceof Partition partition ) {
            return Optional.of(new PlanOutline(partition.id(), partition.footprint(), 0.0, partition.height()));
        }
        if ( element instanceof Opening opening ) {
            return Optional.of(new PlanOutline(opening.id(), OpeningSide.of(environment, opening).footprint(),
                opening.sill(), opening.top()));
        }
        if ( element instanceof Light light && light.kind() == LightKind.DAYLIGHT ) {
            return environment.find(light.window(), Opening.class).flatMap(window -> of(environment, window))
                .map(window -> new PlanOutline(light.id(), window.outline(), window.bottom(), window.top()));
        }
        if ( element instanceof Light light ) {
            return LightBody.of(environment, light)
                .map(body -> new PlanOutline(light.id(), body.outline(), body.bottom(), body.top()));
        }
        if ( element instanceof Furniture furniture ) {
            FurnitureBody body = FurnitureBody.of(furniture);
            return Optional.of(new PlanOutline(furniture.id(), body.outline(), body.bottom(), body.top()));
        }
        return Optional.empty();
    }

    /** @return the volumes of the parts of a piece of furniture or of a lamp, and the only one of the others */
    public static List<PlanOutline> listParts(Environment environment, Element element)
    {
        if ( element instanceof Furniture furniture ) {
            return FurnitureBody.of(furniture).parts();
        }
        Optional<PlanOutline> whole = of(environment, element);
        if ( whole.isPresent() && element instanceof Light light && light.kind() != LightKind.DAYLIGHT ) {
            return Stream.concat(whole.stream(),
                LightBody.of(environment, light).orElseThrow().fittings().stream()).toList();
        }
        return whole.stream().toList();
    }
}
