package interiors.mcp;

import com.fasterxml.jackson.databind.node.JsonNodeFactory;
import com.fasterxml.jackson.databind.node.ObjectNode;
import interiors.access.Visitor;
import interiors.io.JsonFormat;
import java.util.function.BiFunction;

/**
Something that an agent can ask for.

@param isReader whether it changes nothing
@param isRemover whether it takes something away. An `undo` gives it back
@param work does it, with the arguments that came
*/
record Tool(String name, String description, ObjectNode schema, boolean isReader, boolean isRemover,
    BiFunction<Visitor, ObjectNode, ToolAnswer> work)
{
    /** @param type a record with the arguments; what it does not have is an error */
    static <T extends Record> Tool of(
        String name, Class<T> type, boolean isReader, BiFunction<Visitor, T, ToolAnswer> work)
    {
        ToolText text = ToolTexts.get(name);
        return new Tool(name, text.description(), ToolSchema.of(type, text), isReader, false,
            (visitor, arguments) -> work.apply(visitor, JsonFormat.read(arguments.toString(), type)));
    }

    ObjectNode describe()
    {
        ObjectNode node = JsonNodeFactory.instance.objectNode();
        node.put("name", name);
        node.put("description", description);
        node.set("inputSchema", schema);
        node.putObject("annotations").put("readOnlyHint", isReader).put("destructiveHint", isRemover)
            .put("openWorldHint", false);
        return node;
    }
}
