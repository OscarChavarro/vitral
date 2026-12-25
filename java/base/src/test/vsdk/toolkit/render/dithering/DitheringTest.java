package vsdk.toolkit.render.dithering;

import org.junit.jupiter.api.Test;
import static org.junit.jupiter.api.Assertions.*;

class DitheringTest {
    private static int hash(byte[] values) {
        int hash = 0x811c9dc5;
        for (byte value : values) hash = (hash ^ (value & 255)) * 0x01000193;
        return hash;
    }
    @Test void matchesCppPaletteAndConversions() {
        // 1. Arrange
        int width = 47, height = 19;
        byte[] rgb = new byte[width * height * 3], indices = new byte[width * height];
        for (int i = 0; i < rgb.length; i++) rgb[i] = (byte)((i * 73 + i / 7 * 19 + 11) % 256);
        int[][] expected = {{0x82e89bfe, 0x20ce637d, 0xe6e355b9, 0x6476640c},
            {0x91e3e123, 0x48fded21, 0x99eab687, 0xd011121c},
            {0x4a6012d3, 0x919e026d, 0x738c2aec, 0x4bc57a28}};
        int[] counts = {2, 16, 256};

        // Action / Assert
        for (int t = 0; t < counts.length; t++) {
            Dithering.Palette palette = new Dithering.Palette();
            assertTrue(Dithering.optimizePalette(rgb, width, height, counts[t], palette));
            int hash = 0x811c9dc5;
            for (int i = 0; i < counts[t] * 3; i++) hash = (hash ^ palette.getRgb()[i]) * 0x01000193;
            assertEquals(expected[t][0], hash);
            for (Dithering.Method method : Dithering.Method.values()) {
                assertTrue(Dithering.convert(method, rgb, width, height, palette, indices));
                assertEquals(expected[t][method.ordinal() + 1], hash(indices));
            }
        }

        // Action
        Dithering.orderedRgb565(rgb, width, height);

        // Assert
        assertEquals(0x4292ca03, hash(rgb));
    }
    @Test void rejectsInvalidInputs() {
        // 1. Arrange
        Dithering.Palette palette = new Dithering.Palette();

        // Action
        boolean convertSucceeded =
            Dithering.convert(Dithering.Method.Nearest, new byte[3], 1, 1, palette, new byte[1]);
        boolean optimizePaletteSucceeded = Dithering.optimizePalette(new byte[2], 1, 1, 2, palette);

        // Assert
        assertFalse(convertSucceeded);
        assertFalse(optimizePaletteSucceeded);
    }

    /** A palette of the two extremes: black and white, with 6 bits by channel. */
    private static Dithering.Palette blackAndWhite() {
        Dithering.Palette palette = new Dithering.Palette();
        palette.setCount(2);
        for (int c = 0; c < 3; c++) {
            palette.getRgb()[c] = 0;
            palette.getRgb()[3 + c] = 63;
        }
        return palette;
    }

    @Test
    void given_imageOfFewColors_when_paletteOptimized_then_theyAreKeptWithoutErrors() {
        // 1. Arrange: four colors that survive the reduction to 5 bits
        int[][] colors = {{0, 0, 0}, {255, 0, 0}, {0, 255, 0}, {255, 255, 255}};
        byte[] rgb = new byte[8 * 8 * 3];
        for (int i = 0; i < 64; i++) {
            for (int c = 0; c < 3; c++) {
                rgb[3 * i + c] = (byte)colors[(i + i / 8) % 4][c];
            }
        }
        Dithering.Palette palette = new Dithering.Palette();
        byte[] indices = new byte[64];

        // Action
        assertTrue(Dithering.optimizePalette(rgb, 8, 8, 8, palette));

        // Assert
        assertEquals(8, palette.getCount());
        Dithering.Method[] exact = {Dithering.Method.Nearest, Dithering.Method.FloydSteinberg};
        for (Dithering.Method method : exact) {
            assertTrue(Dithering.convert(method, rgb, 8, 8, palette, indices));
            for (int i = 0; i < 64; i++) {
                for (int c = 0; c < 3; c++) {
                    assertEquals((rgb[3 * i + c] & 255) == 255 ? 63 : 0, palette.getRgb()[3 * (indices[i] & 255) + c]);
                }
            }
        }
    }

    @Test
    void given_flatGray_when_dithered_then_theMeanIsKeptAndNearestLosesIt() {
        // 1. Arrange: a quarter of the way from black to white
        byte[] rgb = new byte[32 * 32 * 3];
        java.util.Arrays.fill(rgb, (byte)64);
        byte[] indices = new byte[32 * 32];
        Dithering.Palette palette = blackAndWhite();
        int[] whites = new int[3];

        // Action
        for (Dithering.Method method : Dithering.Method.values()) {
            assertTrue(Dithering.convert(method, rgb, 32, 32, palette, indices));
            for (byte index : indices) {
                whites[method.ordinal()] += index;
            }
        }

        // Assert: 257 = 1024 * 64 / 255 pixels must be white
        assertEquals(0, whites[0]);
        assertEquals(257.0, whites[1], 16);
        assertEquals(257.0, whites[2], 16);
    }

    @Test
    void given_flatGray_when_convertedToRgb565_then_eachBlockOf8x8KeepsItsMean() {
        // 1. Arrange
        byte[] rgb = new byte[8 * 8 * 3];
        java.util.Arrays.fill(rgb, (byte)100);
        byte[] extremes = new byte[8 * 8 * 3];
        for (int i = 0; i < extremes.length; i++) {
            extremes[i] = (byte)(i % 2 == 0 ? 0 : 255);
        }
        byte[] original = extremes.clone();

        // Action
        Dithering.orderedRgb565(rgb, 8, 8);
        Dithering.orderedRgb565(extremes, 8, 8);

        // Assert
        for (int c = 0; c < 3; c++) {
            int levels = c == 1 ? 63 : 31;
            double sum = 0;
            for (int i = 0; i < 64; i++) {
                int value = rgb[3 * i + c] & 255;
                sum += value;
                // Only the two levels around the value are used
                assertTrue(Math.abs(value - 100) <= 255 / levels + 1);
            }
            assertEquals(100.0, sum / 64, 1.0);
        }
        assertArrayEquals(original, extremes);
    }
}
