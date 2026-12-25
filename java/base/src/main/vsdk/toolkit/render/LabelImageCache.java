package vsdk.toolkit.render;

import java.util.ArrayList;
import java.util.HashMap;
import java.util.Map;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.media.image.RGBAImageUncompressed;
import vsdk.toolkit.render.gizmo.InputGizmo2DPainter;

/**
Keeps the label images that a renderer draws as textures, so a text is
rasterized only when it appears, and forgets the ones it stops drawing.

A renderer asks for the image of each label it draws in a frame (`get`), and
calls `releaseUnused` once the frame is drawn: the images not asked for since
the previous call are returned, for the renderer to delete their textures.
The cache also measures texts as its images draw them (it is the
`TextMeasurer` of `InputGizmo2DPainter`), so the layout of a
`Gizmo2DDrawList` matches the labels drawn over it.

Labels with an empty text are given a blank image, as an empty text can not
be rasterized.
*/
public class LabelImageCache implements InputGizmo2DPainter.TextMeasurer
{
    /// Text whose image gives the height of the labels of a font size
    private static final String HEIGHT_REFERENCE_TEXT = "0";
    private static final ColorRgb MEASURE_COLOR = new ColorRgb(1, 1, 1);

    /// BORROW: provider of the caller; must outlive this cache.
    private final LabelImageProvider providerRef;
    private HashMap<String, RGBAImageUncompressed> images;
    private HashMap<String, RGBAImageUncompressed> usedImages;
    private HashMap<String, int[]> sizes;
    private HashMap<String, int[]> usedSizes;

    /**
    @param providerRef rasterizer of the texts
    */
    /// BORROW: `providerRef`: kept in attribute `providerRef` (see its owner).
    public LabelImageCache(LabelImageProvider providerRef)
    {
        this.providerRef = providerRef;
        images = new HashMap<String, RGBAImageUncompressed>();
        usedImages = new HashMap<String, RGBAImageUncompressed>();
        sizes = new HashMap<String, int[]>();
        usedSizes = new HashMap<String, int[]>();
    }

    private static String keyOf(String text, ColorRgb color, int fontSize)
    {
        return fontSize + "|" + color.r() + "," + color.g() + "," + color.b() +
            "|" + text;
    }

    private static String visibleText(String text)
    {
        return text.isEmpty() ? " " : text;
    }

    /**
    @return the image of a label, created the first time it is asked for
    */
    /// BORROW (return): image of this cache; valid until `releaseUnused` or `releaseAll` gives it
    /// away.
    public RGBAImageUncompressed get(String text, ColorRgb color, int fontSize)
    {
        String key = keyOf(text, color, fontSize);
        /// BORROW: element of `usedImages`; valid in this method.
        RGBAImageUncompressed imageRef = usedImages.get(key);

        if ( imageRef != null ) {
            return imageRef;
        }
        imageRef = images.remove(key);
        if ( imageRef == null ) {
            imageRef = providerRef.createLabelImage(visibleText(text), color, fontSize);
        }
        usedImages.put(key, imageRef);
        return imageRef;
    }

    private int[] size(String text, int fontSize)
    {
        String key = fontSize + "|" + text;
        int[] size = usedSizes.get(key);

        if ( size != null ) {
            return size;
        }
        size = sizes.remove(key);
        if ( size == null ) {
            /// OWN: new image of the provider, made only to measure it; released at the end of this
            /// block.
            RGBAImageUncompressed image = providerRef.createLabelImage(
                visibleText(text), MEASURE_COLOR, fontSize);
            size = new int[] {image.getXSize(), image.getYSize()};
        }
        usedSizes.put(key, size);
        return size;
    }

    @Override
    public int getTextWidth(String text, int fontSize)
    {
        return size(text, fontSize)[0];
    }

    @Override
    public int getTextHeight(int fontSize)
    {
        return size(HEIGHT_REFERENCE_TEXT, fontSize)[1];
    }

    /**
    Ends a frame: forgets the images (and the measures) not used since the
    previous call.
    @return the images forgotten, whose textures must be released
    */
    public ArrayList<RGBAImageUncompressed> releaseUnused()
    {
        ArrayList<RGBAImageUncompressed> unused =
            new ArrayList<RGBAImageUncompressed>(images.values());

        images = usedImages;
        usedImages = new HashMap<String, RGBAImageUncompressed>();
        sizes = usedSizes;
        usedSizes = new HashMap<String, int[]>();
        return unused;
    }

    /**
    Forgets every image.
    @return the images forgotten, whose textures must be released
    */
    public ArrayList<RGBAImageUncompressed> releaseAll()
    {
        ArrayList<RGBAImageUncompressed> all =
            new ArrayList<RGBAImageUncompressed>(images.values());

        for ( Map.Entry<String, RGBAImageUncompressed> e : usedImages.entrySet() ) {
            all.add(e.getValue());
        }
        images.clear();
        usedImages.clear();
        sizes.clear();
        usedSizes.clear();
        return all;
    }
}
