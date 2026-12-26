#include "java/lang/IllegalArgumentException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/network/mcp/McpSchemaValidator.h"
#include "vsdk/toolkit/io/network/mcp/McpToolRegistry.h"

McpToolRegistry::McpToolRegistry()
{
}

McpToolRegistry::~McpToolRegistry()
{
    for ( long i = 0; i < tools.size(); i++ ) {
        delete tools.get(i);
    }
}

void
McpToolRegistry::add(McpTool *tool)
{
    if ( tool == nullptr ) {
        throw java::IllegalArgumentException("There is no tool");
    }
    if ( find(tool->getName()) != nullptr ) {
        const java::String name = tool->getName();
        delete tool;
        throw java::IllegalArgumentException("Two tools have the name " + name);
    }
    tools.add(tool);
}

long
McpToolRegistry::size() const
{
    return tools.size();
}

McpTool *
McpToolRegistry::get(long index) const
{
    return tools.get(index);
}

McpTool *
McpToolRegistry::find(const java::String &name) const
{
    for ( long i = 0; i < tools.size(); i++ ) {
        if ( tools.get(i)->getName().equals(name) ) {
            return tools.get(i);
        }
    }
    return nullptr;
}

java::String
McpToolRegistry::validate(const McpTool &tool, const jackson::databind::JsonNode &arguments)
{
    return McpSchemaValidator::validate(tool.getInputSchema(), arguments, "arguments");
}
