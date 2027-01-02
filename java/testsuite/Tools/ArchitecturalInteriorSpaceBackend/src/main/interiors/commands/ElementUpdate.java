package interiors.commands;

import com.fasterxml.jackson.databind.JsonNode;
import interiors.io.JsonFormat;
import interiors.model.Corridor;
import interiors.model.Element;
import interiors.model.Furniture;
import interiors.model.Light;
import interiors.model.Microphone;
import interiors.model.MicrophoneSet;
import interiors.model.Opening;
import interiors.model.Paint;
import interiors.model.Partition;
import interiors.model.Room;
import interiors.model.SoundSource;
import interiors.model.Space;
import interiors.rules.InvalidCommandException;
import interiors.rules.Rule;
import java.util.Collections;
import java.util.LinkedHashMap;
import java.util.Map;
import java.util.Set;
import java.util.TreeSet;

/**
Changes some properties of an element, with the names and the form that they have in the file.
 */
public record ElementUpdate(String element, Map<String, JsonNode> properties) implements Command
{
    private static final Map<Class<? extends Element>, Set<String>> EDITABLE = Map.of(
        Room.class, Set.of("name", "height"),
        Corridor.class, Set.of("name", "height", "width"),
        Partition.class, Set.of("name", "start", "end", "thickness", "height"),
        Opening.class, Set.of("name", "kind", "distance", "width", "height", "sill", "open"),
        Paint.class, Set.of("name", "polygon", "material"),
        Furniture.class, Set.of("name", "position", "yaw", "parameters", "acoustic"),
        Light.class, Set.of("name", "position", "yaw", "sizeX", "sizeY", "color", "emittance"),
        SoundSource.class, Set.of("name", "position", "orientation", "sound"),
        Microphone.class, Set.of("name", "position", "orientation"),
        MicrophoneSet.class, Set.of("name", "members"));

    public ElementUpdate
    {
        properties = Collections.unmodifiableMap(new LinkedHashMap<>(properties));
    }

    @Override
    public void apply(EnvironmentEditor editor)
    {
        Element before = editor.get(element);
        Set<String> editable = EDITABLE.get(before.getClass());
        for ( String property : properties.keySet() ) {
            if ( !editable.contains(property) ) {
                throw new InvalidCommandException(Rule.MALFORMED, element + " has no property " + property +
                    " to change; it has " + new TreeSet<>(editable), element);
            }
        }
        if ( before instanceof MicrophoneSet set && set.head() != null && properties.containsKey("members") ) {
            throw new InvalidCommandException(Rule.WRONG_KIND, "The ears of " + element + " do not change", element);
        }
        Element after = JsonFormat.withProperties(before, properties);
        if ( before instanceof Space space ) {
            editor.reshape(space, (Space)after);
        }
        else if ( before instanceof Furniture piece && properties.containsKey("parameters") ) {
            editor.put(FurniturePlacement.resized(editor.current(), piece, (Furniture)after));
        }
        else if ( after instanceof Furniture piece ) {
            editor.put(FurniturePlacement.placed(editor.current(), piece, false));
        }
        else {
            editor.put(after);
        }
    }
}
