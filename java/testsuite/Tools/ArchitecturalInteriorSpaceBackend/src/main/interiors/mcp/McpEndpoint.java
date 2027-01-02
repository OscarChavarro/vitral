package interiors.mcp;

import com.fasterxml.jackson.databind.JsonNode;
import com.fasterxml.jackson.databind.node.JsonNodeFactory;
import com.fasterxml.jackson.databind.node.ObjectNode;
import interiors.access.Visitor;
import interiors.io.JsonFormat;
import interiors.rules.InvalidCommandException;
import java.nio.charset.StandardCharsets;
import java.util.Base64;
import java.util.List;
import java.util.function.UnaryOperator;

/**
The Model Context Protocol, by its transport Streamable HTTP: the same tools for every agent, and nothing kept between
two requests.

In the version 2026-07-28 each request says its version and repeats its method in the headers. The earlier ones begin
with `initialize`; a session is optional in them, and there is none here.
*/
public final class McpEndpoint
{
    static final String MODERN = "2026-07-28";
    /** From the newest one */
    private static final List<String> LEGACY = List.of("2025-11-25", "2025-06-18", "2025-03-26");

    private static final String VERSION_KEY = "io.modelcontextprotocol/protocolVersion";
    private static final String CAPABILITIES_KEY = "io.modelcontextprotocol/clientCapabilities";
    private static final String SERVER_KEY = "io.modelcontextprotocol/serverInfo";
    private static final String VERSION_HEADER = "MCP-Protocol-Version";
    private static final String BASE64_START = "=?base64?";
    private static final String BASE64_END = "?=";
    private static final int CACHE_MILLISECONDS = 300_000;

    private final ToolBox tools = new ToolBox();

    /** @param headers gives the value of a header, or null */
    public McpAnswer answer(Visitor visitor, UnaryOperator<String> headers, String body)
    {
        JsonNode id = null;
        try {
            JsonNode message = parse(body);
            id = message.get("id");
            String method = message.path("method").asText();
            if ( id == null ) {
                return new McpAnswer(202, null);
            }
            if ( !id.isTextual() && !id.isIntegralNumber() ) {
                id = null;
                throw new McpProblem(400, McpProblem.INVALID_REQUEST, "The id is a text or an integer");
            }
            JsonNode params = message.path("params");
            boolean isModern = isModern(headers, params);
            if ( isModern ) {
                checkModern(headers, method, params);
            }
            ObjectNode result = resultOf(visitor, method, params, isModern);
            if ( isModern ) {
                result.put("resultType", "complete");
                result.putObject("_meta").set(SERVER_KEY, serverInfo());
            }
            return new McpAnswer(200, envelope(id).set("result", result).toString());
        }
        catch ( McpProblem e ) {
            ObjectNode error = JsonNodeFactory.instance.objectNode();
            error.put("code", e.getCode());
            error.put("message", e.getMessage());
            if ( e.getData() != null ) {
                error.set("data", e.getData());
            }
            return new McpAnswer(e.getStatus(), envelope(id).set("error", error).toString());
        }
    }

    private static JsonNode parse(String body)
    {
        JsonNode message;
        try {
            message = JsonFormat.readTree(body);
        }
        catch ( InvalidCommandException e ) {
            throw new McpProblem(400, McpProblem.PARSE_ERROR, e.getMessage());
        }
        if ( !message.isObject() || !"2.0".equals(message.path("jsonrpc").asText()) ||
             !message.path("method").isTextual() ) {
            throw new McpProblem(400, McpProblem.INVALID_REQUEST, "The body is one request of JSON-RPC 2.0");
        }
        return message;
    }

    private static boolean isModern(UnaryOperator<String> headers, JsonNode params)
    {
        String version = headers.apply(VERSION_HEADER);
        return params.path("_meta").has(VERSION_KEY) || version != null && !LEGACY.contains(version);
    }

    private static void checkModern(UnaryOperator<String> headers, String method, JsonNode params)
    {
        JsonNode meta = params.path("_meta");
        String version = meta.path(VERSION_KEY).asText(null);
        String header = headers.apply(VERSION_HEADER);
        if ( version == null && MODERN.equals(header) ) {
            throw new McpProblem(400, McpProblem.INVALID_PARAMS, "The request has no " + VERSION_KEY);
        }
        if ( version != null ) {
            checkHeader(VERSION_HEADER, header, version);
        }
        if ( !MODERN.equals(version) ) {
            ObjectNode data = JsonNodeFactory.instance.objectNode();
            data.set("supported", versions());
            data.put("requested", version == null ? header : version);
            throw new McpProblem(400, McpProblem.UNSUPPORTED_VERSION, "Unsupported protocol version", data);
        }
        checkHeader("Mcp-Method", headers.apply("Mcp-Method"), method);
        if ( method.equals("tools/call") ) {
            checkHeader("Mcp-Name", decoded(headers.apply("Mcp-Name")), params.path("name").asText());
        }
        if ( !meta.path(CAPABILITIES_KEY).isObject() ) {
            throw new McpProblem(400, McpProblem.INVALID_PARAMS, "The request has no " + CAPABILITIES_KEY);
        }
    }

    private static void checkHeader(String name, String value, String expected)
    {
        if ( !expected.equals(value) ) {
            throw new McpProblem(400, McpProblem.HEADER_MISMATCH, "Header mismatch: " + name + " is " +
                (value == null ? "missing" : "'" + value + "'") + ", and the body has '" + expected + "'");
        }
    }

    /** @return the value of a header that can be in Base64, because it is not plain ASCII */
    private static String decoded(String value)
    {
        if ( value == null || !value.startsWith(BASE64_START) || !value.endsWith(BASE64_END) ||
             value.length() < BASE64_START.length() + BASE64_END.length() ) {
            return value;
        }
        try {
            return new String(Base64.getDecoder().decode(
                value.substring(BASE64_START.length(), value.length() - BASE64_END.length())), StandardCharsets.UTF_8);
        }
        catch ( IllegalArgumentException e ) {
            return value;
        }
    }

    private ObjectNode resultOf(Visitor visitor, String method, JsonNode params, boolean isModern)
    {
        ObjectNode result = JsonNodeFactory.instance.objectNode();
        if ( method.equals("tools/list") ) {
            tools.list().forEach(tool -> result.withArray("tools").add(tool.describe()));
        }
        else if ( method.equals("tools/call") ) {
            return tools.call(visitor, params.path("name").asText(), params.get("arguments")).toResult();
        }
        else if ( method.equals("server/discover") && isModern ) {
            result.set("supportedVersions", versions());
            result.putObject("capabilities").putObject("tools");
            result.put("instructions", ToolTexts.INSTRUCTIONS);
        }
        else if ( method.equals("initialize") && !isModern ) {
            String version = params.path("protocolVersion").asText();
            result.put("protocolVersion", LEGACY.contains(version) ? version : LEGACY.get(0));
            result.putObject("capabilities").putObject("tools");
            result.set("serverInfo", serverInfo());
            result.put("instructions", ToolTexts.INSTRUCTIONS);
        }
        else if ( !method.equals("ping") || isModern ) {
            throw new McpProblem(
                isModern ? 404 : 200, McpProblem.METHOD_NOT_FOUND, "There is no method " + method);
        }
        if ( isModern ) {
            result.put("ttlMs", CACHE_MILLISECONDS);
            result.put("cacheScope", "private");
        }
        return result;
    }

    private static JsonNode versions()
    {
        return JsonNodeFactory.instance.arrayNode().add(MODERN).addAll(
            LEGACY.stream().map(JsonNodeFactory.instance::textNode).toList());
    }

    private static ObjectNode serverInfo()
    {
        return JsonNodeFactory.instance.objectNode()
            .put("name", "ArchitecturalInteriorSpaceBackend").put("version", "1.0.0");
    }

    private static ObjectNode envelope(JsonNode id)
    {
        ObjectNode message = JsonNodeFactory.instance.objectNode().put("jsonrpc", "2.0");
        message.set("id", id);
        return message;
    }
}
