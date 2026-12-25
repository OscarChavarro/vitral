package vsdk.framework.shapeMatching.plugins;

// Java classes
import java.util.HashMap;
import java.io.InputStream;
import java.io.File;
import java.nio.file.Files;
import java.nio.file.StandardCopyOption;

// VSDK Classes
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.media.shapeDescriptor.ShapeDescriptor;
import vsdk.framework.shapeMatching.ShapeDescriptor2DGenerator;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.io.image.ImagePersistence;

/**
Calculates the circular harmonics descriptor of a 64x64 distance field image,
given as the contents of an image file (i.e. a PNG one).
*/
public class ShapeDescriptor2DGeneratorFourier extends ShapeDescriptor2DGenerator
{
    private static final int DISTANCE_FIELD_SIZE = 64;

    /**
    An image that can not be read is reported as a fatal error (see
    `Logger`); null is returned when such reports are only logged.
    @return the descriptor, labeled "DETACHED_DATA", or null if the image is
    not of 64x64 pixels
    */
    /// OWN (return): new object, or null when it can not be built; the caller holds it.
    @Override
    public ShapeDescriptor calculateShapeDescriptor(
        InputStream sceneSource,
        String sceneSourceUrl,
        HashMap<String, InputStream> subObjects) {
        File temporaryFile = null;
        try {
            // ImagePersistence reads images from files: the stream is copied
            // to a temporary one
            temporaryFile = File.createTempFile("vsdkDistanceField", ".png");
            Files.copy(sceneSource, temporaryFile.toPath(),
                       StandardCopyOption.REPLACE_EXISTING);
            // The descriptor takes the gray level of the image: it is read
            // as a color one, which every PNG file can be read as
            /// OWN: used only in this method; released at its end.
            RGBImageUncompressed distanceField;
            distanceField = ImagePersistence.importRGB(temporaryFile);

            if ( distanceField.getXSize() != DISTANCE_FIELD_SIZE ||
                 distanceField.getYSize() != DISTANCE_FIELD_SIZE ) {
                Logger.reportMessage(this, VSDK.ERROR, "calculateShapeDescriptor",
                    "Current processor can only compare 64x64 sized images!");
                return null;
            }
            return calculateCircularHarmonicsShapeDescriptor(distanceField,
                                                             "DETACHED_DATA");
        }
        catch ( Exception e ) {
            Logger.reportMessage(this, VSDK.FATAL_ERROR, "calculateShapeDescriptor", "" + e);
            return null;
        }
        finally {
            if ( temporaryFile != null ) {
                temporaryFile.delete();
            }
        }
    }
}
