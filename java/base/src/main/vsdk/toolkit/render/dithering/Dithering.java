package vsdk.toolkit.render.dithering;

import java.util.Arrays;

/** Packed RGB uses 8-bit channels; palette channels use the VGA range 0..63.
 * Palette optimization uses 5-bit color bins and conversion writes one index per pixel.
 */
public final class Dithering {
    public static final int MAX_COLORS = 256;
    public enum Method { Nearest, Ordered, FloydSteinberg }
    public static final class Palette {
        private int count;
        private final int[] rgb = new int[MAX_COLORS * 3];

        public int getCount() {
            return count;
        }

        public void setCount(int value) {
            count = value;
        }

        /// BORROW (return): attribute `rgb`.
        public int[] getRgb() {
            return rgb;
        }
    }
    private static final class Finder {
        private final int count;
        private final int[] pal;
        /// OWN: part of this object; released with it.
        private final int[] cache = new int[32768];
        Finder(Palette palette) {
            count = palette.getCount();
            pal = new int[count * 3];
            for (int i = 0; i < pal.length; i++) {
                int v = palette.getRgb()[i] & 63;
                pal[i] = (v << 2) | (v >> 4);
            }
            Arrays.fill(cache, -1);
        }
        int nearest(int r, int g, int b) {
            int key = ((r >> 3) << 10) | ((g >> 3) << 5) | (b >> 3);
            if (cache[key] >= 0) return cache[key];
            int best = 0, distance = 1 << 30;
            for (int i = 0; i < count; i++) {
                int dr = r - pal[i * 3], dg = g - pal[i * 3 + 1], db = b - pal[i * 3 + 2];
                int d = dr * dr + dg * dg + db * db;
                if (d < distance) { distance = d; best = i; }
            }
            return cache[key] = best;
        }

        int[] getPal()
        {
            return pal;
        }
    }
    private static final class Entry {
        private int key, count;

        int getKey()
        {
            return key;
        }

        void setKey(int key)
        {
            this.key = key;
        }

        int getCount()
        {
            return count;
        }

        void setCount(int count)
        {
            this.count = count;
        }
    }
    private static final class Box {
        private int first, end, longest;
        private long pixels, score;
        private final int[] low = new int[3], high = new int[3];

        int getFirst()
        {
            return first;
        }

        void setFirst(int first)
        {
            this.first = first;
        }

        int getEnd()
        {
            return end;
        }

        void setEnd(int end)
        {
            this.end = end;
        }

        int getLongest()
        {
            return longest;
        }

        void setLongest(int longest)
        {
            this.longest = longest;
        }

        long getPixels()
        {
            return pixels;
        }

        void setPixels(long pixels)
        {
            this.pixels = pixels;
        }

        long getScore()
        {
            return score;
        }

        void setScore(long score)
        {
            this.score = score;
        }

        int[] getLow()
        {
            return low;
        }

        int[] getHigh()
        {
            return high;
        }
    }
    private Dithering() {}
    private static int bayer(int x, int y) {
        int mixed = x ^ y, v = 0;
        for (int bit = 0; bit < 3; bit++) v = (v << 2) | (((y >> bit) & 1) << 1) | ((mixed >> bit) & 1);
        return v;
    }
    private static int clamp(int v) { return Math.max(0, Math.min(255, v)); }
    /// BORROW: `rgbRef`: valid during the call.
    public static void orderedRgb565(byte[] rgbRef, int width, int height) {
        if (rgbRef == null) return;
        for (int y = 0; y < height; y++) for (int x = 0; x < width; x++) {
            int p = (y * width + x) * 3, threshold = bayer(x % 8, y % 8);
            for (int c = 0; c < 3; c++) {
                int levels = c == 1 ? 63 : 31, scaled = (rgbRef[p + c] & 255) * levels, value = scaled / 255;
                if ((scaled % 255) * 64 > threshold * 255 && value < levels) value++;
                rgbRef[p + c] = (byte)((value * 255 + levels - 1) / levels);
            }
        }
    }
    private static boolean valid(byte[] rgb, int width, int height) {
        return rgb != null && width >= 0 && height >= 0 &&
               (width == 0 || height <= rgb.length / 3 / width);
    }
    /// BORROW: `rgbRef`, `indicesRef`: valid during the call.
    public static boolean convert(Method method, byte[] rgbRef, int width, int height, Palette palette, byte[] indicesRef) {
        if (!valid(rgbRef, width, height) || indicesRef == null || (long)width * height > indicesRef.length ||
            palette == null || palette.getCount() <= 0 || palette.getCount() > MAX_COLORS || method == null) return false;
        Finder finder = new Finder(palette);
        int levels = 2;
        while (levels * levels * levels < palette.getCount()) levels++;
        int spread = 255 / (levels - 1);
        if (method != Method.FloydSteinberg) {
            for (int y = 0; y < height; y++) for (int x = 0; x < width; x++) {
                int i = y * width + x, p = i * 3;
                int offset = method == Method.Ordered ? (bayer(x % 8, y % 8) * 2 + 1 - 64) * spread / 128 : 0;
                indicesRef[i] = (byte)finder.nearest(clamp((rgbRef[p] & 255) + offset), clamp((rgbRef[p + 1] & 255) + offset),
                                                   clamp((rgbRef[p + 2] & 255) + offset));
            }
            return true;
        }
        int[] current = new int[(width + 2) * 3], next = new int[(width + 2) * 3];
        int[] wanted = new int[3];
        for (int y = 0; y < height; y++) {
            int step = (y & 1) == 0 ? 1 : -1;
            Arrays.fill(next, 0);
            for (int i = 0; i < width; i++) {
                int x = step == 1 ? i : width - 1 - i, p = (y * width + x) * 3, here = (x + 1) * 3;
                for (int c = 0; c < 3; c++) wanted[c] = clamp((rgbRef[p + c] & 255) + current[here + c] / 16);
                int index = finder.nearest(wanted[0], wanted[1], wanted[2]);
                indicesRef[y * width + x] = (byte)index;
                for (int c = 0; c < 3; c++) {
                    int error = wanted[c] - finder.getPal()[index * 3 + c];
                    current[here + step * 3 + c] += error * 7;
                    next[here - step * 3 + c] += error * 3;
                    next[here + c] += error * 5;
                    next[here + step * 3 + c] += error;
                }
            }
            int[] swap = current; current = next; next = swap;
        }
        return true;
    }
    /// BORROW: `eRef`: valid during the call.
    private static int channel(Entry eRef, int c) { return (eRef.getKey() >> (10 - c * 5)) & 31; }
    /// BORROW: `boxRef`: valid during the call.
    private static void measure(Entry[] entries, Box boxRef) {
        boxRef.setPixels(0);
        Arrays.fill(boxRef.getLow(), 31); Arrays.fill(boxRef.getHigh(), 0);
        for (int i = boxRef.getFirst(); i < boxRef.getEnd(); i++) {
            /// BORROW: element of `entries`; valid in this method.
            Entry eRef = entries[i]; boxRef.setPixels(boxRef.getPixels() + eRef.getCount());
            for (int c = 0; c < 3; c++) { int v = channel(eRef, c); boxRef.getLow()[c] = Math.min(boxRef.getLow()[c], v); boxRef.getHigh()[c] = Math.max(boxRef.getHigh()[c], v); }
        }
        boxRef.setLongest(0);
        for (int c = 1; c < 3; c++) if (boxRef.getHigh()[c] - boxRef.getLow()[c] > boxRef.getHigh()[boxRef.getLongest()] - boxRef.getLow()[boxRef.getLongest()]) boxRef.setLongest(c);
        boxRef.setScore(Math.min(0xffffffffL, boxRef.getPixels() * (boxRef.getHigh()[boxRef.getLongest()] - boxRef.getLow()[boxRef.getLongest()])));
    }
    /// BORROW: `rgbRef`, `outRef`: valid during the call.
    public static boolean optimizePalette(byte[] rgbRef, int width, int height, int colors, Palette outRef) {
        if (!valid(rgbRef, width, height) || colors <= 0 || colors > MAX_COLORS || outRef == null) return false;
        /// OWN: used only in this method; released at its end.
        int[] histogram = new int[32768];
        for (int i = 0; i < width * height; i++) histogram[((rgbRef[i * 3] & 255) >> 3 << 10) |
            ((rgbRef[i * 3 + 1] & 255) >> 3 << 5) | ((rgbRef[i * 3 + 2] & 255) >> 3)]++;
        /// OWN: used only in this method; released at its end.
        Entry[] entries = new Entry[32768]; int distinct = 0;
        for (int key = 0; key < histogram.length; key++) if (histogram[key] != 0) {
            /// OWN: handed to `entries`.
            Entry e = new Entry(); e.setKey(key); e.setCount(histogram[key]); entries[distinct++] = e;
        }
        Box[] boxes = new Box[MAX_COLORS]; int boxCount = 0;
        /// OWN: `box`: handed to `boxes`.
        if (distinct > 0) { Box box = new Box(); box.setEnd(distinct); measure(entries, box); boxes[boxCount++] = box; }
        while (boxCount > 0 && boxCount < colors) {
            int best = 0;
            for (int b = 1; b < boxCount; b++) if (boxes[b].getScore() > boxes[best].getScore()) best = b;
            /// BORROW: element of `boxes`; valid in this method.
            Box boxRef = boxes[best]; if (boxRef.getScore() == 0) break;
            int c = boxRef.getLongest(); long[] perValue = new long[32];
            for (int i = boxRef.getFirst(); i < boxRef.getEnd(); i++) perValue[channel(entries[i], c)] += entries[i].getCount();
            int split = boxRef.getLow()[c]; long seen = 0;
            while (split < boxRef.getHigh()[c] - 1 && (seen += perValue[split]) * 2 < boxRef.getPixels()) split++;
            int i = boxRef.getFirst(), j = boxRef.getEnd();
            /// BORROW: `eRef`: element of `entries`; valid in this method.
            while (i < j) { if (channel(entries[i], c) <= split) i++; else { j--; Entry eRef = entries[i]; entries[i] = entries[j]; entries[j] = eRef; } }
            /// OWN: handed to `boxes`.
            Box upper = new Box(); upper.setFirst(i); upper.setEnd(boxRef.getEnd()); boxRef.setEnd(i);
            measure(entries, boxRef); measure(entries, upper); boxes[boxCount++] = upper;
        }
        outRef.setCount(colors);
        for (int b = 0; b < colors; b++) {
            long[] sum = new long[3];
            if (b < boxCount) {
                /// BORROW: element of `boxes`; valid in this method.
                Box boxRef = boxes[b];
                for (int i = boxRef.getFirst(); i < boxRef.getEnd(); i++) for (int c = 0; c < 3; c++) {
                    int v = channel(entries[i], c); sum[c] += (long)((v << 3) | (v >> 2)) * entries[i].getCount();
                }
                for (int c = 0; c < 3; c++) outRef.getRgb()[b * 3 + c] = (int)((sum[c] / boxRef.getPixels()) >> 2);
            } else for (int c = 0; c < 3; c++) outRef.getRgb()[b * 3 + c] = boxCount > 0 ? outRef.getRgb()[c] : 0;
        }
        return true;
    }
}
