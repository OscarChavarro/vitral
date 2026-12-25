package vsdk.toolkit.render.jogl;

// JOGL classes
import com.jogamp.opengl.util.texture.Texture;

// VitralSDK classes
import vsdk.toolkit.media.image.RGBAImageUncompressed;

public class _JoglRGBAImageUncompressedRendererAssociation extends Jogl2Renderer
{
    private int glList;
    private Texture renderer;
    private RGBAImageUncompressed image;

    public int getGlList() {
        return glList;
    }

    public void setGlList(int value) {
        glList = value;
    }

    public Texture getRenderer() {
        return renderer;
    }

    public void setRenderer(Texture value) {
        renderer = value;
    }

    public RGBAImageUncompressed getImage() {
        return image;
    }

    public void setImage(RGBAImageUncompressed value) {
        image = value;
    }
}
