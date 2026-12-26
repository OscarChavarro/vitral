#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/network/mcp/McpDispatcher.h"
#include "vsdk/toolkit/io/network/mcp/McpProtocol.h"

using jackson::databind::JsonNode;

namespace {

const char *const CAPABILITIES_KEY = "io.modelcontextprotocol/clientCapabilities";
const char *const SERVER_INFORMATION_KEY = "io.modelcontextprotocol/serverInfo";

McpReply failure(const JsonNode &request, int code, const java::String &message, int httpStatus = 200)
{
    return McpReply::of(McpProtocol::errorMessage(request.path("id"), code, message), httpStatus);
}

/// A failure of a message whose identifier is not known
McpReply anonymousFailure(int code, const java::String &message)
{
    return McpReply::of(McpProtocol::errorMessage(JsonNode::missingNode(), code, message), 400);
}

/// The names come from outside: they are cut to a length for a message
java::String shortName(const java::String &name)
{
    return name.length() <= 64 ? name : name.substring(0, 64) + "...";
}

JsonNode toolsCapability()
{
    JsonNode capabilities = JsonNode::newObject();
    capabilities.put("tools", JsonNode::newObject());
    return capabilities;
}

/// The list of tools can not change, but another run of the application may
/// have other ones: the clients do not keep it
void addCacheHints(JsonNode &result)
{
    result.put("ttlMs", JsonNode::newIntegralNumber(0));
    result.put("cacheScope", JsonNode::newString("private"));
}

}

McpDispatcher::McpDispatcher(const McpToolRegistry &registry, const java::String &serverName,
    const java::String &serverVersion)
    : registry(registry), serverName(serverName), serverVersion(serverVersion), queueRef(nullptr)
{
}

void
McpDispatcher::setInstructions(const java::String &text)
{
    instructions = text;
}

void
McpDispatcher::setRequestQueue(McpRequestQueue *queueRef)
{
    this->queueRef = queueRef;
}

McpReply
McpDispatcher::dispatch(const java::String &text, McpSession &session) const
{
    return dispatch(McpProtocol::parse(text), session);
}

McpReply
McpDispatcher::dispatch(const JsonNode &message, McpSession &session) const
{
    if ( message.isMissingNode() ) {
        return anonymousFailure(McpProtocol::PARSE_ERROR, "The message is not JSON");
    }
    if ( message.isArray() ) {
        return dispatchBatch(message, session);
    }
    return dispatchOne(message, session, false);
}

McpReply
McpDispatcher::dispatchBatch(const JsonNode &messages, McpSession &session) const
{
    if ( !McpProtocol::hasBatches(session.getProtocolVersion()) ) {
        return anonymousFailure(McpProtocol::INVALID_REQUEST,
            "This revision of the protocol has no batches of messages");
    }
    if ( messages.size() == 0 ) {
        return anonymousFailure(McpProtocol::INVALID_REQUEST, "The batch is empty");
    }
    JsonNode answers = JsonNode::newArray();
    for ( long i = 0; i < messages.size(); i++ ) {
        const McpReply reply = dispatchOne(messages.path(i), session, true);
        if ( reply.hasMessage() ) {
            answers.add(reply.getMessage());
        }
    }
    return answers.size() == 0 ? McpReply::none() : McpReply::of(answers);
}

McpReply
McpDispatcher::dispatchOne(const JsonNode &message, McpSession &session, bool isInBatch) const
{
    if ( !message.isObject() || !message.path("jsonrpc").asText().equals("2.0") ) {
        return anonymousFailure(McpProtocol::INVALID_REQUEST, "The message is not JSON-RPC 2.0");
    }
    const JsonNode &id = message.path("id");
    const JsonNode &method = message.path("method");
    if ( method.isMissingNode() && !(message.path("result").isMissingNode() &&
         message.path("error").isMissingNode()) ) {
        // The answer to a request that this server did not make
        return McpReply::none();
    }
    if ( !id.isMissingNode() && !id.isString() && !id.isIntegralNumber() ) {
        return anonymousFailure(McpProtocol::INVALID_REQUEST, "The id is not a text or an integer");
    }
    if ( !method.isString() ) {
        return failure(message, McpProtocol::INVALID_REQUEST, "The method is not a text", 400);
    }
    if ( id.isMissingNode() ) {
        // The notifications of the clients (initialized, cancelled) need no
        // action: a call can not be stopped inside its transaction
        return McpReply::none();
    }
    const JsonNode &params = message.path("params");
    if ( !params.isMissingNode() && !params.isObject() ) {
        return failure(message, McpProtocol::INVALID_PARAMS, "The params are not an object");
    }
    if ( !McpProtocol::versionOf(message).isMissingNode() ||
         method.asText().equals("server/discover") ) {
        return dispatchStateless(message);
    }
    return dispatchInSession(message, session, isInBatch);
}

McpReply
McpDispatcher::dispatchStateless(const JsonNode &request) const
{
    const JsonNode &version = McpProtocol::versionOf(request);
    if ( !version.isString() ) {
        return failure(request, McpProtocol::INVALID_PARAMS,
            "The request has no protocol version in its _meta", 400);
    }
    if ( !version.asText().equals(McpProtocol::statelessVersion()) ) {
        return McpReply::of(McpProtocol::unsupportedVersionMessage(request.path("id"),
            shortName(version.asText())), 400);
    }
    if ( !request.path("params").path("_meta").path(CAPABILITIES_KEY).isObject() ) {
        return failure(request, McpProtocol::INVALID_PARAMS,
            "The request has no client capabilities in its _meta", 400);
    }
    const java::String method = request.path("method").asText();
    if ( method.equals("server/discover") ) {
        return discover(request);
    }
    if ( method.equals("tools/list") ) {
        return listTools(request, version.asText());
    }
    if ( method.equals("tools/call") ) {
        return callTool(request, version.asText());
    }
    return failure(request, McpProtocol::METHOD_NOT_FOUND, "Method not found: " + shortName(method), 404);
}

McpReply
McpDispatcher::dispatchInSession(const JsonNode &request, McpSession &session, bool isInBatch) const
{
    const java::String method = request.path("method").asText();
    if ( method.equals("initialize") ) {
        if ( isInBatch || session.isInitialized() ) {
            return failure(request, McpProtocol::INVALID_REQUEST, "The session is already initialized");
        }
        return initialize(request, session);
    }
    if ( method.equals("ping") ) {
        return success(request, JsonNode::newObject(), session.getProtocolVersion());
    }
    if ( !session.isInitialized() ) {
        return failure(request, McpProtocol::INVALID_REQUEST, "The session is not initialized");
    }
    if ( method.equals("tools/list") ) {
        return listTools(request, session.getProtocolVersion());
    }
    if ( method.equals("tools/call") ) {
        return callTool(request, session.getProtocolVersion());
    }
    return failure(request, McpProtocol::METHOD_NOT_FOUND, "Method not found: " + shortName(method));
}

McpReply
McpDispatcher::initialize(const JsonNode &request, McpSession &session) const
{
    const JsonNode &requested = request.path("params").path("protocolVersion");
    if ( !requested.isString() ) {
        return failure(request, McpProtocol::INVALID_PARAMS, "The protocolVersion is not a text");
    }
    session.setProtocolVersion(McpProtocol::isHandshakeVersion(requested.asText()) ?
        requested.asText() : McpProtocol::latestHandshakeVersion());

    JsonNode result = JsonNode::newObject();
    result.put("protocolVersion", JsonNode::newString(session.getProtocolVersion()));
    result.put("capabilities", toolsCapability());
    result.put("serverInfo", serverInformation());
    if ( !instructions.isEmpty() ) {
        result.put("instructions", JsonNode::newString(instructions));
    }
    return success(request, result, session.getProtocolVersion());
}

McpReply
McpDispatcher::discover(const JsonNode &request) const
{
    JsonNode versions = JsonNode::newArray();
    versions.add(JsonNode::newString(McpProtocol::statelessVersion()));
    JsonNode result = JsonNode::newObject();
    result.put("supportedVersions", versions);
    result.put("capabilities", toolsCapability());
    if ( !instructions.isEmpty() ) {
        result.put("instructions", JsonNode::newString(instructions));
    }
    addCacheHints(result);
    return success(request, result, McpProtocol::statelessVersion());
}

McpReply
McpDispatcher::listTools(const JsonNode &request, const java::String &version) const
{
    if ( !request.path("params").path("cursor").isMissingNode() ) {
        return failure(request, McpProtocol::INVALID_PARAMS, "The list of tools has only one page");
    }
    JsonNode tools = JsonNode::newArray();
    for ( long i = 0; i < registry.size(); i++ ) {
        /// BORROW: tool of `registry`; valid in this function; never deleted here.
        const McpTool *toolRef = registry.get(i);
        JsonNode tool = JsonNode::newObject();
        tool.put("name", JsonNode::newString(toolRef->getName()));
        tool.put("description", JsonNode::newString(toolRef->getDescription()));
        tool.put("inputSchema", toolRef->getInputSchema());
        if ( McpProtocol::hasToolAnnotations(version) ) {
            JsonNode annotations = JsonNode::newObject();
            annotations.put("readOnlyHint", JsonNode::newBoolean(toolRef->isReadOnly()));
            annotations.put("destructiveHint", JsonNode::newBoolean(toolRef->isDestructive()));
            tool.put("annotations", annotations);
        }
        tools.add(tool);
    }
    JsonNode result = JsonNode::newObject();
    result.put("tools", tools);
    if ( version.equals(McpProtocol::statelessVersion()) ) {
        addCacheHints(result);
    }
    return success(request, result, version);
}

McpReply
McpDispatcher::callTool(const JsonNode &request, const java::String &version) const
{
    const JsonNode &params = request.path("params");
    const JsonNode &name = params.path("name");
    if ( !name.isString() ) {
        return failure(request, McpProtocol::INVALID_PARAMS, "The name of the tool is not a text");
    }
    /// BORROW: tool of `registry`; valid in this function; never deleted here.
    McpTool *toolRef = registry.find(name.asText());
    if ( toolRef == nullptr ) {
        return failure(request, McpProtocol::INVALID_PARAMS, "Unknown tool: " + shortName(name.asText()));
    }
    const JsonNode arguments = params.get("arguments") == nullptr ?
        JsonNode::newObject() : params.path("arguments");
    if ( !arguments.isObject() ) {
        return failure(request, McpProtocol::INVALID_PARAMS, "The arguments are not an object");
    }

    McpToolResult outcome;
    const java::String problem = McpToolRegistry::validate(*toolRef, arguments);
    if ( !problem.isEmpty() ) {
        outcome = McpToolResult::error("Invalid arguments: " + problem);
    }
    else if ( queueRef != nullptr ) {
        outcome = queueRef->call(toolRef, arguments);
    }
    else {
        outcome = toolRef->callSafely(arguments);
    }

    JsonNode result = JsonNode::newObject();
    result.put("content", outcome.getContent());
    // Before the last revision it could only be an object
    if ( McpProtocol::hasStructuredContent(version) &&
         (outcome.getStructuredContent().isObject() ||
          (version.equals(McpProtocol::statelessVersion()) &&
           !outcome.getStructuredContent().isMissingNode())) ) {
        result.put("structuredContent", outcome.getStructuredContent());
    }
    result.put("isError", JsonNode::newBoolean(outcome.isError()));
    return success(request, result, version);
}

JsonNode
McpDispatcher::serverInformation() const
{
    JsonNode information = JsonNode::newObject();
    information.put("name", JsonNode::newString(serverName));
    information.put("version", JsonNode::newString(serverVersion));
    return information;
}

McpReply
McpDispatcher::success(const JsonNode &request, const JsonNode &result, const java::String &version) const
{
    JsonNode message = JsonNode::newObject();
    message.put("jsonrpc", JsonNode::newString("2.0"));
    message.put("id", request.path("id"));
    if ( version.equals(McpProtocol::statelessVersion()) ) {
        JsonNode complete = result;
        complete.put("resultType", JsonNode::newString("complete"));
        JsonNode meta = JsonNode::newObject();
        meta.put(SERVER_INFORMATION_KEY, serverInformation());
        complete.put("_meta", meta);
        message.put("result", complete);
    }
    else {
        message.put("result", result);
    }
    return McpReply::of(message);
}
