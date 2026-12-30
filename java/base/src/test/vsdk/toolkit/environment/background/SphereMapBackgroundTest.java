package vsdk.toolkit.environment.background;

import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.media.image.RGBAImageUncompressed;
import vsdk.toolkit.media.image.RGBAPixel;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/** The surroundings are the direction itself as a color, so each pixel says where it looks */
class SphereMapBackgroundTest
{
    private static final int SIDE_SIZE = 64;
    private static final int BALL_SIZE = 256;

    private RGBAImageUncompressed ball;

    private static Vector3Dd directionOf(int side, double right, double up)
    {
        switch ( side ) {
          case CubeMapBackground.FRONT: return new Vector3Dd(right, 1, up);
          case CubeMapBackground.RIGHT: return new Vector3Dd(1, -right, up);
          case CubeMapBackground.BACK: return new Vector3Dd(-right, -1, up);
          case CubeMapBackground.LEFT: return new Vector3Dd(-1, right, up);
          case CubeMapBackground.DOWN: return new Vector3Dd(right, up, -1);
          default: return new Vector3Dd(right, -up, 1);
        }
    }

    private static byte toByte(double coordinate)
    {
        return VSDK.unsigned8BitInteger2signedByte((int)Math.round((coordinate + 1) * 127.5));
    }

    @BeforeEach
    void setUp()
    {
        final RGBAImageUncompressed[] images = new RGBAImageUncompressed[CubeMapBackground.SIDE_COUNT];
        for ( int side = 0; side < CubeMapBackground.SIDE_COUNT; side++ ) {
            images[side] = new RGBAImageUncompressed();
            assertThat(images[side].init(SIDE_SIZE, SIDE_SIZE)).isTrue();
            for ( int y = 0; y < SIDE_SIZE; y++ ) {
                for ( int x = 0; x < SIDE_SIZE; x++ ) {
                    final Vector3Dd d = directionOf(side, 2.0*x/(SIDE_SIZE - 1) - 1,
                        1 - 2.0*y/(SIDE_SIZE - 1)).normalized();
                    images[side].putPixel(x, y, toByte(d.x()), toByte(d.y()), toByte(d.z()), (byte)255);
                }
            }
        }
        final CubeMapBackground surroundings = new CubeMapBackground(null, images[0], images[1], images[2],
            images[3], images[4], images[5]);
        ball = SphereMapBackground.createImage(surroundings, BALL_SIZE);
    }

    private static Vector3Dd toDirection(ColorRgb color)
    {
        return new Vector3Dd(2*color.r() - 1, 2*color.g() - 1, 2*color.b() - 1);
    }

    @Test
    void given_aBallOfTheSurroundings_when_lookingAnywhere_then_theyAreTheSame()
    {
        final SphereMapBackground background = new SphereMapBackground(null, ball);
        for ( int i = 0; i < 36; i++ ) {
            for ( int j = 1; j < 18; j++ ) {
                final double yaw = i*Math.PI/18;
                final double pitch = j*Math.PI/18 - Math.PI/2;
                final Vector3Dd d = new Vector3Dd(
                    Math.cos(yaw)*Math.cos(pitch), Math.sin(yaw)*Math.cos(pitch), Math.sin(pitch));
                final Vector3Dd seen = toDirection(background.colorInDireccion(d.multiply(3)));
                // The border of the ball has few pixels for the directions next to the front
                final double tolerance = d.y() > 0.95 ? 0.35 : 0.06;
                assertThat(seen.subtract(d).length()).as(i + " " + j).isCloseTo(0, within(tolerance));
            }
        }
    }

    @Test
    void given_theFront_when_lookingAtIt_then_theBlackOutOfTheBallIsNotMixed()
    {
        final SphereMapBackground background = new SphereMapBackground(null, ball);
        for ( Vector3Dd d : new Vector3Dd[] {
            new Vector3Dd(0, 1, 0), new Vector3Dd(1e-9, 1, 0), new Vector3Dd(-1e-3, 1, 1e-3)} ) {
            assertThat(toDirection(background.colorInDireccion(d)).y()).isGreaterThan(0.9);
        }
    }

    @Test
    void given_aBall_when_made_then_itsMiddleIsTheBackAndItsCornersBlack()
    {
        final RGBAPixel pixel = new RGBAPixel();
        ball.getPixelRgba(BALL_SIZE/2, BALL_SIZE/2, pixel);
        assertThat(pixel.getG() & 0xff).isLessThanOrEqualTo(1);
        ball.getPixelRgba(0, 0, pixel);
        assertThat((int)pixel.getR()).isZero();
        assertThat((int)pixel.getG()).isZero();
        assertThat((int)pixel.getB()).isZero();
        assertThat(pixel.getA()).isEqualTo((byte)255);
    }

    @Test
    void given_noImageOrNoDirection_when_asked_then_itIsBlack()
    {
        final SphereMapBackground background = new SphereMapBackground(null, null);
        assertThat(background.colorInDireccion(new Vector3Dd(1, 0, 0)).r()).isZero();
        background.setImage(ball);
        assertThat(background.getImage()).isSameAs(ball);
        assertThat(background.colorInDireccion(new Vector3Dd(1, 0, 0)).r()).isGreaterThan(0.9);
        assertThat(background.colorInDireccion(new Vector3Dd(0, 0, 0)).r()).isZero();
    }
}
