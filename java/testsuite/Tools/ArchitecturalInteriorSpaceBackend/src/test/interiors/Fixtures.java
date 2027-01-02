package interiors;

import interiors.commands.Command;
import interiors.commands.CommandResult;
import interiors.commands.EnvironmentHistory;
import interiors.io.JsonFormat;
import interiors.model.Environment;
import java.io.IOException;
import java.io.UncheckedIOException;
import java.nio.file.Files;
import java.nio.file.Path;

/** Environments for the tests. Their commands are JSON with single quotes */
final class Fixtures
{
    private static final Path FOLDER = Path.of("etc", "fixtures");

    private Fixtures()
    {
    }

    static Command command(String text)
    {
        return JsonFormat.readCommand(text.replace('\'', '"'));
    }

    static CommandResult execute(EnvironmentHistory history, String text)
    {
        return history.execute(command(text));
    }

    static EnvironmentHistory empty()
    {
        return new EnvironmentHistory(Environment.empty("Test"), 0);
    }

    static String file(String name)
    {
        try {
            return Files.readString(FOLDER.resolve(name));
        }
        catch ( IOException e ) {
            throw new UncheckedIOException(e);
        }
    }

    /** Two rooms with a door, and something of each kind */
    static EnvironmentHistory furnished()
    {
        EnvironmentHistory history = empty();
        history.execute(JsonFormat.readCommand(file("rooms.commands.json")));
        for ( String command : new String[] {
            "{'command':'opening_add','kind':'window','host':'room-2','surface':'wall-2','distance':2}",
            "{'command':'light_add','kind':'daylight','window':'opening-4'}",
            "{'command':'furniture_add','kind':'desk','position':{'x':3,'y':2,'z':0},'yaw':90}",
            "{'command':'surface_paint','element':'room-1','surface':'wall-1','material':'light-wood'," +
                "'polygon':[{'distance':0,'height':0},{'distance':4,'height':0}," +
                "{'distance':4,'height':1},{'distance':0,'height':1}]}",
            "{'command':'partition_add','start':{'x':6,'y':0},'end':{'x':6,'y':2}}",
            "{'command':'source_add','position':{'x':2,'y':2,'z':1.5},'sound':'steps/wood.wav'}",
            "{'command':'microphone_add','position':{'x':5,'y':3,'z':1.6}}",
            "{'command':'microphone_set_add'}",
            "{'command':'head_add','position':{'x':8,'y':3,'z':1.6}}",
            "{'command':'surface_set_material','element':'room-1','surface':'floor','material':'light-wood'}",
            "{'command':'material_add','id':'brick','name':'Brick'," +
                "'reflectance':{'red':0.5,'green':0.2,'blue':0.1},'acoustic':'brick'}"} ) {
            execute(history, command);
        }
        return history;
    }
}
