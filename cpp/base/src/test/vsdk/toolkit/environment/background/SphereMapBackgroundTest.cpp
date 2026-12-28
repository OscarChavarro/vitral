#include <cmath>
#include <memory>

#include <gtest/gtest.h>

#include "vsdk/toolkit/environment/background/CubeMapBackground.h"
#include "vsdk/toolkit/environment/background/SphereMapBackground.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"

/** The surroundings are the direction itself as a color, so each pixel says where it looks */
class SphereMapBackgroundTest : public ::testing::Test {
protected:
    static const int SIDE_SIZE = 64;
    static const int BALL_SIZE = 256;

    RGBAImageUncompressed images[CubeMapBackground::SIDE_COUNT];
    std::unique_ptr<CubeMapBackground> surroundings;
    std::unique_ptr<RGBAImageUncompressed> ball;

    static Vector3Dd directionOf(int side, double right, double up) {
        switch (side) {
          case CubeMapBackground::FRONT: return Vector3Dd(right, 1, up);
          case CubeMapBackground::RIGHT: return Vector3Dd(1, -right, up);
          case CubeMapBackground::BACK: return Vector3Dd(-right, -1, up);
          case CubeMapBackground::LEFT: return Vector3Dd(-1, right, up);
          case CubeMapBackground::DOWN: return Vector3Dd(right, up, -1);
          default: return Vector3Dd(right, -up, 1);
        }
    }

    static char toByte(double coordinate) {
        return static_cast<char>(static_cast<unsigned char>(std::lround((coordinate + 1) * 127.5)));
    }

    void SetUp() override {
        for (int side = 0; side < CubeMapBackground::SIDE_COUNT; ++side) {
            ASSERT_TRUE(images[side].init(SIDE_SIZE, SIDE_SIZE));
            for (int y = 0; y < SIDE_SIZE; ++y) {
                for (int x = 0; x < SIDE_SIZE; ++x) {
                    const Vector3Dd d = directionOf(side, 2.0*x/(SIDE_SIZE - 1) - 1,
                        1 - 2.0*y/(SIDE_SIZE - 1)).normalized();
                    images[side].putPixel(x, y, toByte(d.x()), toByte(d.y()), toByte(d.z()), static_cast<char>(255));
                }
            }
        }
        surroundings.reset(new CubeMapBackground(nullptr, &images[0], &images[1], &images[2], &images[3],
            &images[4], &images[5]));
        ball.reset(SphereMapBackground::createImage(*surroundings, BALL_SIZE));
    }

    static Vector3Dd toDirection(const ColorRgb& color) {
        return Vector3Dd(2*color.r() - 1, 2*color.g() - 1, 2*color.b() - 1);
    }
};

TEST_F(SphereMapBackgroundTest, given_aBallOfTheSurroundings_when_lookingAnywhere_then_theyAreTheSame) {
    SphereMapBackground background(nullptr, ball.get());
    for (int i = 0; i < 36; ++i) {
        for (int j = 1; j < 18; ++j) {
            const double yaw = i*M_PI/18;
            const double pitch = j*M_PI/18 - M_PI/2;
            const Vector3Dd d(std::cos(yaw)*std::cos(pitch), std::sin(yaw)*std::cos(pitch), std::sin(pitch));
            const Vector3Dd seen = toDirection(background.colorInDireccion(d.multiply(3)));
            // The border of the ball has few pixels for the directions next to the front
            const double tolerance = d.y() > 0.95 ? 0.35 : 0.06;
            EXPECT_NEAR(0, seen.subtract(d).length(), tolerance) << i << " " << j;
        }
    }
}

TEST_F(SphereMapBackgroundTest, given_theFront_when_lookingAtIt_then_theBlackOutOfTheBallIsNotMixed) {
    SphereMapBackground background(nullptr, ball.get());
    for (const Vector3Dd& d : {Vector3Dd(0, 1, 0), Vector3Dd(1e-9, 1, 0), Vector3Dd(-1e-3, 1, 1e-3)}) {
        EXPECT_GT(toDirection(background.colorInDireccion(d)).y(), 0.9);
    }
}

TEST_F(SphereMapBackgroundTest, given_aBall_when_made_then_itsMiddleIsTheBackAndItsCornersBlack) {
    RGBAPixel pixel;
    ball->getPixelRgba(BALL_SIZE/2, BALL_SIZE/2, &pixel);
    EXPECT_LE(static_cast<unsigned char>(pixel.getG()), 1);
    ball->getPixelRgba(0, 0, &pixel);
    EXPECT_EQ(0, pixel.getR());
    EXPECT_EQ(0, pixel.getG());
    EXPECT_EQ(0, pixel.getB());
    EXPECT_EQ(static_cast<char>(255), pixel.getA());
}

TEST_F(SphereMapBackgroundTest, given_noImageOrNoDirection_when_asked_then_itIsBlack) {
    SphereMapBackground background(nullptr, nullptr);
    EXPECT_DOUBLE_EQ(0, background.colorInDireccion(Vector3Dd(1, 0, 0)).r());
    background.setImage(ball.get());
    EXPECT_EQ(ball.get(), background.getImage());
    EXPECT_GT(background.colorInDireccion(Vector3Dd(1, 0, 0)).r(), 0.9);
    EXPECT_DOUBLE_EQ(0, background.colorInDireccion(Vector3Dd(0, 0, 0)).r());
}
