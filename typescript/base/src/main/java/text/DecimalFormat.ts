import { Double } from "../lang/Double.js";
import { IllegalArgumentException } from "../lang/IllegalArgumentException.js";
import { FieldPosition } from "./FieldPosition.js";

/**
 * `java.text.DecimalFormat` with the symbols of the English language: writes a
 * number with the digits of a pattern, rounded to the nearest one, and to the
 * even digit when both are at the same distance.
 *
 * The patterns only have `#`, `0`, `,` and `.`: without a prefix, a suffix, a
 * percent, an exponent nor a pattern for the negative numbers.
 */
export class DecimalFormat {
    public static readonly INTEGER_FIELD = 0;
    public static readonly FRACTION_FIELD = 1;

    private minimumIntegerDigits = 0;
    private minimumFractionDigits = 0;
    private maximumFractionDigits = 0;
    /** Digits of each group of the integer part, 0 without groups */
    private groupingSize = 0;
    private decimalSeparatorAlwaysShown = false;

    /** @throws IllegalArgumentException when the pattern is not valid, or has something that is not in this port */
    public constructor(pattern = "#,##0.###") {
        this.applyPattern(pattern);
    }

    private applyPattern(pattern: string): void {
        if (pattern.length === 0) {
            // As Java: all the digits, in groups of three
            this.groupingSize = 3;
            this.maximumFractionDigits = 0x7fffffff;
            return;
        }
        let leftCount = 0;
        let zeroCount = 0;
        let rightCount = 0;
        let point = -1;
        let grouping = -1;
        for (const symbol of pattern) {
            if (symbol === "#" || symbol === "0") {
                if (symbol === "0") {
                    if (rightCount > 0) throw new IllegalArgumentException(`Unexpected '0' in pattern "${pattern}"`);
                    zeroCount++;
                } else if (zeroCount > 0) rightCount++;
                else leftCount++;
                if (grouping >= 0 && point < 0) grouping++;
            } else if (symbol === "," && point < 0) grouping = 0;
            else if (symbol === "." && point < 0) point = leftCount + zeroCount + rightCount;
            else if (symbol === ",") throw DecimalFormat.malformed(pattern);
            else if (symbol === ".") {
                throw new IllegalArgumentException(`Multiple decimal separators in pattern "${pattern}"`);
            } else throw new IllegalArgumentException(`Unsupported DecimalFormat pattern: ${pattern}`);
        }

        if (zeroCount === 0 && leftCount > 0 && point >= 0) {
            // Without zeros, as "#.##": the digit before the point is taken
            // for one, or the first one after it
            const first = globalThis.Math.max(point, 1);
            rightCount = leftCount - first;
            leftCount = first - 1;
            zeroCount = 1;
        }
        if (
            (point < 0 && rightCount > 0) ||
            (point >= 0 && (point < leftCount || point > leftCount + zeroCount)) ||
            grouping === 0
        ) {
            throw DecimalFormat.malformed(pattern);
        }
        const total = leftCount + zeroCount + rightCount;
        this.minimumIntegerDigits = (point >= 0 ? point : total) - leftCount;
        this.maximumFractionDigits = point >= 0 ? total - point : 0;
        this.minimumFractionDigits = point >= 0 ? globalThis.Math.max(leftCount + zeroCount - point, 0) : 0;
        this.groupingSize = globalThis.Math.max(grouping, 0);
        this.decimalSeparatorAlwaysShown = point === 0 || point === total;
    }

    /// OWN (return): new object; the caller owns it
    private static malformed(pattern: string): IllegalArgumentException {
        return new IllegalArgumentException(`Malformed pattern "${pattern}"`);
    }

    /**
     * @param destination where the text is added, if it is given
     * @param positionRef gives the place of its field in the text
     * @returns the text, or the destination when it is given
     */
    /// BORROW: `positionRef`: valid during the call
    public format(
        value: number | bigint,
        destination?: { append(text: string): unknown; length?(): number },
        positionRef?: FieldPosition,
    ): string | { append(text: string): unknown } {
        const start = destination?.length?.() ?? 0;
        positionRef?.setBeginIndex(0);
        positionRef?.setEndIndex(0);
        const text = this.write(value, start, positionRef);
        if (destination === undefined) return text;
        destination.append(text);
        return destination;
    }

    /// BORROW: `positionRef`: valid during the call
    private write(value: number | bigint, start: number, positionRef?: FieldPosition): string {
        const isNegative = value < 0 || globalThis.Object.is(value, -0);
        const sign = isNegative ? "-" : "";
        if (typeof value === "number" && !Number.isFinite(value)) {
            const text = Number.isNaN(value) ? "NaN" : sign + "\u221e";
            DecimalFormat.place(DecimalFormat.INTEGER_FIELD, start + sign.length, start + text.length, positionRef);
            return text;
        }
        const [integerDigits, fractionDigits] =
            typeof value === "bigint"
                ? [globalThis.String(isNegative ? -value : value), ""]
                : this.split(globalThis.Math.abs(value));

        let fraction = fractionDigits;
        while (fraction.length > this.minimumFractionDigits && fraction.endsWith("0")) fraction = fraction.slice(0, -1);
        fraction = fraction.padEnd(this.minimumFractionDigits, "0");
        let whole = integerDigits.replace(/^0+/, "").padStart(this.minimumIntegerDigits, "0");
        if (whole.length === 0 && fraction.length === 0) whole = "0";

        let text = sign;
        for (let i = 0; i < whole.length; i++) {
            if (i > 0 && this.groupingSize > 0 && (whole.length - i) % this.groupingSize === 0) text += ",";
            text += whole.charAt(i);
        }
        DecimalFormat.place(DecimalFormat.INTEGER_FIELD, start + sign.length, start + text.length, positionRef);
        if (this.decimalSeparatorAlwaysShown || fraction.length > 0) text += ".";
        const fractionStart = start + text.length;
        text += fraction;
        DecimalFormat.place(DecimalFormat.FRACTION_FIELD, fractionStart, start + text.length, positionRef);
        return text;
    }

    /// BORROW: `positionRef`: valid during the call
    private static place(field: number, begin: number, end: number, positionRef?: FieldPosition): void {
        if (positionRef?.getField() !== field) return;
        positionRef.setBeginIndex(begin);
        positionRef.setEndIndex(end);
    }

    /** @returns the digits of the integer part and the ones of the fraction, rounded to the ones of the pattern */
    private split(magnitude: number): [string, string] {
        const [mantissa = "", exponentText = "0"] = Double.toString(magnitude).split("E");
        const point = mantissa.indexOf(".");
        const all = mantissa.slice(0, point) + mantissa.slice(point + 1);
        const digits = all.replace(/^0+/, "");
        const exponent = point + Number(exponentText) - (all.length - digits.length);
        const significant = digits.replace(/0+$/, "");
        if (significant.length - exponent > this.maximumFractionDigits) {
            // The digits of `Double.toString` are too many. They are rounded
            // as the exact number, and not as that text
            return DecimalFormat.round(magnitude, this.maximumFractionDigits);
        }
        if (significant.length === 0) return ["", ""];
        if (exponent <= 0) return ["", "0".repeat(-exponent) + significant];
        return [significant.slice(0, exponent).padEnd(exponent, "0"), significant.slice(exponent)];
    }

    /** Rounds the exact value of a number to the nearest one, or to the even digit. */
    private static round(magnitude: number, fractionDigits: number): [string, string] {
        const view = new DataView(new ArrayBuffer(8));
        view.setFloat64(0, magnitude);
        const bits = view.getBigUint64(0);
        const biased = Number(bits >> 52n);
        const fraction = bits & 0xfffffffffffffn;
        const significand = biased === 0 ? fraction : fraction | 0x10000000000000n;
        // A number with too many digits has a fraction: the shift is positive
        const shift = 1075n - BigInt(globalThis.Math.max(biased, 1));
        const scaled = significand * 10n ** BigInt(fractionDigits);
        if (shift <= 0n) return [globalThis.String(significand << -shift), ""];
        let quotient = scaled >> shift;
        const rest = scaled - (quotient << shift);
        const half = 1n << (shift - 1n);
        if (rest > half || (rest === half && (quotient & 1n) === 1n)) quotient++;
        const text = globalThis.String(quotient).padStart(fractionDigits + 1, "0");
        const point = text.length - fractionDigits;
        return [text.slice(0, point), text.slice(point)];
    }
}
