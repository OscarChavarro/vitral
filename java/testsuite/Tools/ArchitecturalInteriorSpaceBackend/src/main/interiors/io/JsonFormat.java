package interiors.io;

import com.fasterxml.jackson.annotation.JsonInclude;
import com.fasterxml.jackson.core.JsonParser;
import com.fasterxml.jackson.core.JsonProcessingException;
import com.fasterxml.jackson.databind.DeserializationFeature;
import com.fasterxml.jackson.databind.JsonMappingException;
import com.fasterxml.jackson.databind.JsonNode;
import com.fasterxml.jackson.databind.MapperFeature;
import com.fasterxml.jackson.databind.ObjectMapper;
import com.fasterxml.jackson.databind.SerializationFeature;
import com.fasterxml.jackson.databind.json.JsonMapper;
import com.fasterxml.jackson.databind.node.ObjectNode;
import interiors.commands.Command;
import interiors.model.Element;
import interiors.model.Environment;
import interiors.rules.EnvironmentRules;
import interiors.rules.InvalidCommandException;
import interiors.rules.Rule;
import java.util.Map;
import java.util.stream.Collectors;

/** How environments and commands are written in JSON. What is not expected is an error, and is not ignored */
public final class JsonFormat
{
    private static final ObjectMapper MAPPER = JsonMapper.builder()
        .enable(DeserializationFeature.FAIL_ON_NULL_FOR_PRIMITIVES, DeserializationFeature.FAIL_ON_TRAILING_TOKENS)
        .enable(DeserializationFeature.FAIL_ON_NUMBERS_FOR_ENUMS, DeserializationFeature.FAIL_ON_READING_DUP_TREE_KEY)
        .enable(JsonParser.Feature.STRICT_DUPLICATE_DETECTION)
        .disable(DeserializationFeature.ACCEPT_FLOAT_AS_INT)
        .disable(MapperFeature.ALLOW_COERCION_OF_SCALARS)
        .enable(SerializationFeature.INDENT_OUTPUT)
        .serializationInclusion(JsonInclude.Include.NON_NULL)
        .build();

    private JsonFormat()
    {
    }

    /** @throws InvalidCommandException when it is not an environment, or breaks a rule */
    public static Environment readEnvironment(String json)
    {
        Environment environment = read(json, Environment.class);
        EnvironmentRules.check(environment);
        return environment;
    }

    public static Command readCommand(String json)
    {
        return read(json, Command.class);
    }

    public static String write(Object value)
    {
        try {
            return MAPPER.writeValueAsString(value) + "\n";
        }
        catch ( JsonProcessingException e ) {
            throw new IllegalStateException(e);
        }
    }

    /** @return the value without changes of line */
    public static String writeLine(Object value)
    {
        try {
            return MAPPER.writer().without(SerializationFeature.INDENT_OUTPUT).writeValueAsString(value);
        }
        catch ( JsonProcessingException e ) {
            throw new IllegalStateException(e);
        }
    }

    /** @throws InvalidCommandException when the text is not JSON */
    public static JsonNode readTree(String json)
    {
        return read(json, JsonNode.class);
    }

    public static JsonNode toTree(Object value)
    {
        return MAPPER.valueToTree(value);
    }

    /** @return the name that a constant has in JSON */
    public static String nameOf(Enum<?> constant)
    {
        return MAPPER.convertValue(constant, String.class);
    }

    /** @return the same element with other values for some properties */
    public static Element withProperties(Element element, Map<String, JsonNode> properties)
    {
        try {
            ObjectNode node = (ObjectNode)MAPPER.readTree(MAPPER.writeValueAsString(element));
            node.setAll(properties);
            return MAPPER.treeToValue(node, Element.class);
        }
        catch ( JsonProcessingException e ) {
            throw malformed(e, element.id());
        }
    }

    /** @throws InvalidCommandException when the text does not have the form of the class */
    public static <T> T read(String json, Class<T> type)
    {
        T value;
        try {
            value = MAPPER.readValue(json, type);
        }
        catch ( JsonProcessingException e ) {
            throw malformed(e);
        }
        if ( value == null ) {
            throw new InvalidCommandException(Rule.MALFORMED, "The text has nothing");
        }
        return value;
    }

    private static InvalidCommandException malformed(JsonProcessingException cause, String... elements)
    {
        String place = cause instanceof JsonMappingException mapping ? mapping.getPath().stream()
            .map(step -> step.getFieldName() != null ? step.getFieldName() : String.valueOf(step.getIndex()))
            .collect(Collectors.joining("/")) : "";
        String problem = cause.getCause() instanceof NullPointerException ?
            "a value is missing" : cause.getOriginalMessage();
        return new InvalidCommandException(
            Rule.MALFORMED, (place.isEmpty() ? "" : "In " + place + ": ") + problem, elements);
    }
}
