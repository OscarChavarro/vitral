package interiors;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

import interiors.commands.EnvironmentHistory;
import interiors.io.JsonFormat;
import interiors.model.Element;
import interiors.model.Environment;
import interiors.model.Room;
import interiors.planar.Polygons;
import interiors.rules.InvalidCommandException;
import interiors.shape.BuildingMesh;
import interiors.shape.BuildingSkin;
import interiors.shape.PatchSizes;
import interiors.shape.ShellBuilder;
import interiors.shape.Slot;
import java.util.ArrayList;
import java.util.List;
import java.util.Map;
import java.util.Random;
import java.util.TreeMap;
import org.junit.jupiter.api.Test;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.skin.SolidSkinFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.skin.SolidSkinLargestPatchBuilder;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.skin.SolidSkinPatch;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.skin.SolidSkinRegion;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.skin.SolidSkinValidator;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

class SkinTest
{
    private static final double TOLERANCE = 1.0e-4;

    private static EnvironmentHistory rooms(String... commands)
    {
        EnvironmentHistory history = Fixtures.empty();
        history.execute(JsonFormat.readCommand(Fixtures.file("rooms.commands.json")));
        for ( String command : commands ) {
            Fixtures.execute(history, command);
        }
        return history;
    }

    private static EnvironmentHistory of(String... commands)
    {
        EnvironmentHistory history = Fixtures.empty();
        for ( String command : commands ) {
            Fixtures.execute(history, command);
        }
        return history;
    }

    /** Makes the skin with every check */
    private static BuildingSkin skinOf(EnvironmentHistory history, double volume)
    {
        Environment environment = history.getEnvironment();
        PolyhedralBoundedSolid shell = new ShellBuilder(true).build(environment);
        assertThat(volumeOf(shell)).isCloseTo(volume, within(1.0e-6));
        BuildingSkin skin = new BuildingSkin(environment, shell);
        for ( PatchSizes sizes : List.of(PatchSizes.ANY, PatchSizes.DEFAULT, new PatchSizes(1.0, 4.0, 0.25)) ) {
            assertThat(SolidSkinValidator.validate(skin.getSkin(), new ArrayList<>(
                skin.listVisualPatches(sizes)), true)).isEmpty();
        }
        assertThat(SolidSkinValidator.validate(skin.acousticSkin(), new ArrayList<>(
            new SolidSkinLargestPatchBuilder().build(skin.acousticSkin())), false)).isEmpty();
        return skin;
    }

    private static double volumeOf(PolyhedralBoundedSolid solid)
    {
        double sum = 0.0;
        for ( int i = 0; i < solid.getPolygonsList().size(); i++ ) {
            _PolyhedralBoundedSolidFace face = solid.getPolygonsList().get(i);
            for ( int j = 0; j < face.getBoundariesList().size(); j++ ) {
                var sides = face.getBoundariesList().get(j).getHalfEdgesList();
                Vector3Dd first = sides.get(0).getStartingVertex().getPosition();
                for ( int k = 2; k < sides.size(); k++ ) {
                    sum += first.dotProduct(sides.get(k - 1).getStartingVertex().getPosition().crossProduct(
                        sides.get(k).getStartingVertex().getPosition())) / 6.0;
                }
            }
        }
        return sum;
    }

    /** @return the area of each slot, as `room-1/floor` */
    private static Map<String, Double> areasOf(BuildingSkin skin)
    {
        Map<String, Double> areas = new TreeMap<>();
        for ( SolidSkinFace face : skin.getSkin().getFaces() ) {
            for ( SolidSkinRegion region : face.getRegions() ) {
                Slot slot = skin.getSlots().slotOf(region.getSlot());
                areas.merge(slot.element() + "/" + slot.surface(), region.getArea(), Double::sum);
            }
        }
        return areas;
    }

    private static void checkArea(Map<String, Double> areas, String slot, double area)
    {
        assertThat(areas.get(slot)).as(slot).isNotNull().isCloseTo(area, within(TOLERANCE));
    }

    @Test
    void given_aBox_when_skinned_then_hasItsSixPolygons()
    {
        EnvironmentHistory box = Fixtures.empty();
        box.execute(JsonFormat.readCommand(Fixtures.file("box.commands.json")));
        Room room = box.getEnvironment().list(Room.class).get(0);
        double area = Polygons.signedArea(room.outline());
        double sizeX = room.listWalls().get(0).length();
        double sizeY = room.listWalls().get(1).length();

        BuildingSkin skin = skinOf(box, (sizeX + 0.3) * (sizeY + 0.3) * (room.height() + 0.4) - area * room.height());

        assertThat(skin.listAcousticPolygons()).hasSize(6);
    }

    @Test
    void given_rooms_when_skinned_then_eachRoomKeepsItsFloorAndThereAre20AcousticPolygons()
    {
        BuildingSkin skin = skinOf(rooms(), 33.48);

        Map<String, Double> areas = areasOf(skin);
        assertThat(skin.getSkin().getFaces()).hasSize(20);
        checkArea(areas, "room-1/floor", 20.0);
        checkArea(areas, "room-2/floor", 25.0);
        checkArea(areas, "opening-3/sill", 0.9 * 0.15);
        checkArea(areas, "opening-3/lintel", 0.9 * 0.15);
        checkArea(areas, "opening-3/jamb-start", 2.1 * 0.15);
        checkArea(areas, "room-1/wall-2", 5.0 * 2.7 - 0.9 * 2.1);
        checkArea(areas, "room-2/wall-4", 5.0 * 2.7 - 0.9 * 2.1);
        checkArea(areas, "null/outside", 2.0 * (9.45 * 5.3 + (9.45 + 5.3) * 3.1));
        // Floor, ceiling, door wall in 3 and other 3 walls, twice; and 4 of the door
        assertThat(skin.listAcousticPolygons()).hasSize(20);
    }

    @Test
    void given_floorsOfTwoMaterials_when_skinned_then_theAcousticPolygonsDoNotCrossThem()
    {
        BuildingSkin skin = skinOf(rooms(
            "{'command':'surface_set_material','element':'room-1','surface':'floor','material':'light-wood'}"), 33.48);

        // The sill has the carpet of the other room
        assertThat(skin.listAcousticPolygons()).hasSize(20);
    }

    @Test
    void given_aBandAndAPartition_when_skinned_then_eachOneHasItsSurface()
    {
        BuildingSkin skin = skinOf(rooms(
            "{'command':'surface_paint','element':'room-1','surface':'wall-2','material':'light-wood'," +
                "'polygon':[{'distance':-1,'height':0},{'distance':9,'height':0}," +
                "{'distance':9,'height':1},{'distance':-1,'height':1}]}",
            "{'command':'partition_add','start':{'x':6,'y':0},'end':{'x':6,'y':2},'thickness':0.1,'height':2.7}",
            "{'command':'surface_paint','element':'partition-5','surface':'right','material':'light-wood'," +
                "'polygon':[{'distance':0.5,'height':1},{'distance':1.5,'height':1},{'distance':1.5,'height':2}]}"),
            33.48 + 0.1 * 2.0 * 2.7);

        Map<String, Double> areas = areasOf(skin);
        checkArea(areas, "paint-4/paint", 5.0 - 0.9);
        checkArea(areas, "room-1/wall-2", 5.0 * 1.7 - 0.9 * 1.1);
        checkArea(areas, "partition-5/left", 5.4);
        checkArea(areas, "partition-5/right", 4.9);
        checkArea(areas, "partition-5/end", 0.27);
        checkArea(areas, "paint-6/paint", 0.5);
        checkArea(areas, "room-2/floor", 24.8);
        checkArea(areas, "room-2/wall-1", 4.9 * 2.7);
        // Its start is in the wall, and its top in the ceiling
        assertThat(areas).doesNotContainKeys("partition-5/start", "partition-5/top");
    }

    @Test
    void given_aWindowAndAClosedDoor_when_skinned_then_theirLeavesClose()
    {
        BuildingSkin skin = skinOf(rooms(
            "{'command':'opening_add','kind':'window','host':'room-2','surface':'wall-2','distance':2}",
            "{'command':'element_update','element':'opening-3','properties':{'open':false}}"),
            33.48 - 1.2 * 1.2 * 0.11 + 0.9 * 2.1 * 0.04);

        Map<String, Double> areas = areasOf(skin);
        checkArea(areas, "opening-3/leaf-inner", 1.89);
        checkArea(areas, "opening-3/leaf-outer", 1.89);
        checkArea(areas, "opening-3/sill", 0.9 * 0.11);
        checkArea(areas, "opening-4/leaf-inner", 1.44);
        checkArea(areas, "opening-4/leaf-outer", 1.44);
    }

    @Test
    void given_anObliquePartitionAndASlantedRoom_when_skinned_then_hasTrianglesWithoutGaps()
    {
        // A wall of 45 degrees, and a low partition that ends in it
        double outer = volumeOfSlantedRoom(0.15, 3.1);
        double inner = volumeOfSlantedRoom(0.0, 2.7);
        EnvironmentHistory history = of("{'command':'room_add_polygon','outline':[{'x':0,'y':0},{'x':6,'y':0}," +
            "{'x':6,'y':3},{'x':4,'y':5},{'x':0,'y':5}]}",
            "{'command':'partition_add','start':{'x':2,'y':4},'end':{'x':5,'y':4},'thickness':0.1,'height':1}");

        // The axis has 3 m, and what is over it and under it are equal
        BuildingSkin skin = skinOf(history, outer - inner + 3.0 * 0.1);

        List<SolidSkinPatch> patches = skin.listVisualPatches(PatchSizes.DEFAULT);
        assertThat(patches).anyMatch(patch -> patch.getCorners().size() == 3);
        checkArea(areasOf(skin), "partition-2/top", 0.3);
    }

    private static double volumeOfSlantedRoom(double growth, double height)
    {
        double side = 6.0 + 2.0 * growth;
        double depth = 5.0 + 2.0 * growth;
        double cut = 2.0 + 2.0 * growth - growth * Math.sqrt(2.0);
        return (side * depth - cut * cut / 2.0) * height;
    }

    @Test
    void given_neighborsOfOtherHeight_when_skinned_then_theHighWallOverTheRoofIsOutside()
    {
        BuildingSkin skin = skinOf(of(
            "{'command':'room_add','x':0,'y':0,'sizeX':4,'sizeY':4,'height':4}",
            "{'command':'room_add','x':4.15,'y':0,'sizeX':3,'sizeY':3}"),
            4.3 * 4.3 * 4.4 - 64.0 + 3.3 * 3.3 * 3.1 - 0.15 * 3.3 * 3.1 - 27.0 * 0.9);

        checkArea(areasOf(skin), "room-2/wall-4", 8.1);
        checkArea(areasOf(skin), "room-1/wall-2", 16.0);
    }

    @Test
    void given_joinedRooms_when_skinned_then_nothingIsBetweenThem()
    {
        // The corridor has 1 m of its 6 in the room
        BuildingSkin skin = skinOf(of(
            "{'command':'room_add','x':0,'y':0,'sizeX':4,'sizeY':4}",
            "{'command':'corridor_add','axis':[{'x':3,'y':2},{'x':9,'y':2}],'width':1.5,'join':true}"),
            4.3 * 4.3 * 3.1 + 5.0 * 1.8 * 3.1 - 16.0 * 2.7 - 5.0 * 1.5 * 2.7);

        Map<String, Double> areas = areasOf(skin);
        checkArea(areas, "room-1/floor", 16.0);
        checkArea(areas, "corridor-2/floor", 7.5);
        checkArea(areas, "room-1/wall-2", 2.5 * 2.7);
        checkArea(areas, "corridor-2/right-1", 5.0 * 2.7);
        assertThat(areas).doesNotContainKey("corridor-2/start");
    }

    @Test
    void given_aRoomWhoseWallsMeet_when_skinned_then_theyAreOneWallAndACourtyard()
    {
        // A U of 0.2 m between its arms; and another one that closes around 1 x 1 m with a slit of 0.2 m
        BuildingSkin slit = skinOf(of("{'command':'room_add_polygon','outline':[{'x':0,'y':0},{'x':4,'y':0}," +
            "{'x':4,'y':3},{'x':2.1,'y':3},{'x':2.1,'y':1},{'x':1.9,'y':1},{'x':1.9,'y':3},{'x':0,'y':3}]}"),
            4.3 * 3.3 * 3.1 - (12.0 - 0.4) * 2.7);
        BuildingSkin courtyard = skinOf(of("{'command':'room_add_polygon','outline':[{'x':0,'y':0},{'x':5,'y':0}," +
            "{'x':5,'y':5},{'x':2.6,'y':5},{'x':2.6,'y':4},{'x':4,'y':4},{'x':4,'y':1},{'x':1,'y':1}," +
            "{'x':1,'y':4},{'x':2.4,'y':4},{'x':2.4,'y':5},{'x':0,'y':5}]}"),
            (5.3 * 5.3 - 2.7 * 2.7) * 3.1 - (25.0 - 9.0 - 0.2) * 2.7);

        checkArea(areasOf(slit), "room-1/floor", 11.6);
        checkArea(areasOf(courtyard), "null/outside",
            2.0 * (5.3 * 5.3 - 2.7 * 2.7) + 4.0 * (5.3 + 2.7) * 3.1);
    }

    @Test
    void given_corridorsAroundABlockOfRooms_when_skinned_then_theirFloorWithAHoleHasItsOwners()
    {
        EnvironmentHistory history = Fixtures.empty();
        for ( String command : new String[] {
            "{'command':'room_add','x':14.15,'y':34.3,'sizeX':7.95,'sizeY':4.7}",
            "{'command':'corridor_add','axis':[{'x':5.05,'y':0},{'x':5.05,'y':47.1}],'width':1.8}",
            "{'command':'corridor_add','axis':[{'x':23.15,'y':0},{'x':23.15,'y':47.1}],'width':1.8}",
            "{'command':'corridor_add','axis':[{'x':5.95,'y':23.55},{'x':22.25,'y':23.55}],'width':1.8}",
            "{'command':'corridor_add','axis':[{'x':5.95,'y':40.05},{'x':22.25,'y':40.05}],'width':1.8}",
            "{'command':'opening_add','kind':'door','host':'room-1','surface':'wall-2','distance':1.9}"} ) {
            Fixtures.execute(history, command);
        }

        Environment environment = history.getEnvironment();

        assertThat(BuildingMesh.of(environment, new ShellBuilder(true).build(environment)).surfaces())
            .filteredOn(surface -> surface.surface().equals("floor")).hasSize(5);
    }

    @Test
    void given_aSharpCorner_when_skinned_then_itsWallsDoNotGoFar()
    {
        EnvironmentHistory history = of("{'command':'room_add_polygon','outline':" +
            "[{'x':0,'y':0},{'x':8,'y':0},{'x':0,'y':1.5}]}");
        PolyhedralBoundedSolid shell = new ShellBuilder(true).build(history.getEnvironment());
        BuildingSkin skin = new BuildingSkin(history.getEnvironment(), shell);

        assertThat(SolidSkinValidator.validate(skin.getSkin(), new ArrayList<>(
            skin.listVisualPatches(PatchSizes.DEFAULT)), true)).isEmpty();
        assertThat(shell.getMinMax()[3]).isLessThan(8.2);
    }

    @Test
    void given_randomEdits_when_eachOneReusesThePieces_then_theSolidIsTheOneMadeFromTheStart()
    {
        Random random = new Random(5);
        ShellBuilder builder = new ShellBuilder(false);
        EnvironmentHistory history = Fixtures.empty();
        Map<String, Integer> accepted = new TreeMap<>();
        for ( int i = 0; i < 300; i++ ) {
            // 1. Arrange
            List<String> ids = history.getEnvironment().elements().stream().map(Element::id).toList();
            String id = ids.isEmpty() ? "none" : ids.get(random.nextInt(ids.size()));
            double x = random.nextInt(5) * 4.15;
            double y = random.nextInt(4) * 4.15;
            String command = switch ( random.nextInt(8) ) {
                case 0, 1, 2 -> "{'command':'room_add','snap':false,'x':" + x + ",'y':" + y +
                    ",'sizeX':4,'sizeY':" + (3 + random.nextInt(2)) + ",'height':" + (2.7 + random.nextInt(2)) + "}";
                case 3, 4 -> "{'command':'opening_add','kind':'" + (random.nextBoolean() ? "door" : "window") +
                    "','host':'" + id + "','surface':'wall-" + (1 + random.nextInt(4)) +
                    "','distance':" + (0.5 + random.nextInt(3)) + "}";
                case 5 -> "{'command':'partition_add','start':{'x':" + (x + 1) + ",'y':" + y + "},'end':{'x':" +
                    (x + 1) + ",'y':" + (y + 1.5) + "}}";
                case 6 -> "{'command':'element_remove','element':'" + id + "'}";
                default -> "{'command':'element_move','element':'" + id + "','offsetX':0,'offsetY':4.15,'offsetZ':0,'snap':false}";
            };
            try {
                Fixtures.execute(history, command);
            }
            catch ( InvalidCommandException e ) {
                continue;
            }
            Environment environment = history.getEnvironment();
            accepted.merge(command.split("'")[3], 1, Integer::sum);

            // Action
            PolyhedralBoundedSolid shell = builder.build(environment);

            // Assert
            PolyhedralBoundedSolid whole = new ShellBuilder(false).build(environment);
            assertThat(volumeOf(shell)).isCloseTo(volumeOf(whole), within(1.0e-6));
            assertThat(shell.getPolygonsList().size()).isEqualTo(whole.getPolygonsList().size());
            if ( i % 10 == 0 ) {
                assertThat(SolidSkinValidator.validate(new BuildingSkin(environment, shell).getSkin(),
                    new ArrayList<>(new BuildingSkin(environment, shell).listVisualPatches(PatchSizes.ANY)), true))
                    .isEmpty();
            }
        }
        assertThat(accepted).containsOnlyKeys(
            "element_move", "element_remove", "opening_add", "partition_add", "room_add");
        assertThat(accepted.values()).allMatch(count -> count >= 5);
    }
}
