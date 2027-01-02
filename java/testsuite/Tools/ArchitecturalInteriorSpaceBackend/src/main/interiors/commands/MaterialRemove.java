package interiors.commands;

import interiors.model.Element;
import interiors.model.Environment;
import interiors.model.Furniture;
import interiors.model.Paint;
import interiors.model.SurfacedElement;
import interiors.rules.InvalidCommandException;
import interiors.rules.MaterialRules;
import interiors.rules.Rule;

public record MaterialRemove(String id) implements Command
{
    @Override
    public void apply(EnvironmentEditor editor)
    {
        Environment now = editor.current();
        MaterialRules.checkMaterial(now, id, "The command");
        String[] users = now.elements().stream()
            .filter(element -> isUsedBy(now, element)).map(Element::id).toArray(String[]::new);
        if ( users.length > 0 || now.defaultMaterials().containsValue(id) ) {
            throw new InvalidCommandException(Rule.MATERIAL_IN_USE, id + " is in use by " +
                (users.length > 0 ? String.join(", ", users) : "the defaults"), users);
        }
        editor.setSettings(now.withMaterials(
            now.materials().stream().filter(material -> !material.id().equals(id)).toList(),
            now.defaultMaterials()));
    }

    private boolean isUsedBy(Environment environment, Element element)
    {
        return element instanceof Paint paint && id.equals(paint.material()) ||
            element instanceof SurfacedElement surfaced && surfaced.materials().containsValue(id) ||
            element instanceof Furniture piece && piece.listSurfaces().stream()
                .anyMatch(surface -> id.equals(environment.materialOf(piece, surface)));
    }
}
