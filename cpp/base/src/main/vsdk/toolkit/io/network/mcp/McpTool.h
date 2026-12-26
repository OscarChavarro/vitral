#ifndef __MCP_TOOL__
#define __MCP_TOOL__

#include "java/lang/String.h"
#include "jackson/databind/JsonNode.h"
#include "vsdk/toolkit/io/network/mcp/McpToolResult.h"

/**
An operation of the application that an agent can call. The application
extends it, one class for each tool, and gives it to a `McpToolRegistry`.

The hints tell the client what to expect: a read-only tool changes nothing,
and a destructive one may lose data. They do not enforce anything.
*/
class McpTool {
private:
    java::String name;
    java::String description;
    jackson::databind::JsonNode inputSchema;
    bool readOnly;
    bool destructive;

    void setInputSchema(const jackson::databind::JsonNode &schema);

    McpTool(const McpTool &);
    McpTool &operator=(const McpTool &);

protected:
    /**
    @param name 1 to 128 letters, digits, '_', '-' and '.'
    @param inputSchemaText JSON Schema of the arguments, an object (see
    `McpSchemaValidator` for the supported part); empty for no arguments
    @throws IllegalArgumentException when the name or the schema are wrong
    */
    McpTool(const java::String &name, const java::String &description,
        const java::String &inputSchemaText, bool readOnly, bool destructive);

    /**
    As the other one, with the schema as a tree.
    */
    McpTool(const java::String &name, const java::String &description,
        const jackson::databind::JsonNode &inputSchema, bool readOnly, bool destructive);

public:
    virtual ~McpTool();

    /**
    Runs the tool. It is one transaction: it is applied completely or the
    model does not change.
    @param arguments an object that follows the input schema
    @return the result; `McpToolResult::error` for a failure that the agent
    can read. A `java::Throwable` is given to the agent as an error with its
    message.
    */
    virtual McpToolResult call(const jackson::databind::JsonNode &arguments) = 0;

    /**
    As `call`, with the exceptions turned into error results.
    */
    McpToolResult callSafely(const jackson::databind::JsonNode &arguments);

    const java::String &getName() const { return name; }
    const java::String &getDescription() const { return description; }
    const jackson::databind::JsonNode &getInputSchema() const { return inputSchema; }
    bool isReadOnly() const { return readOnly; }
    bool isDestructive() const { return destructive; }
};

#endif
