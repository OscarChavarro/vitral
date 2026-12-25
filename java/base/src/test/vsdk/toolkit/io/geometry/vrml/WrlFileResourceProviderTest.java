package vsdk.toolkit.io.geometry.vrml;

import java.io.IOException;
import java.nio.charset.StandardCharsets;
import org.junit.jupiter.api.Test;
import vsdk.toolkit.io.PersistenceElement;

import static org.assertj.core.api.Assertions.assertThat;
import static vsdk.toolkit.GTestAssertions.vitralRepositoryRoot;

class WrlFileResourceProviderTest
{
    private static final String ETC = vitralRepositoryRoot() + "/etc";

    @Test
    void OnlyFileUrlsHaveAPath()
    {
        String[][] cases = {
            { "file:///home/scene.wrl", "/home/scene.wrl" },
            { "file:scene.wrl", "scene.wrl" },
            { "parts/scene.wrl", "parts/scene.wrl" },
            { "C:/scene.wrl", "C:/scene.wrl" },
            { "a b:c.wrl", "a b:c.wrl" },
            { "http://host/scene.wrl", "" },
            { "urn:inet:scene", "" },
            { "x-3d+v1.0:scene", "" }
        };
        for ( String[] each : cases ) {
            assertThat(WrlFileResourceProvider.pathOf(each[0])).as(each[0]).isEqualTo(each[1]);
        }
    }

    @Test
    void OpensPlainAndCompressedFiles() throws IOException
    {
        WrlFileResourceProvider provider = new WrlFileResourceProvider();
        String[] names = { "earth.wrl", "earth.wrl.gz" };
        for ( String name : names ) {
            PersistenceElement source = provider.open("file://" + ETC + "/geometry/vrml/" + name);
            assertThat(source).as(name).isNotNull();
            byte[] first = new byte[15];
            source.readBytes(first, 0, first.length);
            source.close();
            assertThat(new String(first, StandardCharsets.UTF_8)).as(name).isEqualTo("#VRML V2.0 utf8");
        }
    }

    /**
    C++ port note: `ReadsImages` is there only; the Java images need helpers of other modules
    */
    @Test
    void GivesNothingForMissingFilesAndOtherSchemes()
    {
        WrlFileResourceProvider provider = new WrlFileResourceProvider();
        assertThat(provider.open("http://localhost/scene.wrl")).isNull();
        assertThat(provider.open("/nonexistent/scene.wrl")).isNull();
        assertThat(provider.readImage("http://localhost/image.png")).isNull();
        assertThat(provider.readImage("/nonexistent/image.png")).isNull();
    }
}
