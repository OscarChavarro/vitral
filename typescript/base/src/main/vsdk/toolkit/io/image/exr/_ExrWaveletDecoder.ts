export class _ExrWaveletDecoder {
    public static decode(values: Uint16Array, width: number, height: number, largest: number): void {
        const pair = (a: number, b: number) => {
            const average = values[a]!;
            const difference = values[b]!;
            if (largest < 16384) {
                const signed = (difference << 16) >> 16;
                const first = ((average << 16) >> 16) + (signed & 1) + (signed >> 1);
                values[a] = first;
                values[b] = first - signed;
            } else {
                const second = average - (difference >> 1);
                values[a] = difference + second - 32768;
                values[b] = second;
            }
        };
        let side = 1;
        while (2 * side <= Math.min(width, height)) side *= 2;
        for (side >>= 1; side > 0; side >>= 1) {
            const step = 2 * side;
            let y = 0;
            for (; y + step <= height; y += step) {
                const row = y * width,
                    next = row + side * width;
                let x = 0;
                for (; x + step <= width; x += step) {
                    pair(row + x, next + x);
                    pair(row + x + side, next + x + side);
                    pair(row + x, row + x + side);
                    pair(next + x, next + x + side);
                }
                if (width & side) pair(row + x, next + x);
            }
            if (height & side) {
                for (let x = 0; x + step <= width; x += step) pair(y * width + x, y * width + x + side);
            }
        }
    }
}
