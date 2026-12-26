#include "vsdk/toolkit/media/video/YuvImage.h"

constexpr int YuvImage::PLANES;

YuvImage::YuvImage() : width(0), height(0)
{
}

void YuvImage::setSize(int newWidth, int newHeight)
{
    if (newWidth == width && newHeight == height)
    {
        return;
    }
    width = newWidth;
    height = newHeight;
    for (int i = 0; i < PLANES; i++)
    {
        planes[i].clear();
        const int size = getPlaneWidth(i) * getPlaneHeight(i);
        planes[i].ensureCapacity(size);
        for (int j = 0; j < size; j++)
        {
            planes[i].add(0);
        }
    }
}

int YuvImage::getWidth() const
{
    return width;
}

int YuvImage::getHeight() const
{
    return height;
}

int YuvImage::getPlaneWidth(int plane) const
{
    return plane == 0 ? width : (width + 1) / 2;
}

int YuvImage::getPlaneHeight(int plane) const
{
    return plane == 0 ? height : (height + 1) / 2;
}

const java::ArrayList<unsigned char> &YuvImage::getPlane(int plane) const
{
    return planes[plane];
}

void YuvImage::setRow(int plane, int row, const unsigned char *bytesRef)
{
    const int rowSize = getPlaneWidth(plane);
    for (int i = 0; i < rowSize; i++)
    {
        planes[plane].set(row * rowSize + i, bytesRef[i]);
    }
}
