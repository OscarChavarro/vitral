package interiors;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.catchThrowableOfType;

import interiors.commands.EnvironmentHistory;
import interiors.io.JsonFormat;
import interiors.model.Light;
import interiors.rules.InvalidCommandException;
import interiors.rules.Rule;
import java.util.List;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;

/** A command that breaks a rule says which one and who breaks it, and changes nothing */
class RulesTest
{
    private static final String SNAPLESS_ROOM = "{'command':'room_add','snap':false,'sizeX':3,'sizeY':3,";

    private static InvalidCommandException refusalOf(EnvironmentHistory history, String command)
    {
        String before = JsonFormat.write(history.getEnvironment());
        InvalidCommandException refusal = catchThrowableOfType(
            InvalidCommandException.class, () -> Fixtures.execute(history, command));
        assertThat(refusal).as(command).isNotNull();
        assertThat(JsonFormat.write(history.getEnvironment())).isEqualTo(before);
        return refusal;
    }

    @ParameterizedTest
    @CsvSource(delimiter = '|', quoteCharacter = '`', value = {
        "OUT_OF_RANGE | | {'command':'room_add','x':20,'y':0,'sizeX':0,'sizeY':2}",
        "OUT_OF_RANGE | room-15 | {'command':'room_add','x':20,'y':0,'sizeX':2,'sizeY':2,'height':0.2}",
        "OUT_OF_RANGE | | {'command':'environment_update','wallThickness':3}",
        "UNKNOWN_ELEMENT | | {'command':'element_remove','element':'room-99'}",
        "UNKNOWN_ELEMENT | room-1 | {'command':'corner_remove','element':'room-1','corner':9}",
        "WRONG_KIND | room-1 | {'command':'element_turn','element':'room-1','angle':90}",
        "WRONG_KIND | opening-3 | {'command':'element_move','element':'opening-3','offsetX':1,'offsetY':0,'offsetZ':0}",
        "WRONG_KIND | source-9 | {'command':'surface_clear','element':'source-9','surface':'floor'}",
        "UNKNOWN_SURFACE | room-1 | {'command':'surface_set_material','element':'room-1','surface':'wall-9','material':'glass'}",
        "UNKNOWN_SURFACE | opening-15 room-1 | {'command':'opening_add','kind':'door','host':'room-1','surface':'floor','distance':1}",
        "UNKNOWN_MATERIAL | room-1 | {'command':'surface_set_material','element':'room-1','surface':'floor','material':'gold'}",
        "DUPLICATED_ID | glass | {'command':'material_add','id':'glass','name':'Other','reflectance':{'red':0,'green':0,'blue':0},'acoustic':'glass'}",
        "MATERIAL_IN_USE | room-1 paint-7 | {'command':'material_remove','id':'light-wood'}",
        "OUTLINE_NOT_SIMPLE | room-15 | {'command':'room_add_polygon','outline':[{'x':20,'y':0},{'x':24,'y':4},{'x':24,'y':0},{'x':20,'y':4}]}",
        "OUTLINE_NOT_SIMPLE | corridor-15 | {'command':'corridor_add','axis':[{'x':20,'y':0},{'x':25,'y':0},{'x':20,'y':1}]}",
        "OPENING_OUTSIDE_WALL | opening-15 room-1 | {'command':'opening_add','kind':'door','host':'room-1','surface':'wall-4','distance':4.1}",
        "OPENING_OUTSIDE_WALL | opening-15 room-1 | {'command':'opening_add','kind':'door','host':'room-1','surface':'wall-4','distance':0}",
        "OPENING_OUTSIDE_WALL | opening-15 room-1 | {'command':'opening_add','kind':'door','host':'room-1','surface':'wall-4','distance':1,'height':2.8}",
        "OPENING_NEEDS_FLOOR | opening-15 | {'command':'opening_add','kind':'door','host':'room-1','surface':'wall-4','distance':1,'sill':0.1}",
        "OPENINGS_MEET | opening-3 opening-15 | {'command':'opening_add','kind':'window','host':'room-2','surface':'wall-4','distance':2.4}",
        "PARTITION_OUTSIDE_SPACE | | {'command':'partition_add','start':{'x':3,'y':1},'end':{'x':5,'y':1}}",
        "PARTITION_IN_WALL | partition-15 room-1 | {'command':'partition_add','start':{'x':0,'y':1},'end':{'x':0,'y':3}}",
        "PARTITION_BLOCKS_OPENING | partition-15 opening-3 | {'command':'partition_add','start':{'x':2,'y':2.5},'end':{'x':4,'y':2.5}}",
        "OUTSIDE_SPACES | furniture-15 | {'command':'furniture_add','kind':'desk','position':{'x':-3,'y':2,'z':0}}",
        "OUTSIDE_SPACES | light-15 room-1 | {'command':'light_add','kind':'lamp','position':{'x':2,'y':2,'z':2.9}}",
        "OUTSIDE_SPACES | light-15 room-1 | {'command':'light_add','kind':'lamp','position':{'x':2,'y':2,'z':2.65}}",
        "LIGHT_NEEDS_AIR | light-15 room-1 | {'command':'light_add','kind':'lamp','position':{'x':0.3,'y':2,'z':2}}",
        "LIGHT_NEEDS_AIR | light-15 partition-8 | {'command':'light_add','kind':'ceilingPanel','position':{'x':6.1,'y':1,'z':0}}",
        "DUPLICATED_ID | light-15 light-5 | {'command':'light_add','kind':'daylight','window':'opening-4'}",
        "PAINT_OUTSIDE_WALL | paint-7 room-1 | {'command':'element_update','element':'paint-7','properties':{'polygon':[{'distance':5,'height':0},{'distance':6,'height':0},{'distance':6,'height':1}]}}",
        "DUPLICATED_ID | set-15 microphone-13 | {'command':'microphone_set_add','members':['microphone-13']}",
        "MALFORMED | light-15 | {'command':'light_add','kind':'daylight','window':'opening-3'}",
        "MALFORMED | opening-4 | {'command':'element_update','element':'opening-4','properties':{'open':true}}",
        "MALFORMED | room-1 | {'command':'element_update','element':'room-1','properties':{'corners':[]}}",
        "MALFORMED | opening-3 | {'command':'element_update','element':'opening-3','properties':{'width':'wide'}}",
        "MALFORMED | source-15 | {'command':'source_add'}",
        "MALFORMED | | {'command':'room_add','x':1}",
        "MALFORMED | | {'command':'room_add','x':1,'y':1,'sizeX':2,'sizeY':2,'color':'red'}",
        "MALFORMED | | {'command':'room_add_polygon'}",
        "MALFORMED | | {'command':'explode'}",
        "MALFORMED | | {'command':'batch','commands':[null]}",
        "MALFORMED | | null",
        "MALFORMED | | {"})
    void given_aWrongCommand_when_executed_then_namesTheRuleAndTheElements(Rule rule, String elements, String command)
    {
        InvalidCommandException refusal = refusalOf(Fixtures.furnished(), command);

        assertThat(refusal.getRule()).as(refusal.getMessage()).isEqualTo(rule);
        assertThat(String.join(" ", refusal.getElements())).isEqualTo(elements == null ? "" : elements);
        assertThat(refusal.getMessage()).isNotBlank();
    }

    @Test
    void given_aCeilingPanel_when_itsCeilingMoves_then_goesWithIt()
    {
        EnvironmentHistory history = Fixtures.empty();
        Fixtures.execute(history, "{'command':'room_add','x':0,'y':0,'sizeX':4,'sizeY':4,'height':2.7}");
        Fixtures.execute(history, "{'command':'light_add','kind':'ceilingPanel','position':{'x':2,'y':2,'z':0}}");
        double before = history.getEnvironment().list(Light.class).get(0).position().z();

        var result = Fixtures.execute(history,
            "{'command':'element_update','element':'room-1','properties':{'height':3.5}}");

        assertThat(before).isEqualTo(2.65);
        assertThat(result.updated()).containsExactlyInAnyOrder("room-1", "light-2");
        assertThat(history.getEnvironment().list(Light.class).get(0).position().z()).isEqualTo(3.45);
        InvalidCommandException twice = refusalOf(history,
            "{'command':'light_add','kind':'ceilingPanel','position':{'x':2.5,'y':2,'z':0}}");
        assertThat(twice.getRule()).isEqualTo(Rule.LIGHT_NEEDS_AIR);
        assertThat(twice.getElements()).containsExactly("light-3", "light-2");
        // Under the panel there is place for a lamp
        Fixtures.execute(history, "{'command':'light_add','kind':'lamp','position':{'x':2.5,'y':2,'z':2}}");
    }

    @Test
    void given_aRoom_when_anotherOneOverlapsOrIsTooNear_then_isRefused()
    {
        EnvironmentHistory history = Fixtures.empty();
        Fixtures.execute(history, SNAPLESS_ROOM + "'x':0,'y':0}");

        for ( String place : List.of("'x':2,'y':2}", "'x':0,'y':0}", "'x':3,'y':0}", "'x':3.1,'y':0}", "'x':3.1,'y':3.1}") ) {
            InvalidCommandException refusal = refusalOf(history, SNAPLESS_ROOM + place);
            assertThat(refusal.getRule()).as(place).isEqualTo(Rule.SPACES_TOO_NEAR);
            assertThat(refusal.getElements()).first().isEqualTo("room-1");
        }
        InvalidCommandException inside = refusalOf(history,
            "{'command':'room_add','snap':false,'x':1,'y':1,'sizeX':1,'sizeY':1}");
        assertThat(inside.getRule()).isEqualTo(Rule.SPACES_TOO_NEAR);
    }

    @Test
    void given_aWallInFrontOfTwoRooms_when_openedBetweenThem_then_isRefused()
    {
        // 1. Arrange
        EnvironmentHistory history = Fixtures.empty();
        Fixtures.execute(history, "{'command':'room_add','x':0,'y':0,'sizeX':8,'sizeY':3}");
        Fixtures.execute(history, "{'command':'room_add','x':0,'y':3.15,'sizeX':4,'sizeY':3,'snap':false}");

        // Action: from the left room to the outside, which begins in the middle of the door
        InvalidCommandException refusal = refusalOf(history,
            "{'command':'opening_add','kind':'door','host':'room-1','surface':'wall-3','distance':3.5}");

        // Assert
        assertThat(refusal.getRule()).isEqualTo(Rule.OPENING_HALF_BLOCKED);
        assertThat(refusal.getElements()).containsExactly("opening-3", "room-2");
    }

    @Test
    void given_joinedRooms_when_openedWhereThereIsNoWall_then_isRefused()
    {
        EnvironmentHistory history = Fixtures.empty();
        Fixtures.execute(history, "{'command':'room_add','x':0,'y':0,'sizeX':4,'sizeY':4}");
        Fixtures.execute(history, "{'command':'room_add','x':3,'y':0,'sizeX':4,'sizeY':2,'join':true}");

        InvalidCommandException refusal = refusalOf(history,
            "{'command':'opening_add','kind':'door','host':'room-1','surface':'wall-2','distance':0.5}");

        assertThat(refusal.getRule()).isEqualTo(Rule.OPENING_WITHOUT_WALL);
    }

    @Test
    void given_aNewHistory_when_undoneOrRedone_then_saysThatThereIsNothing()
    {
        EnvironmentHistory history = Fixtures.empty();

        assertThat(catchThrowableOfType(InvalidCommandException.class, history::undo).getRule())
            .isEqualTo(Rule.NOTHING_TO_UNDO);
        assertThat(catchThrowableOfType(InvalidCommandException.class, history::redo).getRule())
            .isEqualTo(Rule.NOTHING_TO_REDO);
    }

    @ParameterizedTest
    @CsvSource(delimiter = '|', quoteCharacter = '`', value = {
        "\"schemaVersion\" : 1 | \"schemaVersion\" : 2",
        "\"nextId\" : 4 | \"nextId\" : 3",
        "\"host\" : \"room-1\" | \"host\" : \"room-7\"",
        "\"id\" : \"room-2\" | \"id\" : \"room-1\"",
        "\"surface\" : \"wall-2\" | \"surface\" : \"wall-7\"",
        "\"name\" : \"Rooms\" | \"author\" : \"Rooms\""})
    void given_aDamagedFile_when_read_then_isRefused(String text, String damage)
    {
        String file = Fixtures.file("rooms.environment.json");
        assertThat(file).contains(text);

        assertThat(catchThrowableOfType(InvalidCommandException.class,
            () -> JsonFormat.readEnvironment(file.replaceFirst(text, damage)))).isNotNull();
    }
}
