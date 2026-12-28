#ifndef __SPHERE_MAP_BACKGROUND__
#define __SPHERE_MAP_BACKGROUND__

#include "vsdk/toolkit/environment/background/Background.h"

class Camera;
class CubeMapBackground;
class RGBAImageUncompressed;
class Sphere;

/**
Background defined by a sphere map: one image of a mirror ball, seen from far
away by somebody who looks to the front (+y), with +x at the right and +z up.
It has every direction: the middle of the ball shows the back (-y), and its
border the front, where the image has few pixels and so the background is
blurred. It is the image of the `GL_SPHERE_MAP` texture coordinates of
OpenGL. Image and camera are referenced, not owned.
*/
class SphereMapBackground : public Background {
private:
    /// Pixels at the border of the ball that are not used, as they are mixed with what is out of it
    enum { BORDER_DIAMETER = 3 };

    /// BORROW: image of the caller, usually in `SimpleScene::addImage`; must outlive this
    /// background; never deleted here.
    RGBAImageUncompressed* imageRef;
    /// BORROW: camera of the caller; must outlive this background; never deleted here.
    Camera* cameraRef;
    /// OWN: deleted in `SphereMapBackground::~SphereMapBackground`.
    Sphere* boundingSphere;

    SphereMapBackground(const SphereMapBackground& other);
    SphereMapBackground& operator=(const SphereMapBackground& other);

public:
    static const Class CLASS;
    virtual const Class* getClass() const;
    /// BORROW: `cameraRef`: kept in attribute `cameraRef` (see its owner); never deleted here.
    /// BORROW: `imageRef`: kept in attribute `imageRef` (see its owner); never deleted here.
    SphereMapBackground(Camera* cameraRef, RGBAImageUncompressed* imageRef);
    virtual ~SphereMapBackground();

    /**
    The ray from the center of a sphere around the scene hits it at a point,
    whose texture coordinates are those of the pixel of the ball that reflects
    that point.
    @param d viewing direction
    @return color as viewed in given direction; black without an image or a
    direction
    */
    virtual ColorRgb colorInDireccion(const Vector3Dd& d);

    /**
    The ball that reflects the surroundings of a cube map.
    @param size width and height of the image
    @return the ball, which touches the borders of the image, over black
    */
    /// OWN (return): new object; the caller deletes it.
    static RGBAImageUncompressed* createImage(const CubeMapBackground& surroundings, int size);

    /// BORROW (return): attribute `imageRef`; never deleted by the caller.
    RGBAImageUncompressed* getImage() const;
    /// BORROW: `imageRef`: kept in attribute `imageRef` (see its owner); never deleted here.
    void setImage(RGBAImageUncompressed* imageRef);
    /// BORROW (return): attribute `cameraRef`; never deleted by the caller.
    Camera* getCamera() const;
    /// BORROW: `cameraRef`: kept in attribute `cameraRef` (see its owner); never deleted here.
    void setCamera(Camera* cameraRef);
};

#endif
