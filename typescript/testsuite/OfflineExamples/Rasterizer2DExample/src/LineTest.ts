// Basic JDK classes
import { File } from "@vitral/fs";

// VSDK classes
import { RGBImageUncompressed, RGBPixel, JavaMath } from "@vitral/base";
import { ImagePersistence } from "@vitral/fs";
import { Rasterizer2D } from "@vitral/base";

export class LineTest {
    /**
    Draws the image and writes it to `outputFileName`.
    @return the exit code of the program
    */
    public static run(outputFileName: string, outputWidth: number, outputHeight: number): number {
        //-----------------------------------------------------------------
        let img: RGBImageUncompressed | null = null;
        const color: RGBPixel = new RGBPixel();

        color.r = -1;
        color.g = 0;
        color.b = 0;

        img = new RGBImageUncompressed();
        img.init(outputWidth, outputHeight);
        //img.createTestPattern();

        //-----------------------------------------------------------------
        let x: number;
        let y: number;
        let a: number;

        for (a = 0; a < 360.0; a += 15.0) {
            x = 320 + Math.trunc(200.0 * Math.cos(JavaMath.toRadians(a)));
            y = 240 + Math.trunc(200.0 * Math.sin(JavaMath.toRadians(a)));
            Rasterizer2D.drawLine(img, 320, 240, x, y, color);
        }

        //-----------------------------------------------------------------
        ImagePersistence.exportPNG(new File(outputFileName), img);
        console.log('Resulting image has been written to "' + outputFileName + '"');
        return 0;
    }
}
