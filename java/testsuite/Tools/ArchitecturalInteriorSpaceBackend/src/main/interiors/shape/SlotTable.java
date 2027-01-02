package interiors.shape;

import interiors.model.Environment;
import interiors.model.Material;
import interiors.model.Paint;
import interiors.model.SurfaceKind;
import interiors.model.SurfacedElement;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

/** The slots of an environment as numbers, which is how the skin knows them, and their materials */
public final class SlotTable
{
    /** Name of the surface of a paint, which has only one */
    static final String PAINT = "paint";

    private final List<Slot> slots = new ArrayList<>();
    private final List<Material> materials = new ArrayList<>();
    private final Map<Slot, Integer> numbers = new HashMap<>();

    public SlotTable(Environment environment)
    {
        add(environment, Slot.OUTSIDE, environment.defaultMaterials().get(SurfaceKind.OUTSIDE));
        for ( SurfacedElement element : environment.list(SurfacedElement.class) ) {
            element.listSurfaces().forEach(surface -> add(environment,
                new Slot(element.id(), surface.name()), environment.materialOf(element, surface)));
        }
        for ( Paint paint : environment.list(Paint.class) ) {
            add(environment, new Slot(paint.id(), PAINT), paint.material());
        }
    }

    private void add(Environment environment, Slot slot, String materialId)
    {
        numbers.put(slot, slots.size());
        slots.add(slot);
        materials.add(environment.materials().stream()
            .filter(material -> material.id().equals(materialId)).findFirst().orElseThrow());
    }

    public int numberOf(Slot slot)
    {
        return numbers.get(slot);
    }

    public Slot slotOf(int number)
    {
        return slots.get(number);
    }

    public Material materialOf(int number)
    {
        return materials.get(number);
    }

    /** @return for each slot, a number shared by the ones that sound the same; the outside has its own one */
    public int[] groupByAcoustic()
    {
        List<String> names = new ArrayList<>();
        int[] groups = new int[slots.size()];
        for ( int i = 0; i < groups.length; i++ ) {
            // No acoustic material has an empty name
            String name = slots.get(i).isOutside() ? "" : materials.get(i).acoustic();
            if ( !names.contains(name) ) {
                names.add(name);
            }
            groups[i] = names.indexOf(name);
        }
        return groups;
    }

    /** @return the number that `groupByAcoustic` gives to the outside */
    public int outsideGroup()
    {
        return 0;
    }
}
