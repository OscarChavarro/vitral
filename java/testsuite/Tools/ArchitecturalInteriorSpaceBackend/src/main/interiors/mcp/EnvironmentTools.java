package interiors.mcp;

import interiors.access.Visitor;
import interiors.model.Element;
import interiors.model.Environment;
import interiors.rules.InvalidCommandException;
import interiors.rules.Rule;
import interiors.shape.BuildingReport;
import interiors.store.DerivedFile;
import interiors.store.EnvironmentState;
import interiors.store.MeshState;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;

/** Which environments there are, and how they are */
final class EnvironmentTools
{
    private record Nothing()
    {
    }

    private record Name(String environment)
    {
    }

    /** @param kind the first part of the ids, as `room` */
    private record Selection(String environment, List<String> elements, String kind)
    {
    }

    private record Item(String name, String modified, List<DerivedFile> files)
    {
    }

    private EnvironmentTools()
    {
    }

    static List<Tool> listTools()
    {
        return List.of(
            Tool.of("environment_list", Nothing.class, true, (visitor, arguments) -> ToolAnswer.of(
                visitor.workspace().list().stream().map(entry ->
                    new Item(entry.name(), entry.modified(), visitor.files().list(entry.name()))).toList())),
            Tool.of("environment_create", Name.class, false, (visitor, arguments) ->
                ToolAnswer.of(Map.of("revision", visitor.create(arguments.environment()).revision()))),
            Tool.of("environment_describe", Selection.class, true, EnvironmentTools::describe),
            Tool.of("environment_validate", Name.class, true, EnvironmentTools::validate));
    }

    private static ToolAnswer describe(Visitor visitor, Selection selection)
    {
        EnvironmentState state = visitor.workspace().getState(selection.environment());
        Environment environment = state.environment();
        Map<String, Object> answer = new LinkedHashMap<>();
        answer.put("revision", state.revision());
        answer.put("canUndo", state.canUndo());
        answer.put("canRedo", state.canRedo());
        if ( selection.elements() == null && selection.kind() == null ) {
            answer.put("environment", environment);
            return ToolAnswer.of(answer);
        }
        if ( selection.elements() != null ) {
            for ( String id : selection.elements() ) {
                if ( environment.find(id).isEmpty() ) {
                    throw new InvalidCommandException(Rule.UNKNOWN_ELEMENT, "There is no element " + id, id);
                }
            }
        }
        answer.put("elements", environment.elements().stream()
            .filter(element -> isSelected(element, selection)).toList());
        return ToolAnswer.of(answer);
    }

    private static boolean isSelected(Element element, Selection selection)
    {
        return (selection.elements() == null || selection.elements().contains(element.id())) &&
            (selection.kind() == null || element.id().startsWith(selection.kind() + "-"));
    }

    private static ToolAnswer validate(Visitor visitor, Name name)
    {
        // The rules are always kept, as no other environment is saved. What can fail is its solid
        MeshState mesh;
        try {
            mesh = visitor.meshes().waitForEnd(name.environment());
        }
        catch ( InterruptedException e ) {
            return ToolAnswer.ofProblem("notReady", "The solid is not ready; ask again", List.of(), null);
        }
        EnvironmentState state = visitor.workspace().getState(name.environment());
        if ( mesh.failure() != null && mesh.failure().revision() == state.revision() ) {
            return ToolAnswer.ofProblem(
                "meshFailure", mesh.failure().message(), mesh.failure().elements(), state.revision());
        }
        Map<String, Object> answer = new LinkedHashMap<>();
        answer.put("revision", state.revision());
        answer.put("report", BuildingReport.of(state.environment()));
        answer.put("files", visitor.files().list(name.environment()));
        return ToolAnswer.of(answer);
    }
}
