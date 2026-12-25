package vsdk.toolkit.render.androidgles10;

// Java classes
import java.util.ArrayList;

// Android classes: OpenGL ES 2.0
import android.opengl.GLES10;

// VSDK classes
import vsdk.toolkit.media.image.RGBAImageUncompressed;

public class AndroidGLES10RGBAImageUncompressedRenderer extends AndroidGLES10Renderer
{
    private static ArrayList<_AndroidGLES10RGBAImageUncompressedRendererAssociation> compiledImages;

    static {
        compiledImages = new ArrayList<_AndroidGLES10RGBAImageUncompressedRendererAssociation>();
    }

    public static int activate(RGBAImageUncompressed img)
    {
        int list = activateBase(img);

        return list;
    }

    private static int activateBase(RGBAImageUncompressed img)
    {
        //- 1. Initialization of texture parameters -----------------------
        int x_tam = img.getXSize();
        int y_tam = img.getYSize();
        int lists[] = new int[1];

        if ( (x_tam % 4) == 0 ) {
            GLES10.glPixelStorei(GLES10.GL_UNPACK_ALIGNMENT, 4);
          }
          else if ( (x_tam % 2) == 0 ) {
            GLES10.glPixelStorei(GLES10.GL_UNPACK_ALIGNMENT, 2);
          }
          else {
            GLES10.glPixelStorei(GLES10.GL_UNPACK_ALIGNMENT, 1);
        }

        //- 2. Seek if there is a precompiled glList for this image -------
        boolean glListIsCompiled = false;
        _AndroidGLES10RGBAImageUncompressedRendererAssociation item = null;

        int i;
        for ( i = 0; i < compiledImages.size(); i++ ) {
            item = compiledImages.get(i);
            if ( item.getImage() == img ) {
                glListIsCompiled = true;
                break;
            }
        }

        //- 3. If there is no glList, create it ---------------------------
        GLES10.glBlendFunc(GLES10.GL_SRC_ALPHA, GLES10.GL_ONE_MINUS_SRC_ALPHA);
        GLES10.glEnable(GLES10.GL_BLEND);
        if ( glListIsCompiled == false ) {
            //----
            item = new _AndroidGLES10RGBAImageUncompressedRendererAssociation();
            item.setImage(img);
            item.setGlList(1);
            compiledImages.add(item);

            //----
            GLES10.glGenTextures(1, lists, 0);
            item.setGlList(lists[0]);
            GLES10.glBindTexture(GLES10.GL_TEXTURE_2D, item.getGlList());

            GLES10.glTexImage2D(
                GLES10.GL_TEXTURE_2D, 0, GLES10.GL_RGBA, x_tam, y_tam, 0, GLES10.GL_RGBA,
                GLES10.GL_UNSIGNED_BYTE, item.getImage().getRawImageDirectBuffer());
            checkGlError("glTexImage2D");
        }

        //- 4. Use the image's glList -------------------------------------
        GLES10.glBindTexture(GLES10.GL_TEXTURE_2D, item.getGlList());

        return item.getGlList();
    }
    
    public static void disable(RGBAImageUncompressed img)
    {
        //- 1. Seek if there is a precompiled glList for this image -------
        boolean glListIsCompiled = false;
        _AndroidGLES10RGBAImageUncompressedRendererAssociation item = null;

        int i;
        for ( i = 0; i < compiledImages.size(); i++ ) {
            item = compiledImages.get(i);
            if ( item.getImage() == img ) {
                glListIsCompiled = true;
                break;
            }
        }

        //- 2. If there is a glList, delete it ----------------------------
        if ( glListIsCompiled != false && item != null ) {
            int arr[] = {item.getGlList()};
            GLES10.glDeleteTextures(1, arr, 0);
        }
    }

}
