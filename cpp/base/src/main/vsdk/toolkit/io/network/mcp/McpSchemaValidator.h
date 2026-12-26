#ifndef __MCP_SCHEMA_VALIDATOR__
#define __MCP_SCHEMA_VALIDATOR__

#include "java/lang/String.h"
#include "jackson/databind/JsonNode.h"

/**
Checks JSON values against the simple part of JSON Schema that the tools use:
`type` (a name or a list of them), `properties`, `required`,
`additionalProperties` (true or false), `items`, `enum`, `minimum` and
`maximum`; `title`, `description` and `default` are only information.

An object schema with `properties` is closed: a property that it does not
name is rejected, unless `additionalProperties` is true. `complete` writes
that rule in the schema, so that the agents know it.
*/
class McpSchemaValidator {
private:
    static java::String checkType(const jackson::databind::JsonNode &schema,
        const jackson::databind::JsonNode &value, const java::String &path);
    static java::String checkEnum(const jackson::databind::JsonNode &schema,
        const jackson::databind::JsonNode &value, const java::String &path);
    static java::String checkRange(const jackson::databind::JsonNode &schema,
        const jackson::databind::JsonNode &value, const java::String &path);
    static java::String checkObject(const jackson::databind::JsonNode &schema,
        const jackson::databind::JsonNode &value, const java::String &path);
    static java::String checkArray(const jackson::databind::JsonNode &schema,
        const jackson::databind::JsonNode &value, const java::String &path);
    static bool isOfType(const jackson::databind::JsonNode &value, const java::String &typeName);

public:
    /**
    @param path name of the value for the messages, as "arguments"
    @return what is wrong, as "arguments.x must be a number", or an empty
    text if the value follows the schema
    */
    static java::String validate(const jackson::databind::JsonNode &schema,
        const jackson::databind::JsonNode &value, const java::String &path);

    /**
    @return what a schema has out of the supported part, or an empty text
    */
    static java::String findProblem(const jackson::databind::JsonNode &schema, const java::String &path);

    /**
    @param schema a schema without problems
    @return the schema with `additionalProperties` in its closed objects
    */
    static jackson::databind::JsonNode complete(const jackson::databind::JsonNode &schema);
};

#endif
