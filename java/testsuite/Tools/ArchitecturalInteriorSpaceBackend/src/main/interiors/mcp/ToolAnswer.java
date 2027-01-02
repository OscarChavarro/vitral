package interiors.mcp;

import com.fasterxml.jackson.databind.node.ArrayNode;
import com.fasterxml.jackson.databind.node.JsonNodeFactory;
import com.fasterxml.jackson.databind.node.ObjectNode;
import interiors.access.Problem;
import interiors.io.JsonFormat;
import java.util.Base64;
import java.util.List;
import java.util.Map;
import java.util.TreeMap;

/**
What a tool says.

@param text JSON in one line
@param image a PNG file, or null
@param isError whether it was not done
*/
record ToolAnswer(String text, byte[] image, boolean isError)
{
    static ToolAnswer of(Object value)
    {
        return new ToolAnswer(JsonFormat.writeLine(value), null, false);
    }

    /** @param value what has to be read with the image */
    static ToolAnswer ofImage(Object value, byte[] png)
    {
        return new ToolAnswer(JsonFormat.writeLine(value), png, false);
    }

    static ToolAnswer ofProblem(Problem problem)
    {
        return ofProblem(problem.code(), problem.message(), problem.elements(), problem.revision());
    }

    /** @param revision the last one, or null when it was not needed to know it */
    static ToolAnswer ofProblem(String problem, String message, List<String> elements, Long revision)
    {
        Map<String, Object> body = new TreeMap<>(Map.of("problem", problem, "message", message));
        if ( !elements.isEmpty() ) {
            body.put("elements", elements);
        }
        if ( revision != null ) {
            body.put("revision", revision);
        }
        return new ToolAnswer(JsonFormat.writeLine(body), null, true);
    }

    ObjectNode toResult()
    {
        ObjectNode result = JsonNodeFactory.instance.objectNode();
        ArrayNode content = result.putArray("content");
        content.addObject().put("type", "text").put("text", text);
        if ( image != null ) {
            content.addObject().put("type", "image").put("mimeType", "image/png")
                .put("data", Base64.getEncoder().encodeToString(image));
        }
        result.put("isError", isError);
        return result;
    }
}
