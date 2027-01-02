package interiors.mcp;

import com.fasterxml.jackson.databind.JsonNode;
import com.fasterxml.jackson.databind.node.JsonNodeFactory;
import com.fasterxml.jackson.databind.node.ObjectNode;
import interiors.commands.Command;
import interiors.io.JsonFormat;
import java.lang.reflect.ParameterizedType;
import java.lang.reflect.RecordComponent;
import java.lang.reflect.Type;
import java.util.List;
import java.util.Map;
import java.util.Set;

/** The JSON schema of the arguments of a tool, made from the record that receives them, so both are always the same */
final class ToolSchema
{
    private static final Set<Class<?>> NUMBERS = Set.of(double.class, Double.class);
    private static final Set<Class<?>> INTEGERS = Set.of(int.class, Integer.class, long.class, Long.class);
    private static final Set<Class<?>> BOOLEANS = Set.of(boolean.class, Boolean.class);

    private ToolSchema()
    {
    }

    static ObjectNode of(Class<? extends Record> type, ToolText text)
    {
        ObjectNode schema = objectOf(type);
        for ( RecordComponent component : type.getRecordComponents() ) {
            String name = component.getName();
            String description = text.fields().get(name);
            if ( description == null ) {
                throw new IllegalStateException("Nothing says what " + name + " of " + type.getSimpleName() + " is");
            }
            ((ObjectNode)schema.get("properties").get(name)).put("description", description);
            if ( text.needed().contains(name) && !component.getType().isPrimitive() ) {
                schema.withArray("required").add(name);
            }
        }
        return schema;
    }

    /** @return the schema of a record, where only what cannot be null is required */
    private static ObjectNode objectOf(Class<?> type)
    {
        ObjectNode schema = JsonNodeFactory.instance.objectNode().put("type", "object");
        ObjectNode properties = schema.putObject("properties");
        for ( RecordComponent component : type.getRecordComponents() ) {
            properties.set(component.getName(), valueOf(component.getGenericType()));
            if ( component.getType().isPrimitive() ) {
                schema.withArray("required").add(component.getName());
            }
        }
        return schema.put("additionalProperties", false);
    }

    private static ObjectNode valueOf(Type type)
    {
        ObjectNode schema = JsonNodeFactory.instance.objectNode();
        if ( type instanceof ParameterizedType generic ) {
            Type[] parts = generic.getActualTypeArguments();
            if ( generic.getRawType() == List.class ) {
                schema.put("type", "array").set("items", valueOf(parts[0]));
                return schema;
            }
            if ( generic.getRawType() == Map.class ) {
                schema.put("type", "object");
                if ( parts[1] != JsonNode.class ) {
                    schema.set("additionalProperties", valueOf(parts[1]));
                }
                return schema;
            }
        }
        else if ( type == String.class ) {
            return schema.put("type", "string");
        }
        else if ( NUMBERS.contains(type) ) {
            return schema.put("type", "number");
        }
        else if ( INTEGERS.contains(type) ) {
            return schema.put("type", "integer");
        }
        else if ( BOOLEANS.contains(type) ) {
            return schema.put("type", "boolean");
        }
        else if ( type == Command.class ) {
            return commandSchema();
        }
        else if ( type instanceof Class<?> each && each.isEnum() ) {
            schema.put("type", "string");
            for ( Object constant : each.getEnumConstants() ) {
                schema.withArray("enum").add(JsonFormat.nameOf((Enum<?>)constant));
            }
            return schema;
        }
        else if ( type instanceof Class<?> each && each.isRecord() ) {
            return objectOf(each);
        }
        throw new IllegalStateException("There is no schema for " + type);
    }

    private static ObjectNode commandSchema()
    {
        ObjectNode schema = JsonNodeFactory.instance.objectNode().put("type", "object");
        ObjectNode name = schema.putObject("properties").putObject("command").put("type", "string");
        CommandTools.listNames().forEach(each -> name.withArray("enum").add(each));
        schema.withArray("required").add("command");
        return schema;
    }
}
