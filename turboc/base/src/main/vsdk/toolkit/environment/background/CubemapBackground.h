#ifndef __CUBEMAP_BACKGROUND__
#define __CUBEMAP_BACKGROUND__

#include "vsdk/toolkit/environment/background/Background.h"

class Box;
class Camera;
class RGBAImageUncompressed;

/**
Background defined by the six faces of a cube map. Images and camera are
referenced, not owned.
*/
class CubemapBackground : public Background {
private:
    /// BORROW: images of the caller, usually in `SimpleScene::addImage`; must outlive this
    /// background; never deleted here.
    RGBAImageUncompressed* imagesRef[6];
    /// BORROW: camera of the caller; must outlive this background; never deleted here.
    Camera* cameraRef;
    /// OWN: deleted in `CubemapBackground::~CubemapBackground`.
    Box* boundingCube;

    int classifyPlane(const Vector3Dd& normal) const;

    CubemapBackground(const CubemapBackground& other);
    CubemapBackground& operator=(const CubemapBackground& other);

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    /// BORROW: `cameraRef`: kept in attribute `cameraRef` (see its owner); never deleted here.
    /// BORROW: `frontRef`, `rightRef`, `backRef`, `leftRef`, `downRef`, `upRef`: image of the
    /// caller, kept in `imagesRef`; must outlive this background; never deleted here.
    CubemapBackground(Camera* cameraRef,
                      RGBAImageUncompressed* frontRef,
                      RGBAImageUncompressed* rightRef,
                      RGBAImageUncompressed* backRef,
                      RGBAImageUncompressed* leftRef,
                      RGBAImageUncompressed* downRef,
                      RGBAImageUncompressed* upRef);
    virtual ~CubemapBackground();

    /**
    @param d viewing direction
    @return color as viewed in given direction
    */
    virtual ColorRgb colorInDireccion(const Vector3Dd& d);

    /**
    @return array of 6 images: front, right, back, left, down and up
    */
    /// BORROW (return): array `imagesRef`; never deleted by the caller.
    RGBAImageUncompressed* const* getImages() const;
    /// BORROW (return): attribute `cameraRef`; never deleted by the caller.
    Camera* getCamera() const;
    /// BORROW: `cameraRef`: kept in attribute `cameraRef` (see its owner); never deleted here.
    void setCamera(Camera* cameraRef);
};

#endif
