package interiors.mcp;

import interiors.access.Visitor;
import interiors.acoustics.AcousticSettings;
import interiors.acoustics.DividedSpace;
import interiors.model.Element;
import interiors.model.Environment;
import interiors.model.Microphone;
import interiors.model.Position;
import interiors.model.SoundSource;
import interiors.rules.InvalidCommandException;
import interiors.rules.Rule;
import interiors.store.DerivedFiles;
import java.util.List;
import java.util.Map;
import java.util.stream.Stream;

/** The space divided in cells, for the sound */
final class BspTools
{
    private record Division(String environment, Boolean walls, Boolean furniture)
    {
    }

    private record Question(String environment, Integer leaf, Position point)
    {
    }

    private BspTools()
    {
    }

    static List<Tool> listTools()
    {
        return List.of(
            Tool.of("bsp_build", Division.class, false, (visitor, arguments) -> {
                Visitor.MadeBsp made = visitor.makeBsp(arguments.environment(),
                    AcousticSettings.of(arguments.walls(), arguments.furniture()));
                return ToolAnswer.of(Map.of(
                    "file", made.file(), "content", made.content(), "milliseconds", made.milliseconds()));
            }),
            Tool.of("bsp_describe", Question.class, true, BspTools::describe));
    }

    private static ToolAnswer describe(Visitor visitor, Question question)
    {
        Environment environment = visitor.workspace().getState(question.environment()).environment();
        DerivedFiles.Content content = visitor.files().find(question.environment(), DerivedFiles.BSP).orElseThrow(
            () -> new InvalidCommandException(Rule.UNKNOWN_ELEMENT,
                question.environment() + " is not divided yet: bsp_build does it"));
        DividedSpace space = DividedSpace.read(content.bytes());
        if ( question.leaf() != null && question.point() != null ) {
            throw new InvalidCommandException(Rule.MALFORMED, "Ask for a leaf or for a point, not for both");
        }
        if ( question.leaf() != null || question.point() != null ) {
            int leaf = question.leaf() != null ? question.leaf() : space.findLeaf(question.point());
            if ( leaf < 0 || leaf >= space.getLeafCount() ) {
                throw new InvalidCommandException(Rule.OUT_OF_RANGE,
                    "The cells go from 0 to " + (space.getLeafCount() - 1));
            }
            return ToolAnswer.of(Map.of("file", content.state(), "cell", space.describe(leaf)));
        }
        List<Map<String, Object>> places = Stream.concat(
            environment.list(SoundSource.class).stream().map(source -> placeOf(space, source, source.position())),
            environment.list(Microphone.class).stream().map(each -> placeOf(space, each, each.position()))).toList();
        return ToolAnswer.of(Map.of("file", content.state(), "settings", space.getSettings(),
            "content", space.getCounts(), "places", places));
    }

    private static Map<String, Object> placeOf(DividedSpace space, Element element, Position position)
    {
        int leaf = space.findLeaf(position);
        return Map.of("element", element.id(), "leaf", leaf, "kind", space.getKind(leaf));
    }
}
