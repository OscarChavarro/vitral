package vsdk.toolkit.io.geometry;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.util.zip.GZIPOutputStream;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.SimpleScene;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static org.assertj.core.api.Assertions.within;
import static vsdk.toolkit.GTestAssertions.removeFile;
import static vsdk.toolkit.GTestAssertions.tempDir;
import static vsdk.toolkit.GTestAssertions.writeFile;

class ReaderVrmlTest
{
    private static final double EPSILON = 1.0e-9;

    private static final String HEADER = "#VRML V2.0 utf8\n# a comment\n";

    private static final String FACE_SET =
        "IndexedFaceSet {\n" +
        "  solid FALSE\n" +
        "  coord Coordinate { point [ 0 0 0, 1 0 0, 1 1 0, 0 1 0, 0 0 1 ] }\n" +
        "  color Color { color [ 1 0 0, 0 1 0, 0 0 1, 1 1 0, 1 1 1 ] }\n" +
        "  coordIndex [ 0 1 2 3 -1, 0 1 4 -1 ]\n" +
        "  creaseAngle 0.5\n" +
        "}\n";

    private static String path(String extension)
    {
        return tempDir() + "reader_vrml_" + Thread.currentThread().getId() +
            extension;
    }

    private static SimpleScene importText(String text) throws Exception
    {
        String path = path(".wrl");
        SimpleScene scene = new SimpleScene();

        writeFile(path, text);
        try {
            ReaderVrml.importEnvironment(new File(path), scene);
        }
        finally {
            removeFile(path);
        }
        return scene;
    }

    private static TriangleMesh meshOf(SimpleScene scene, int body)
    {
        return (TriangleMesh)scene.getSimpleBodies().get(body).getGeometry();
    }

    @Test
    void given_rotatedShape_when_importing_then_addsItsMeshWithColors()
        throws Exception
    {
        // 1. Arrange
        String text = HEADER +
            "WorldInfo { title \"simple\" info [ \"a \\\" # not a comment\" ] }\n" +
            "Transform {\n" +
            "  rotation 0 0 1 1.5707963267948966\n" +
            "  children [ Shape {\n" +
            "    appearance Appearance { material Material { } }\n" +
            "    geometry " + FACE_SET + "  } ]\n" +
            "}\n";

        // Action
        SimpleScene scene = importText(text);

        // Assert
        assertThat(scene.getSimpleBodies()).hasSize(1);
        TriangleMesh mesh = meshOf(scene, 0);
        assertThat(mesh.getNumVertices()).isEqualTo(5);
        assertThat(mesh.getTriangleIndexes())
            .containsExactly(0, 1, 2, 0, 2, 3, 0, 1, 4);
        assertThat(mesh.getVertexColors()).hasSize(15);
        assertThat(mesh.getVertexNormals()).isNotNull();

        Vector3Dd x = scene.getSimpleBodies().get(0).getRotation()
            .multiply(new Vector3Dd(1, 0, 0));
        assertThat(x.x()).isCloseTo(0.0, within(EPSILON));
        assertThat(x.y()).isCloseTo(1.0, within(EPSILON));
    }

    @Test
    void given_gzipFile_when_importing_then_readsItsContent()
        throws Exception
    {
        // 1. Arrange
        String path = path(".wrl.gz");
        try ( GZIPOutputStream out =
                  new GZIPOutputStream(new FileOutputStream(path)) ) {
            out.write((HEADER + "Shape { geometry " + FACE_SET + "}\n")
                .getBytes(StandardCharsets.UTF_8));
        }
        SimpleScene scene = new SimpleScene();

        // Action
        try {
            ReaderVrml.importEnvironment(new File(path), scene);
        }
        finally {
            removeFile(path);
        }

        // Assert
        assertThat(meshOf(scene, 0).getNumTriangles()).isEqualTo(3);
    }

    @Test
    void given_nestedGroups_when_importing_then_placesEveryShape()
        throws Exception
    {
        // 1. Arrange
        String text = HEADER +
            "PROTO Wheel [ field SFFloat radius 1 ] { Group { } }\n" +
            "EXTERNPROTO Far [ field SFFloat size ] \"far.wrl\"\n" +
            "EXTERNPROTO Near [ ] [ \"near.wrl\", \"other.wrl\" ]\n" +
            "DEF Root Transform {\n" +
            "  translation 1 2 3\n" +
            "  children [\n" +
            "    DEF Unit Shape { geometry " + FACE_SET + " }\n" +
            "    Group { children [\n" +
            "      Transform { translation 10 0 0 children USE Unit }\n" +
            "      Collision { children [ Shape { geometry Box { } } ] }\n" +
            "      Shape { }\n" +
            "      NULL\n" +
            "    ] }\n" +
            "    DEF Clock Script {\n" +
            "      eventIn SFTime tick\n" +
            "      eventOut SFBool done\n" +
            "      field SFNode target NULL\n" +
            "      url \"clock.js\"\n" +
            "      ROUTE Clock.done TO Clock.tick\n" +
            "      documentation \"first line\nsecond line\"\n" +
            "    }\n" +
            "  ]\n" +
            "}\n" +
            "ROUTE Clock.done TO Root.set_translation\n";

        // Action
        SimpleScene scene = importText(text);

        // Assert
        assertThat(scene.getSimpleBodies()).hasSize(2);
        SimpleBody first = scene.getSimpleBodies().get(0);
        SimpleBody second = scene.getSimpleBodies().get(1);
        assertThat(first.getPosition().x()).isCloseTo(1, within(EPSILON));
        assertThat(first.getPosition().z()).isCloseTo(3, within(EPSILON));
        assertThat(second.getPosition().x()).isCloseTo(11, within(EPSILON));
        assertThat(((TriangleMesh)second.getGeometry()).getNumTriangles())
            .isEqualTo(3);
    }

    @Test
    void given_irregularPolygons_when_importing_then_keepsTheValidOnes()
        throws Exception
    {
        // 1. Arrange
        String text = HEADER +
            "Shape { geometry IndexedFaceSet {\n" +
            "  coord Coordinate { point [ 0 0 0, 1 0 0, 1 1 0, 0 1 0 ] }\n" +
            "  colorPerVertex FALSE\n" +
            "  color Color { color [ 1 0 0, 0 1 0 ] }\n" +
            "  coordIndex [ 0 1 -1, 0 1 9 -1, 0 1 2 3 ]\n" +
            "} }\n" +
            "Shape { geometry IndexedFaceSet {\n" +
            "  coord Coordinate { point [ 0 0 0, 1 0 0, 1 1 0 ] }\n" +
            "  color Color { color [ 1 0 0 ] }\n" +
            "  coordIndex [ 0 1 2 ]\n" +
            "} }\n" +
            "Shape { geometry IndexedFaceSet {\n" +
            "  coord Coordinate { point [ 0 0 0, 1 0 0, 1 1 0 ] }\n" +
            "  color Color { color [ 1 0 0, 0 1 0, 0 0 1 ] }\n" +
            "  colorIndex [ 0 0 0 ]\n" +
            "  coordIndex [ 0 1 2 ]\n" +
            "} }\n" +
            "Shape { geometry IndexedFaceSet { } }\n";

        // Action
        SimpleScene scene = importText(text);

        // Assert
        assertThat(meshOf(scene, 0).getTriangleIndexes())
            .containsExactly(0, 1, 2, 0, 2, 3);
        assertThat(meshOf(scene, 0).getVertexColors()).isNull();
        assertThat(meshOf(scene, 1).getVertexColors()).isNull();
        assertThat(meshOf(scene, 2).getVertexColors()).isNull();
        assertThat(meshOf(scene, 3).getNumTriangles()).isZero();
    }

    @Test
    void given_wrongFiles_when_importing_then_throws()
    {
        // 1. Arrange
        String[] texts = {
            "Shape { }\n",
            HEADER + "Shape geometry\n",
            HEADER + "Transform { children USE Missing }\n",
            HEADER + "Transform { children [\n",
            HEADER + "Shape { geometry IndexedFaceSet { coord Coordinate " +
                "{ point [ a b ] } } }\n",
            HEADER + "Shape { geometry IndexedFaceSet { coordIndex " +
                "[ \"x\" ] } }\n",
            HEADER + "Transform { translation 1 2 3 { } }\n",
            HEADER + "\"string\" { }\n",
            HEADER + "ROUTE a.b FROM c.d\n"
        };
        String[] problems = {"is not a VRML file", "\"{\" expected",
            "USE of a name", "ends inside a node", "value expected",
            "where a number is expected", "value expected", "node expected",
            "\"TO\" expected"};

        for ( int i = 0; i < texts.length; i++ ) {
            final String text = texts[i];

            // Action / Assert
            assertThatThrownBy(() -> importText(text)).as("case %d", i)
                .isInstanceOf(IOException.class)
                .hasMessageContaining(problems[i]);
        }
    }
}
