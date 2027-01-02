package interiors.rules;

import interiors.model.Environment;
import interiors.model.Furniture;
import interiors.model.Light;
import interiors.model.LightKind;
import interiors.model.Opening;
import interiors.model.OpeningKind;
import interiors.model.Partition;
import interiors.model.Space;
import interiors.planar.Point;
import interiors.planar.Polygons;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

/** A light is in the air of a space, or is a window */
final class LightRules
{
    private LightRules()
    {
    }

    static void check(Environment environment)
    {
        List<Light> lights = environment.list(Light.class);
        Map<String, String> windows = new HashMap<>();
        for ( int i = 0; i < lights.size(); i++ ) {
            Light light = lights.get(i);
            checkValues(light);
            if ( light.kind() == LightKind.DAYLIGHT ) {
                checkWindow(environment, light);
                String other = windows.put(light.window(), light.id());
                if ( other != null ) {
                    throw new InvalidCommandException(Rule.DUPLICATED_ID,
                        light.window() + " has the light of the day twice", light.id(), other);
                }
            }
            else {
                checkPlace(environment, light);
                for ( Light other : lights.subList(0, i) ) {
                    checkApart(environment, light, other);
                }
            }
        }
    }

    private static void checkValues(Light light)
    {
        String id = light.id();
        EnvironmentRules.checkPresent(light.kind(), "kind", id);
        MaterialRules.checkColor(light.color(), Range.FRACTION, "The color of " + id, id);
        Range.EMITTANCE.check(light.emittance(), "The emittance of " + id, id);
        Range.ANGLE.check(light.yaw(), "The angle of " + id, id);
    }

    private static void checkWindow(Environment environment, Light light)
    {
        boolean hasWindow = environment.find(light.window(), Opening.class)
            .filter(opening -> opening.kind() == OpeningKind.WINDOW).isPresent();
        if ( !hasWindow || light.position() != null || light.sizeX() != null || light.sizeY() != null ) {
            throw new InvalidCommandException(Rule.MALFORMED, light.id() +
                ": the light of the day needs a window, and takes its place and its size from it", light.id());
        }
    }

    private static void checkPlace(Environment environment, Light light)
    {
        String id = light.id();
        if ( light.window() != null ) {
            throw new InvalidCommandException(Rule.MALFORMED, id + ": only the light of the day has a window", id);
        }
        EnvironmentRules.checkPresent(light.sizeX(), "sizeX", id);
        EnvironmentRules.checkPresent(light.sizeY(), "sizeY", id);
        Range.SIZE.check(light.sizeX(), "The size of " + id, id);
        Range.SIZE.check(light.sizeY(), "The size of " + id, id);
        ContentRules.checkPosition(light.position(), id);

        Space space = LightBody.findSpace(environment, light.position()).orElseThrow(
            () -> new InvalidCommandException(Rule.OUTSIDE_SPACES, id + " is not inside a room nor a corridor", id));
        LightBody body = LightBody.of(environment, light).orElseThrow(
            () -> new InvalidCommandException(Rule.OUTSIDE_SPACES,
                id + " is not under the ceiling of " + space.id(), id, space.id()));
        List<Point> reach = LightBody.outlineOf(light, LightBody.GAP);
        for ( int i = 0; i < reach.size(); i++ ) {
            if ( !Polygons.containsSegment(space.outline(), reach.get(i), reach.get((i + 1) % reach.size())) ) {
                throw new InvalidCommandException(Rule.LIGHT_NEEDS_AIR,
                    id + " touches a wall of " + space.id(), id, space.id());
            }
        }
        for ( PlanOutline part : body.fittings() ) {
            for ( int i = 0; i < part.outline().size(); i++ ) {
                Point next = part.outline().get((i + 1) % part.outline().size());
                if ( !Polygons.containsSegment(space.outline(), part.outline().get(i), next) ) {
                    throw new InvalidCommandException(Rule.LIGHT_NEEDS_AIR,
                        id + " goes into a wall of " + space.id(), id, space.id());
                }
            }
        }
        List<PlanOutline> parts = partsOf(environment, light);
        for ( Partition partition : environment.list(Partition.class) ) {
            checkApart(light, parts, LightBody.GAP,
                new PlanOutline(partition.id(), partition.footprint(), 0.0, partition.height()));
        }
        // The foot of a lamp touches what it is on
        double gap = light.kind() == LightKind.DESK_LAMP ? -LightBody.GAP : LightBody.GAP;
        for ( Furniture piece : environment.list(Furniture.class) ) {
            FurnitureBody.of(piece).parts().forEach(part -> checkApart(light, parts, gap, part));
        }
    }

    /** @return its box, with the free air around it, and what holds it */
    private static List<PlanOutline> partsOf(Environment environment, Light light)
    {
        LightBody body = LightBody.of(environment, light).orElseThrow();
        List<PlanOutline> parts = new ArrayList<>(body.fittings());
        parts.add(new PlanOutline(
            light.id(), LightBody.outlineOf(light, LightBody.GAP), body.bottom(), body.top()));
        return parts;
    }

    private static void checkApart(Environment environment, Light light, Light other)
    {
        if ( other.kind() == LightKind.DAYLIGHT ) {
            return;
        }
        List<PlanOutline> parts = partsOf(environment, light);
        PlanOutline.listParts(environment, other).forEach(part -> checkApart(light, parts, LightBody.GAP, part));
    }

    private static void checkApart(Light light, List<PlanOutline> parts, double gap, PlanOutline other)
    {
        for ( PlanOutline part : parts ) {
            if ( part.bottom() < other.top() + gap && other.bottom() < part.top() + gap &&
                 Polygons.distance(other.outline(), part.outline()) == 0.0 ) {
                throw new InvalidCommandException(Rule.LIGHT_NEEDS_AIR,
                    light.id() + " touches " + other.element(), light.id(), other.element());
            }
        }
    }
}
