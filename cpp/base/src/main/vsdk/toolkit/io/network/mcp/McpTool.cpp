#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Throwable.h"
#include "java/util/ArrayList.txx"
#include "jackson/databind/ObjectMapper.h"
#include "vsdk/toolkit/io/network/mcp/McpSchemaValidator.h"
#include "vsdk/toolkit/io/network/mcp/McpTool.h"

using jackson::databind::JsonNode;

namespace {

bool isToolName(const java::String &name)
{
    if ( name.isEmpty() || name.length() > 128 ) {
        return false;
    }
    for ( int i = 0; i < name.length(); i++ ) {
        const char c = name.charAt(i);
        const bool isLetter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
        if ( !isLetter && !(c >= '0' && c <= '9') && c != '_' && c != '-' && c != '.' ) {
            return false;
        }
    }
    return true;
}

JsonNode readSchema(const java::String &text)
{
    if ( text.isEmpty() ) {
        JsonNode schema = JsonNode::newObject();
        schema.put("type", JsonNode::newString("object"));
        return schema;
    }
    jackson::databind::ObjectMapper mapper;
    const JsonNode schema = mapper.readTree(text);
    if ( !mapper.getReadProblem().isEmpty() ) {
        throw java::IllegalArgumentException("Schema of a tool: " + mapper.getReadProblem());
    }
    return schema;
}

}

McpTool::McpTool(const java::String &name, const java::String &description,
    const java::String &inputSchemaText, bool readOnly, bool destructive)
    : name(name), description(description), readOnly(readOnly), destructive(destructive)
{
    setInputSchema(readSchema(inputSchemaText));
}

McpTool::McpTool(const java::String &name, const java::String &description,
    const JsonNode &inputSchema, bool readOnly, bool destructive)
    : name(name), description(description), readOnly(readOnly), destructive(destructive)
{
    setInputSchema(inputSchema);
}

McpTool::~McpTool()
{
}

void
McpTool::setInputSchema(const JsonNode &schema)
{
    if ( !isToolName(name) ) {
        throw java::IllegalArgumentException("Wrong name of a tool: " + name);
    }
    const java::String problem = McpSchemaValidator::findProblem(schema, name);
    if ( !problem.isEmpty() ) {
        throw java::IllegalArgumentException("Schema of a tool: " + problem);
    }
    if ( !schema.path("type").asText().equals("object") ) {
        throw java::IllegalArgumentException("Schema of a tool: the arguments of " + name +
            " are not an object");
    }
    JsonNode withProperties = schema;
    if ( schema.get("properties") == nullptr ) {
        withProperties.put("properties", JsonNode::newObject());
    }
    inputSchema = McpSchemaValidator::complete(withProperties);
}

McpToolResult
McpTool::callSafely(const JsonNode &arguments)
{
    try {
        return call(arguments);
    }
    catch ( const java::Throwable &e ) {
        return McpToolResult::error(e.getMessage().isEmpty() ? java::String("The tool failed") : e.getMessage());
    }
    catch ( ... ) {
        return McpToolResult::error("The tool failed");
    }
}
