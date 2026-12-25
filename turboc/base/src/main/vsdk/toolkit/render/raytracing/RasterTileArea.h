#ifndef __RASTER_TILE_AREA__
#define __RASTER_TILE_AREA__

class Image;

class RasterTileArea {
private:
    /// BORROW: image of the caller; must outlive this object; never deleted here.
    Image* imageRef;
    int startX;
    int startY;
    int width;
    int height;

public:
    // Only used by ArrayList
    RasterTileArea();
    /// BORROW: `imageRef`: kept in attribute `imageRef` (see its owner); never deleted here.
    RasterTileArea(Image* imageRef, int startX, int startY, int width, int height);

    /// BORROW (return): attribute `imageRef`; never deleted by the caller.
    Image* getImage() const;
    int getStartX() const;
    int getStartY() const;
    int getWidth() const;
    int getHeight() const;
    int getEndX() const;
    int getEndY() const;
};

#endif
