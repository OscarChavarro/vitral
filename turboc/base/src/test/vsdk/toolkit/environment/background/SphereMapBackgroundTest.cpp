#include <math.h>
#include "vsdk/toolkit/VitralTest.h"
#include "vsdk/toolkit/media/image/RGBAPixel.h"
#include "vsdk/toolkit/environment/background/CubeMapBackground.h"
#include "vsdk/toolkit/environment/background/SphereMapBackground.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"

TEST(SphereMapBackgroundTest, ReflectsTheSixFaces) {
    RGBAImageUncompressed faces[6];
    for ( int i = 0; i < 6; i++ ) {
        faces[i].init(2, 2);
        for ( int y = 0; y < 2; y++ ) {
            for ( int x = 0; x < 2; x++ ) {
                faces[i].putPixel(x, y, (char)(i*40), 0, 0, (char)255);
            }
        }
    }
    CubeMapBackground cube(0, &faces[0], &faces[1], &faces[2], &faces[3], &faces[4], &faces[5]);
    /// OWN: deleted at the end of the test.
    RGBAImageUncompressed* image = SphereMapBackground::createImage(cube, 64);
    SphereMapBackground ball(0, image);
    const Vector3Dd axes[] = {Vector3Dd(0,1,0), Vector3Dd(1,0,0), Vector3Dd(0,-1,0),
        Vector3Dd(-1,0,0), Vector3Dd(0,0,-1), Vector3Dd(0,0,1)};
    for ( int side = 0; side < 6; side++ ) {
        EXPECT_NEAR(cube.colorInDireccion(axes[side]).r(), ball.colorInDireccion(axes[side]).r(), 0.001);
    }
    delete image;
}

static Vector3Dd directionOf(int side, double right, double up)
{
    switch (side) {
        case CubeMapBackground::FRONT: return Vector3Dd(right, 1, up);
        case CubeMapBackground::RIGHT: return Vector3Dd(1, -right, up);
        case CubeMapBackground::BACK: return Vector3Dd(-right, -1, up);
        case CubeMapBackground::LEFT: return Vector3Dd(-1, right, up);
        case CubeMapBackground::DOWN: return Vector3Dd(right, up, -1);
        default: return Vector3Dd(right, -up, 1);
    }
}

static char toByte(double coordinate)
{
    return (char)(unsigned char)floor((coordinate + 1)*127.5 + 0.5);
}

TEST(SphereMapBackgroundTest, DirectionIsPreservedAcrossTheFaces)
{
    RGBAImageUncompressed faces[6];
    for ( int side = 0; side < 6; side++ ) {
        faces[side].init(64, 64);
        for ( int y = 0; y < 64; y++ ) {
            for ( int x = 0; x < 64; x++ ) {
                const Vector3Dd d = directionOf(side, 2.0*x/63 - 1, 1 - 2.0*y/63).normalized();
                faces[side].putPixel(x, y, toByte(d.x()), toByte(d.y()), toByte(d.z()), (char)255);
            }
        }
    }
    CubeMapBackground cube(0, &faces[0], &faces[1], &faces[2], &faces[3], &faces[4], &faces[5]);
    /// OWN: deleted at the end of the test.
    RGBAImageUncompressed* image = SphereMapBackground::createImage(cube, 256);
    SphereMapBackground ball(0, image);
    for ( int i = 0; i < 36; i++ ) {
        for ( int j = 1; j < 18; j++ ) {
            const double yaw = i*M_PI/18;
            const double pitch = j*M_PI/18 - M_PI/2;
            const Vector3Dd d(cos(yaw)*cos(pitch), sin(yaw)*cos(pitch), sin(pitch));
            const ColorRgb color = ball.colorInDireccion(d.multiply(3));
            const Vector3Dd seen(2*color.r()-1, 2*color.g()-1, 2*color.b()-1);
            EXPECT_NEAR(0, seen.subtract(d).length(), d.y() > 0.95 ? 0.35 : 0.06);
        }
    }
    EXPECT_TRUE(ball.colorInDireccion(Vector3Dd(0, 1, 0)).g() > 0.95);
    EXPECT_TRUE(ball.colorInDireccion(Vector3Dd(1e-9, 1, 0)).g() > 0.95);
    EXPECT_TRUE(ball.colorInDireccion(Vector3Dd(-1e-3, 1, 1e-3)).g() > 0.95);
    RGBAPixel pixel;
    image->getPixelRgba(128, 128, &pixel);
    EXPECT_TRUE((unsigned char)pixel.getG() <= 1);
    image->getPixelRgba(0, 0, &pixel);
    EXPECT_EQ(0, pixel.getR());
    EXPECT_EQ(0, pixel.getG());
    EXPECT_EQ(0, pixel.getB());
    EXPECT_EQ(255, (unsigned char)pixel.getA());
    EXPECT_EQ(0, ball.colorInDireccion(Vector3Dd(0, 0, 0)).r());
    ball.setImage(0);
    EXPECT_EQ(0, ball.colorInDireccion(Vector3Dd(1, 0, 0)).r());
    delete image;
}

VITRAL_TEST_MAIN()
