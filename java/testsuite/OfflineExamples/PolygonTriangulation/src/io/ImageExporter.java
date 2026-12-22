package io;

import java.io.BufferedOutputStream;
import java.io.FileOutputStream;
import java.io.OutputStream;

import common.ErrorReporter;
import vsdk.toolkit.io.image.ImagePersistence;
import vsdk.toolkit.media.image.RGBImageUncompressed;

public class ImageExporter
{
    /**
    Writes a PNG file. Throws a VSDKFatalException if it is not possible.
    */
    public static void exportImage(RGBImageUncompressed image, String outputFileName)
    {
        if ( !exportPng(image, outputFileName) ) {
            ErrorReporter.fail("exportImage", "failed writing PNG file: " + outputFileName);
        }
        System.out.print("Image written to: " + outputFileName + "\n");
    }

    /**
    The method of ImagePersistence that receives a file does not tell if it fails.
    */
    private static boolean exportPng(RGBImageUncompressed image, String outputFileName)
    {
        if ( !ImagePersistence.isPngExportAvailable() ) {
            return false;
        }
        try ( OutputStream output = new BufferedOutputStream(new FileOutputStream(outputFileName)) ) {
            ImagePersistence.exportPNG(output, image);
            return true;
        }
        catch ( Exception exception ) {
            return false;
        }
    }
}
