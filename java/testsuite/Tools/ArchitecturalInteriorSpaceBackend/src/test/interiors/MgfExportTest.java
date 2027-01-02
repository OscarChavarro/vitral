package interiors;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static org.assertj.core.api.Assertions.within;
import static org.junit.jupiter.api.Assumptions.assumeTrue;

import com.fasterxml.jackson.databind.JsonNode;
import interiors.acoustics.AcousticSettings;
import interiors.acoustics.BspExporter;
import interiors.commands.EnvironmentHistory;
import interiors.io.JsonFormat;
import interiors.mgf.MgfExport;
import interiors.mgf.MgfExporter;
import interiors.model.Color;
import interiors.model.Environment;
import interiors.model.Furniture;
import interiors.model.Light;
import interiors.model.Material;
import interiors.shape.BuildingSkin;
import interiors.shape.FurnitureShape;
import interiors.shape.LightFace;
import interiors.shape.PatchSizes;
import interiors.shape.ShellBuilder;
import interiors.shape.ShellException;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.Map;
import java.util.TreeMap;
import java.util.concurrent.TimeUnit;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.ValueSource;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.skin.SolidSkinPatch;
import vsdk.toolkit.environment.material.PhongMaterial;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.geometry.mgf.MgfError;
import vsdk.toolkit.io.geometry.mgf.MgfMaterialConverter;
import vsdk.toolkit.io.geometry.mgf.MgfMaterialDefinition;
import vsdk.toolkit.io.geometry.mgf.MgfReader;
import vsdk.toolkit.io.geometry.mgf.MgfReaderConfiguration;
import vsdk.toolkit.io.geometry.mgf.MgfSceneBuilder;
import vsdk.toolkit.io.geometry.mgf.MgfWarningReporter;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/** The MGF of an environment, as MgfReader and rpk read it */
class MgfExportTest
{
    /** The area of some polygons in each plane, by the side that they look to */
    private static final class PlaneAreas
    {
        private final List<Vector3Dd> normals = new ArrayList<>();
        private final List<Double> distances = new ArrayList<>();
        private final List<Double> areas = new ArrayList<>();

        private void add(List<Vector3Dd> corners)
        {
            Vector3Dd normal = normalOf(corners);
            add(normal.normalized(), corners.get(0).dotProduct(normal.normalized()), normal.length());
        }

        private void add(Vector3Dd normal, double distance, double area)
        {
            for ( int i = 0; i < areas.size(); i++ ) {
                if ( normals.get(i).subtract(normal).length() < 1.0e-3 &&
                     Math.abs(distances.get(i) - distance) < 1.0e-3 ) {
                    areas.set(i, areas.get(i) + area);
                    return;
                }
            }
            normals.add(normal);
            distances.add(distance);
            areas.add(area);
        }

        private void subtract(PlaneAreas others)
        {
            for ( int i = 0; i < others.areas.size(); i++ ) {
                add(others.normals.get(i), others.distances.get(i), -others.areas.get(i));
            }
        }
    }

    /** The scene that MgfReader gives */
    private static final class Scene implements MgfSceneBuilder
    {
        private final MgfMaterialConverter converter = new MgfMaterialConverter();
        private final List<PhongMaterial> materials = new ArrayList<>();
        private final List<String> names = new ArrayList<>();
        private final List<Vector3Dd> points = new ArrayList<>();
        private final List<String> warnings = new ArrayList<>();
        /** Of the faces of each material */
        private final Map<String, Double> areas = new TreeMap<>();
        private final PlaneAreas planes = new PlaneAreas();
        private final List<Vector3Dd> emissionNormals = new ArrayList<>();
        private int faces;
        private int objects;
        private int selected;

        @Override
        public int defineMaterial(MgfMaterialDefinition definition, MgfWarningReporter reporter)
        {
            materials.add(converter.convert(definition, warnings::add));
            names.add(definition.getName());
            assertThat(definition.isSided()).isTrue();
            return materials.size() - 1;
        }

        @Override
        public void selectMaterial(int handle)
        {
            selected = handle;
        }

        @Override
        public void beginSurface()
        {
        }

        @Override
        public boolean endSurface(String objectName)
        {
            return true;
        }

        @Override
        public boolean beginObject()
        {
            objects++;
            return true;
        }

        @Override
        public int endObject()
        {
            return OBJECT_CLOSED_WITH_GEOMETRY;
        }

        @Override
        public void beginScene()
        {
        }

        @Override
        public void endScene()
        {
        }

        @Override
        public int addVertex(Vector3Dd point, Vector3Dd normal)
        {
            points.add(point);
            return points.size() - 1;
        }

        @Override
        public void addBackVertex(int handle)
        {
            throw new AssertionError("The materials have one side");
        }

        @Override
        public void addFace(int count, int[] handles, boolean reversed, boolean withBackFace)
        {
            assertThat(reversed || withBackFace).isFalse();
            List<Vector3Dd> corners = new ArrayList<>();
            for ( int i = 0; i < count; i++ ) {
                corners.add(points.get(handles[i]));
            }
            Vector3Dd normal = normalOf(corners);
            planes.add(corners);
            areas.merge(names.get(selected), normal.length(), Double::sum);
            if ( materials.get(selected).getEmission() != null ) {
                emissionNormals.add(normal);
            }
            faces++;
        }

        private ColorRgb reflectanceOf(String material)
        {
            return materials.get(names.indexOf(material)).getReflection().getDiffuse();
        }

        private ColorRgb emittanceOf(String material)
        {
            return materials.get(names.indexOf(material)).getEmission().getDiffuse();
        }
    }

    /** @return the normal of a flat convex polygon, with its area as its length */
    private static Vector3Dd normalOf(List<Vector3Dd> corners)
    {
        Vector3Dd sum = new Vector3Dd(0.0, 0.0, 0.0);
        for ( int i = 1; i + 1 < corners.size(); i++ ) {
            sum = sum.add(corners.get(i).subtract(corners.get(0))
                .crossProduct(corners.get(i + 1).subtract(corners.get(0))));
        }
        return sum.multiply(0.5);
    }

    private static Scene read(byte[] text)
    {
        Scene scene = new Scene();
        int status = MgfReader.read(FilePersistenceElement.ofBytes(text), "scene.mgf", null,
            new MgfReaderConfiguration(), scene);
        assertThat(status).isEqualTo(MgfError.MGF_OK);
        return scene;
    }

    private static byte[] export(Environment environment) throws IOException
    {
        ByteArrayOutputStream text = new ByteArrayOutputStream();
        MgfExporter.write(environment, text);
        return text.toByteArray();
    }

    private static Environment fixture(String name)
    {
        return JsonFormat.readEnvironment(Fixtures.file(name + ".environment.json"));
    }

    private static void expectColor(ColorRgb color, Color expected, double scale)
    {
        assertThat(color.getR()).isCloseTo(expected.red() * scale, within(2.0e-6 * scale));
        assertThat(color.getG()).isCloseTo(expected.green() * scale, within(2.0e-6 * scale));
        assertThat(color.getB()).isCloseTo(expected.blue() * scale, within(2.0e-6 * scale));
    }

    @ParameterizedTest
    @ValueSource(strings = {"box", "rooms", "suite", "classroom", "office"})
    void given_aFixture_when_exported_then_mgfReaderGivesItsFacesAreasAndMaterials(String name) throws IOException
    {
        // 1. Arrange
        Environment environment = fixture(name);
        BuildingSkin skin = new BuildingSkin(environment, new ShellBuilder(true).build(environment), true);
        Map<String, Double> areas = new TreeMap<>();
        int faceCount = 0;
        for ( SolidSkinPatch patch : skin.listVisualPatches(PatchSizes.DEFAULT) ) {
            if ( !skin.getSlots().slotOf(patch.getSlot()).isOutside() ) {
                areas.merge("material:" + skin.getSlots().materialOf(patch.getSlot()).id(),
                    normalOf(patch.getCorners()).length(), Double::sum);
                faceCount++;
            }
        }
        for ( Furniture furniture : environment.list(Furniture.class) ) {
            for ( FurnitureShape.Face face : FurnitureShape.listFaces(furniture, PatchSizes.DEFAULT) ) {
                areas.merge("material:" + furniture.materials().getOrDefault(
                    face.slot(), furniture.usualMaterialOf(face.slot())),
                    normalOf(face.corners()).length(), Double::sum);
                faceCount++;
            }
        }
        for ( Light light : environment.list(Light.class) ) {
            areas.merge(light.id() + ":emission", light.sizeX() * light.sizeY(), Double::sum);
        }

        // Action
        ByteArrayOutputStream text = new ByteArrayOutputStream();
        MgfExport result = MgfExporter.write(environment, text);
        Scene scene = read(text.toByteArray());

        // Assert
        assertThat(scene.warnings).isEmpty();
        assertThat(scene.faces).isEqualTo(result.faces());
        assertThat(scene.materials).hasSize(result.materials());
        assertThat(result.lights()).isEqualTo(environment.list(Light.class).size());
        scene.areas.remove("light:body");
        assertThat(scene.areas.keySet()).isEqualTo(areas.keySet());
        areas.forEach((material, area) -> assertThat(scene.areas.get(material)).isCloseTo(area, within(1.0e-3)));
        if ( environment.list(Light.class).isEmpty() ) {
            assertThat(scene.faces).isEqualTo(faceCount);
        }
        for ( Material material : environment.materials() ) {
            if ( areas.containsKey("material:" + material.id()) ) {
                expectColor(scene.reflectanceOf("material:" + material.id()), material.reflectance(), 1.0);
            }
        }
        for ( Light light : environment.list(Light.class) ) {
            expectColor(scene.emittanceOf(light.id() + ":emission"), light.color(), light.emittance());
        }
        // The lamps give their light downwards
        assertThat(scene.emissionNormals).allMatch(normal -> normal.z() < 0.0);
        assertThat(new String(text.toByteArray(), StandardCharsets.US_ASCII).lines())
            .noneMatch(line -> line.startsWith("i "));
    }

    @ParameterizedTest
    @ValueSource(strings = {"box", "rooms", "suite", "classroom", "office"})
    void given_aShell_when_exportedAndDivided_then_bothFilesHaveTheSameAreaInEachPlane(String name) throws IOException
    {
        // 1. Arrange
        Environment complete = fixture(name);
        Environment shell = complete.withContent(1, complete.joins(), complete.elements().stream()
            .filter(element -> !(element instanceof Light || element instanceof Furniture)).toList());

        // Action
        PlaneAreas difference = read(export(shell)).planes;
        String divided = new String(
            BspExporter.make(shell, AcousticSettings.of(false, true)).file(), StandardCharsets.UTF_8);
        PlaneAreas polygons = new PlaneAreas();
        for ( JsonNode polygon : JsonFormat.read(divided, JsonNode.class).get("polygons") ) {
            List<Vector3Dd> corners = new ArrayList<>();
            polygon.get("corners").forEach(corner -> corners.add(
                new Vector3Dd(corner.get(0).asDouble(), corner.get(1).asDouble(), corner.get(2).asDouble())));
            polygons.add(corners);
        }

        // Assert
        assertThat(polygons.areas).hasSameSizeAs(difference.areas);
        difference.subtract(polygons);
        assertThat(difference.areas).hasSameSizeAs(polygons.areas)
            .allSatisfy(area -> assertThat(area).isCloseTo(0.0, within(1.0e-3)));
    }

    @Test
    void given_theLightOfTheDay_when_exported_then_onlyTheInnerSideOfTheWindowGivesLight() throws IOException
    {
        Environment environment = Fixtures.furnished().getEnvironment();
        Light daylight = environment.list(Light.class).get(0);

        Scene scene = read(export(environment));

        assertThat(scene.areas.get(daylight.id() + ":emission")).isCloseTo(1.2 * 1.2, within(1.0e-6));
        assertThat(scene.emissionNormals).isNotEmpty().allMatch(normal -> Math.abs(normal.z()) < 1.0e-9);
        // The pane is still there for the light that arrives to it, and its outer side is dark
        expectColor(scene.reflectanceOf(daylight.id() + ":emission"), new Color(0.1, 0.12, 0.13), 1.0);
        assertThat(scene.areas.get("material:glass")).isCloseTo(1.2 * 1.2, within(1.0e-6));
    }

    @Test
    void given_aDarkLightOrNoSpaces_when_exported_then_hasNoLightsOrIsRefused() throws IOException
    {
        EnvironmentHistory history = Fixtures.empty();
        assertThatThrownBy(() -> export(history.getEnvironment())).isInstanceOf(ShellException.class);

        Fixtures.execute(history, "{'command':'room_add','x':0,'y':0,'sizeX':4,'sizeY':4}");
        Fixtures.execute(history, "{'command':'light_add','kind':'lamp','position':{'x':2,'y':2,'z':2},'emittance':0}");
        ByteArrayOutputStream text = new ByteArrayOutputStream();

        assertThat(MgfExporter.write(history.getEnvironment(), text).lights()).isZero();
        assertThat(read(text.toByteArray()).emissionNormals).isEmpty();
    }

    @Test
    void given_aLongPanel_when_exported_then_itsPiecesAreSmall()
    {
        EnvironmentHistory history = Fixtures.empty();
        Fixtures.execute(history, "{'command':'room_add','x':0,'y':0,'sizeX':6,'sizeY':4}");
        Fixtures.execute(history,
            "{'command':'light_add','kind':'ceilingPanel','position':{'x':3,'y':2,'z':0},'sizeX':2.5,'sizeY':1}");
        Light light = history.getEnvironment().list(Light.class).get(0);

        List<LightFace> faces = LightFace.listFaces(history.getEnvironment(), light, 1.0);

        assertThat(faces.stream().filter(face -> face.part() == LightFace.Part.EMISSION)).hasSize(3);
        assertThat(faces.stream().filter(face -> face.part() == LightFace.Part.SIDE)).hasSize(8);
        // The box is closed
        Vector3Dd sum = new Vector3Dd(0.0, 0.0, 0.0);
        for ( LightFace face : faces ) {
            sum = sum.add(normalOf(face.corners()));
        }
        assertThat(sum.length()).isCloseTo(0.0, within(1.0e-9));
    }

    /** It needs `RPK_BIN`, and its libraries in `LD_LIBRARY_PATH` */
    @ParameterizedTest
    @ValueSource(strings = {"box", "rooms", "suite", "classroom", "office"})
    void given_aFixture_when_rpkReadsIt_then_hasNothingToSay(String name, @TempDir Path folder) throws Exception
    {
        // 1. Arrange
        String program = System.getenv("RPK_BIN");
        assumeTrue(program != null && Files.isExecutable(Path.of(program)), "RPK_BIN is not a program");
        Path scene = Files.write(folder.resolve("scene.mgf"), export(fixture(name)));
        Path output = folder.resolve("output.txt");

        // Action
        Process process = new ProcessBuilder(program, scene.toString(), "--radiance-method", "galerkin",
            "--iterations", "1").redirectErrorStream(true).redirectOutput(output.toFile()).directory(folder.toFile())
            .start();
        boolean isFinished = process.waitFor(60, TimeUnit.SECONDS);
        process.destroyForcibly();

        // Assert
        assertThat(isFinished).isTrue();
        assertThat(process.exitValue()).isZero();
        assertThat(Files.readString(output)).contains("totalArea").doesNotContainIgnoringCase("warning")
            .doesNotContain("scene.mgf:", "error:");
    }
}
