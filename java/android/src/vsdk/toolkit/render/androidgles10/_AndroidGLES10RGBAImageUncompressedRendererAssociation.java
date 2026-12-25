package vsdk.toolkit.render.androidgles10;

// VitralSDK classes
import vsdk.toolkit.media.image.RGBAImageUncompressed;

public class _AndroidGLES10RGBAImageUncompressedRendererAssociation
extends AndroidGLES10Renderer
{
    private int glList;
    private RGBAImageUncompressed image;

    public int getGlList() {
        return glList;
    }

    public void setGlList(int value) {
        glList = value;
    }

    public RGBAImageUncompressed getImage() {
        return image;
    }

    public void setImage(RGBAImageUncompressed value) {
        image = value;
    }
}
