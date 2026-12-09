package vsdk.toolkit.io.geometry;

import java.io.File;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.nio.file.StandardCopyOption;
import java.util.Arrays;
import java.util.List;

import org.junit.jupiter.api.AfterEach;
import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.geometry.surface.TriangleMeshGroup;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.io.geometry.obj.ReaderObj;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static org.assertj.core.api.Assertions.within;
import static vsdk.toolkit.GTestAssertions.tempDir;
import static vsdk.toolkit.GTestAssertions.vitralRepositoryRoot;

class ReaderObjTest
{
    private static final String GEOMETRY = vitralRepositoryRoot() +
        "/etc/geometry/";

    private Path folder;

    @BeforeEach
    void createFolder() throws IOException
    {
        folder = Files.createDirectories(Paths.get(tempDir() + "readerObj_" +
            Thread.currentThread().getId()));
    }

    @AfterEach
    void removeFolder() throws IOException
    {
        try ( var files = Files.list(folder) ) {
            for ( Path file : files.toList() ) {
                Files.delete(file);
            }
        }
        Files.delete(folder);
    }

    /** Writes the lines as a file of the folder. */
    private File write(String name, String... lines) throws IOException
    {
        Path path = folder.resolve(name);
        Files.write(path, (String.join("\n", lines) + "\n")
            .getBytes(StandardCharsets.US_ASCII));
        return path.toFile();
    }

    private static SimpleBody read(File file) throws Exception
    {
        SimpleScene scene = new SimpleScene();
        ReaderObj.importEnvironment(file, scene);
        assertThat(scene.getSimpleBodies()).hasSize(1);
        return scene.getSimpleBodies().get(0);
    }

    private static List<TriangleMesh> meshes(File file) throws Exception
    {
        return ((TriangleMeshGroup)read(file).getGeometry()).getMeshes();
    }

    /** The corner of a triangle as the file has it: (x, -z, y) is (x, y, z). */
    private static double[] position(TriangleMesh mesh, int triangle,
        int corner)
    {
        int vertex = mesh.getTriangleIndexes()[3 * triangle + corner];
        double[] p = mesh.getVertexPositions();
        return new double[] {p[3 * vertex], p[3 * vertex + 2],
            -p[3 * vertex + 1]};
    }

    private static double[] uv(TriangleMesh mesh, int triangle, int corner)
    {
        int vertex = mesh.getTriangleIndexes()[3 * triangle + corner];
        return new double[] {mesh.getVertexUvs()[2 * vertex],
            mesh.getVertexUvs()[2 * vertex + 1]};
    }

    private static double[] normal(TriangleMesh mesh, int triangle,
        int corner)
    {
        int vertex = mesh.getTriangleIndexes()[3 * triangle + corner];
        double[] n = mesh.getVertexNormals();
        return new double[] {n[3 * vertex], n[3 * vertex + 2],
            -n[3 * vertex + 1]};
    }

    @Test
    void given_sampleFile_when_reading_then_hasAMeshForEachGroup()
        throws Exception
    {
        // 1. Arrange
        File file = new File(GEOMETRY + "trivial.obj");

        // Action
        SimpleBody body = read(file);

        // Assert
        assertThat(body.getMaterial().getDiffuse())
            .isEqualTo(new ColorRgb(0.5, 0.9, 0.5));
        List<TriangleMesh> meshes =
            ((TriangleMeshGroup)body.getGeometry()).getMeshes();
        assertThat(meshes).extracting(TriangleMesh::getName)
            .containsExactly("group1", "group2");
        TriangleMesh first = meshes.get(0);
        assertThat(first.getNumTriangles()).isEqualTo(3);
        assertThat(first.getMaterials()).extracting(SimpleMaterial::getName)
            .containsExactly("testRed", "testGreen", "testBlue");
        assertThat(first.getMaterialRanges())
            .isDeepEqualTo(new int[][] {{0, 0}, {1, 0}, {2, 1}, {3, 2}});
        assertThat(meshes.get(1).getNumTriangles()).isEqualTo(5);
        // Which textures are read depends on the image formats of the port
        int[][] textureRanges = meshes.get(1).getTextureRanges();
        assertThat(textureRanges).hasNumberOfRows(4);
        assertThat(Arrays.stream(textureRanges).mapToInt(range -> range[0]))
            .containsExactly(0, 0, 0, 0);
    }

    @Test
    void given_eachFormOfCorner_when_reading_then_findsItsIndexes()
        throws Exception
    {
        // 1. Arrange
        File file = write("corners.obj",
            "v 0 0 0", "v 1 0 0", "v 1 1 0", "v\t0 1 0",
            "vt 0.25 0.5 w", "vt 0.75 1 9",
            "vn 0 0 1", "vn 0 1 0",
            "f 1 2 3", "f -4 -2 -1", "f 1/1 2/2 3/1", "f 1//2 3//1 4//2",
            "f 2/2/1 3/1/2 4/x/1", "f 1/1/1 2/2/1", "f 9 1 2");

        // Action
        TriangleMesh mesh = meshes(file).get(0);

        // Assert
        assertThat(mesh.getNumTriangles()).isEqualTo(6);
        assertThat(position(mesh, 1, 2)).containsExactly(new double[] {0, 1, 0},
            within(1e-12));
        assertThat(uv(mesh, 0, 0)).containsExactly(0, 0);
        assertThat(normal(mesh, 0, 0)).containsExactly(new double[] {0, 0, 0},
            within(0.0));
        assertThat(uv(mesh, 2, 1)).containsExactly(0.75, 1);
        assertThat(normal(mesh, 2, 1)).containsExactly(new double[] {0, 0, 0},
            within(0.0));
        assertThat(uv(mesh, 3, 1)).containsExactly(0, 0);
        assertThat(normal(mesh, 3, 0)).containsExactly(new double[] {0, 1, 0},
            within(1e-12));
        assertThat(uv(mesh, 4, 0)).containsExactly(0.75, 1);
        assertThat(normal(mesh, 4, 0)).containsExactly(new double[] {0, 0, 1},
            within(1e-12));
        assertThat(uv(mesh, 4, 2)).containsExactly(0, 0);
        assertThat(position(mesh, 5, 0)).containsExactly(new double[] {0, 0, 0},
            within(1e-12));
    }

    @Test
    void given_repeatedCorners_when_reading_then_sharesTheirVertexes()
        throws Exception
    {
        // 1. Arrange
        File file = write("square.obj", "v 0 0 0", "v 1 0 0", "v 1 1 0",
            "v 0 1 0", "vn 0 0 1", "f 1//1 2//1 3//1 4//1", "f 1 2 3");

        // Action
        TriangleMesh mesh = meshes(file).get(0);

        // Assert
        assertThat(mesh.getNumTriangles()).isEqualTo(3);
        assertThat(mesh.getNumVertices()).isEqualTo(7);
        assertThat(mesh.getTriangleIndexes())
            .containsExactly(0, 1, 2, 0, 2, 3, 4, 5, 6);
    }

    @Test
    void given_objects_when_reading_then_sharesThePositionsAndSkipsEmptyOnes()
        throws Exception
    {
        // 1. Arrange
        File file = write("objects.obj", "# objects", "g named",
            "o first", "v 0 0 0", "v 1 0 0", "v 0 1 0", "f 1 2 3",
            "g", "s 1", "o empty", "o last", "v 0 0 1", "f 1 2 4");

        // Action
        List<TriangleMesh> meshes = meshes(file);

        // Assert
        assertThat(meshes).extracting(TriangleMesh::getName)
            .containsExactly("first", "last");
        assertThat(position(meshes.get(1), 0, 2))
            .containsExactly(new double[] {0, 0, 1}, within(1e-12));
        assertThat(meshes.get(0).getMaterials())
            .extracting(SimpleMaterial::getName)
            .containsExactly("default obj material");
        assertThat(meshes.get(0).getMaterialRanges())
            .isDeepEqualTo(new int[][] {{0, 0}});
    }

    @Test
    void given_fileWithoutPositions_when_reading_then_hasNoMeshes()
        throws Exception
    {
        // 1. Arrange
        File file = write("empty.obj", "g nothing", "usemtl none");

        // Action
        List<TriangleMesh> meshes = meshes(file);

        // Assert
        assertThat(meshes).isEmpty();
    }

    @Test
    void given_materialLibrary_when_reading_then_usesItsMaterials()
        throws Exception
    {
        // 1. Arrange
        write("lib.mtl", "Kd 0.1 0.2 0.3", "newmtl red", "Kd 1 0 0",
            "Ka 0.1 0.1 0.1", "Ks 0.5 0.5 0.5", "Ns 20", "d 0.5",
            "newmtl blue", "Ke 0.2 0.2 0.2", "Tf 0.3 0.3 0.3", "Ni 1.5",
            "Tr 0.25", "illum 2", "map_Kd none.png", "newmtl teal",
            "Kt 0 0.5 0.5");
        File file = write("material.obj", "mtllib lib.mtl", "v 0 0 0",
            "v 1 0 0", "v 0 1 0", "usemtl red", "f 1 2 3",
            "usemtl missing", "f 1 2 3", "usemtl blue", "f 1 2 3",
            "usemtl teal", "g second", "f 3 2 1");

        // Action
        List<TriangleMesh> meshes = meshes(file);

        // Assert
        SimpleMaterial[] materials = meshes.get(0).getMaterials();
        assertThat(materials).extracting(SimpleMaterial::getName)
            .containsExactly("red", "VSDK_default_material", "blue", "teal");
        SimpleMaterial red = materials[0];
        assertThat(red.getDiffuse()).isEqualTo(new ColorRgb(1, 0, 0));
        assertThat(red.getAmbient().r()).isCloseTo(0.1, within(1e-7));
        assertThat(red.getSpecular()).isEqualTo(new ColorRgb(0.5, 0.5, 0.5));
        assertThat(red.getPhongExponent()).isEqualTo(20.0);
        assertThat(red.getOpacity()).isEqualTo(0.5);
        assertThat(red.isDoubleSided()).isFalse();
        SimpleMaterial blue = materials[2];
        assertThat(blue.getEmission().r()).isCloseTo(0.2, within(1e-7));
        assertThat(blue.getTransmittance().g()).isCloseTo(0.3, within(1e-7));
        assertThat(blue.getIndexOfRefraction()).isEqualTo(1.5);
        assertThat(blue.getOpacity()).isEqualTo(0.75);
        assertThat(materials[3].getTransmittance().b()).isEqualTo(0.5);
        assertThat(meshes.get(0).getMaterialRanges()).isDeepEqualTo(
            new int[][] {{0, 0}, {1, 0}, {2, 1}, {3, 2}, {3, 3}});
        SimpleMaterial first = meshes.get(1).getMaterials()[0];
        assertThat(first.getName()).isEqualTo("default");
        assertThat(first.getDiffuse().b()).isCloseTo(0.3, within(1e-7));
    }

    @Test
    void given_missingLibrary_when_reading_then_usesDefaultMaterials()
        throws Exception
    {
        // 1. Arrange
        File file = write("nolib.obj", "mtllib absent.mtl", "usemtl red",
            "v 0 0 0", "v 1 0 0", "v 0 1 0", "f 1 2 3");

        // Action
        TriangleMesh mesh = meshes(file).get(0);

        // Assert
        assertThat(mesh.getMaterials()).hasSize(1);
        assertThat(mesh.getMaterials()[0].getName())
            .isEqualTo("VSDK_default_material");
    }

    @Test
    void given_libraryWithoutDefaultLines_when_readingWithoutUsemtl_then_usesItsFirstNamedMaterial()
        throws Exception
    {
        // 1. Arrange
        write("named.mtl", "# only named materials", "newmtl gray",
            "Kd 0.8 0.8 0.8", "newmtl red", "Kd 1 0 0");
        File file = write("nousemtl.obj", "mtllib named.mtl", "v 0 0 0",
            "v 1 0 0", "v 0 1 0", "f 1 2 3");

        // Action
        TriangleMesh mesh = meshes(file).get(0);

        // Assert
        assertThat(mesh.getMaterials()).extracting(SimpleMaterial::getName)
            .containsExactly("gray");
        assertThat(mesh.getMaterials()[0].getDiffuse().r())
            .isCloseTo(0.8, within(1e-7));
    }

    @Test
    void given_textures_when_reading_then_readsEachFileOnce()
        throws Exception
    {
        // 1. Arrange
        Files.copy(Paths.get(vitralRepositoryRoot(), "etc", "textures",
            "miniearth.png"), folder.resolve("earth.png"),
            StandardCopyOption.REPLACE_EXISTING);
        File file = write("textures.obj", "v 0 0 0", "v 1 0 0", "v 0 1 0",
            "usemap earth.png", "f 1 2 3", "usemap (null)", "f 1 2 3",
            "usemap absent.png", "usemap earth.png", "f 1 2 3",
            "usemap absent.png");

        // Action
        TriangleMesh mesh = meshes(file).get(0);

        // Assert
        assertThat(mesh.getTextures()).hasSize(1);
        assertThat(mesh.getTextures()[0]).isNotNull();
        assertThat(mesh.getTextureRanges()).isDeepEqualTo(
            new int[][] {{0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 1}, {0, 1}});
    }

    @Test
    void given_brokenFiles_when_reading_then_throws() throws Exception
    {
        // 1. Arrange
        String[] lines = {"v 1 2", "vn 1 x 2", "vt 1", "usemtl", "mtllib",
            "usemap"};
        write("broken.mtl", "newmtl red", "Kd 1 0");
        File brokenLibrary = write("library.obj", "mtllib broken.mtl");
        write("number.mtl", "Ns x");
        File brokenNumber = write("number.obj", "mtllib number.mtl");

        for ( String line : lines ) {
            File file = write("broken.obj", line);

            // Action / Assert
            assertThatThrownBy(() -> read(file)).as(line)
                .isInstanceOf(IOException.class)
                .hasMessageContaining("\"" + line + "\" is malformed");
        }
        assertThatThrownBy(() -> read(brokenLibrary))
            .isInstanceOf(IOException.class)
            .hasMessageContaining("\"Kd 1 0\" is malformed");
        assertThatThrownBy(() -> read(brokenNumber))
            .isInstanceOf(IOException.class)
            .hasMessageContaining("\"Ns x\" is malformed");
        assertThatThrownBy(() -> read(new File(GEOMETRY + "absent.obj")))
            .isInstanceOf(IOException.class);
    }
}
