#include <math.h>

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/media/doom/DoomPicture.h"
#include "vsdk/toolkit/media/doom/DoomSkyFaces.h"


Vector3Dd DoomSkyFaces::directionOf(long face, double u, double v)
{
    switch (face)
    {
        case DoomSkyFaces::FRONT:
            return Vector3Dd(u - 0.5, 0.5, 0.5 - v);
        case DoomSkyFaces::RIGHT:
            return Vector3Dd(0.5, 0.5 - u, 0.5 - v);
        case DoomSkyFaces::BACK:
            return Vector3Dd(0.5 - u, -0.5, 0.5 - v);
        case DoomSkyFaces::LEFT:
            return Vector3Dd(-0.5, u - 0.5, 0.5 - v);
        case DoomSkyFaces::DOWN:
            return Vector3Dd(u - 0.5, 0.5 - v, -0.5);
        default:
            return Vector3Dd(u - 0.5, v - 0.5, 0.5);
    }
}

DoomSkyFaces::DoomSkyFaces(const DoomPicture &sky, const RGBColorPalette &palette, long size)
{
    /// OWN: deleted in this function.
    RGBImageUncompressed *image = sky.isEmpty() ? NULL : sky.exportToRgbImage(palette);
    const double pi = acos(-1.0);
    for (long face = 0; face < FACES; face++)
    {
        faces[face] = new RGBAImageUncompressed();
        // C++ port note: new gives NULL, without exceptions (Turbo C++ 3.0),
        // when there is no memory: the face stays without image
        if (faces[face] == NULL)
        {
            continue;
        }
        faces[face]->init(size, size);
        for (long y = 0; y < size; y++)
        {
            for (long x = 0; x < size; x++)
            {
                if (image == NULL)
                {
                    faces[face]->putPixel(x, y, 0, 0, 0, ((char)(255)));
                    continue;
                }
                const Vector3Dd d = directionOf(face, (x + 0.5) / size, (y + 0.5) / size);
                const double turn = atan2(d.y(), d.x()) / (2.0 * pi);
                long column = ((long)(floor(turn * COLUMNS_IN_A_TURN)));
                column = ((column % sky.getWidth()) + sky.getWidth()) % sky.getWidth();
                const double horizontal = sqrt(d.x() * d.x() + d.y() * d.y());
                const double row = horizontal > 0.0 ? HORIZON_ROW - FOCAL_LENGTH * d.z() / horizontal
                                                    : (d.z() > 0.0 ? 0.0 : sky.getHeight() - 1.0);
                long r = ((long)(floor(row)));
                r = r < 0 ? 0 : (r >= sky.getHeight() ? sky.getHeight() - 1 : r);
                RGBPixel texel;
                image->getPixelRgb(column, r, &texel);
                faces[face]->putPixel(x, y, texel.getR(), texel.getG(), texel.getB(), ((char)(255)));
            }
        }
    }
    delete image;
}

DoomSkyFaces::~DoomSkyFaces()
{
    for (long face = 0; face < FACES; face++)
    {
        delete faces[face];
    }
}
