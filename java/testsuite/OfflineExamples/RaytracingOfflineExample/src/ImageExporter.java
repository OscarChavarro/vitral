import java.io.File;
import java.util.Locale;

import vsdk.toolkit.io.image.ImagePersistence;
import vsdk.toolkit.media.image.RGBImageUncompressed;

final class ImageExporter {
    boolean export(String requestedFileName, RGBImageUncompressed image)
    {
        String outputFileName = withAvailableFormat(requestedFileName);
        File outputFile = new File(outputFileName);

        System.out.print("Exporting result image to file \"" + outputFileName + "\": ");
        boolean exported = export(outputFile, image);
        if ( exported ) {
            System.out.println(" OK!");
        }
        return exported;
    }

    /**
    PNG is used when an exporter is available; otherwise a .png name becomes
    a .ppm one, the built-in PPM writer being the fallback.
    */
    private static String withAvailableFormat(String outputFileName)
    {
        String lowerName = outputFileName.toLowerCase(Locale.ROOT);
        if ( !lowerName.endsWith(".png") || ImagePersistence.isPngExportAvailable() ) {
            return outputFileName;
        }
        String ppmName = outputFileName.substring(0, outputFileName.length() - 4) + ".ppm";
        System.out.println("PNG export is not available, using PPM: \"" + ppmName + "\"");
        return ppmName;
    }

    private boolean export(File outputFile, RGBImageUncompressed image)
    {
        String lowerName = outputFile.getName().toLowerCase(Locale.ROOT);
        if ( lowerName.endsWith(".png") ) {
            ImagePersistence.exportPNG(outputFile, image);
            return true;
        }
        if ( lowerName.endsWith(".jpg") || lowerName.endsWith(".jpeg") ) {
            return ImagePersistence.exportJPG(outputFile, image);
        }
        return ImagePersistence.exportPPM(outputFile, image);
    }
}
