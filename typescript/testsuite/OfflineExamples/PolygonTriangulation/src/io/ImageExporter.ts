// Basic JDK classes
import { FileOutputStream, ImagePersistence } from "@vitral/fs";

// VSDK classes
import { BufferedOutputStream, RGBImageUncompressed } from "@vitral/base";

// Application classes
import { ErrorReporter } from "../ErrorReporter.js";

export class ImageExporter {
    /** Writes a PNG file. Throws a VSDKFatalException if it is not possible. */
    public static exportImage(image: RGBImageUncompressed, outputFileName: string): void {
        try {
            // The method for files does not tell whether it has failed
            const writer: BufferedOutputStream = new BufferedOutputStream(new FileOutputStream(outputFileName));
            ImagePersistence.exportPNG(writer, image);
            writer.close();
        } catch {
            ErrorReporter.fail("exportImage", "failed writing PNG file: " + outputFileName);
        }
        console.log("Image written to: " + outputFileName);
    }
}
