package interiors.commands;

import interiors.model.Element;
import interiors.model.Environment;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;

/**
What a command changed.

@param revision of the environment after it
@param added ids of the new elements
@param settings whether something changed that is not an element, as the materials
@param notices what the user should know, as a door that leads to the outside
*/
public record CommandResult(
    long revision,
    List<String> added,
    List<String> updated,
    List<String> removed,
    boolean settings,
    List<String> notices)
{
    static CommandResult between(Environment before, Environment after, long revision, List<String> notices)
    {
        Map<String, Element> old = mapElements(before);
        Map<String, Element> now = mapElements(after);
        return new CommandResult(revision,
            now.keySet().stream().filter(id -> !old.containsKey(id)).toList(),
            now.keySet().stream().filter(id -> old.containsKey(id) && !old.get(id).equals(now.get(id))).toList(),
            old.keySet().stream().filter(id -> !now.containsKey(id)).toList(),
            !before.withContent(0, List.of(), List.of()).equals(after.withContent(0, List.of(), List.of())) ||
                !before.joins().equals(after.joins()),
            notices);
    }

    private static Map<String, Element> mapElements(Environment environment)
    {
        Map<String, Element> elements = new LinkedHashMap<>();
        environment.elements().forEach(element -> elements.put(element.id(), element));
        return elements;
    }
}
