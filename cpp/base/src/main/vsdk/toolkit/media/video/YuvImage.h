#ifndef __VSDK_YUV_IMAGE__
#define __VSDK_YUV_IMAGE__

#include "java/util/ArrayList.txx"

/**
A picture as the video formats keep it: a plane of light (Y) and two of color
(U and V), of half its width and half its height (4:2:0), rounded up. The rows
go from the highest one to the lowest one, without bytes between them.
*/
class YuvImage
{
  public:
    static constexpr int PLANES = 3;

  private:
    int width;
    int height;
    java::ArrayList<unsigned char> planes[PLANES];

  public:
    YuvImage();

    /**
    Changes the size; what the planes have is not kept
    */
    void setSize(int newWidth, int newHeight);
    int getWidth() const;
    int getHeight() const;

    /**
    The size of a plane: 0 for Y, 1 for U, 2 for V
    */
    int getPlaneWidth(int plane) const;
    int getPlaneHeight(int plane) const;

    /**
    The bytes of a plane, a row after the other
    */
    const java::ArrayList<unsigned char> &getPlane(int plane) const;

    /// BORROW: `bytesRef`: a row, valid during the call; never deleted here.
    void setRow(int plane, int row, const unsigned char *bytesRef);
};

#endif
