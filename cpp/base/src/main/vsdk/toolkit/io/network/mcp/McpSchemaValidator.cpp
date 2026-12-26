#include <cmath>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/json/JsonWriter.h"
#include "vsdk/toolkit/io/network/mcp/McpSchemaValidator.h"

using jackson::databind::JsonNode;

namespace {

/// BORROW: `namesRef`: valid during the call; never deleted here.
bool isOneOf(const java::String &text, const char *const *namesRef)
{
    for ( int i = 0; namesRef[i] != nullptr; i++ ) {
        if ( text.equals(namesRef[i]) ) {
            return true;
        }
    }
    return false;
}

java::String elementPath(const java::String &path, long index)
{
    return path + "[" + java::String::valueOf(index) + "]";
}

/// The names of the schema come from the application; the ones of a value,
/// from outside: they are cut to a length that a message can have
java::String shortName(const java::String &name)
{
    return name.length() <= 64 ? name : name.substring(0, 64) + "...";
}

/// As JSON Schema, 1 and 1.0 are the same number
bool areEqual(const JsonNode &a, const JsonNode &b)
{
    if ( a.isNumber() && b.isNumber() ) {
        return !(a.asDouble() < b.asDouble()) && !(a.asDouble() > b.asDouble());
    }
    return a.type() == b.type() && JsonWriter::toString(a).equals(JsonWriter::toString(b));
}

}

bool
McpSchemaValidator::isOfType(const JsonNode &value, const java::String &typeName)
{
    if ( typeName.equals("object") ) {
        return value.isObject();
    }
    if ( typeName.equals("array") ) {
        return value.isArray();
    }
    if ( typeName.equals("string") ) {
        return value.isString();
    }
    if ( typeName.equals("boolean") ) {
        return value.isBoolean();
    }
    if ( typeName.equals("null") ) {
        return value.isNull();
    }
    // A number that does not fit in a double was read as infinite
    if ( !value.isNumber() || !std::isfinite(value.asDouble()) ) {
        return false;
    }
    return typeName.equals("number") || value.isIntegralNumber() ||
        std::fabs(value.asDouble() - std::floor(value.asDouble())) <= 0.0;
}

java::String
McpSchemaValidator::validate(const JsonNode &schema, const JsonNode &value, const java::String &path)
{
    java::String problem = checkType(schema, value, path);
    if ( problem.isEmpty() ) {
        problem = checkEnum(schema, value, path);
    }
    if ( problem.isEmpty() && value.isNumber() ) {
        problem = checkRange(schema, value, path);
    }
    if ( problem.isEmpty() && value.isObject() ) {
        problem = checkObject(schema, value, path);
    }
    if ( problem.isEmpty() && value.isArray() ) {
        problem = checkArray(schema, value, path);
    }
    return problem;
}

java::String
McpSchemaValidator::checkType(const JsonNode &schema, const JsonNode &value, const java::String &path)
{
    const JsonNode &type = schema.path("type");
    if ( type.isString() ) {
        return isOfType(value, type.asText()) ? "" : path + " must be of type " + type.asText();
    }
    if ( !type.isArray() ) {
        return "";
    }
    java::String names;
    for ( long i = 0; i < type.size(); i++ ) {
        if ( isOfType(value, type.path(i).asText()) ) {
            return "";
        }
        names += (i > 0 ? java::String(" or ") : java::String("")) + type.path(i).asText();
    }
    return path + " must be of type " + names;
}

java::String
McpSchemaValidator::checkEnum(const JsonNode &schema, const JsonNode &value, const java::String &path)
{
    const JsonNode &allowed = schema.path("enum");
    if ( !allowed.isArray() ) {
        return "";
    }
    for ( long i = 0; i < allowed.size(); i++ ) {
        if ( areEqual(allowed.path(i), value) ) {
            return "";
        }
    }
    return path + " must be one of " + JsonWriter::toString(allowed);
}

java::String
McpSchemaValidator::checkRange(const JsonNode &schema, const JsonNode &value, const java::String &path)
{
    const JsonNode &minimum = schema.path("minimum");
    if ( minimum.isNumber() && value.asDouble() < minimum.asDouble() ) {
        return path + " must be at least " + JsonWriter::toString(minimum);
    }
    const JsonNode &maximum = schema.path("maximum");
    if ( maximum.isNumber() && value.asDouble() > maximum.asDouble() ) {
        return path + " must be at most " + JsonWriter::toString(maximum);
    }
    return "";
}

java::String
McpSchemaValidator::checkObject(const JsonNode &schema, const JsonNode &value, const java::String &path)
{
    const JsonNode &required = schema.path("required");
    for ( long i = 0; i < required.size(); i++ ) {
        if ( value.get(required.path(i).asText()) == nullptr ) {
            return path + "." + required.path(i).asText() + " is required";
        }
    }
    const JsonNode &properties = schema.path("properties");
    const bool isOpen = schema.path("additionalProperties").asBoolean(!properties.isObject());
    java::Iterator<java::String> names = value.fieldNames();
    while ( names.hasNext() ) {
        const java::String name = names.next();
        /// BORROW: child of `properties`; valid in this function; never deleted here.
        const JsonNode *propertyRef = properties.get(name);
        if ( propertyRef == nullptr ) {
            if ( !isOpen ) {
                return path + "." + shortName(name) + " is not a known property";
            }
            continue;
        }
        const java::String problem = validate(*propertyRef, value.path(name), path + "." + name);
        if ( !problem.isEmpty() ) {
            return problem;
        }
    }
    return "";
}

java::String
McpSchemaValidator::checkArray(const JsonNode &schema, const JsonNode &value, const java::String &path)
{
    const JsonNode &items = schema.path("items");
    if ( !items.isObject() ) {
        return "";
    }
    for ( long i = 0; i < value.size(); i++ ) {
        const java::String problem = validate(items, value.path(i), elementPath(path, i));
        if ( !problem.isEmpty() ) {
            return problem;
        }
    }
    return "";
}

java::String
McpSchemaValidator::findProblem(const JsonNode &schema, const java::String &path)
{
    static const char *const KEYWORDS[] = {"type", "properties", "required", "additionalProperties",
        "items", "enum", "minimum", "maximum", "title", "description", "default", nullptr};
    static const char *const TYPES[] = {"object", "array", "string", "number", "integer", "boolean",
        "null", nullptr};

    if ( !schema.isObject() ) {
        return path + " is not an object";
    }
    java::Iterator<java::String> names = schema.fieldNames();
    while ( names.hasNext() ) {
        const java::String name = names.next();
        if ( !isOneOf(name, KEYWORDS) ) {
            return path + "." + name + " is not a supported keyword";
        }
    }

    const JsonNode &type = schema.path("type");
    for ( long i = 0; i < type.size(); i++ ) {
        if ( !isOneOf(type.path(i).asText(), TYPES) ) {
            return path + ".type has an unknown type";
        }
    }
    if ( !type.isMissingNode() && !(type.isArray() && type.size() > 0) &&
         !(type.isString() && isOneOf(type.asText(), TYPES)) ) {
        return path + ".type is not a type";
    }
    if ( !schema.path("enum").isMissingNode() && !schema.path("enum").isArray() ) {
        return path + ".enum is not an array";
    }
    if ( !schema.path("additionalProperties").isMissingNode() &&
         !schema.path("additionalProperties").isBoolean() ) {
        return path + ".additionalProperties is not true or false";
    }
    static const char *const LIMITS[] = {"minimum", "maximum"};
    for ( int i = 0; i < 2; i++ ) {
        const JsonNode &limit = schema.path(LIMITS[i]);
        if ( !limit.isMissingNode() && !limit.isNumber() ) {
            return path + "." + LIMITS[i] + " is not a number";
        }
    }

    const JsonNode &properties = schema.path("properties");
    if ( !properties.isMissingNode() && !properties.isObject() ) {
        return path + ".properties is not an object";
    }
    java::Iterator<java::String> propertyNames = properties.fieldNames();
    while ( propertyNames.hasNext() ) {
        const java::String name = propertyNames.next();
        const java::String problem = findProblem(properties.path(name), path + "." + name);
        if ( !problem.isEmpty() ) {
            return problem;
        }
    }
    const JsonNode &required = schema.path("required");
    if ( !required.isMissingNode() && !required.isArray() ) {
        return path + ".required is not an array";
    }
    for ( long i = 0; i < required.size(); i++ ) {
        if ( !required.path(i).isString() || properties.get(required.path(i).asText()) == nullptr ) {
            return path + ".required names a property that is not in properties";
        }
    }
    const JsonNode &items = schema.path("items");
    return items.isMissingNode() ? java::String("") : findProblem(items, path + "[]");
}

JsonNode
McpSchemaValidator::complete(const JsonNode &schema)
{
    JsonNode result = JsonNode::newObject();
    java::Iterator<java::String> names = schema.fieldNames();
    while ( names.hasNext() ) {
        const java::String name = names.next();
        if ( name.equals("items") ) {
            result.put(name, complete(schema.path(name)));
        }
        else if ( name.equals("properties") ) {
            JsonNode properties = JsonNode::newObject();
            java::Iterator<java::String> propertyNames = schema.path(name).fieldNames();
            while ( propertyNames.hasNext() ) {
                const java::String propertyName = propertyNames.next();
                properties.put(propertyName, complete(schema.path(name).path(propertyName)));
            }
            result.put(name, properties);
        }
        else {
            result.put(name, schema.path(name));
        }
    }
    if ( schema.path("properties").isObject() &&
         schema.path("additionalProperties").isMissingNode() ) {
        result.put("additionalProperties", JsonNode::newBoolean(false));
    }
    return result;
}
