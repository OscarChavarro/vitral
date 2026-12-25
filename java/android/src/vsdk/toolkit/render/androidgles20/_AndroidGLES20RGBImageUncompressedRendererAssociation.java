package vsdk.toolkit.render.androidgles20;

// VitralSDK classes
import vsdk.toolkit.media.image.RGBImageUncompressed;

public class _AndroidGLES20RGBImageUncompressedRendererAssociation
extends AndroidGLES20Renderer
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
