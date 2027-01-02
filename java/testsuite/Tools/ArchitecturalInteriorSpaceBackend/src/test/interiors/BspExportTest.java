package interiors;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static org.assertj.core.api.Assertions.within;

import com.fasterxml.jackson.databind.JsonNode;
import interiors.acoustics.AcousticSettings;
import interiors.acoustics.BspExporter;
import interiors.acoustics.CellKind;
import interiors.acoustics.DividedSpace;
import interiors.acoustics.SpaceCell;
import interiors.commands.EnvironmentHistory;
import interiors.io.JsonFormat;
import interiors.model.Environment;
import interiors.model.Furniture;
import interiors.model.Position;
import interiors.rules.InvalidCommandException;
import interiors.shape.ShellException;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.stream.IntStream;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;
import org.junit.jupiter.params.provider.ValueSource;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import vsdk.toolkit.environment.geometry.spatialIndex.bsp.BinarySpacePartitionPolygonBuilder;
import vsdk.toolkit.environment.geometry.spatialIndex.bsp.BinarySpacePartitionSubdivision;
import vsdk.toolkit.environment.geometry.spatialIndex.bsp.BinarySpacePartitionValidator;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/** The space of an environment divided in cells, and its file */
class BspExportTest
{
    private static final AcousticSettings USUAL = AcousticSettings.of(null, null);
    private static final AcousticSettings WHOLE_WALLS = AcousticSettings.of(true, null);

    /** The divided spaces that the tests of the C++ port read */
    private static final Path SHARED = Path.of("..", "..", "..", "..", "etc", "acoustics");

    private static EnvironmentHistory box()
    {
        EnvironmentHistory history = Fixtures.empty();
        Fixtures.execute(history, "{'command':'room_add','x':0,'y':0,'sizeX':5,'sizeY':5,'height':5}");
        return history;
    }

    /** Two rooms of 4 x 5 x 2.7 m with a door of 0.9 x 2.1 m between them */
    private static EnvironmentHistory rooms(boolean open)
    {
        EnvironmentHistory history = Fixtures.empty();
        Fixtures.execute(history, "{'command':'room_add','x':0,'y':0,'sizeX':4,'sizeY':5}");
        Fixtures.execute(history, "{'command':'room_add','x':4.15,'y':0,'sizeX':4,'sizeY':5}");
        Fixtures.execute(history, "{'command':'opening_add','kind':'door','host':'room-1','surface':'wall-2'," +
            "'distance':2,'width':0.9,'height':2.1,'open':" + open + "}");
        return history;
    }

    private static DividedSpace divide(Environment environment, AcousticSettings settings)
    {
        return DividedSpace.read(BspExporter.make(environment, settings).file());
    }

    private static double volumeOf(DividedSpace space, CellKind kind)
    {
        return IntStream.range(0, space.getLeafCount()).filter(leaf -> space.getKind(leaf) == kind)
            .mapToDouble(leaf -> space.describe(leaf).volume()).sum();
    }

    private static JsonNode read(byte[] file)
    {
        return JsonFormat.read(new String(file, StandardCharsets.UTF_8), JsonNode.class);
    }

    @ParameterizedTest
    @CsvSource({"false, 6, 7, 0", "true, 12, 13, 6"})
    void given_theModelBox_when_divided_then_hasTheCellsOfThePaper(boolean walls, int polygons, int cells, int ofWalls)
    {
        BspExporter.Result result = BspExporter.make(box().getEnvironment(), AcousticSettings.of(walls, null));

        assertThat(result.content().polygons()).isEqualTo(polygons);
        assertThat(result.content().leaves()).isEqualTo(cells);
        assertThat(result.content().cells().getOrDefault(CellKind.WALL, 0)).isEqualTo(ofWalls);
        assertThat(result.content().cells()).containsEntry(CellKind.AIR, 1).containsEntry(CellKind.OUTSIDE, 6);
    }

    @ParameterizedTest
    @ValueSource(strings = {"box", "rooms", "office"})
    void given_anEnvironment_when_divided_then_givesTheFileOfTheOtherPorts(String name) throws IOException
    {
        Environment environment = JsonFormat.readEnvironment(Fixtures.file(name + ".environment.json"));

        byte[] file = BspExporter.make(environment, WHOLE_WALLS).file();

        assertThat(new String(file, StandardCharsets.UTF_8))
            .isEqualTo(Files.readString(SHARED.resolve(name + ".bsp.json")));
    }

    /** The sources and the microphones do not change the space */
    @ParameterizedTest
    @ValueSource(strings = {"box", "rooms"})
    void given_anEnvironmentWithSourcesAndAHead_when_used_then_isTheFileOfTheOtherPorts(String name) throws IOException
    {
        String content = Files.readString(SHARED.resolve(name + ".environment.json"));
        Environment environment = JsonFormat.readEnvironment(content);

        assertThat(JsonFormat.write(environment)).isEqualTo(content);
        assertThat(new String(BspExporter.make(environment, WHOLE_WALLS).file(), StandardCharsets.UTF_8))
            .isEqualTo(Files.readString(SHARED.resolve(name + ".bsp.json")));
    }

    @Test
    void given_aDoor_when_itIsOpenOrClosed_then_theAirHasItsVolume_andTheLeafOfTheDoorIsThere()
    {
        double door = 0.9 * 2.1;
        DividedSpace open = divide(rooms(true).getEnvironment(), WHOLE_WALLS);
        DividedSpace closed = divide(rooms(false).getEnvironment(), WHOLE_WALLS);

        assertThat(volumeOf(open, CellKind.AIR)).isCloseTo(2 * 4 * 5 * 2.7 + door * 0.15, within(1e-3));
        // The leaf has 4 cm
        assertThat(volumeOf(closed, CellKind.AIR)).isCloseTo(2 * 4 * 5 * 2.7 + door * 0.11, within(1e-3));
        Position middle = new Position(4.075, 2.45, 1.0);
        assertThat(open.getKind(open.findLeaf(middle))).isEqualTo(CellKind.AIR);
        assertThat(closed.getKind(closed.findLeaf(middle))).isEqualTo(CellKind.WALL);
    }

    @Test
    void given_furniture_when_divided_then_eachPieceIsItsBox_andTheOnesThatDoNotSoundAreOut()
    {
        EnvironmentHistory history = box();
        Fixtures.execute(history,
            "{'command':'furniture_add','kind':'desk','position':{'x':2,'y':2,'z':0},'yaw':30}");
        Furniture desk = history.getEnvironment().list(Furniture.class).get(0);

        BspExporter.Result furnished = BspExporter.make(history.getEnvironment(), USUAL);
        BspExporter.Result empty = BspExporter.make(history.getEnvironment(), AcousticSettings.of(null, false));
        DividedSpace space = DividedSpace.read(furnished.file());
        Fixtures.execute(history,
            "{'command':'element_update','element':'" + desk.id() + "','properties':{'acoustic':false}}");
        BspExporter.Result silent = BspExporter.make(history.getEnvironment(), USUAL);

        // Its box has no face on the floor
        assertThat(furnished.content().polygons()).isEqualTo(6 + 5);
        assertThat(furnished.content().cells()).containsEntry(CellKind.FURNITURE, 1);
        SpaceCell cell = space.describe(space.findLeaf(new Position(2, 2, 0.1)));
        assertThat(cell.kind()).isEqualTo(CellKind.FURNITURE);
        assertThat(cell.walls()).filteredOn(wall -> wall.surfaces().get(0).element().equals(desk.id())).hasSize(5);
        assertThat(volumeOf(space, CellKind.AIR) + cell.volume()).isCloseTo(125.0, within(1e-3));
        assertThat(empty.content().leaves()).isEqualTo(7);
        assertThat(silent.content().leaves()).isEqualTo(7);
    }

    @Test
    void given_aRoom_when_divided_then_eachPolygonSaysItsSurfaces()
    {
        DividedSpace space = divide(rooms(true).getEnvironment(), USUAL);

        SpaceCell cell = space.describe(space.findLeaf(new Position(1, 1, 1)));

        assertThat(cell.kind()).isEqualTo(CellKind.AIR);
        assertThat(cell.walls()).flatExtracting(SpaceCell.Wall::surfaces).allSatisfy(
            surface -> assertThat(surface.element()).isIn("room-1", "opening-3"));
        assertThat(cell.walls()).flatExtracting(SpaceCell.Wall::surfaces).extracting("surface")
            .contains("floor", "ceiling", "wall-1", "wall-2", "wall-3", "wall-4");
        assertThat(cell.walls()).extracting(SpaceCell.Wall::acoustic).doesNotContainNull();
    }

    @ParameterizedTest
    @CsvSource({"false", "true"})
    void given_theFurnishedFixture_when_divided_then_theFileIsRight_andAlwaysTheSame(boolean walls)
    {
        Environment environment = Fixtures.furnished().getEnvironment();
        AcousticSettings settings = AcousticSettings.of(walls, true);

        byte[] file = BspExporter.make(environment, settings).file();
        JsonNode content = read(file);

        assertThat(BspExporter.make(environment, settings).file()).isEqualTo(file);
        ArrayList<ArrayList<Vector3Dd>> polygons = new ArrayList<>();
        for ( JsonNode polygon : content.get("polygons") ) {
            ArrayList<Vector3Dd> corners = new ArrayList<>();
            polygon.get("corners").forEach(corner -> corners.add(
                new Vector3Dd(corner.get(0).asDouble(), corner.get(1).asDouble(), corner.get(2).asDouble())));
            polygons.add(corners);
        }
        JsonNode domain = content.get("domain");
        BinarySpacePartitionSubdivision subdivision = BinarySpacePartitionPolygonBuilder.build(polygons,
            new AxisAlignedBoundingBox(
                new Vector3Dd(domain.get(0).asDouble(), domain.get(1).asDouble(), domain.get(2).asDouble()),
                new Vector3Dd(domain.get(3).asDouble(), domain.get(4).asDouble(), domain.get(5).asDouble())),
            content.get("tolerance").asDouble(), content.get("splitWeight").asDouble());
        assertThat(BinarySpacePartitionValidator.validate(subdivision, polygons)).isEmpty();
        assertThat(content.get("leaves")).hasSize(subdivision.getTree().getLeafCount());
        assertThat(content.get("nodes")).hasSize(subdivision.getTree().getNodeCount());
    }

    @Test
    void given_noRoomsOrAWrongFile_when_used_then_saysIt()
    {
        assertThatThrownBy(() -> BspExporter.make(Fixtures.empty().getEnvironment(), USUAL))
            .isInstanceOf(ShellException.class);
        for ( String wrong : List.of("{", "{}", "{\"version\":\"0\"}") ) {
            assertThatThrownBy(() -> DividedSpace.read(wrong.getBytes(StandardCharsets.UTF_8)))
                .isInstanceOf(InvalidCommandException.class);
        }
    }
}
