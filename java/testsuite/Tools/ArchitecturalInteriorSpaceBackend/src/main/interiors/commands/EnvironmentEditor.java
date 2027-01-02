package interiors.commands;

import interiors.model.Element;
import interiors.model.Environment;
import interiors.model.Furniture;
import interiors.model.Join;
import interiors.model.Light;
import interiors.model.LightKind;
import interiors.model.Microphone;
import interiors.model.MicrophoneSet;
import interiors.model.Opening;
import interiors.model.Paint;
import interiors.model.Partition;
import interiors.model.PlacedElement;
import interiors.model.Position;
import interiors.model.Space;
import interiors.model.Surface;
import interiors.model.SurfacedElement;
import interiors.model.WallPoint;
import interiors.planar.Grid;
import interiors.planar.Point;
import interiors.planar.Polygons;
import interiors.planar.WallSegment;
import interiors.rules.ContentRules;
import interiors.rules.EnvironmentRules;
import interiors.rules.InvalidCommandException;
import interiors.rules.LightBody;
import interiors.rules.OpeningSide;
import interiors.rules.Rule;
import interiors.rules.WallMount;
import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.Objects;
import java.util.Optional;
import java.util.Set;
import java.util.TreeMap;
import java.util.stream.Collectors;
import java.util.stream.Stream;

/** The work of a command over an environment. Nothing of it is seen until `finish` accepts it */
public final class EnvironmentEditor
{
    private final Environment original;
    private final Map<String, Element> elements = new LinkedHashMap<>();
    private final List<String> notices = new ArrayList<>();
    private Environment settings;
    private List<Join> joins;
    /** For each element that a batch made, the number of its command */
    private final Map<String, Integer> makers = new TreeMap<>();
    private int nextId;
    /** Of the command of a batch that is being executed; 0 when it is not in a batch */
    private int step;

    public EnvironmentEditor(Environment original)
    {
        this.original = original;
        settings = original;
        joins = new ArrayList<>(original.joins());
        nextId = original.nextId();
        original.elements().forEach(element -> elements.put(element.id(), element));
    }

    /** @return the environment with what was done until now, without the check of the rules */
    public Environment current()
    {
        return settings.withContent(nextId, joins, List.copyOf(elements.values()));
    }

    /** @param newSettings its elements and joins are not used */
    public void setSettings(Environment newSettings)
    {
        settings = newSettings;
    }

    public void addNotice(String notice)
    {
        notices.add(notice);
    }

    public List<String> getNotices()
    {
        return List.copyOf(notices);
    }

    public String newId(String kind)
    {
        String id = kind + "-" + nextId++;
        if ( step > 0 ) {
            makers.put(id, step);
        }
        return id;
    }

    /**
    Executes one command of a batch, so its problems say which one it is. A batch inside another one is one command.

    @param number from 1
    */
    void executeStep(int number, Runnable command)
    {
        if ( step > 0 ) {
            command.run();
            return;
        }
        step = number;
        try {
            command.run();
        }
        catch ( InvalidCommandException e ) {
            throw e.withNote("command " + number + " of the batch");
        }
        finally {
            step = 0;
        }
    }

    /** @return the name that was given, or one that no other element has, as "Room 3" */
    public String nameOr(String name, String kind)
    {
        if ( name != null ) {
            return name;
        }
        Set<String> names = elements.values().stream().map(Element::name).collect(Collectors.toSet());
        int number = 1;
        while ( names.contains(kind + " " + number) ) {
            number++;
        }
        return kind + " " + number;
    }

    public <T extends Element> T get(String id, Class<T> type, String kind)
    {
        Element element = get(id);
        if ( !type.isInstance(element) ) {
            throw new InvalidCommandException(Rule.WRONG_KIND, id + " is not " + kind, id);
        }
        return type.cast(element);
    }

    public Element get(String id)
    {
        Element element = id == null ? null : elements.get(id);
        if ( element == null ) {
            throw new InvalidCommandException(Rule.UNKNOWN_ELEMENT, "There is no element " + id);
        }
        return element;
    }

    /** Adds an element, or puts it in the place of the one with its id */
    public void put(Element element)
    {
        elements.put(element.id(), element);
    }

    public void join(String space, String other)
    {
        if ( joins.stream().noneMatch(join -> join.has(space, other)) ) {
            joins.add(new Join(space, other));
        }
    }

    /** Joins a space with the ones that it overlaps or touches */
    public void joinWithNeighbors(Space space)
    {
        for ( Space other : current().list(Space.class) ) {
            if ( !other.id().equals(space.id()) && areTouching(space, other) ) {
                join(space.id(), other.id());
            }
        }
    }

    /** Removes an element with all that cannot be without it */
    public void remove(String id)
    {
        Element removed = get(id);
        elements.remove(id);
        for ( Element element : List.copyOf(elements.values()) ) {
            if ( elements.containsKey(element.id()) && dependsOn(element, removed) ) {
                remove(element.id());
            }
        }
        if ( removed instanceof MicrophoneSet set ) {
            set.members().forEach(elements::remove);
        }
        if ( removed instanceof Microphone ) {
            for ( MicrophoneSet set : current().list(MicrophoneSet.class) ) {
                if ( set.members().contains(id) ) {
                    put(set.withMembers(set.members().stream().filter(each -> !each.equals(id)).toList()));
                }
            }
        }
        joins.removeIf(join -> join.has(id));
    }

    private boolean dependsOn(Element element, Element removed)
    {
        String id = removed.id();
        if ( element instanceof Opening opening ) {
            return opening.host().equals(id);
        }
        if ( element instanceof Paint paint ) {
            return paint.element().equals(id);
        }
        if ( element instanceof Partition partition ) {
            return partition.space().equals(id);
        }
        if ( element instanceof Furniture piece && removed instanceof Partition partition ) {
            return WallMount.sidesOf(partition).stream().anyMatch(side -> WallMount.isOn(side, piece));
        }
        if ( element instanceof Light light && light.kind() == LightKind.DAYLIGHT ) {
            return light.window().equals(id);
        }
        // What is in the air of a space goes with it; the sound can be anywhere
        return removed instanceof Space space && (element instanceof Furniture || element instanceof Light) &&
            isInside(space, ((PlacedElement)element).position()) &&
            current().list(Space.class).stream()
                .noneMatch(other -> isInside(other, ((PlacedElement)element).position()));
    }

    /**
    Changes the shape of a space. Its openings and its paint stay where they are in the building, or go with
    their wall when it moves, and the parts of a divided wall keep its material.
    */
    public void reshape(Space before, Space after)
    {
        Map<String, String> materials = new TreeMap<>(before.materials());
        for ( WallSegment wall : after.listWalls() ) {
            if ( before.findWall(wall.surface()).isEmpty() ) {
                before.listWalls().stream()
                    .filter(old -> isOver(old, wall.start(), wall.end()))
                    .map(old -> materials.get(old.surface())).filter(Objects::nonNull).findFirst()
                    .ifPresent(material -> materials.put(wall.surface(), material));
            }
        }
        materials.keySet().removeIf(name ->
            before.findWall(name).isPresent() && after.findWall(name).isEmpty());
        put(after.withMaterials(materials));

        for ( Opening opening : current().list(Opening.class) ) {
            if ( opening.host().equals(before.id()) ) {
                WallSegment old = wallOf(before, opening.surface());
                WallSegment wall = wallAfter(
                    old, opening.distance(), opening.distance() + opening.width(), after).orElseThrow(
                        () -> new InvalidCommandException(Rule.OPENING_OUTSIDE_WALL,
                            "The edit leaves " + opening.id() + " without its wall", opening.id(), before.id()));
                put(opening.withPlace(wall.surface(),
                    Grid.cleaned(wall.positionOf(old.pointAt(opening.distance())))));
            }
        }
        for ( Paint paint : current().list(Paint.class) ) {
            Optional<WallSegment> old = before.findWall(paint.surface());
            if ( paint.element().equals(before.id()) && old.isPresent() ) {
                double from = paint.polygon().stream().mapToDouble(WallPoint::distance).min().orElse(0.0);
                double to = paint.polygon().stream().mapToDouble(WallPoint::distance).max().orElse(0.0);
                wallAfter(old.get(), from, to, after).ifPresentOrElse(
                    wall -> put(paint.withPlace(
                        wall.surface(), wall.positionOf(old.get().pointAt(from)) - from)),
                    () -> elements.remove(paint.id()));
            }
        }
    }

    /** @return the wall that now has a part of an old one: the one over it, or else the one with its name */
    private static Optional<WallSegment> wallAfter(WallSegment old, double from, double to, Space after)
    {
        Optional<WallSegment> sameName = after.findWall(old.surface());
        return Stream.concat(sameName.stream(), after.listWalls().stream())
            .filter(wall -> isOver(wall, old.pointAt(from), old.pointAt(to))).findFirst()
            .or(() -> sameName);
    }

    private static WallSegment wallOf(Space space, String surface)
    {
        return space.findWall(surface).orElseThrow(() -> new InvalidCommandException(
            Rule.UNKNOWN_SURFACE, space.id() + " has no wall " + surface, space.id()));
    }

    private static boolean isOver(WallSegment wall, Point start, Point end)
    {
        return Math.abs(wall.depthOf(start)) < Grid.TOLERANCE && Math.abs(wall.depthOf(end)) < Grid.TOLERANCE &&
            wall.positionOf(start) > -Grid.TOLERANCE && wall.positionOf(end) < wall.length() + Grid.TOLERANCE &&
            wall.positionOf(start) < wall.positionOf(end);
    }

    static boolean isInside(Space space, Position position)
    {
        return position != null && Polygons.contains(space.outline(), position.overFloor());
    }

    private static boolean areTouching(Space space, Space other)
    {
        return Polygons.distance(space.outline(), other.outline()) < Grid.TOLERANCE;
    }

    /** @return the new environment, when it fulfills every rule */
    public Environment finish()
    {
        joins.removeIf(join -> !areTouching(
            get(join.first(), Space.class, "a space"), get(join.second(), Space.class, "a space")));
        removeHiddenPaint();
        FurniturePlacement.followWalls(this, original);
        placeLights();
        Environment result = current();
        try {
            EnvironmentRules.check(result);
        }
        catch ( InvalidCommandException e ) {
            throw e.getElements().stream().filter(makers::containsKey).findFirst()
                .map(id -> e.withNote(id + " is of the command " + makers.get(id) + " of the batch")).orElse(e);
        }
        reportOutside(result);
        return result;
    }

    /** A wall that became shorter or lower can leave all its paint out */
    private void removeHiddenPaint()
    {
        Environment now = current();
        for ( Paint paint : now.list(Paint.class) ) {
            Optional<Surface> wall = wallOf(now, paint);
            Optional<Surface> before = original.find(paint.id(), Paint.class).flatMap(old -> wallOf(original, old));
            if ( wall.isPresent() && before.isPresent() && !wall.equals(before) &&
                 !ContentRules.isSeen(paint, wall.get()) ) {
                elements.remove(paint.id());
            }
        }
    }

    /** The ceiling panels are always under their ceiling, and the desk lamps on what is under them */
    private void placeLights()
    {
        Environment now = current();
        for ( Light light : now.list(Light.class) ) {
            if ( light.position() != null && light.sizeX() != null && light.sizeY() != null ) {
                Position place = light.position();
                put(light.withPosition(new Position(place.x(), place.y(), LightBody.heightFor(now, light))));
            }
        }
    }

    /** @return the desk lamps that are on a piece of furniture */
    public List<Light> listLampsOn(Furniture furniture)
    {
        Environment now = current();
        return now.list(Light.class).stream()
            .filter(light -> light.kind() == LightKind.DESK_LAMP && light.position() != null &&
                furniture.id().equals(LightBody.supportOf(now, light).element())).toList();
    }

    private static Optional<Surface> wallOf(Environment environment, Paint paint)
    {
        return environment.find(paint.element(), SurfacedElement.class)
            .flatMap(element -> element.findSurface(paint.surface())).filter(Surface::isWall);
    }

    private void reportOutside(Environment result)
    {
        for ( Opening opening : result.list(Opening.class) ) {
            boolean wasOutside = original.find(opening.id(), Opening.class)
                .filter(before -> OpeningSide.of(original, before).isOutside()).isPresent();
            if ( !wasOutside && OpeningSide.of(result, opening).isOutside() ) {
                addNotice(opening.id() + " leads to the outside");
            }
        }
    }
}
