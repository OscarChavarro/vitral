package vsdk.toolkit.gui;

import java.io.File;
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.io.image.ImagePersistence;
import vsdk.toolkit.media.image.Image;
import vsdk.toolkit.media.image.RGBAImageUncompressed;
import vsdk.toolkit.media.image.RGBAPixel;
import vsdk.toolkit.media.image.RGBPixel;

/**
A button-like image of a head-up display: an image at a position of the
viewport, with an interaction area and the key that a click on it means.

The position follows the X11 geometry style: a negative coordinate is the
distance from the right (or bottom) border of the viewport to the right (or
bottom) border of the icon. The size of the interaction area is the given
one, or that of the image when it is 0 or less.
*/
public class HudIcon extends PresentationElement {
    /// Image to show, can be null
    /// OWN: part of this object; released with it, or in `HudIcon.setImage`.
    private RGBAImageUncompressed image;

    /// Position in the viewport, with 0, 0 at its top left corner; a
    /// negative value is measured from the right or bottom border
    private int x;
    private int y;

    /// Size of the interaction area; 0 or less means the size of the image
    private int xSize;
    private int ySize;

    /// Key code (see `KeyEvent`) that a click on the icon means
    private int keyEvent;

    /**
    @param x horizontal position, negative from the right border
    @param y vertical position, negative from the bottom border
    @param xSize width of the interaction area, 0 for that of the image
    @param ySize height of the interaction area, 0 for that of the image
    @param imageFilename image to show, or null for none
    @param keyEvent key code that a click on the icon means
    */
    public HudIcon(int x, int y, int xSize, int ySize, String imageFilename, int keyEvent)
    {
        this.x = x;
        this.y = y;
        this.xSize = xSize;
        this.ySize = ySize;
        this.keyEvent = keyEvent;
        image = null;
        if ( imageFilename != null ) {
            loadImage(imageFilename);
        }
    }

    private void loadImage(String imageFilename)
    {
        try {
            image = ImagePersistence.importRGBA(new File(imageFilename));
        }
        catch ( Exception e ) {
            Logger.reportMessageWithException(this, VSDK.WARNING, "HudIcon",
                "Image not found", e);
            image = null;
            return;
        }
        if ( xSize == 0 ) {
            xSize = image.getXSize();
        }
        if ( ySize == 0 ) {
            ySize = image.getYSize();
        }
    }

    /**
    @return the width of the interaction area: the given one, or that of the
    image when it is 0 or less (0 without image)
    */
    private int effectiveXSize()
    {
        if ( xSize > 0 || image == null ) {
            return Math.max(xSize, 0);
        }
        return image.getXSize();
    }

    /**
    @return the height of the interaction area: the given one, or that of the
    image when it is 0 or less (0 without image)
    */
    private int effectiveYSize()
    {
        if ( ySize > 0 || image == null ) {
            return Math.max(ySize, 0);
        }
        return image.getYSize();
    }

    /**
    @return the coordinate of the left (or top) border of the icon in a
    viewport of the given size, resolving a negative position from the
    right (or bottom) border
    */
    private static int resolve(int position, int size, int viewportSize)
    {
        if ( position < 0 ) {
            return viewportSize - size + position;
        }
        return position;
    }

    /**
    Given a (x, y) coordinate in screen reference system (with 0, 0 coordinate
    on top left corner of screen), this method determines if that coordinate
    falls between current hud icon.
    @param inX horizontal coordinate
    @param inY vertical coordinate
    @param c camera whose viewport holds the icon
    @return true if current coordinate lies inside HudIcon with respect to
    camera's viewport configuration, false otherwise
    */
    public boolean doIntersection(int inX, int inY, Camera c)
    {
        return doIntersectionWithMargin(inX, inY, 0, c);
    }

    /**
    Given a (x, y) coordinate in screen reference system (with 0, 0 coordinate
    on top left corner of screen), this method determines if that coordinate
    falls between current hud icon. This version takes into account a gravity
    range around base rectangles.
    @param inX horizontal coordinate
    @param inY vertical coordinate
    @param gravity pixels added around the interaction area
    @param c camera whose viewport holds the icon
    @return true if current coordinate lies inside HudIcon with respect to
    camera's viewport configuration, false otherwise
    */
    public boolean doIntersectionWithGravity(int inX, int inY, int gravity,
        Camera c)
    {
        return doIntersection(inX, inY, c) ||
            doIntersectionWithMargin(inX, inY, gravity, c);
    }

    private boolean doIntersectionWithMargin(int inX, int inY, int margin,
        Camera c)
    {
        int currentXSize = effectiveXSize();
        int currentYSize = effectiveYSize();
        int xx = resolve(x, currentXSize, (int)c.getViewportXSize());
        int yy = resolve(y, currentYSize, (int)c.getViewportYSize());

        return inX >= xx - margin && inX <= xx + margin + currentXSize &&
            inY >= yy - margin && inY <= yy + margin + currentYSize;
    }

    /**
    Generates a segment of HTML1 code to encode current icon over a map for
    simple image interaction.
    @param baseUrl prefix of the link, followed by the name of the key
    @return a string representing contents
    */
    public String getMapTag(String baseUrl)
    {
        return "    <AREA SHAPE=\"rect\" COORDS=\"" +
                getX() + ", " +
                getY() + ", " +
                (getX() + xSize) + ", " +
                (getY() + ySize) + "\" HREF=\"" +
                baseUrl + KeyEvent.getKeyName(getKeyEvent()) + "\" " +
                "style=\"cursor: default;\"" +
                "/>";
    }

    /**
    Draws the opaque pixels of the image (alpha over 250) over an output
    image, at the position of the icon in it; the pixels that fall outside
    the output image are skipped.
    @param outputRef Image to where pixels will be drawn
    */
    /// BORROW: `outputRef`: valid during the call.
    public void overWritePixels(Image outputRef)
    {
        if ( image == null ) {
            return;
        }

        int myXSize = image.getXSize();
        int myYSize = image.getYSize();
        int left = resolve(x, myXSize, outputRef.getXSize());
        int top = resolve(y, myYSize, outputRef.getYSize());
        int xi, yi;
        RGBAPixel origin = new RGBAPixel();
        RGBPixel target = new RGBPixel();

        for ( xi = 0; xi < myXSize; xi++ ) {
            int outX = xi + left;
            if ( outX < 0 || outX >= outputRef.getXSize() ) {
                continue;
            }
            for ( yi = 0; yi < myYSize; yi++ ) {
                int outY = yi + top;
                if ( outY < 0 || outY >= outputRef.getYSize() ) {
                    continue;
                }
                image.getPixelRgba(xi, yi, origin);
                if ( VSDK.signedByte2unsignedInteger(origin.getA()) > 250 ) {
                    target.setR(origin.getR());
                    target.setG(origin.getG());
                    target.setB(origin.getB());
                    outputRef.putPixelRgb(outX, outY, target);
                }
            }
        }
    }

    /**
    @return the image
    */
    /// BORROW (return): attribute `image`.
    public RGBAImageUncompressed getImage() {
        return image;
    }

    /**
    @param image the image to set
    */
    /// OWN: `image`: ownership passes to this icon; released when it is replaced, or with it.
    public void setImage(RGBAImageUncompressed image) {
        this.image = image;
    }

    @Override
    public String toString()
    {
        return "ICON -> x:" + getX() + " y: " + getY() + " xSize: " +
            xSize + " ySize: " + ySize +
            " img: " + (image != null ? "LOADED" : "null") +
            " keyEvent: " + KeyEvent.getKeyName(getKeyEvent()) + "\n";
    }

    /**
    @return the x
    */
    public int getX() {
        return x;
    }

    /**
    @param x the x to set
    */
    public void setX(int x) {
        this.x = x;
    }

    /**
    @return the y
    */
    public int getY() {
        return y;
    }

    /**
    @param y the y to set
    */
    public void setY(int y) {
        this.y = y;
    }

    /**
    @return the key code that a click on the icon means
    */
    public int getKeyEvent() {
        return keyEvent;
    }
}
