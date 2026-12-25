#include "java/io/File.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/gui/HudIcon.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/media/image/RGBAPixel.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"

HudIcon::HudIcon(int x, int y, int xSize, int ySize,
    const char* imageFilenameRef, int keyEvent) :
    image(NULL), x(x), y(y), xSize(xSize), ySize(ySize), keyEvent(keyEvent)
{
    if ( imageFilenameRef != NULL ) {
        loadImage(imageFilenameRef);
    }
}

HudIcon::~HudIcon()
{
    delete image;
}

/**
Turbo C++ port note: Java catches the exception of a file that cannot be
read; here `ImagePersistence::importRGBA` gives null, or an empty image for
a format without transparency, and both mean that there is no image.
*/
void HudIcon::loadImage(const char* imageFilenameRef)
{
    /// OWN: deleted in this function, handed to `image`.
    RGBAImageUncompressed* loaded =
        ImagePersistence::importRGBA(File(imageFilenameRef));
    if ( loaded == NULL || loaded->getXSize() <= 0 ||
         loaded->getYSize() <= 0 ) {
        delete loaded;
        Logger::reportMessage("HudIcon", Logger::WARNING, "HudIcon",
            "Image not found");
        return;
    }
    image = loaded;
    if ( xSize == 0 ) {
        xSize = image->getXSize();
    }
    if ( ySize == 0 ) {
        ySize = image->getYSize();
    }
}

int HudIcon::effectiveXSize() const
{
    if ( xSize > 0 || image == NULL ) {
        return xSize > 0 ? xSize : 0;
    }
    return image->getXSize();
}

int HudIcon::effectiveYSize() const
{
    if ( ySize > 0 || image == NULL ) {
        return ySize > 0 ? ySize : 0;
    }
    return image->getYSize();
}

int HudIcon::resolve(int position, int size, int viewportSize)
{
    if ( position < 0 ) {
        return viewportSize - size + position;
    }
    return position;
}

BOOLEAN HudIcon::doIntersection(int inX, int inY, const Camera& c) const
{
    return doIntersectionWithMargin(inX, inY, 0, c);
}

BOOLEAN HudIcon::doIntersectionWithGravity(int inX, int inY, int gravity,
    const Camera& c) const
{
    return doIntersection(inX, inY, c) ||
        doIntersectionWithMargin(inX, inY, gravity, c);
}

BOOLEAN HudIcon::doIntersectionWithMargin(int inX, int inY, int margin,
    const Camera& c) const
{
    int currentXSize = effectiveXSize();
    int currentYSize = effectiveYSize();
    int xx = resolve(x, currentXSize, (int)c.getViewportXSize());
    int yy = resolve(y, currentYSize, (int)c.getViewportYSize());

    return inX >= xx - margin && inX <= xx + margin + currentXSize &&
        inY >= yy - margin && inY <= yy + margin + currentYSize;
}

String HudIcon::getMapTag(const String& baseUrl) const
{
    return String("    <AREA SHAPE=\"rect\" COORDS=\"") +
        String::valueOf(getX()) + ", " +
        String::valueOf(getY()) + ", " +
        String::valueOf(getX() + xSize) + ", " +
        String::valueOf(getY() + ySize) + "\" HREF=\"" +
        baseUrl + KeyEvent::getKeyName(getKeyEvent()) + "\" " +
        "style=\"cursor: default;\"" +
        "/>";
}

void HudIcon::overWritePixels(Image* outputRef) const
{
    if ( image == NULL ) {
        return;
    }

    int myXSize = image->getXSize();
    int myYSize = image->getYSize();
    int left = resolve(x, myXSize, outputRef->getXSize());
    int top = resolve(y, myYSize, outputRef->getYSize());
    RGBAPixel origin;
    RGBPixel target;
    int xi;
    int yi;
    int outX;
    int outY;

    for ( xi = 0; xi < myXSize; xi++ ) {
        outX = xi + left;
        if ( outX < 0 || outX >= outputRef->getXSize() ) {
            continue;
        }
        for ( yi = 0; yi < myYSize; yi++ ) {
            outY = yi + top;
            if ( outY < 0 || outY >= outputRef->getYSize() ) {
                continue;
            }
            image->getPixelRgba(xi, yi, &origin);
            if ( (int)(unsigned char)origin.getA() > 250 ) {
                target.setR(origin.getR());
                target.setG(origin.getG());
                target.setB(origin.getB());
                outputRef->putPixelRgb(outX, outY, &target);
            }
        }
    }
}

RGBAImageUncompressed* HudIcon::getImage() const
{
    return image;
}

void HudIcon::setImage(RGBAImageUncompressed* newImage)
{
    if ( newImage != image ) {
        delete image;
    }
    image = newImage;
}

String HudIcon::toString() const
{
    return String("ICON -> x:") + String::valueOf(getX()) +
        " y: " + String::valueOf(getY()) +
        " xSize: " + String::valueOf(xSize) +
        " ySize: " + String::valueOf(ySize) +
        " img: " + (image != NULL ? "LOADED" : "null") +
        " keyEvent: " + KeyEvent::getKeyName(getKeyEvent()) + "\n";
}

int HudIcon::getX() const { return x; }
void HudIcon::setX(int value) { x = value; }
int HudIcon::getY() const { return y; }
void HudIcon::setY(int value) { y = value; }
int HudIcon::getKeyEvent() const { return keyEvent; }

const Class HudIcon::CLASS = { "HudIcon", &PresentationElement::CLASS };

const Class *
HudIcon::getClass() const
{
    return &CLASS;
}
