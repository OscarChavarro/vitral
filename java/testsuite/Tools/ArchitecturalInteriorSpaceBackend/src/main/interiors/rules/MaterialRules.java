package interiors.rules;

import interiors.model.Color;
import interiors.model.Environment;
import interiors.model.Furniture;
import interiors.model.Material;
import interiors.model.Paint;
import interiors.model.SurfaceKind;
import interiors.model.SurfacedElement;
import java.util.HashSet;
import java.util.Set;

/** The library of materials, and who uses it */
public final class MaterialRules
{
    private MaterialRules()
    {
    }

    static void check(Environment environment)
    {
        Set<String> ids = new HashSet<>();
        for ( Material material : environment.materials() ) {
            String id = material.id();
            if ( id == null || !id.matches("[a-z0-9][a-z0-9-]{0,99}") ) {
                throw new InvalidCommandException(Rule.MALFORMED,
                    "The id of a material has small letters, digits and hyphens, and it is " + id);
            }
            if ( !ids.add(id) ) {
                throw new InvalidCommandException(Rule.DUPLICATED_ID, "Two materials are " + id, id);
            }
            EnvironmentRules.checkName(material.name(), id);
            EnvironmentRules.checkName(material.acoustic(), "The acoustic material of " + id);
            checkColor(material.reflectance(), Range.REFLECTANCE, "The reflectance of " + id, id);
        }
        for ( SurfaceKind kind : SurfaceKind.values() ) {
            checkMaterial(environment, environment.defaultMaterials().get(kind), "The default of " + kind);
        }
        for ( SurfacedElement element : environment.list(SurfacedElement.class) ) {
            element.materials().forEach((surface, material) -> {
                checkSurface(element, surface);
                checkMaterial(environment, material, element.id(), element.id());
            });
        }
        for ( Furniture piece : environment.list(Furniture.class) ) {
            piece.listSurfaces().forEach(surface -> checkMaterial(
                environment, environment.materialOf(piece, surface), piece.id(), piece.id()));
        }
        for ( Paint paint : environment.list(Paint.class) ) {
            checkMaterial(environment, paint.material(), paint.id(), paint.id());
        }
    }

    public static void checkMaterial(
        Environment environment, String material, String user, String... elements)
    {
        if ( material == null || !environment.hasMaterial(material) ) {
            throw new InvalidCommandException(Rule.UNKNOWN_MATERIAL,
                user + " has the material " + material + ", which is not in the library", elements);
        }
    }

    /** @param surface name of a surface or of a group of them */
    public static void checkSurface(SurfacedElement element, String surface)
    {
        if ( surface == null || element.findSurface(surface).isEmpty() && !element.hasGroup(surface) ) {
            throw new InvalidCommandException(Rule.UNKNOWN_SURFACE,
                element.id() + " has no surface " + surface, element.id());
        }
    }

    static void checkColor(Color color, Range range, String label, String element)
    {
        EnvironmentRules.checkPresent(color, "color", element);
        range.check(color.red(), label, element);
        range.check(color.green(), label, element);
        range.check(color.blue(), label, element);
    }
}
