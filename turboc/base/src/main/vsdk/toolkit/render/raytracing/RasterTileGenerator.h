#ifndef __RASTER_TILE_GENERATOR__
#define __RASTER_TILE_GENERATOR__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/raytracing/RasterTileGenerationStrategy.h"

class Image;
class RasterTileArea;

class RasterTileGenerator {
  private:
    RasterTileGenerationStrategy strategy;
    /// BORROW: image of the caller; must outlive this object; never deleted here.
    Image* imageRef;
    int startX;
    int startY;
    int width;
    int height;
    int numberOfThreads;
    ArrayList<RasterTileArea> tiles;

    void initialize();
    ArrayList<RasterTileArea> generateTiles() const;
    ArrayList<RasterTileArea> generateLinearTiles() const;
    ArrayList<RasterTileArea> generateSerialTile() const;

  public:
    /// BORROW: `imageRef`: kept in attribute `imageRef` (see its owner); never deleted here.
    RasterTileGenerator(
        RasterTileGenerationStrategy strategy,
        Image* imageRef,
        int width,
        int height,
        int numberOfThreads);

    /// BORROW: `imageRef`: kept in attribute `imageRef` (see its owner); never deleted here.
    RasterTileGenerator(
        RasterTileGenerationStrategy strategy,
        Image* imageRef,
        int startX,
        int startY,
        int width,
        int height,
        int numberOfThreads);

    const ArrayList<RasterTileArea>& getTiles() const;
};

#endif
