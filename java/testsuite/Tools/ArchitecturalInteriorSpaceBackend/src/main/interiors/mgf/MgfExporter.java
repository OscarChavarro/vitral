package interiors.mgf;

import interiors.model.Color;
import interiors.model.Element;
import interiors.model.Environment;
import interiors.model.Furniture;
import interiors.model.Light;
import interiors.model.LightKind;
import interiors.model.Material;
import interiors.model.Opening;
import interiors.model.Space;
import interiors.shape.BuildingSkin;
import interiors.shape.FurnitureShape;
import interiors.shape.LightFace;
import interiors.shape.PatchSizes;
import interiors.shape.ShellBuilder;
import interiors.shape.ShellException;
import interiors.shape.Slot;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.OutputStream;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.Set;
import java.util.TreeMap;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.skin.SolidSkin;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.skin.SolidSkinPatch;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.geometry.mgf.MgfWriter;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
Writes an environment as one file of MGF, for the calculation of its light: an object for each element, with its id as
its name. The outside of the building is not in the file, nor what the furniture hides, as no light of the rooms arrives there.
*/
public final class MgfExporter
{
    /** It changes when the same environment gives another file */
    public static final String VERSION = "2";

    private static final ColorRgb BLACK = new ColorRgb(0.0, 0.0, 0.0);
    /** Of the box of a ceiling panel or of a lamp. No material of the library has a colon */
    private static final String BODY = "light:body";
    private static final ColorRgb BODY_COLOR = new ColorRgb(0.8, 0.8, 0.8);
    private static final String EMISSION_SUFFIX = ":emission";
    private static final String MATERIAL_PREFIX = "material:";

    private final Environment environment;
    private final MgfWriter writer;
    private final BuildingSkin skin;
    private final Map<String, Light> daylights = new HashMap<>();
    /** The faces of each element, with the names of their materials */
    private final Map<String, List<Face>> faces = new HashMap<>();
    /** In the order of their names, so that the same environment gives the same file */
    private final Map<String, Surface> materials = new TreeMap<>();

    private record Face(String material, List<Vector3Dd> corners)
    {
    }

    private record Surface(ColorRgb reflectance, ColorRgb emittance)
    {
    }

    private MgfExporter(Environment environment, OutputStream output) throws IOException
    {
        this.environment = environment;
        writer = new MgfWriter(new FilePersistenceElement(output));
        skin = new BuildingSkin(environment, new ShellBuilder(true).build(environment), true);
        environment.list(Light.class).stream()
            .filter(light -> light.kind() == LightKind.DAYLIGHT && isBright(light))
            .forEach(light -> daylights.put(light.window(), light));
    }

    /**
    @param output receives the file; it is not closed
    @throws ShellException when there is nothing to write, or its solid cannot be made
    */
    public static MgfExport write(Environment environment, OutputStream output) throws IOException
    {
        if ( environment.list(Space.class).isEmpty() ) {
            throw new ShellException("There are no rooms nor corridors to export", List.of(), null);
        }
        // Whole in memory, so that a failure writes nothing
        ByteArrayOutputStream text = new ByteArrayOutputStream();
        MgfExport result = new MgfExporter(environment, text).write();
        text.writeTo(output);
        return result;
    }

    private static boolean isBright(Light light)
    {
        return !emittanceOf(light).isBlack();
    }

    private static ColorRgb emittanceOf(Light light)
    {
        return rgbOf(light.color()).multiply(light.emittance());
    }

    private static ColorRgb rgbOf(Color color)
    {
        return new ColorRgb(color.red(), color.green(), color.blue());
    }

    private MgfExport write() throws IOException
    {
        for ( SolidSkinPatch patch : skin.listVisualPatches(PatchSizes.DEFAULT) ) {
            addPatch(patch);
        }
        environment.list(Light.class).forEach(this::addLight);
        environment.list(Furniture.class).forEach(this::addFurniture);

        writer.writeComment("Interior of a building. Units are meters, and Z is up");
        for ( Map.Entry<String, Surface> material : materials.entrySet() ) {
            writer.defineMaterial(
                material.getKey(), material.getValue().reflectance(), material.getValue().emittance());
        }
        int faceCount = 0;
        for ( Element element : environment.elements() ) {
            List<Face> own = faces.getOrDefault(element.id(), List.of());
            if ( own.isEmpty() ) {
                continue;
            }
            writer.beginObject(element.id());
            for ( Face face : own ) {
                writer.writeFace(face.material(), face.corners());
            }
            writer.endObject();
            faceCount += own.size();
        }
        int lightCount = (int)environment.list(Light.class).stream().filter(MgfExporter::isBright).count();
        return new MgfExport(faceCount, materials.size(), lightCount);
    }

    private void addPatch(SolidSkinPatch patch)
    {
        if ( patch.getSlot() == SolidSkin.UNCLAIMED ) {
            throw new ShellException(
                "The surface at " + patch.getCorners().get(0) + " has no owner", List.of(), null);
        }
        Slot slot = skin.getSlots().slotOf(patch.getSlot());
        if ( slot.isOutside() ) {
            return;
        }
        Material material = skin.getSlots().materialOf(patch.getSlot());
        Light daylight = daylights.get(slot.element());
        if ( daylight != null && slot.surface().equals(Opening.INNER_LEAF) ) {
            addFace(slot.element(), daylight.id() + EMISSION_SUFFIX,
                new Surface(rgbOf(material.reflectance()), emittanceOf(daylight)), patch.getCorners());
        }
        else {
            addFace(slot.element(), MATERIAL_PREFIX + material.id(),
                new Surface(rgbOf(material.reflectance()), BLACK), patch.getCorners());
        }
    }

    private void addLight(Light light)
    {
        // Nobody sees what is against the ceiling
        Set<LightFace.Part> hidden = light.kind() == LightKind.CEILING_PANEL ? Set.of(LightFace.Part.TOP) : Set.of();
        for ( LightFace face : LightFace.listFaces(environment, light, PatchSizes.DEFAULT.largestSize()) ) {
            if ( hidden.contains(face.part()) ) {
                continue;
            }
            if ( face.part() == LightFace.Part.EMISSION && isBright(light) ) {
                addFace(light.id(), light.id() + EMISSION_SUFFIX,
                    new Surface(BLACK, emittanceOf(light)), face.corners());
            }
            else {
                addFace(light.id(), BODY, new Surface(BODY_COLOR, BLACK), face.corners());
            }
        }
    }

    private void addFurniture(Furniture piece)
    {
        for ( FurnitureShape.Face face : FurnitureShape.listFaces(piece, PatchSizes.DEFAULT) ) {
            Material material = skin.getSlots().materialOf(
                skin.getSlots().numberOf(new Slot(piece.id(), face.slot())));
            addFace(piece.id(), MATERIAL_PREFIX + material.id(),
                new Surface(rgbOf(material.reflectance()), BLACK), face.corners());
        }
    }

    private void addFace(String element, String material, Surface surface, List<Vector3Dd> corners)
    {
        materials.put(material, surface);
        faces.computeIfAbsent(element, key -> new ArrayList<>())
            .add(new Face(material, corners.stream().map(BuildingSkin::rounded).toList()));
    }
}
