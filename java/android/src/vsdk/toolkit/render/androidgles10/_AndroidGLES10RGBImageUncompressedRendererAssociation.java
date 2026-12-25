package vsdk.toolkit.render.androidgles10;

// VitralSDK classes
import vsdk.toolkit.media.image.RGBImageUncompressed;

public class _AndroidGLES10RGBImageUncompressedRendererAssociation
extends AndroidGLES10Renderer
{
    private int glList;
    private RGBImageUncompressed image;

    public int getGlList() {
        return glList;
    }

    public void setGlList(int value) {
        glList = value;
    }

    public RGBImageUncompressed getImage() {
        return image;
    }

    public void setImage(RGBImageUncompressed value) {
        image = value;
    }
}
