#ifndef __CUBE_MAP_BACKGROUND__
#define __CUBE_MAP_BACKGROUND__

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Df.h"
#include "vsdk/toolkit/environment/background/Background.h"
#include "vsdk/toolkit/media/image/RGBAPixel.h"

class Box;
class Camera;
class RGBAImageUncompressed;

/**
Background defined by the six faces of a cube map, as somebody inside the cube
sees each one: front (+y), right (+x), back (-y), left (-x), down (-z) and up
(+z). The bottom of the up image and the top of the down image are next to the
front one. Images and camera are referenced, not owned.
*/
class CubeMapBackground : public Background {
public:
    static const int SIDE_COUNT = 6;
    // Places in the array of images
    static const int FRONT = 0;
    static const int RIGHT = 1;
    static const int BACK = 2;
    static const int LEFT = 3;
    static const int DOWN = 4;
    static const int UP = 5;

private:
    /// BORROW: images of the caller, usually in `SimpleScene::addImage`; must outlive this
    /// background; never deleted here.
    RGBAImageUncompressed* imagesRef[SIDE_COUNT];
    /// BORROW: camera of the caller; must outlive this background; never deleted here.
    Camera* cameraRef;
    /// OWN: deleted in `CubeMapBackground::~CubeMapBackground`.
    Box* boundingCube;

    int classifyPlane(const Vector3Dd& normal) const;

    CubeMapBackground(const CubeMapBackground& other);
    CubeMapBackground& operator=(const CubeMapBackground& other);

public:
    /// BORROW: `cameraRef`: kept in attribute `cameraRef` (see its owner); never deleted here.
    /// BORROW: `frontRef`, `rightRef`, `backRef`, `leftRef`, `downRef`, `upRef`: image of the
    /// caller, kept in `imagesRef`; must outlive this background; never deleted here.
    CubeMapBackground(Camera* cameraRef,
                      RGBAImageUncompressed* frontRef,
                      RGBAImageUncompressed* rightRef,
                      RGBAImageUncompressed* backRef,
                      RGBAImageUncompressed* leftRef,
                      RGBAImageUncompressed* downRef,
                      RGBAImageUncompressed* upRef);
    virtual ~CubeMapBackground();

    /**
    @param d viewing direction
    @return color as viewed in given direction
    */
    virtual ColorRgb colorInDireccion(const Vector3Dd& d) override;

    /**
    The pixel seen in a direction, with bilinear interpolation between the
    centers of the pixels of its image. It never goes out of that image, while
    `colorInDireccion` mixes each border with the opposite one.
    @param direction not null, of any length
    @return black and transparent if the image is missing
    */
    RGBAPixel sampleInsideImage(const Vector3Df& direction) const;

    /**
    An image as a face of the cube maps of the graphics cards (OpenGL, Vulkan
    and Direct3D), which are seen from outside of the cube: the four images
    around are turned half around, and those of up and down stay as they are.
    The axes of those cube maps are the ones of OpenGL, with y up: the programs
    look for the direction (x, z, -y), and the faces +X, -X, +Y, -Y, +Z and -Z
    are `RIGHT`, `LEFT`, `UP`, `DOWN`, `BACK` and `FRONT`.
    @param side `FRONT`, `RIGHT`...
    */
    /// OWN (return): new object, or null if the image is missing; the caller deletes it.
    RGBAImageUncompressed* createCubeMapFace(int side) const;

    /**
    @return array of 6 images: front, right, back, left, down and up
    */
    /// BORROW (return): array `images`; never deleted by the caller.
    RGBAImageUncompressed* const* getImages() const;
    /// BORROW (return): attribute `cameraRef`; never deleted by the caller.
    Camera* getCamera() const;
    /// BORROW: `cameraRef`: kept in attribute `cameraRef` (see its owner); never deleted here.
    void setCamera(Camera* cameraRef);
};

#endif
