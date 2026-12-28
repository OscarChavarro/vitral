#include <cmath>

#include "vsdk/toolkit/environment/background/CubeMapBackground.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/media/image/ImageOperations.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"

CubeMapBackground::CubeMapBackground(Camera* cameraRef,
                                     RGBAImageUncompressed* frontRef,
                                     RGBAImageUncompressed* rightRef,
                                     RGBAImageUncompressed* backRef,
                                     RGBAImageUncompressed* leftRef,
                                     RGBAImageUncompressed* downRef,
                                     RGBAImageUncompressed* upRef)
    : cameraRef(cameraRef)
{
    imagesRef[FRONT] = frontRef;
    imagesRef[RIGHT] = rightRef;
    imagesRef[BACK] = backRef;
    imagesRef[LEFT] = leftRef;
    imagesRef[DOWN] = downRef;
    imagesRef[UP] = upRef;
    boundingCube = new Box(1, 1, 1);
}

CubeMapBackground::~CubeMapBackground()
{
    delete boundingCube;
}

ColorRgb CubeMapBackground::colorInDireccion(const Vector3Dd& direction)
{
    double u;
    double v;
    /// BORROW: element of `imagesRef`; valid in this function; never deleted here.
    RGBAImageUncompressed* imgRef;

    Vector3Dd d = direction.normalized();
    Ray r(Vector3Dd(0, 0, 0), d);
    RayHit hit;
    if ( !boundingCube->doIntersectionFirstHit(r, &hit) ) {
        return ColorRgb();
    }
    int plane = classifyPlane(hit.getNormal());

    u = 1 - hit.getU();
    v = 1 - hit.getV();
    switch ( plane ) {
      case 1: // Top
        imgRef = imagesRef[UP];
        u = 1 - hit.getV();
        v = hit.getU();
        break;
      case 2: // Down
        imgRef = imagesRef[DOWN];
        u = hit.getV();
        v = 1 - hit.getU();
        break;
      case 3: // Front
        imgRef = imagesRef[FRONT];
        break;
      case 4: // Back
        imgRef = imagesRef[BACK];
        break;
      case 5: // Right
        imgRef = imagesRef[RIGHT];
        break;
      default: // Left
        imgRef = imagesRef[LEFT];
        break;
    }

    if ( imgRef == nullptr ) {
        return ColorRgb();
    }
    /// OWN: deleted in this function.
    ColorRgb* sample = imgRef->getColorRgbBiLinear(u, v);
    ColorRgb color(*sample);
    delete sample;
    return color;
}

int CubeMapBackground::classifyPlane(const Vector3Dd& normal) const
{
    double ax = std::fabs(normal.x());
    double ay = std::fabs(normal.y());
    double az = std::fabs(normal.z());

    if ( az >= ax && az >= ay ) {
        return normal.z() >= 0 ? 1 : 2;
    }
    if ( ay >= ax ) {
        return normal.y() >= 0 ? 3 : 4;
    }
    return normal.x() >= 0 ? 5 : 6;
}

RGBAPixel CubeMapBackground::sampleInsideImage(const Vector3Df& direction) const
{
    const float x = direction.x();
    const float y = direction.y();
    const float z = direction.z();
    const float absoluteX = std::fabs(x);
    const float absoluteY = std::fabs(y);
    const float absoluteZ = std::fabs(z);
    int side;
    // Place in the image, right and up from its middle
    float right;
    float up;
    if ( absoluteY >= absoluteZ && absoluteY >= absoluteX ) {
        side = y < 0.0f ? BACK : FRONT;
        right = (y < 0.0f ? -x : x) / absoluteY;
        up = z / absoluteY;
    }
    else if ( absoluteX > absoluteZ ) {
        side = x > 0.0f ? RIGHT : LEFT;
        right = (x > 0.0f ? -y : y) / absoluteX;
        up = z / absoluteX;
    }
    else {
        side = z > 0.0f ? UP : DOWN;
        right = x / absoluteZ;
        up = (z > 0.0f ? -y : y) / absoluteZ;
    }

    /// BORROW: element of `imagesRef`; valid in this function; never deleted here.
    const RGBAImageUncompressed* imageRef = imagesRef[side];
    if ( imageRef == nullptr ) {
        return RGBAPixel(0, 0, 0, 0);
    }
    const int lastColumn = imageRef->getXSize() - 1;
    const int lastRow = imageRef->getYSize() - 1;
    const float column = (right + 1.0f) * 0.5f * static_cast<float>(lastColumn);
    const float row = (up + 1.0f) * 0.5f * static_cast<float>(lastRow);
    const float columnPart = column - std::floor(column);
    const float rowPart = row - std::floor(row);
    float values[2][2][4];
    for ( int j = 0; j < 2; j++ ) {
        for ( int i = 0; i < 2; i++ ) {
            int pixelX = static_cast<int>(std::floor(column)) + i;
            int pixelY = static_cast<int>(std::floor(row)) + j;
            pixelX = pixelX < 0 ? 0 : (pixelX > lastColumn ? lastColumn : pixelX);
            pixelY = pixelY < 0 ? 0 : (pixelY > lastRow ? lastRow : pixelY);
            RGBAPixel pixel;
            // Here rows are counted from the bottom, and in the image from the top
            imageRef->getPixelRgba(pixelX, lastRow - pixelY, &pixel);
            values[j][i][0] = static_cast<float>(static_cast<unsigned char>(pixel.getR()));
            values[j][i][1] = static_cast<float>(static_cast<unsigned char>(pixel.getG()));
            values[j][i][2] = static_cast<float>(static_cast<unsigned char>(pixel.getB()));
            values[j][i][3] = static_cast<float>(static_cast<unsigned char>(pixel.getA()));
        }
    }
    unsigned char mixed[4];
    for ( int channel = 0; channel < 4; channel++ ) {
        const float low = values[0][0][channel] * (1.0f - columnPart) + values[0][1][channel] * columnPart;
        const float high = values[1][0][channel] * (1.0f - columnPart) + values[1][1][channel] * columnPart;
        mixed[channel] = static_cast<unsigned char>(low * (1.0f - rowPart) + high * rowPart + 0.5f);
    }
    return RGBAPixel(static_cast<char>(mixed[0]), static_cast<char>(mixed[1]), static_cast<char>(mixed[2]),
        static_cast<char>(mixed[3]));
}

RGBAImageUncompressed* CubeMapBackground::createCubeMapFace(int side) const
{
    if ( imagesRef[side] == nullptr ) {
        return nullptr;
    }
    if ( side == UP || side == DOWN ) {
        return imagesRef[side]->clone();
    }
    /// OWN: deleted in this function.
    const RGBAImageUncompressed* mirrored = ImageOperations::flipHorizontally(*imagesRef[side]);
    /// OWN: returned to the caller.
    RGBAImageUncompressed* face = ImageOperations::flipVertically(*mirrored);
    delete mirrored;
    return face;
}

RGBAImageUncompressed* const* CubeMapBackground::getImages() const
{
    return imagesRef;
}

Camera* CubeMapBackground::getCamera() const
{
    return cameraRef;
}

void CubeMapBackground::setCamera(Camera* cameraRef)
{
    this->cameraRef = cameraRef;
}
