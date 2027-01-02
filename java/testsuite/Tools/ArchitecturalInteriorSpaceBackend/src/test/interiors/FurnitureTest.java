package interiors;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.catchThrowableOfType;
import static org.assertj.core.api.Assertions.within;

import interiors.catalog.Block;
import interiors.catalog.FurnitureCatalog;
import interiors.catalog.FurnitureKind;
import interiors.catalog.FurnitureParameter;
import interiors.catalog.FurniturePlace;
import interiors.catalog.FurnitureSlot;
import interiors.commands.CommandResult;
import interiors.commands.EnvironmentHistory;
import interiors.io.JsonFormat;
import interiors.model.Environment;
import interiors.model.Furniture;
import interiors.model.Light;
import interiors.model.MaterialLibrary;
import interiors.model.Position;
import interiors.planar.Point;
import interiors.rules.InvalidCommandException;
import interiors.rules.Rule;
import interiors.shape.FurnitureShape;
import interiors.shape.PatchSizes;
import java.util.List;
import java.util.Map;
import java.util.TreeMap;
import java.util.function.ToDoubleFunction;
import java.util.stream.Stream;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.Arguments;
import org.junit.jupiter.params.provider.CsvSource;
import org.junit.jupiter.params.provider.MethodSource;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/** The pieces of the catalog, where they can be and how they are edited */
class FurnitureTest
{
    private static final double TOLERANCE = 1.0e-6;
    private static final String DESK = "{'command':'furniture_add','kind':'desk','position':{'x':3,'y':2,'z':0}}";

    /** A room of 6 x 4 m, room-1, with a door in its wall of Y = 0 from X = 1 to X = 1.9, opening-2 */
    private static EnvironmentHistory room(String... commands)
    {
        EnvironmentHistory history = Fixtures.empty();
        Fixtures.execute(history, "{'command':'room_add','x':0,'y':0,'sizeX':6,'sizeY':4}");
        Fixtures.execute(history,
            "{'command':'opening_add','kind':'door','host':'room-1','surface':'wall-1','distance':1,'width':0.9}");
        for ( String command : commands ) {
            Fixtures.execute(history, command);
        }
        return history;
    }

    private static Furniture piece(EnvironmentHistory history, String id)
    {
        return history.getEnvironment().list(Furniture.class).stream()
            .filter(each -> each.id().equals(id)).findFirst().orElseThrow();
    }

    private static Light light(EnvironmentHistory history, String id)
    {
        return history.getEnvironment().list(Light.class).stream()
            .filter(each -> each.id().equals(id)).findFirst().orElseThrow();
    }

    private static InvalidCommandException refusalOf(EnvironmentHistory history, String command)
    {
        String before = JsonFormat.write(history.getEnvironment());
        InvalidCommandException refusal = catchThrowableOfType(
            InvalidCommandException.class, () -> Fixtures.execute(history, command));
        assertThat(refusal).as(command).isNotNull();
        assertThat(JsonFormat.write(history.getEnvironment())).isEqualTo(before);
        return refusal;
    }

    private static Stream<Arguments> listKindsWithSizes()
    {
        List<ToDoubleFunction<FurnitureParameter>> sizes =
            List.of(FurnitureParameter::minimum, FurnitureParameter::value, FurnitureParameter::maximum);
        return FurnitureCatalog.listKinds().stream().flatMap(kind -> sizes.stream().map(size -> {
            Map<String, Double> given = new TreeMap<>();
            kind.parameters().forEach(parameter -> given.put(parameter.name(), size.applyAsDouble(parameter)));
            return Arguments.of(kind.id(), given);
        }));
    }

    @ParameterizedTest
    @MethodSource("listKindsWithSizes")
    void given_aKind_when_itHasItsLimits_then_itsModelFillsItsSizes(String id, Map<String, Double> sizes)
    {
        // 1. Arrange
        FurnitureKind kind = FurnitureCatalog.find(id).orElseThrow();
        Furniture furniture = new Furniture("furniture-1", "One", id, new Position(0.0, 0.0, 0.0), 0.0,
            new TreeMap<>(sizes), new TreeMap<>(), true);

        // Action
        List<FurnitureShape.Face> faces = FurnitureShape.listFaces(furniture, PatchSizes.DEFAULT);

        // Assert
        List<Vector3Dd> corners = faces.stream().flatMap(face -> face.corners().stream()).toList();
        double width = kind.widthOf(sizes);
        double back = kind.place() == FurniturePlace.WALL ? 0.0 : kind.depthOf(sizes) / 2.0;
        assertThat(corners.stream().mapToDouble(Vector3Dd::x).max().orElseThrow())
            .isCloseTo(width / 2.0, within(0.03));
        assertThat(corners).allMatch(corner -> Math.abs(corner.x()) < width / 2.0 + TOLERANCE)
            .allMatch(corner -> corner.y() < back + TOLERANCE)
            .allMatch(corner -> corner.z() > -TOLERANCE);
        assertThat(faces.stream().map(FurnitureShape.Face::slot).distinct())
            .containsExactlyInAnyOrderElementsOf(kind.slots().stream().map(FurnitureSlot::name).toList());
        for ( FurnitureShape.Face face : faces ) {
            Vector3Dd normal = face.corners().get(1).subtract(face.corners().get(0))
                .crossProduct(face.corners().get(2).subtract(face.corners().get(0)));
            assertThat(normal.length()).isPositive();
            boolean isOnFloor = face.corners().stream().allMatch(corner -> corner.z() < TOLERANCE);
            assertThat(isOnFloor && kind.place() == FurniturePlace.FLOOR).isFalse();
            // Each face looks to the air: at its other side there is a block
            Vector3Dd inner = face.corners().get(0).add(face.corners().get(1)).add(face.corners().get(2))
                .multiply(1.0 / 3.0).subtract(normal.multiply(1.0e-4 / normal.length()));
            assertThat(kind.listBlocks(sizes).stream()
                .anyMatch(block -> block.contains(inner.x(), inner.y(), inner.z()))).isTrue();
        }
    }

    @Test
    void given_theCatalog_when_listed_then_itsMaterialsAreInTheLibrary()
    {
        List<String> materials = MaterialLibrary.listMaterials().stream().map(material -> material.id()).toList();

        assertThat(FurnitureCatalog.listKinds()).extracting(FurnitureKind::id).doesNotHaveDuplicates();
        assertThat(FurnitureCatalog.listKinds()).flatExtracting(FurnitureKind::slots)
            .extracting(FurnitureSlot::material).isSubsetOf(materials);
        for ( FurnitureKind kind : FurnitureCatalog.listKinds() ) {
            List<Block> blocks = kind.listBlocks(Map.of());
            assertThat(blocks).as(kind.id()).isNotEmpty();
        }
    }

    @ParameterizedTest
    @CsvSource(delimiter = '|', quoteCharacter = '`', value = {
        "UNKNOWN_FURNITURE | 'kind':'throne','position':{'x':3,'y':2,'z':0}",
        "MALFORMED | 'kind':'desk','position':{'x':3,'y':2,'z':0},'parameters':{'diameter':1}",
        "UNKNOWN_SURFACE | 'kind':'desk','position':{'x':3,'y':2,'z':0},'materials':{'handle':'glass'}",
        "OUT_OF_RANGE | 'kind':'desk','position':{'x':3,'y':2,'z':0},'parameters':{'width':30}",
        "OUT_OF_RANGE | 'kind':'bookcase','position':{'x':3,'y':2,'z':0},'parameters':{'height':3}",
        "OUTSIDE_SPACES | 'kind':'desk','position':{'x':9,'y':2,'z':0}",
        "FURNITURE_NEEDS_PLACE | 'kind':'desk','position':{'x':5.9,'y':2,'z':0},'snap':false",
        "FURNITURE_BLOCKS_OPENING | 'kind':'desk','position':{'x':1.4,'y':0.5,'z':0}",
        "FURNITURE_BLOCKS_OPENING | 'kind':'screen','position':{'x':1.4,'y':0,'z':1}",
        "FURNITURE_NEEDS_WALL | 'kind':'blackboard','position':{'x':3,'y':2,'z':0.9}"})
    void given_aWrongPlace_when_aPieceIsPut_then_isRefused(Rule rule, String values)
    {
        InvalidCommandException refusal = refusalOf(room(), "{'command':'furniture_add'," + values + "}");

        assertThat(refusal.getRule()).as(refusal.getMessage()).isEqualTo(rule);
    }

    @Test
    void given_aTable_when_aChairGoesUnderIt_then_onlyTheirPartsAreCompared()
    {
        // 1. Arrange
        EnvironmentHistory history = room(
            "{'command':'furniture_add','kind':'classroom-table','position':{'x':3,'y':2,'z':0},'snap':false}");
        String chair = "{'command':'furniture_add','kind':'classroom-chair','snap':false,'yaw':180," +
            "'position':{'x':3,'y':%s,'z':0}}";

        // Action
        InvalidCommandException refusal = refusalOf(history, chair.formatted("2.0"));
        CommandResult result = Fixtures.execute(history, chair.formatted("1.6"));

        // Assert
        assertThat(refusal.getRule()).isEqualTo(Rule.FURNITURE_NEEDS_PLACE);
        assertThat(refusal.getElements()).containsExactlyInAnyOrder("furniture-3", "furniture-4");
        assertThat(result.added()).containsExactly("furniture-4");
    }

    @Test
    void given_aPiece_when_aDoorOrAPartitionComes_then_theyAreRefused()
    {
        EnvironmentHistory history = room(DESK);

        InvalidCommandException partition = refusalOf(history,
            "{'command':'partition_add','start':{'x':3,'y':0},'end':{'x':3,'y':3}}");
        InvalidCommandException wall = refusalOf(history,
            "{'command':'wall_move','element':'room-1','surface':'wall-2','distance':-3}");

        assertThat(partition.getRule()).isEqualTo(Rule.FURNITURE_NEEDS_PLACE);
        assertThat(wall.getElements()).contains("furniture-3");
    }

    @Test
    void given_aPieceOfAWall_when_putNearIt_then_goesToItAndFollowsIt()
    {
        // 1. Arrange: near the wall of X = 6, which looks to -X
        EnvironmentHistory history = room(
            "{'command':'furniture_add','kind':'blackboard','position':{'x':5.6,'y':2,'z':0.9}}");
        Furniture before = piece(history, "furniture-3");

        // Action
        Fixtures.execute(history,
            "{'command':'wall_move','element':'room-1','surface':'wall-2','distance':1}");
        InvalidCommandException turn = refusalOf(history,
            "{'command':'element_turn','element':'furniture-3','angle':90}");

        // Assert
        assertThat(before.position().x()).isCloseTo(6.0, within(TOLERANCE));
        assertThat(Math.floorMod(Math.round(before.yaw()), 360L)).isEqualTo(270L);
        assertThat(piece(history, "furniture-3").position().x()).isCloseTo(7.0, within(TOLERANCE));
        assertThat(turn.getRule()).isEqualTo(Rule.WRONG_KIND);
    }

    @Test
    void given_aPiece_when_itsSizeChanges_then_itsBackStays()
    {
        EnvironmentHistory history = room(DESK);
        FurnitureKind kind = FurnitureCatalog.find("desk").orElseThrow();
        ToDoubleFunction<Furniture> back = each ->
            each.placed(new Point(0.0, kind.depthOf(each.parameters()) / 2.0)).y();
        double before = back.applyAsDouble(piece(history, "furniture-3"));

        Fixtures.execute(history, "{'command':'element_update','element':'furniture-3'," +
            "'properties':{'parameters':{'depth':0.9}}}");

        assertThat(back.applyAsDouble(piece(history, "furniture-3"))).isCloseTo(before, within(TOLERANCE));
    }

    @Test
    void given_aLampOnADesk_when_theDeskMovesAndTurns_then_goesWithIt()
    {
        // 1. Arrange
        EnvironmentHistory history = room(DESK,
            "{'command':'light_add','kind':'deskLamp','position':{'x':3.4,'y':2,'z':0}}",
            "{'command':'light_add','kind':'deskLamp','position':{'x':5,'y':3,'z':0}}");
        Position before = light(history, "light-4").position();
        Position onFloor = light(history, "light-5").position();

        // Action
        Fixtures.execute(history,
            "{'command':'element_move','element':'furniture-3','offsetX':0.5,'offsetY':0.5,'offsetZ':0}");
        Position moved = light(history, "light-4").position();
        Fixtures.execute(history, "{'command':'element_turn','element':'furniture-3','angle':90}");

        // Assert
        Position center = piece(history, "furniture-3").position();
        Position turned = light(history, "light-4").position();
        assertThat(before.z()).isGreaterThan(onFloor.z() + 0.5);
        assertThat(moved.x()).isCloseTo(before.x() + 0.5, within(TOLERANCE));
        assertThat(turned.x() - center.x()).isCloseTo(-(moved.y() - center.y()), within(TOLERANCE));
        assertThat(turned.y() - center.y()).isCloseTo(moved.x() - center.x(), within(TOLERANCE));
        assertThat(light(history, "light-5").position()).isEqualTo(onFloor);
    }

    @Test
    void given_aHangingLamp_when_aHighPieceIsUnderIt_then_isRefused()
    {
        EnvironmentHistory history = room(
            "{'command':'light_add','kind':'hangingLamp','position':{'x':3,'y':2,'z':1.5}}");

        InvalidCommandException refusal = refusalOf(history,
            "{'command':'furniture_add','kind':'bookcase','position':{'x':3,'y':2,'z':0}}");
        CommandResult low = Fixtures.execute(history, DESK);

        assertThat(refusal.getElements()).contains("light-3");
        assertThat(low.added()).containsExactly("furniture-4");
    }

    @Test
    void given_aMaterialOfAPiece_when_changedAndRemoved_then_isInUseUntilItIsCleared()
    {
        EnvironmentHistory history = room(DESK);
        String slot = piece(history, "furniture-3").findKind().orElseThrow().slots().get(0).name();
        Fixtures.execute(history, "{'command':'material_add','id':'brick','name':'Brick'," +
            "'reflectance':{'red':0.5,'green':0.2,'blue':0.1},'acoustic':'brick'}");
        Fixtures.execute(history, "{'command':'surface_set_material','element':'furniture-3','surface':'" + slot +
            "','material':'brick'}");

        InvalidCommandException refusal = refusalOf(history, "{'command':'material_remove','id':'brick'}");
        Environment painted = history.getEnvironment();
        Fixtures.execute(history, "{'command':'surface_clear','element':'furniture-3','surface':'" + slot + "'}");
        Fixtures.execute(history, "{'command':'material_remove','id':'brick'}");

        assertThat(refusal.getRule()).isEqualTo(Rule.MATERIAL_IN_USE);
        assertThat(painted.list(Furniture.class).get(0).materials()).containsEntry(slot, "brick");
        assertThat(piece(history, "furniture-3").materials()).isEmpty();
    }

    @Test
    void given_aPieceInAPartition_when_thePartitionIsRemoved_then_goesWithIt()
    {
        EnvironmentHistory history = room(
            "{'command':'partition_add','start':{'x':4,'y':0},'end':{'x':4,'y':3}}",
            "{'command':'furniture_add','kind':'wall-shelf','position':{'x':4.2,'y':1.5,'z':1.2}}");

        CommandResult result = Fixtures.execute(history, "{'command':'element_remove','element':'partition-3'}");
        history.undo();

        assertThat(result.removed()).containsExactlyInAnyOrder("partition-3", "furniture-4");
        assertThat(piece(history, "furniture-4").position().x()).isCloseTo(4.05, within(0.011));
    }
}
