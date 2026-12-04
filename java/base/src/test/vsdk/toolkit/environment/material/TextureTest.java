package vsdk.toolkit.environment.material;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;
import org.junit.jupiter.params.provider.ValueSource;

import vsdk.toolkit.common.color.ColorRgb;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

class TextureTest
{
    private static final ColorRgb BLACK = new ColorRgb(0, 0, 0);

    private static void expectSameColor(ColorRgb expected, ColorRgb actual)
    {
        assertThat(actual.r()).isCloseTo(expected.r(), within(1e-9));
        assertThat(actual.g()).isCloseTo(expected.g(), within(1e-9));
        assertThat(actual.b()).isCloseTo(expected.b(), within(1e-9));
    }

    @Test
    void given_noData_when_evaluating_then_theColorIsBlack()
    {
        // 1. Arrange
        Texture empty = new Texture();
        Texture withoutData = new Texture(2, 2, 3, null);
        Texture withoutPixels = new Texture(0, 2, 3, new byte[6]);

        // Action / Assert
        assertThat(empty.evaluateColor(0.3, 0.7)).isEqualTo(BLACK);
        assertThat(withoutData.evaluateColor(0.3, 0.7)).isEqualTo(BLACK);
        assertThat(withoutPixels.evaluateColor(0.3, 0.7)).isEqualTo(BLACK);
        assertThat(empty.getWidth() + empty.getHeight() + empty.getChannels()).isZero();
        assertThat(withoutData.getData()).isNull();
        assertThat(withoutPixels.getData()).isNull();
    }

    @Test
    void given_aTexture_when_changingTheGivenData_then_theTextureKeepsItsOwn()
    {
        // 1. Arrange
        byte[] data = {1, 2, 3, 4, 5, 6};
        Texture texture = new Texture(2, 1, 3, data);

        // Action
        data[0] = 100;

        // Assert
        assertThat(texture.getWidth()).isEqualTo(2);
        assertThat(texture.getHeight()).isEqualTo(1);
        assertThat(texture.getChannels()).isEqualTo(3);
        assertThat(texture.getData()).containsExactly(1, 2, 3, 4, 5, 6);
    }

    @ParameterizedTest
    @CsvSource({"0, 0", "0.3, 0.2", "0.6, 0.9", "0.99, 0.99"})
    void given_theSameLevelsInOneThreeAndFourChannels_when_evaluating_then_theColorsAreEqual(double u, double v)
    {
        // 1. Arrange
        // Levels over 127 check that the bytes are unsigned
        int[] levels = {10, 250, 130, 60};
        byte[] gray = new byte[4];
        byte[] rgb = new byte[12];
        byte[] rgba = new byte[16];
        for ( int i = 0; i < 4; i++ ) {
            gray[i] = (byte)levels[i];
            for ( int c = 0; c < 3; c++ ) {
                rgb[3 * i + c] = (byte)levels[i];
                rgba[4 * i + c] = (byte)levels[i];
            }
        }

        // Action
        ColorRgb expected = new Texture(2, 2, 1, gray).evaluateColor(u, v);
        ColorRgb fromRgb = new Texture(2, 2, 3, rgb).evaluateColor(u, v);
        ColorRgb fromRgba = new Texture(2, 2, 4, rgba).evaluateColor(u, v);

        // Assert
        assertThat(expected.r()).isPositive();
        assertThat(expected.g()).isEqualTo(expected.r());
        assertThat(expected.b()).isEqualTo(expected.r());
        assertThat(fromRgb).isEqualTo(expected);
        assertThat(fromRgba).isEqualTo(expected);
    }

    @Test
    void given_twoChannels_when_evaluating_then_theColorIsBlack()
    {
        // 1. Arrange
        Texture texture = new Texture(1, 1, 2, new byte[] {100, 100});

        // Action / Assert
        assertThat(texture.evaluateColor(0.5, 0.5)).isEqualTo(BLACK);
    }

    @Test
    void given_aTexture_when_evaluatingAtPointsThatDifferInIntegers_then_itRepeats()
    {
        // 1. Arrange
        Texture texture = new Texture(2, 2, 3, new byte[] {9, 80, 70, 60, 50, 40, 30, 20, 10, 100, 90, 11});
        ColorRgb expected = texture.evaluateColor(0.25, 0.75);

        // Action / Assert
        expectSameColor(expected, texture.evaluateColor(3.25, 0.75));
        expectSameColor(expected, texture.evaluateColor(-0.75, -5.25));
    }

    // The first texel is that of the bottom left corner
    @Test
    void given_aTexture_when_evaluatingItsCorners_then_theRowsGoUp()
    {
        // 1. Arrange
        Texture red = new Texture(2, 2, 3, new byte[] {100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0});
        Texture top = new Texture(2, 2, 3, new byte[] {0, 0, 0, 0, 0, 0, 0, 0, 100, 0, 0, 100});

        // Action
        ColorRgb corner = red.evaluateColor(0, 0);
        ColorRgb bottomRow = top.evaluateColor(0.2, 0);
        ColorRgb topRow = top.evaluateColor(0.2, 0.9);

        // Assert
        assertThat(corner.r()).isPositive();
        assertThat(bottomRow.b()).isZero();
        assertThat(topRow.b()).isPositive();
    }

    @ParameterizedTest
    @CsvSource({"0, 0", "0.3, 0.2", "0.6, 0.9", "0.99, 0.99", "1, 1"})
    void given_aConstantTexture_when_evaluating_then_theLevelIsKept(double u, double v)
    {
        // 1. Arrange
        byte white = (byte)255;
        Texture texture = new Texture(3, 2, 1, new byte[] {white, white, white, white, white, white});

        // Action
        ColorRgb color = texture.evaluateColor(u, v);

        // Assert
        expectSameColor(new ColorRgb(1, 1, 1), color);
    }

    // The fractional part of -1e-18 is rounded to 1, the place of the first texel
    @ParameterizedTest
    @ValueSource(ints = {1, 2, 5})
    void given_tinyNegativeCoordinates_when_evaluating_then_theFirstTexelIsTaken(int size)
    {
        // 1. Arrange
        byte[] data = new byte[size * size];
        for ( int i = 0; i < data.length; i++ ) {
            data[i] = (byte)(200 - 5 * i);
        }
        Texture texture = new Texture(size, size, 1, data);

        // Action
        ColorRgb color = texture.evaluateColor(-1e-18, -1e-18);

        // Assert
        expectSameColor(texture.evaluateColor(0, 0), color);
    }
}
