package interiors.shape;

import interiors.model.Corridor;
import interiors.model.Environment;
import interiors.model.Light;
import interiors.model.LightKind;
import interiors.model.Opening;
import interiors.model.Space;
import interiors.planar.Polygons;
import interiors.rules.OpeningSide;
import java.util.ArrayDeque;
import java.util.ArrayList;
import java.util.Deque;
import java.util.List;
import java.util.Locale;
import java.util.Objects;
import java.util.Set;
import java.util.TreeSet;

/**
What a building has, and what is strange in it without being an error.

@param corridors they are not in `rooms`
@param polygons the convex ones of its surfaces for the sound: neighbors that sound the same are one
@param connections where the openings lead to
@param separated the rooms and corridors where nobody arrives from the first one, by doors and passages
@param dark the ones without a light of their own
*/
public record BuildingReport(int rooms, int corridors, int polygons, List<Connection> connections,
    List<String> separated, List<String> dark)
{
    /** @param to null for the outside of the building; the same as `from` for an opening in a partition */
    public record Connection(String opening, String kind, String from, String to)
    {
    }

    /** @throws ShellException when the solid of the building cannot be made */
    public static BuildingReport of(Environment environment)
    {
        List<Space> spaces = environment.list(Space.class);
        List<Connection> connections = environment.list(Opening.class).stream()
            .map(opening -> connectionOf(environment, opening)).toList();
        List<String> ids = spaces.stream().map(Space::id).toList();
        Set<String> arrived = listArrived(environment, ids, connections);
        int polygons = spaces.isEmpty() ? 0 :
            new BuildingSkin(environment, new ShellBuilder(false).build(environment)).listAcousticPolygons().size();
        int corridors = environment.list(Corridor.class).size();
        return new BuildingReport(spaces.size() - corridors, corridors, polygons, connections,
            ids.stream().filter(id -> !arrived.contains(id)).toList(),
            spaces.stream().filter(space -> !isLit(environment, space)).map(Space::id).toList());
    }

    private static Connection connectionOf(Environment environment, Opening opening)
    {
        String from = environment.find(opening.host(), Space.class).map(Space::id)
            .orElseGet(() -> OpeningSide.of(environment, opening).space());
        return new Connection(
            opening.id(), opening.kind().name().toLowerCase(Locale.ROOT), from,
            OpeningSide.of(environment, opening).space());
    }

    private static Set<String> listArrived(Environment environment, List<String> spaces, List<Connection> connections)
    {
        Set<String> arrived = new TreeSet<>();
        Deque<String> pending = new ArrayDeque<>(spaces.stream().limit(1).toList());
        while ( !pending.isEmpty() ) {
            String space = pending.pop();
            if ( !arrived.add(space) ) {
                continue;
            }
            List<String> next = new ArrayList<>(spaces.stream()
                .filter(other -> environment.areJoined(space, other)).toList());
            connections.stream().filter(connection -> !connection.kind().equals("window"))
                .filter(connection -> space.equals(connection.from()) || space.equals(connection.to()))
                .map(connection -> space.equals(connection.from()) ? connection.to() : connection.from())
                .filter(Objects::nonNull).forEach(next::add);
            pending.addAll(next);
        }
        return arrived;
    }

    private static boolean isLit(Environment environment, Space space)
    {
        return environment.list(Light.class).stream().anyMatch(light -> light.kind() == LightKind.DAYLIGHT ?
            environment.find(light.window(), Opening.class).map(window -> connectionOf(environment, window))
                .filter(window -> space.id().equals(window.from()) || space.id().equals(window.to())).isPresent() :
            Polygons.contains(space.outline(), light.position().overFloor()));
    }
}
