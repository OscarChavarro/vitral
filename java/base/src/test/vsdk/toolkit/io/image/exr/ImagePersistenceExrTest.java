package vsdk.toolkit.io.image.exr;

import java.io.File;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;

import vsdk.toolkit.io.image.ImagePersistence;
import vsdk.toolkit.media.image.RGBAImageHDRUncompressed;

import static org.assertj.core.api.Assertions.assertThat;

/**
The tests of the C++ port for the files that need the library of OpenEXR are
not here, as this port does not have it.
*/
class ImagePersistenceExrTest
{
    @TempDir
    Path temporary;

    @Test
    void given_filesThatAreNotExr_when_imported_then_thereIsNoImage() throws Exception
    {
        // 1. Arrange
        final File file = Files.write(temporary.resolve("wrong.exr"),
            "This is not a picture".getBytes(StandardCharsets.US_ASCII)).toFile();

        // Action
        final RGBAImageHDRUncompressed wrong = ImagePersistence.importRGBAHDR(file);
        final RGBAImageHDRUncompressed missing =
            ImagePersistence.importRGBAHDR(temporary.resolve("missing.exr").toFile());
        final RGBAImageHDRUncompressed other =
            ImagePersistence.importRGBAHDR(temporary.resolve("other.png").toFile());

        // Assert
        assertThat(wrong).isNull();
        assertThat(missing).isNull();
        assertThat(other).isNull();
    }
}
