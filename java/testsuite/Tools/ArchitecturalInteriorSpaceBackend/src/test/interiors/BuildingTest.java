package interiors;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

import interiors.commands.CommandResult;
import interiors.commands.EnvironmentHistory;
import interiors.model.Corridor;
import interiors.model.Element;
import interiors.model.Environment;
import interiors.model.MicrophoneSet;
import interiors.model.Microphone;
import interiors.model.Opening;
import interiors.model.OpeningKind;
import interiors.model.Paint;
import interiors.model.Partition;
import interiors.model.Room;
import interiors.model.SoundSource;
import interiors.model.SurfacedElement;
import interiors.planar.Point;
import interiors.planar.Polygons;
import interiors.rules.OpeningSide;
import org.junit.jupiter.api.Test;

/** Where the commands put the parts of a building */
class BuildingTest
{
    private final EnvironmentHistory history = Fixtures.empty();

    private CommandResult execute(String command)
    {
        return Fixtures.execute(history, command);
    }

    private <T extends Element> T get(String id, Class<T> type)
    {
        return history.getEnvironment().find(id, type).orElseThrow();
    }

    private String materialOf(String id, String surface)
    {
        SurfacedElement element = get(id, SurfacedElement.class);
        return history.getEnvironment().materialOf(element, element.findSurface(surface).orElseThrow());
    }

    @Test
    void given_aRoomNearOthers_when_added_then_onlyOneWallIsBetweenThemInBothAxes()
    {
        execute("{'command':'room_add','x':0,'y':0,'sizeX':4,'sizeY':4}");
        execute("{'command':'room_add','x':4.3,'y':4.2,'sizeX':4,'sizeY':4,'snap':false}");
        // Near the right side of the first one and the lower side of the second one
        execute("{'command':'room_add','x':4.4,'y':0.9,'sizeX':3,'sizeY':3}");

        assertThat(get("room-3", Room.class).corners().get(0).point()).isEqualTo(new Point(4.15, 1.05));
    }

    @Test
    void given_aRoomFarFromOthers_when_added_then_onlyGoesToTheGrid()
    {
        execute("{'command':'room_add','x':0,'y':0,'sizeX':4,'sizeY':4}");
        execute("{'command':'room_add','x':5.02,'y':0.01,'sizeX':4,'sizeY':4}");

        assertThat(get("room-2", Room.class).corners().get(0).point()).isEqualTo(new Point(5.0, 0.0));
    }

    @Test
    void given_aClockwiseOutline_when_added_then_isCounterclockwise()
    {
        execute("{'command':'room_add_polygon','outline':[{'x':0,'y':0},{'x':0,'y':3},{'x':3,'y':0}]}");

        assertThat(Polygons.signedArea(get("room-1", Room.class).outline())).isEqualTo(4.5);
    }

    @Test
    void given_aCorridorBetweenTwoRooms_when_added_then_arrivesToTheirWallsAndOpensThere()
    {
        // 1. Arrange
        execute("{'command':'room_add','x':0,'y':0,'sizeX':4,'sizeY':4}");
        execute("{'command':'room_add','x':10,'y':0,'sizeX':4,'sizeY':4}");

        // Action: from the middle of a room to the middle of the other one
        CommandResult result = execute("{'command':'corridor_add','axis':[{'x':2,'y':2},{'x':12,'y':2}]}");

        // Assert
        Corridor corridor = get("corridor-3", Corridor.class);
        assertThat(corridor.corners().get(0).point()).isEqualTo(new Point(4.15, 2.0));
        assertThat(corridor.corners().get(1).point()).isEqualTo(new Point(9.85, 2.0));
        assertThat(result.added()).containsExactly("corridor-3", "opening-4", "opening-5");
        assertThat(result.notices()).isEmpty();
        Environment environment = history.getEnvironment();
        assertThat(environment.list(Opening.class)).extracting(
            opening -> OpeningSide.of(environment, opening).space()).containsExactly("room-1", "room-2");
    }

    @Test
    void given_aCorridorThatEndsInTheStreet_when_added_then_thatEndIsClosedAndReported()
    {
        execute("{'command':'room_add','x':0,'y':0,'sizeX':4,'sizeY':4}");

        CommandResult result = execute("{'command':'corridor_add','axis':[{'x':2,'y':2},{'x':12,'y':2},{'x':12,'y':8}]}");

        assertThat(result.added()).containsExactly("corridor-2", "opening-3");
        assertThat(result.notices()).containsExactly("The end of corridor-2 is closed: no room is in front of it");
    }

    @Test
    void given_aCorridorWithATurn_when_itsOutlineIsAsked_then_keepsItsWidth()
    {
        execute("{'command':'corridor_add','width':2,'axis':[{'x':0,'y':0},{'x':6,'y':0},{'x':6,'y':6}]}");

        assertThat(get("corridor-1", Corridor.class).outline()).containsExactly(
            new Point(0, -1), new Point(7, -1), new Point(7, 6), new Point(5, 6), new Point(5, 1), new Point(0, 1));
    }

    @Test
    void given_aWallWithADoor_when_moved_then_theOtherOpeningsStayInTheirPlace()
    {
        // 1. Arrange
        execute("{'command':'room_add','x':0,'y':0,'sizeX':4,'sizeY':4}");
        execute("{'command':'opening_add','kind':'door','host':'room-1','surface':'wall-4','distance':1}");
        execute("{'command':'opening_add','kind':'window','host':'room-1','surface':'wall-1','distance':2}");

        // Action: the left wall goes one meter to the left
        execute("{'command':'wall_move','element':'room-1','surface':'wall-4','distance':1}");

        // Assert
        assertThat(get("opening-2", Opening.class).distance()).isEqualTo(1.0);
        assertThat(get("opening-3", Opening.class).distance()).isEqualTo(3.0);
        assertThat(get("room-1", Room.class).corners().get(0).point()).isEqualTo(new Point(-1, 0));
    }

    @Test
    void given_aWallWithMaterialPaintAndWindow_when_dividedAndJoinedAgain_then_keepsThem()
    {
        // 1. Arrange
        execute("{'command':'room_add','x':0,'y':0,'sizeX':8,'sizeY':4}");
        execute("{'command':'surface_set_material','element':'room-1','surface':'wall-1','material':'concrete'}");
        execute("{'command':'opening_add','kind':'window','host':'room-1','surface':'wall-1','distance':5}");
        execute("{'command':'surface_paint','element':'room-1','surface':'wall-1','material':'glass'," +
            "'polygon':[{'distance':6.5,'height':0},{'distance':7.5,'height':0},{'distance':7.5,'height':1}]}");

        // Action
        execute("{'command':'corner_insert','element':'room-1','after':1,'distance':4}");

        // Assert
        assertThat(materialOf("room-1", "wall-5")).isEqualTo("concrete");
        assertThat(get("opening-2", Opening.class).surface()).isEqualTo("wall-5");
        assertThat(get("opening-2", Opening.class).distance()).isEqualTo(1.0);
        assertThat(get("paint-3", Paint.class).surface()).isEqualTo("wall-5");
        assertThat(get("paint-3", Paint.class).polygon().get(0).distance()).isEqualTo(2.5);

        execute("{'command':'corner_remove','element':'room-1','corner':5}");
        assertThat(get("opening-2", Opening.class).surface()).isEqualTo("wall-1");
        assertThat(get("opening-2", Opening.class).distance()).isEqualTo(5.0);
        assertThat(get("room-1", Room.class).materials()).containsOnlyKeys("wall-1");
    }

    @Test
    void given_paintAtTheEndOfAWall_when_theWallIsShorter_then_isCutOrRemoved()
    {
        execute("{'command':'room_add','x':0,'y':0,'sizeX':8,'sizeY':4}");
        execute("{'command':'surface_paint','element':'room-1','surface':'wall-1','material':'glass'," +
            "'polygon':[{'distance':5,'height':0},{'distance':7.5,'height':0},{'distance':7.5,'height':1}]}");

        CommandResult cut = execute("{'command':'wall_move','element':'room-1','surface':'wall-2','distance':-2}");
        CommandResult removed = execute("{'command':'wall_move','element':'room-1','surface':'wall-2','distance':-2}");

        assertThat(cut.removed()).isEmpty();
        assertThat(removed.removed()).containsExactly("paint-2");
    }

    @Test
    void given_surfaces_when_theyTakeMaterials_then_theNearestOneIsSeen()
    {
        execute("{'command':'room_add','x':0,'y':0,'sizeX':4,'sizeY':4}");
        assertThat(materialOf("room-1", "wall-1")).isEqualTo("white-plaster");

        execute("{'command':'default_set_material','kind':'wall','material':'concrete'}");
        assertThat(materialOf("room-1", "wall-1")).isEqualTo("concrete");

        execute("{'command':'surface_set_material','element':'room-1','surface':'wall-1','material':'glass'}");
        execute("{'command':'surface_set_material','element':'room-1','surface':'walls','material':'light-wood'}");
        assertThat(materialOf("room-1", "wall-1")).isEqualTo("glass");
        assertThat(materialOf("room-1", "wall-2")).isEqualTo("light-wood");

        execute("{'command':'surface_clear','element':'room-1','surface':'wall-1'}");
        assertThat(materialOf("room-1", "wall-1")).isEqualTo("light-wood");
    }

    @Test
    void given_aRoomWithContent_when_moved_then_takesItAll()
    {
        // 1. Arrange
        EnvironmentHistory furnished = Fixtures.furnished();

        // Action
        Fixtures.execute(furnished,
            "{'command':'element_move','element':'room-2','offsetX':2,'offsetY':1,'offsetZ':0}");

        // Assert
        Environment environment = furnished.getEnvironment();
        assertThat(environment.find("partition-8", Partition.class).orElseThrow().start()).isEqualTo(new Point(8, 1));
        assertThat(environment.find("microphone-10", Microphone.class).orElseThrow().position().x()).isEqualTo(7.0);
        MicrophoneSet head = environment.find("set-12", MicrophoneSet.class).orElseThrow();
        assertThat(head.head().position().x()).isEqualTo(10.0);
        assertThat(environment.find("microphone-13", Microphone.class).orElseThrow().position().y())
            .isCloseTo(4.0875, within(1.0e-9));
        // The source is in the other room
        assertThat(environment.find("source-9", SoundSource.class).orElseThrow().position().x()).isEqualTo(2.0);
    }

    @Test
    void given_theRoomBehindADoor_when_removed_then_saysThatTheDoorLeadsToTheOutside()
    {
        EnvironmentHistory furnished = Fixtures.furnished();

        CommandResult result = Fixtures.execute(furnished, "{'command':'element_remove','element':'room-2'}");

        assertThat(result.removed()).containsExactly("room-2", "opening-4", "light-5", "partition-8");
        assertThat(result.notices()).containsExactly("opening-3 leads to the outside");
    }

    @Test
    void given_joinedRooms_when_separated_then_theJoinEnds()
    {
        execute("{'command':'room_add','x':0,'y':0,'sizeX':4,'sizeY':4}");
        execute("{'command':'room_add','x':3,'y':0,'sizeX':4,'sizeY':2,'join':true}");
        assertThat(history.getEnvironment().areJoined("room-1", "room-2")).isTrue();

        execute("{'command':'element_move','element':'room-2','offsetX':5,'offsetY':0,'offsetZ':0}");

        assertThat(history.getEnvironment().joins()).isEmpty();
    }

    @Test
    void given_aHead_when_turned_then_itsEarsGoAround()
    {
        execute("{'command':'head_add','position':{'x':1,'y':1,'z':1.6}}");

        execute("{'command':'element_turn','element':'set-1','angle':90}");

        // The left ear was in +Y
        Microphone leftEar = get("microphone-2", Microphone.class);
        assertThat(leftEar.position().x()).isCloseTo(0.9125, within(1.0e-9));
        assertThat(leftEar.position().y()).isCloseTo(1.0, within(1.0e-9));
        assertThat(leftEar.orientation().yaw()).isEqualTo(180.0);
    }

    @Test
    void given_aPartition_when_opened_then_bothSidesAreTheSameRoom()
    {
        execute("{'command':'room_add','x':0,'y':0,'sizeX':6,'sizeY':4}");
        execute("{'command':'partition_add','start':{'x':3,'y':0},'end':{'x':3,'y':4}}");
        execute("{'command':'opening_add','kind':'passage','host':'partition-2','distance':1}");

        Opening passage = get("opening-3", Opening.class);

        assertThat(passage.kind()).isEqualTo(OpeningKind.PASSAGE);
        assertThat(OpeningSide.of(history.getEnvironment(), passage).space()).isEqualTo("room-1");
    }

    @Test
    void given_anElementThatWasUndone_when_anotherOneIsMade_then_itHasANewId()
    {
        execute("{'command':'room_add','x':0,'y':0,'sizeX':4,'sizeY':4}");
        history.undo();

        CommandResult result = execute("{'command':'room_add','x':0,'y':0,'sizeX':4,'sizeY':4}");

        assertThat(result.added()).containsExactly("room-2");
        assertThat(history.canRedo()).isFalse();
    }
}
