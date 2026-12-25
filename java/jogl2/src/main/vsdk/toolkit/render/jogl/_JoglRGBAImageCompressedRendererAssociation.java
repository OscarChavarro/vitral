package vsdk.toolkit.render.jogl;

import vsdk.toolkit.media.image.RGBAImageCompressed;

public class _JoglRGBAImageCompressedRendererAssociation extends Jogl2Renderer
{
    private int glList;
    private RGBAImageCompressed image;

    public int getGlList() {
        return glList;
    }

    public void setGlList(int value) {
        glList = value;
    }

    public RGBAImageCompressed getImage() {
        return image;
    }

    public void setImage(RGBAImageCompressed value) {
        image = value;
    }
}
