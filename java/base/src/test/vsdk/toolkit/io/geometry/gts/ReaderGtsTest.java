package vsdk.toolkit.io.geometry.gts;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.OutputStream;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.scene.SimpleScene;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static vsdk.toolkit.GTestAssertions.removeFile;
import static vsdk.toolkit.GTestAssertions.tempDir;
import static vsdk.toolkit.GTestAssertions.vitralRepositoryRoot;
import static vsdk.toolkit.GTestAssertions.writeFile;
import vsdk.toolkit.io.geometry.EnvironmentPersistence;

class ReaderGtsTest
{
    private static String path()
    {
        return tempDir() + "reader_gts_" + Thread.currentThread().getId() +
            ".gts";
    }

    private static SimpleScene importText(String text) throws Exception
    {
        String path = path();
        SimpleScene scene = new SimpleScene();

        writeFile(path, text);
        try {
            ReaderGts.importEnvironment(new File(path), scene);
        }
        finally {
            removeFile(path);
        }
        return scene;
    }

    @Test
    void given_meshWrittenByWriterGts_when_importing_then_hasTheSameTriangles()
        throws Exception
    {
        // 1. Arrange
        SimpleScene original = new SimpleScene();
        EnvironmentPersistence.importEnvironment(new File(
            vitralRepositoryRoot() + "/etc/geometry/box.3ds"), original);
        TriangleMesh box = (TriangleMesh)original.getSimpleBodies().get(0)
            .getGeometry();
        String path = path();
        try ( OutputStream out = new FileOutputStream(path) ) {
            EnvironmentPersistence.exportEnvironmentGts(out, original);
        }
        SimpleScene scene = new SimpleScene();

        // Action
        try {
            EnvironmentPersistence.importEnvironment(new File(path), scene);
        }
        finally {
            removeFile(path);
        }

        // Assert
        TriangleMesh mesh = (TriangleMesh)scene.getSimpleBodies().get(0)
            .getGeometry();
        assertThat(mesh.getVertexPositions())
            .containsExactly(box.getVertexPositions());
        assertThat(mesh.getTriangleIndexes())
            .containsExactly(box.getTriangleIndexes());
        assertThat(mesh.getVertexNormals()).isNotNull();
    }

    @Test
    void given_commentsAndTabs_when_importing_then_skipsTheComments()
        throws Exception
    {
        // 1. Arrange
        String text = "# a tetrahedron side\n3\t3\t1 GtsSurface\n\n" +
            "0 0 0\n1 0 0\n# vertex 3\n0 1 0\n1 2\n2 3\n3 1\n1 2 3\n";

        // Action
        SimpleScene scene = importText(text);

        // Assert
        TriangleMesh mesh = (TriangleMesh)scene.getSimpleBodies().get(0)
            .getGeometry();
        assertThat(mesh.getTriangleIndexes()).containsExactly(0, 1, 2);
    }

    @Test
    void given_malformedFiles_when_importing_then_throwsWithTheLine()
    {
        // 1. Arrange
        String surface = "3 3 1\n0 0 0\n1 0 0\n0 1 0\n1 2\n2 3\n3 1\n";
        String[] texts = {
            "3 3\n",
            "3 x 1\n",
            "3 3 1\n0 0 zero\n",
            surface,
            surface + "1 2 4\n",
            "4 4 1\n0 0 0\n1 0 0\n0 1 0\n1 1 0\n1 2\n3 4\n2 3\n3 1\n1 2 3\n"
        };
        String[] problems = {"GTS line 1 has 2 values instead of 3",
            "\"x\" where an integer is expected",
            "\"zero\" where a number is expected", "GTS file ends at line 8",
            "refers to edge 4 of 3", "two edges without a common vertex"};

        for ( int i = 0; i < texts.length; i++ ) {
            final String text = texts[i];

            // Action / Assert
            assertThatThrownBy(() -> importText(text)).as("case %d", i)
                .isInstanceOf(IOException.class)
                .hasMessageContaining(problems[i]);
        }
    }
}
