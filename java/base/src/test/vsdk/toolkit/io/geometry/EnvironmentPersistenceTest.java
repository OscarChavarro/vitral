package vsdk.toolkit.io.geometry;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Paths;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.zip.GZIPOutputStream;

import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.background.CubemapBackground;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.geometry.surface.TriangleMeshGroup;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.io.image.ImagePersistence;
import vsdk.toolkit.media.image.Image;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static vsdk.toolkit.GTestAssertions.removeFile;
import static vsdk.toolkit.GTestAssertions.tempDir;
import static vsdk.toolkit.GTestAssertions.vitralRepositoryRoot;
import static vsdk.toolkit.GTestAssertions.writeFile;

/**
The scenes are read by the reader of the extension of their file, in upper or
lower case. The readers themselves are tested on their own.
*/
class EnvironmentPersistenceTest
{
    private static final String ASE_TRIANGLE =
        "*3DSMAX_ASCIIEXPORT\t200\n" +
        "*GEOMOBJECT {\n" +
        "\t*NODE_NAME \"Tri01\"\n" +
        "\t*MESH {\n" +
        "\t\t*MESH_VERTEX_LIST {\n" +
        "\t\t\t*MESH_VERTEX 0\t0 0 0\n" +
        "\t\t\t*MESH_VERTEX 1\t1 0 0\n" +
        "\t\t\t*MESH_VERTEX 2\t0 1 0\n" +
        "\t\t}\n" +
        "\t\t*MESH_FACE_LIST {\n" +
        "\t\t\t*MESH_FACE 0: A: 0 B: 1 C: 2 AB: 1 BC: 1 CA: 1\n" +
        "\t\t}\n" +
        "\t}\n" +
        "}\n";

    private static final String VRML_TRIANGLE =
        "#VRML V2.0 utf8\n" +
        "Shape { geometry IndexedFaceSet {\n" +
        "  coord Coordinate { point [ 0 0 0, 1 0 0, 0 1 0 ] }\n" +
        "  coordIndex [ 0 1 2 -1 ]\n" +
        "} }\n";

    private static String path(String name)
    {
        return tempDir() + "environment_" + Thread.currentThread().getId() +
            "_" + name;
    }

    private static SimpleScene importFile(String path) throws Exception
    {
        SimpleScene scene = new SimpleScene();
        try {
            EnvironmentPersistence.importEnvironment(new File(path), scene);
        }
        finally {
            removeFile(path);
        }
        return scene;
    }

    /**
    Whether this build decodes the image (C++ port note: there VITRAL_WITH_PNG
    and VITRAL_WITH_JPEG tell; in Java, the PNG and JPEG readers are in the awt
    module, found only when it is on the class path)
    */
    private static boolean decodes(String path)
    {
        try {
            return ImagePersistence.importRGBA(new File(path)) != null;
        }
        catch ( Exception e ) {
            return false;
        }
    }

    /**
    A JPEG image of the folder, for `decodes`; the folder itself when it has none
    */
    private static String firstJpegOf(String folder)
    {
        String[] names = new File(folder).list();
        for ( int i = 0; names != null && i < names.length; i++ ) {
            if ( names[i].toLowerCase().endsWith(".jpg") ) {
                return folder + "/" + names[i];
            }
        }
        return folder;
    }

    private static int trianglesOf(SimpleScene scene)
    {
        Object geometry = scene.getSimpleBodies().get(0).getGeometry();
        if ( geometry instanceof TriangleMeshGroup ) {
            return ((TriangleMeshGroup)geometry).getMeshAt(0).getNumTriangles();
        }
        return ((TriangleMesh)geometry).getNumTriangles();
    }

    @Test
    void given_plyFile_when_importing_then_readsItsMesh()
        throws Exception
    {
        // 1. Arrange
        File file = new File(vitralRepositoryRoot() + "/etc/geometry/mug.ply");
        SimpleScene scene = new SimpleScene();

        // Action
        EnvironmentPersistence.importEnvironment(file, scene);

        // Assert
        assertThat(scene.getSimpleBodies()).hasSize(1);
        assertThat(trianglesOf(scene)).isEqualTo(3450);
    }

    @Test
    void given_aseAndVrmlFiles_when_importing_then_readsThemWhateverTheCaseOfTheExtension()
        throws Exception
    {
        // 1. Arrange
        String[] names = {"triangle.ase", "triangle.ASE", "triangle.wrl",
                          "triangle.WRL"};
        String[] texts = {ASE_TRIANGLE, ASE_TRIANGLE, VRML_TRIANGLE,
                          VRML_TRIANGLE};

        for ( int i = 0; i < names.length; i++ ) {
            String path = path(names[i]);
            writeFile(path, texts[i]);

            // Action
            SimpleScene scene = importFile(path);

            // Assert
            assertThat(scene.getSimpleBodies()).as(names[i]).hasSize(1);
            assertThat(trianglesOf(scene)).as(names[i]).isEqualTo(1);
        }
    }

    @Test
    void given_gzipFile_when_importing_then_readsItAsVrml()
        throws Exception
    {
        // 1. Arrange
        String path = path("triangle.wrl.gz");
        try ( GZIPOutputStream out =
                  new GZIPOutputStream(new FileOutputStream(path)) ) {
            out.write(VRML_TRIANGLE.getBytes(StandardCharsets.UTF_8));
        }

        // Action
        SimpleScene scene = importFile(path);

        // Assert
        assertThat(scene.getSimpleBodies()).hasSize(1);
        assertThat(trianglesOf(scene)).isEqualTo(1);
    }

    @Test
    void given_fileOfAnUnknownExtension_when_importing_then_leavesTheSceneEmpty()
        throws Exception
    {
        // 1. Arrange
        String path = path("triangle.txt");
        writeFile(path, VRML_TRIANGLE);

        // Action
        SimpleScene scene = importFile(path);

        // Assert
        assertThat(scene.getSimpleBodies()).isEmpty();
    }

    @Test
    void given_vrmlFileWithAnImageTexture_when_importing_then_readsTheImageBesideIt()
        throws Exception
    {
        // 1. Arrange: etc/geometry/vrml/earth.wrl names ../../textures/miniearth.png
        File file = new File(vitralRepositoryRoot() + "/etc/geometry/vrml/earth.wrl");
        SimpleScene scene = new SimpleScene();

        // Action
        EnvironmentPersistence.importEnvironment(file, scene);

        // Assert
        assertThat(scene.getSimpleBodies()).hasSize(1);
        assertThat(scene.getSimpleBodies().get(0).getGeometry()).isInstanceOf(Sphere.class);
        if ( decodes(vitralRepositoryRoot() + "/etc/textures/miniearth.png") ) {
            Image texture = scene.getSimpleBodies().get(0).getTexture();
            assertThat(texture).isNotNull();
            assertThat(texture.getXSize()).isGreaterThan(0);
            assertThat(texture.getYSize()).isGreaterThan(0);
        }
    }

    @Test
    void given_vrmlFileWithAPanorama_when_importing_then_makesACubemapOfTheJpegImages()
        throws Exception
    {
        // 1. Arrange: etc/geometry/vrml/lightsAndBackground.wrl names the six faces of ../../cubemaps/dorise1
        Assumptions.assumeTrue(decodes(firstJpegOf(vitralRepositoryRoot() + "/etc/cubemaps/dorise1")),
            "no JPEG reader");
        File file = new File(vitralRepositoryRoot() + "/etc/geometry/vrml/lightsAndBackground.wrl");
        SimpleScene scene = new SimpleScene();

        // Action
        EnvironmentPersistence.importEnvironment(file, scene);

        // Assert
        assertThat(scene.getActiveBackground()).isInstanceOf(CubemapBackground.class);
        CubemapBackground cubemap = (CubemapBackground)scene.getActiveBackground();
        for ( int i = 0; i < 6; i++ ) {
            assertThat(cubemap.getImages()[i]).isNotNull();
            assertThat(cubemap.getImages()[i].getXSize()).isGreaterThan(0);
        }
    }

    @Test
    void given_vrmlFileWithAnError_when_importing_then_throwsWithItsLineAndLeavesTheSceneAsItWas()
        throws Exception
    {
        // 1. Arrange: a scene with one body; errors/unknownNode.wrl has an error on line 3
        SimpleScene scene = new SimpleScene();
        EnvironmentPersistence.importEnvironment(
            new File(vitralRepositoryRoot() + "/etc/geometry/vrml/earthPixel.wrl"), scene);
        assertThat(scene.getSimpleBodies()).hasSize(1);
        ArrayList<String> messages = new ArrayList<String>();
        String problem = "";

        // Action
        try {
            EnvironmentPersistence.importEnvironment(
                new File(vitralRepositoryRoot() + "/etc/geometry/vrml/errors/unknownNode.wrl"), scene, messages);
        }
        catch ( IOException e ) {
            problem = e.getMessage();
        }

        // Assert
        assertThat(problem).contains("line 3: error: unknown node type Teapot");
        assertThat(scene.getSimpleBodies()).hasSize(1);
    }

    @Test
    void given_vrmlFileWithWarnings_when_importingWithMessages_then_givesThemWithTheirLines()
        throws Exception
    {
        // 1. Arrange: grouping.wrl inlines doesNotExist.wrl on line 80
        SimpleScene scene = new SimpleScene();
        ArrayList<String> messages = new ArrayList<String>();

        // Action
        EnvironmentPersistence.importEnvironment(
            new File(vitralRepositoryRoot() + "/etc/geometry/vrml/grouping.wrl"), scene, messages);

        // Assert
        assertThat(messages).isNotEmpty();
        boolean missingInline = false;
        for ( int i = 0; i < messages.size(); i++ ) {
            assertThat(messages.get(i)).startsWith("grouping.wrl: line ");
            missingInline = missingInline || messages.get(i).contains("line 80: warning:");
        }
        assertThat(missingInline).isTrue();
        assertThat(scene.getSimpleBodies()).isNotEmpty();
    }

    @Test
    void given_gzipCompressedVrmlFile_when_importing_then_readsTheSameSceneAsThePlainOne()
        throws Exception
    {
        // 1. Arrange
        SimpleScene plain = new SimpleScene();
        SimpleScene compressed = new SimpleScene();
        ArrayList<String> plainMessages = new ArrayList<String>();
        ArrayList<String> compressedMessages = new ArrayList<String>();

        // Action
        EnvironmentPersistence.importEnvironment(
            new File(vitralRepositoryRoot() + "/etc/geometry/vrml/earth.wrl"), plain, plainMessages);
        EnvironmentPersistence.importEnvironment(
            new File(vitralRepositoryRoot() + "/etc/geometry/vrml/earth.wrl.gz"), compressed, compressedMessages);

        // Assert
        assertThat(compressed.getSimpleBodies()).hasSize(1);
        assertThat(compressed.getSimpleBodies().get(0).getGeometry()).isInstanceOf(Sphere.class);
        Sphere sphere = (Sphere)compressed.getSimpleBodies().get(0).getGeometry();
        assertThat(sphere.getRadius()).isEqualTo(6.371);
        assertThat(compressed.getCameras().size()).isEqualTo(plain.getCameras().size());
        assertThat(compressed.getLights().size()).isEqualTo(plain.getLights().size());
        assertThat(compressedMessages.size()).isEqualTo(plainMessages.size());
        if ( decodes(vitralRepositoryRoot() + "/etc/textures/miniearth.png") ) {
            assertThat(compressed.getSimpleBodies().get(0).getTexture()).isNotNull();
        }
    }

    @Test
    void given_truncatedGzipVrmlFile_when_importing_then_throwsAndLeavesTheSceneAsItWas()
        throws Exception
    {
        // 1. Arrange: the first half of earth.wrl.gz
        byte[] bytes = Files.readAllBytes(Paths.get(vitralRepositoryRoot() + "/etc/geometry/vrml/earth.wrl.gz"));
        String path = path("truncated.wrl.gz");
        Files.write(Paths.get(path), Arrays.copyOf(bytes, bytes.length / 2));
        SimpleScene scene = new SimpleScene();
        String problem = "";

        // Action
        try {
            EnvironmentPersistence.importEnvironment(new File(path), scene, null);
        }
        catch ( IOException e ) {
            problem = e.getMessage();
        }
        finally {
            removeFile(path);
        }

        // Assert
        assertThat(problem).contains("gzip");
        assertThat(scene.getSimpleBodies()).isEmpty();
    }

    @Test
    void given_filesThatDoNotExist_when_importing_then_throwsWithTheirPaths()
    {
        String[] names = {"/nonexistent/scene.3ds", "/nonexistent/scene.wrl"};
        for ( String name : names ) {
            // 1. Arrange
            SimpleScene scene = new SimpleScene();

            // Action / Assert
            assertThatThrownBy(() -> EnvironmentPersistence.importEnvironment(
                new File(name), scene))
                .isInstanceOf(IOException.class).hasMessageContaining(name);
            assertThat(scene.getSimpleBodies()).isEmpty();
        }
    }

    @Test
    void given_aFileThatIsNotA3dsScene_when_importing_then_throwsWithItsName()
        throws Exception
    {
        // 1. Arrange
        String path = path("other.3ds");
        writeFile(path, VRML_TRIANGLE);

        // Action / Assert
        assertThatThrownBy(() -> importFile(path))
            .isInstanceOf(IOException.class)
            .hasMessageContaining("_other.3ds");
    }

    @Test
    void given_aSceneExportedAsVrml_when_importing_then_readsTheSameSphere()
        throws Exception
    {
        // 1. Arrange
        SimpleScene scene = new SimpleScene();
        SimpleBody body = new SimpleBody();
        body.setGeometry(new Sphere(2.5));
        scene.getSimpleBodies().add(body);
        String path = path("exported.wrl");

        // Action
        try ( FileOutputStream out = new FileOutputStream(path) ) {
            EnvironmentPersistence.exportEnvironmentWrl(out, scene);
        }
        SimpleScene back = importFile(path);

        // Assert
        assertThat(back.getSimpleBodies()).hasSize(1);
        Sphere sphere = (Sphere)back.getSimpleBodies().get(0).getGeometry();
        assertThat(sphere.getRadius()).isEqualTo(2.5);
    }
}
