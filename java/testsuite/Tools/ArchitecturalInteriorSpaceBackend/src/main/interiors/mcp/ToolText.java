package interiors.mcp;

import java.util.LinkedHashMap;
import java.util.LinkedHashSet;
import java.util.Map;
import java.util.Set;

/**
What an agent reads of a tool. The types are not here: they are the ones of its class.

@param fields what each argument is
@param needed the ones that must be given; the numbers and the other values that cannot be null always are
*/
record ToolText(String description, Map<String, String> fields, Set<String> needed)
{
    static ToolText of(String description)
    {
        return new ToolText(description, new LinkedHashMap<>(), new LinkedHashSet<>());
    }

    ToolText field(String name, String text)
    {
        fields.put(name, text);
        return this;
    }

    ToolText needs(String name, String text)
    {
        needed.add(name);
        return field(name, text);
    }
}
