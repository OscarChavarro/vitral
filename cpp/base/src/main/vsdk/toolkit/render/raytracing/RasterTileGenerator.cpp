#include "java/lang/IllegalArgumentException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/media/image/Image.h"
#include "vsdk/toolkit/render/raytracing/RasterTileArea.h"
#include "vsdk/toolkit/render/raytracing/RasterTileGenerator.h"

RasterTileGenerator::RasterTileGenerator(
    RasterTileGenerationStrategy strategyIn,
    Image* imageInRef,
    int widthIn,
    int heightIn,
    int numberOfThreadsIn)
    : RasterTileGenerator(strategyIn, imageInRef, 0, 0, widthIn, heightIn, numberOfThreadsIn)
{
}

RasterTileGenerator::RasterTileGenerator(
    RasterTileGenerationStrategy strategyIn,
    Image* imageInRef,
    int startXIn,
    int startYIn,
    int widthIn,
    int heightIn,
    int numberOfThreadsIn)
    : strategy(strategyIn), imageRef(imageInRef), startX(startXIn), startY(startYIn),
      width(widthIn), height(heightIn), numberOfThreads(numberOfThreadsIn)
{
    if ( imageRef == 0 ) {
        Logger::reportMessage("RasterTileGenerator", Logger::ERROR, "RasterTileGenerator", "image can not be null");
        throw java::IllegalArgumentException("image can not be null");
    }
    if ( startX < 0 || startY < 0 ) {
        Logger::reportMessage("RasterTileGenerator", Logger::ERROR, "RasterTileGenerator", "origin must be >= 0");
        throw java::IllegalArgumentException("origin must be >= 0");
    }
    if ( width <= 0 || height <= 0 ) {
        Logger::reportMessage("RasterTileGenerator", Logger::ERROR, "RasterTileGenerator", "width/height must be > 0");
        throw java::IllegalArgumentException("width/height must be > 0");
    }
    if ( startX + width > imageRef->getXSize() || startY + height > imageRef->getYSize() ) {
        Logger::reportMessage("RasterTileGenerator", Logger::ERROR, "RasterTileGenerator", "requested tile area must be inside image");
        throw java::IllegalArgumentException("requested tile area must be inside image");
    }
    if ( numberOfThreads <= 0 ) {
        Logger::reportMessage("RasterTileGenerator", Logger::ERROR, "RasterTileGenerator", "numberOfThreads must be > 0");
        throw java::IllegalArgumentException("numberOfThreads must be > 0");
    }
    tiles = generateTiles();
}

const java::ArrayList<RasterTileArea>& RasterTileGenerator::getTiles() const {
    return tiles;
}

java::ArrayList<RasterTileArea> RasterTileGenerator::generateTiles() const
{
    if ( strategy == RasterTileGenerationStrategy::LINEAR ) return generateLinearTiles();
    return generateSerialTile();
}

java::ArrayList<RasterTileArea> RasterTileGenerator::generateLinearTiles() const
{
    java::ArrayList<RasterTileArea> out;
    int workerBands = numberOfThreads;
    if ( workerBands > height ) workerBands = height;
    int baseBandHeight = height / workerBands;
    int extraRows = height % workerBands;
    int y = 0;

    out.ensureCapacity((long int)workerBands);
    for ( int i = 0; i < workerBands; i++ ) {
        int currentBandHeight = baseBandHeight + (i < extraRows ? 1 : 0);
        out.add(RasterTileArea(imageRef, startX, startY + y, width, currentBandHeight));
        y += currentBandHeight;
    }
    return out;
}

java::ArrayList<RasterTileArea> RasterTileGenerator::generateSerialTile() const
{
    java::ArrayList<RasterTileArea> out;
    out.ensureCapacity(1);
    out.add(RasterTileArea(imageRef, startX, startY, width, height));
    return out;
}
