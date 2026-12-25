package vsdk.toolkit.render.android;

// Android classes: misc
import android.graphics.Bitmap;
import android.graphics.Color;

// VitralSDK classes
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.render.RenderingElement;
import vsdk.toolkit.media.image.RGBPixel;
import vsdk.toolkit.media.image.RGBImageUncompressed;

public class AndroidRGBImageUncompressedRenderer extends AndroidRenderer {
    public static boolean
    importFromAndroidBitmap(Bitmap input, RGBImageUncompressed output)
    {
        output.init(input.getWidth(), input.getHeight());

        //input.copyPixelsToBuffer(output.getRawImageDirectBuffer());
        int x;
        int y;
        RGBPixel p = new RGBPixel();
        int c;

        for ( y = 0; y < output.getYSize(); y++ ) {
            for ( x = 0; x < output.getXSize(); x++ ) {
                c = input.getPixel(x, y);
                p.setR(VSDK.unsigned8BitInteger2signedByte(Color.red(c)));
                p.setG(VSDK.unsigned8BitInteger2signedByte(Color.green(c)));
                p.setB(VSDK.unsigned8BitInteger2signedByte(Color.blue(c)));
                output.putPixel(x, y, p);
            }
        }

        return true;
    }
}
