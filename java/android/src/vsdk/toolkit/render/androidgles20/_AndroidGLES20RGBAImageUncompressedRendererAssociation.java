package vsdk.toolkit.render.androidgles20;

// VitralSDK classes
import vsdk.toolkit.media.image.RGBAImageUncompressed;

public class _AndroidGLES20RGBAImageUncompressedRendererAssociation
extends AndroidGLES20Renderer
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
