#ifndef __FIXED_BACKGROUND__
#define __FIXED_BACKGROUND__

#include "vsdk/toolkit/environment/background/Background.h"

class Camera;
class RGBAImageUncompressed;

/**
Background defined by a fixed image. Image and camera are referenced, not
owned.
*/
class FixedBackground : public Background {
private:
    /// BORROW: image of the caller; must outlive this background; never deleted here.
    RGBAImageUncompressed* imageRef;
    /// BORROW: camera of the caller; must outlive this background; never deleted here.
    Camera* cameraRef;

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    /// BORROW: `cameraRef`: kept in attribute `cameraRef` (see its owner); never deleted here.
    /// BORROW: `imageRef`: kept in attribute `imageRef` (see its owner); never deleted here.
    FixedBackground(Camera* cameraRef, RGBAImageUncompressed* imageRef);
    virtual ~FixedBackground() {}

    /// BORROW: `imageRef`: kept in attribute `imageRef` (see its owner); never deleted here.
    void setImage(RGBAImageUncompressed* imageRef);
    /// BORROW (return): attribute `imageRef`; never deleted by the caller.
    RGBAImageUncompressed* getImage() const;

    /**
    The image covers the viewport of the camera: the projector ray of the pixel
    (x, y) gives the texel at the same relative position of the image.

    PRE: updateVectors() must be called on the camera after changing it.
    @param d viewing direction
    @return color as viewed in given direction from the camera, black if that
    direction does not cross the viewport. All the projectors of an orthogonal
    camera have the same direction, which gives the center of the image.
    */
    virtual ColorRgb colorInDireccion(const Vector3Dd& d);

    /// BORROW (return): attribute `cameraRef`; never deleted by the caller.
    Camera* getCamera() const;
};

#endif
