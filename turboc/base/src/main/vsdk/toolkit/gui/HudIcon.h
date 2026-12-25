#ifndef __HUD_ICON__
#define __HUD_ICON__

#include "java/lang/String.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/gui/PresentationElement.h"
#include "vsdk/toolkit/media/image/Image.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"

/**
A button-like image of a head-up display: an image at a position of the
viewport, with an interaction area and the key that a click on it means.

The position follows the X11 geometry style: a negative coordinate is the
distance from the right (or bottom) border of the viewport to the right (or
bottom) border of the icon. The size of the interaction area is the given
one, or that of the image when it is 0 or less.

Turbo C++ port note: the icon owns its image, and deletes it when it is replaced
or when the icon is destroyed.
*/
class HudIcon : public PresentationElement {
private:
    /// Image to show, can be null
    /// OWN: deleted in `HudIcon::setImage`, `HudIcon::~HudIcon`.
    RGBAImageUncompressed* image;

    /// Position in the viewport, with 0, 0 at its top left corner; a
    /// negative value is measured from the right or bottom border
    int x;
    int y;

    /// Size of the interaction area; 0 or less means the size of the image
    int xSize;
    int ySize;

    /// Key code (see `KeyEvent`) that a click on the icon means
    int keyEvent;

    HudIcon(const HudIcon& other);
    HudIcon& operator=(const HudIcon& other);

    /// BORROW: `imageFilenameRef`: valid during the call; never deleted here.
    void loadImage(const char* imageFilenameRef);
    int effectiveXSize() const;
    int effectiveYSize() const;
    static int resolve(int position, int size, int viewportSize);
    BOOLEAN doIntersectionWithMargin(int inX, int inY, int margin,
        const Camera& c) const;

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    /**
    @param x horizontal position, negative from the right border
    @param y vertical position, negative from the bottom border
    @param xSize width of the interaction area, 0 for that of the image
    @param ySize height of the interaction area, 0 for that of the image
    @param imageFilenameRef image to show, or null for none
    @param keyEvent key code that a click on the icon means
    */
    /// BORROW: `imageFilenameRef`: valid during the call; never deleted here.
    HudIcon(int x, int y, int xSize, int ySize, const char* imageFilenameRef,
        int keyEvent);
    virtual ~HudIcon();

    /**
    Given a (x, y) coordinate in screen reference system (with 0, 0
    coordinate on top left corner of screen), this method determines if that
    coordinate falls between current hud icon.
    @param inX horizontal coordinate
    @param inY vertical coordinate
    @param c camera whose viewport holds the icon
    @return TRUE if current coordinate lies inside HudIcon with respect to
    camera's viewport configuration, FALSE otherwise
    */
    BOOLEAN doIntersection(int inX, int inY, const Camera& c) const;

    /**
    As `doIntersection`, taking into account a gravity range around the
    interaction area.
    @param gravity pixels added around the interaction area
    */
    BOOLEAN doIntersectionWithGravity(int inX, int inY, int gravity,
        const Camera& c) const;

    /**
    Generates a segment of HTML1 code to encode current icon over a map for
    simple image interaction.
    @param baseUrl prefix of the link, followed by the name of the key
    @return a string representing contents
    */
    String getMapTag(const String& baseUrl) const;

    /**
    Draws the opaque pixels of the image (alpha over 250) over an output
    image, at the position of the icon in it; the pixels that fall outside
    the output image are skipped.
    @param outputRef Image to where pixels will be drawn
    */
    /// BORROW: `outputRef`: valid during the call; never deleted here.
    void overWritePixels(Image* outputRef) const;

    /// BORROW (return): attribute `image`; never deleted by the caller.
    RGBAImageUncompressed* getImage() const;

    /**
    @param image the image to show, owned by the icon from now on; the
    previous one is deleted
    */
    /// OWN: `image`: ownership passes to this icon; deleted when replaced or in the destructor.
    void setImage(RGBAImageUncompressed* image);

    String toString() const;
    int getX() const;
    void setX(int x);
    int getY() const;
    void setY(int y);

    /**
    @return the key code that a click on the icon means
    */
    int getKeyEvent() const;
};

#endif
