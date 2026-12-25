// Basic JDK classes
import { File } from "@vitral/fs";

// VSDK classes
import { RGBImageUncompressed, RGBPixel } from "@vitral/base";
import { Polygon2D } from "@vitral/base";
import { Rasterizer2D } from "@vitral/base";
import { ImagePersistence } from "@vitral/fs";

export class PolygonTest {
    /**
    Draws the image and writes it to `outputFileName`.
    @return the exit code of the program
    */
    public static run(outputFileName: string, outputWidth: number, outputHeight: number): number {
        //-----------------------------------------------------------------
        let img: RGBImageUncompressed | null = null;
        const fillcolor: RGBPixel = new RGBPixel();
        const bordercolor: RGBPixel = new RGBPixel();

        fillcolor.setR(-1);
        fillcolor.setG(0);
        fillcolor.setB(0);

        bordercolor.setR(-1);
        bordercolor.setG(-1);
        bordercolor.setB(0);

        img = new RGBImageUncompressed();
        img.init(outputWidth, outputHeight);
        //img.createTestPattern();

        //-----------------------------------------------------------------
        const pol: Polygon2D = new Polygon2D();

        pol.addVertex(70, 50);
        pol.addVertex(400, 200);
        pol.addVertex(100, 300);
        pol.nextLoop();
        pol.addVertex(120, 150);
        pol.addVertex(250, 150);
        pol.addVertex(230, 220);

        /*
        pol.addVertex(400, 50);
        pol.addVertex(400, 150);
        pol.addVertex(80, 150);
        */

        /*
        pol.addVertex(100, 50);
        pol.addVertex(100, 400);
        pol.addVertex(90, 400);
        */

        Rasterizer2D.fillPolygon(img, pol, fillcolor);
        Rasterizer2D.drawPolygon(img, pol, bordercolor);

        //-----------------------------------------------------------------
        ImagePersistence.exportPNG(new File(outputFileName), img);
        console.log('Resulting image has been written to "' + outputFileName + '"');
        return 0;
    }
}
