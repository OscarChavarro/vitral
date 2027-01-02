package interiors.mcp;

import com.fasterxml.jackson.annotation.JsonSubTypes;
import com.fasterxml.jackson.databind.JsonNode;
import com.fasterxml.jackson.databind.node.ObjectNode;
import interiors.access.Visitor;
import interiors.commands.Command;
import interiors.commands.CommandResult;
import interiors.io.JsonFormat;
import interiors.rules.InvalidCommandException;
import interiors.rules.Rule;
import interiors.store.EnvironmentChange;
import interiors.store.MeshFailure;
import interiors.store.MeshState;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.Set;

/**
One tool for each command of the model, with its name and its arguments, and two more: the environment, and the
revision that the agent has seen.

The answer waits until the solid of the building is made, so a command that the solids cannot follow is an error of
its tool.
*/
final class CommandTools
{
    private static final String ENVIRONMENT = "environment";
    private static final String REVISION = "revision";
    private static final Set<String> REMOVERS =
        Set.of("element_remove", "corner_remove", "material_remove", "microphone_set_ungroup");

    /** The arguments of `undo` and `redo` */
    private record Step(String environment, long revision)
    {
    }

    private CommandTools()
    {
    }

    static List<String> listNames()
    {
        return Arrays.stream(Command.class.getAnnotation(JsonSubTypes.class).value())
            .map(JsonSubTypes.Type::name).toList();
    }

    static List<Tool> listTools()
    {
        List<Tool> tools = new ArrayList<>();
        for ( JsonSubTypes.Type type : Command.class.getAnnotation(JsonSubTypes.class).value() ) {
            tools.add(toolOf(type.name(), type.value().asSubclass(Record.class)));
        }
        tools.add(Tool.of("undo", Step.class, false, (visitor, step) -> {
            visitor.checkEditor();
            return answerOf(visitor, visitor.workspace().undo(step.environment(), step.revision()));
        }));
        tools.add(Tool.of("redo", Step.class, false, (visitor, step) -> {
            visitor.checkEditor();
            return answerOf(visitor, visitor.workspace().redo(step.environment(), step.revision()));
        }));
        return tools;
    }

    private static Tool toolOf(String name, Class<? extends Record> type)
    {
        ToolText text = ToolTexts.get(name);
        ObjectNode schema = ToolSchema.of(type, text);
        // First what every command has
        ObjectNode step = ToolSchema.of(Step.class, ToolTexts.get("undo"));
        ObjectNode properties = (ObjectNode)step.get("properties");
        properties.setAll((ObjectNode)schema.get("properties"));
        schema.withArray("required").forEach(each -> step.withArray("required").add(each));
        return new Tool(name, text.description(), step, false, REMOVERS.contains(name),
            (visitor, arguments) -> execute(visitor, name, arguments));
    }

    private static ToolAnswer execute(Visitor visitor, String name, ObjectNode arguments)
    {
        visitor.checkEditor();
        ObjectNode command = arguments.deepCopy();
        JsonNode environment = command.remove(ENVIRONMENT);
        JsonNode revision = command.remove(REVISION);
        if ( environment == null || !environment.isTextual() || revision == null || !revision.isIntegralNumber() ) {
            throw new InvalidCommandException(Rule.MALFORMED,
                "A command needs the name of its environment, and the last revision that you have seen");
        }
        command.put("command", name);
        return answerOf(visitor, visitor.workspace().execute(
            environment.asText(), revision.asLong(), JsonFormat.readCommand(command.toString())));
    }

    private static ToolAnswer answerOf(Visitor visitor, EnvironmentChange change)
    {
        CommandResult result = change.result();
        MeshState mesh;
        try {
            mesh = visitor.meshes().waitForEnd(change.name());
        }
        catch ( InterruptedException e ) {
            return ToolAnswer.ofProblem("notReady", "The command was done, and its solid is not ready: " +
                "environment_validate tells whether it can be made", List.of(), result.revision());
        }
        MeshFailure failure = mesh.failure();
        if ( failure != null && failure.revision() == result.revision() ) {
            return ToolAnswer.ofProblem("meshFailure", failure.message() +
                (failure.isUndone() ? ". The command was undone" : ". The environment was already so"),
                failure.elements(), visitor.workspace().getState(change.name()).revision());
        }
        Map<String, Object> answer = new LinkedHashMap<>();
        answer.put(REVISION, result.revision());
        put(answer, "added", result.added());
        put(answer, "updated", result.updated());
        put(answer, "removed", result.removed());
        if ( result.settings() ) {
            answer.put("settings", true);
        }
        put(answer, "notices", result.notices());
        return ToolAnswer.of(answer);
    }

    private static void put(Map<String, Object> answer, String name, List<String> values)
    {
        if ( !values.isEmpty() ) {
            answer.put(name, values);
        }
    }
}
