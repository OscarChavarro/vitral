package interiors;

import static org.assertj.core.api.Assertions.assertThat;

import com.fasterxml.jackson.annotation.JsonSubTypes;
import interiors.commands.Command;
import interiors.commands.CommandResult;
import interiors.commands.EnvironmentHistory;
import interiors.io.JsonFormat;
import java.util.Arrays;
import java.util.List;
import java.util.stream.Stream;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.MethodSource;

/** Every command can be undone and done again, and its result is the same after it is written and read */
class CommandsTest
{
    private static final List<String> COMMANDS = List.of(
        "{'command':'environment_update','name':'Other','defaultHeight':3}",
        "{'command':'room_add','x':20,'y':0,'sizeX':3,'sizeY':2}",
        "{'command':'room_add_polygon','outline':[{'x':20,'y':0},{'x':20,'y':3},{'x':24,'y':0}]}",
        "{'command':'corridor_add','axis':[{'x':2,'y':4},{'x':2,'y':9},{'x':7,'y':9}]}",
        "{'command':'partition_add','start':{'x':1,'y':0},'end':{'x':1,'y':2},'height':1}",
        "{'command':'opening_add','kind':'window','host':'room-1','surface':'wall-4','distance':1}",
        "{'command':'wall_move','element':'room-1','surface':'wall-4','distance':1}",
        "{'command':'corner_move','element':'room-1','corner':4,'x':-1,'y':6}",
        "{'command':'corner_insert','element':'room-1','after':4,'distance':2}",
        "{'command':'corner_remove','element':'room-1','corner':4}",
        "{'command':'element_move','element':'room-2','offsetX':0,'offsetY':0.5,'offsetZ':0}",
        "{'command':'element_turn','element':'set-12','angle':30,'axis':{'x':0,'y':1,'z':0}}",
        "{'command':'element_remove','element':'room-1'}",
        "{'command':'element_update','element':'opening-3','properties':{'open':false,'width':1.1}}",
        "{'command':'surface_set_material','element':'room-1','surface':'walls','material':'concrete'}",
        "{'command':'surface_clear','element':'room-1','surface':'floor'}",
        "{'command':'surface_paint','element':'room-1','surface':'wall-4','material':'concrete'," +
            "'polygon':[{'distance':0,'height':0},{'distance':3,'height':0},{'distance':3,'height':1}]}",
        "{'command':'default_set_material','kind':'wall','material':'concrete'}",
        "{'command':'material_add','id':'red','name':'Red'," +
            "'reflectance':{'red':0.8,'green':0.1,'blue':0.1},'acoustic':'plaster'}",
        "{'command':'material_update','id':'glass','name':'Dark glass'}",
        "{'command':'material_remove','id':'brick'}",
        "{'command':'furniture_add','kind':'desk','position':{'x':1,'y':4,'z':0},'parameters':{'width':1.5}}",
        "{'command':'light_add','kind':'ceilingPanel','position':{'x':2,'y':3,'z':2.6}}",
        "{'command':'source_add','position':{'x':2,'y':3,'z':1.5}}",
        "{'command':'source_set_sound','element':'source-9','sound':'other/file.wav'}",
        "{'command':'microphone_add','position':{'x':1,'y':1,'z':1.5}}",
        "{'command':'microphone_set_add','members':['microphone-10']}",
        "{'command':'microphone_set_ungroup','element':'set-11'}",
        "{'command':'head_add','position':{'x':1,'y':1,'z':1.6},'yaw':90}",
        "{'command':'batch','commands':[{'command':'element_remove','element':'opening-3'}," +
            "{'command':'element_remove','element':'room-2'}]}");

    static List<String> listCommands()
    {
        return COMMANDS;
    }

    @Test
    void given_theListOfTheseTests_when_compared_then_hasEveryCommand()
    {
        List<String> tested = COMMANDS.stream().map(text -> text.split("'")[3]).toList();
        List<String> known = Stream.of(Command.class.getAnnotation(JsonSubTypes.class).value())
            .map(JsonSubTypes.Type::name).toList();

        assertThat(tested).containsExactlyInAnyOrderElementsOf(known);
    }

    @ParameterizedTest
    @MethodSource("listCommands")
    void given_aCommand_when_undoneAndRedone_then_givesTheSameJson(String command)
    {
        // 1. Arrange
        EnvironmentHistory history = Fixtures.furnished();
        String before = JsonFormat.write(history.getEnvironment());
        long revision = history.getRevision();

        // Action
        CommandResult checked = history.check(Fixtures.command(command)).result();
        String afterCheck = JsonFormat.write(history.getEnvironment());
        CommandResult result = history.execute(Fixtures.command(command));
        String after = JsonFormat.write(history.getEnvironment());
        history.undo();
        String undone = JsonFormat.write(history.getEnvironment());
        history.redo();
        String redone = JsonFormat.write(history.getEnvironment());

        // Assert
        assertThat(afterCheck).isEqualTo(before);
        assertThat(after).isNotEqualTo(before);
        assertThat(undone).isEqualTo(before);
        assertThat(redone).isEqualTo(after);
        assertThat(JsonFormat.readEnvironment(after)).isEqualTo(history.getEnvironment());
        assertThat(JsonFormat.write(JsonFormat.readEnvironment(after))).isEqualTo(after);
        assertThat(checked.added()).isEqualTo(result.added());
        assertThat(checked.updated()).isEqualTo(result.updated());
        assertThat(checked.removed()).isEqualTo(result.removed());
        assertThat(result.revision()).isEqualTo(revision + 1);
        assertThat(history.getRevision()).isEqualTo(revision + 3);
    }

    @ParameterizedTest
    @MethodSource("listCommands")
    void given_aCommand_when_written_then_isReadAgain(String command)
    {
        Command read = Fixtures.command(command);

        assertThat(JsonFormat.readCommand(JsonFormat.write(read))).isEqualTo(read);
    }

    @Test
    void given_everyCommand_when_allAreUndone_then_isTheFirstEnvironment()
    {
        // 1. Arrange
        EnvironmentHistory history = Fixtures.furnished();
        String before = JsonFormat.write(history.getEnvironment());
        List<String> commands = Arrays.asList(
            COMMANDS.get(1), COMMANDS.get(3), COMMANDS.get(5), COMMANDS.get(10), COMMANDS.get(28), COMMANDS.get(12));

        // Action
        commands.forEach(command -> history.execute(Fixtures.command(command)));
        commands.forEach(command -> history.undo());

        // Assert
        assertThat(JsonFormat.write(history.getEnvironment())).isEqualTo(before);
    }
}
