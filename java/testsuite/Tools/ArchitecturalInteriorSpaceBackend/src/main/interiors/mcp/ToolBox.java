package interiors.mcp;

import com.fasterxml.jackson.databind.JsonNode;
import com.fasterxml.jackson.databind.node.JsonNodeFactory;
import com.fasterxml.jackson.databind.node.ObjectNode;
import interiors.access.Problem;
import interiors.access.Visitor;
import java.io.PrintWriter;
import java.io.StringWriter;
import java.util.Collection;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.stream.Stream;
import vsdk.toolkit.common.logging.Logger;

/** All the tools, always in the same order */
final class ToolBox
{
    private final Map<String, Tool> tools = new LinkedHashMap<>();

    ToolBox()
    {
        Stream.of(EnvironmentTools.listTools(), CommandTools.listTools(), ContentTools.listTools(),
            LightTools.listTools(), BspTools.listTools(), ViewTools.listTools()).flatMap(List::stream)
            .forEach(tool -> tools.put(tool.name(), tool));
    }

    Collection<Tool> list()
    {
        return tools.values();
    }

    /** @param arguments null for none */
    ToolAnswer call(Visitor visitor, String name, JsonNode arguments)
    {
        Tool tool = tools.get(name);
        if ( tool == null ) {
            throw new McpProblem(200, McpProblem.INVALID_PARAMS, "There is no tool " + name);
        }
        if ( arguments != null && !arguments.isObject() ) {
            throw new McpProblem(200, McpProblem.INVALID_PARAMS, "The arguments of a tool are an object");
        }
        try {
            return tool.work().apply(visitor,
                arguments == null ? JsonNodeFactory.instance.objectNode() : (ObjectNode)arguments);
        }
        catch ( RuntimeException e ) {
            Problem problem = Problem.of(e);
            if ( problem.status() == Problem.INTERNAL ) {
                StringWriter text = new StringWriter();
                e.printStackTrace(new PrintWriter(text));
                Logger.reportMessage(this, Logger.ERROR, "call", text.toString());
            }
            return ToolAnswer.ofProblem(problem);
        }
    }
}
