/**
Exact decimal and hexadecimal floating-point literal conversion, for the cases
where a binary64 parse followed by a binary32 rounding (two roundings) can give
a different float than Java's `Float.parseFloat`, which rounds the exact value
once (`jdk.internal.math.FloatingDecimal`).

The literal has already been validated and trimmed by `Double.parseDouble`;
the optional `f`/`F`/`d`/`D` suffix may still be present.

It also writes the texts of `Double.toString` and `Float.toString`, digit by
digit the ones of the JDK 17.
*/

const DECIMAL = /^([+-]?)(\d*)(?:\.(\d*))?(?:[eE]([+-]?\d+))?[fFdD]?$/;
const HEXADECIMAL = /^([+-]?)0[xX]([\da-fA-F]*)(?:\.([\da-fA-F]*))?[pP]([+-]?\d+)[fFdD]?$/;

function bitLength(value: bigint): number {
    return value === 0n ? 0 : value.toString(2).length;
}

/**
The exact value of a validated literal as sign, numerator and denominator.
@return null if the literal is not a finite decimal or hexadecimal number
*/
export function exactLiteralValue(
    literal: string,
): { negative: boolean; numerator: bigint; denominator: bigint } | null {
    const decimal = DECIMAL.exec(literal);
    if (decimal !== null) {
        const fraction = decimal[3] ?? "";
        const digits = (decimal[2] ?? "") + fraction;
        const exponent = Number(decimal[4] ?? "0") - fraction.length;
        const significand = BigInt(digits === "" ? "0" : digits);
        return {
            negative: decimal[1] === "-",
            numerator: exponent >= 0 ? significand * 10n ** BigInt(exponent) : significand,
            denominator: exponent >= 0 ? 1n : 10n ** BigInt(-exponent),
        };
    }
    const hexadecimal = HEXADECIMAL.exec(literal);
    if (hexadecimal !== null) {
        const fraction = hexadecimal[3] ?? "";
        const digits = (hexadecimal[2] ?? "") + fraction;
        const exponent = Number(hexadecimal[4]) - 4 * fraction.length;
        const significand = BigInt("0x" + (digits === "" ? "0" : digits));
        return {
            negative: hexadecimal[1] === "-",
            numerator: exponent >= 0 ? significand << BigInt(exponent) : significand,
            denominator: exponent >= 0 ? 1n : 1n << BigInt(-exponent),
        };
    }
    return null;
}

/**
`numerator / denominator` rounded once to binary32, ties to even, with the
binary32 subnormal range and overflow to infinity.
*/
export function roundToBinary32(negative: boolean, numerator: bigint, denominator: bigint): number {
    const sign = negative ? -1 : 1;
    if (numerator === 0n) return sign * 0;
    // Choose q so that the quotient numerator / (denominator * 2^q) has 24 bits
    let q = bitLength(numerator) - bitLength(denominator) - 24;
    const quotient = (exponent: number): bigint =>
        exponent >= 0 ? numerator / (denominator << BigInt(exponent)) : (numerator << BigInt(-exponent)) / denominator;
    while (quotient(q) >= 1n << 24n) q++;
    while (quotient(q) < 1n << 23n) q--;
    // Subnormal: the step is fixed at 2^-149
    if (q < -149) q = -149;
    const scaledNumerator = q >= 0 ? numerator : numerator << BigInt(-q);
    const scaledDenominator = q >= 0 ? denominator << BigInt(q) : denominator;
    let mantissa = scaledNumerator / scaledDenominator;
    const twiceRemainder = 2n * (scaledNumerator - mantissa * scaledDenominator);
    if (twiceRemainder > scaledDenominator || (twiceRemainder === scaledDenominator && (mantissa & 1n) === 1n)) {
        mantissa++;
    }
    if (mantissa === 1n << 24n) {
        mantissa = 1n << 23n;
        q++;
    }
    // 2^q is exact in binary64 over the whole binary32 range
    const magnitude = Number(mantissa) * 2 ** q;
    return sign * (magnitude > 3.4028234663852886e38 ? Infinity : magnitude);
}

const LOG10_OF_2 = 0.301029995663981;

/** Largest exponent of an integer that fits in a `long`. */
const MAX_INTEGER_EXPONENT = 62;

/** A binary format: the bits of its mantissa and the exponent of its smallest normal number. */
export interface BinaryFormat {
    readonly precision: number;
    readonly minExponent: number;
}

export const BINARY64: BinaryFormat = { precision: 53, minExponent: -1022 };
export const BINARY32: BinaryFormat = { precision: 24, minExponent: -126 };

/**
@return bits of 5^power, as the table of the JDK: exact up to 26, and an
upper bound for the larger ones
*/
function bitsOfPowerOf5(power: number): number {
    if (power === 0) return 0;
    return power <= 26 ? Math.floor(power * 2.321928094887362) + 1 : power * 3;
}

/** The last digit plus one, with its carry. */
function roundUp(digits: string, exponent: number): { digits: string; exponent: number } {
    const kept = digits.replace(/9+$/, "");
    const zeros = "0".repeat(digits.length - kept.length);
    if (kept === "") {
        return { digits: "1" + zeros.slice(1), exponent: exponent + 1 };
    }
    return { digits: kept.slice(0, -1) + String(Number(kept.slice(-1)) + 1) + zeros, exponent };
}

/**
The digits of an integer, without the ones that its format does not tell
apart.
*/
function integerDigits(integer: bigint, insignificantDigits: number): { digits: string; exponent: number } {
    const step = 10n ** BigInt(insignificantDigits);
    const text = String((integer + step / 2n) / step);
    return { digits: text.replace(/(?<=.)0+$/, ""), exponent: text.length + insignificantDigits };
}

/**
The significant digits that the JDK 17 writes for a finite, positive value,
0.ddd * 10^exponent. They are not always the shortest ones: 2.0E23 is written
as 1.9999999999999998E23 (the JDK 19 changed it).
*/
function decimalDigits(magnitude: number, format: BinaryFormat): { digits: string; exponent: number } {
    // magnitude = mantissa * 2^scale, with an odd mantissa
    const view = new DataView(new ArrayBuffer(8));
    view.setFloat64(0, magnitude);
    const bits = view.getBigUint64(0);
    const biasedExponent = Number((bits >> 52n) & 0x7ffn);
    const fractionBits52 = bits & 0xfffffffffffffn;
    let mantissa = biasedExponent === 0 ? fractionBits52 : fractionBits52 | (1n << 52n);
    let scale = (biasedExponent === 0 ? 1 : biasedExponent) - 1075;
    while ((mantissa & 1n) === 0n) {
        mantissa >>= 1n;
        scale++;
    }
    const mantissaBits = bitLength(mantissa);
    const binaryExponent = scale + mantissaBits - 1;
    const significantBits =
        binaryExponent < format.minExponent
            ? format.precision - (format.minExponent - binaryExponent)
            : format.precision;

    const fractionBits = Math.max(0, -scale);
    if (fractionBits === 0 && binaryExponent <= MAX_INTEGER_EXPONENT) {
        const unknownBits = binaryExponent - significantBits - 1;
        return integerDigits(mantissa << BigInt(scale), unknownBits > 1 ? Math.floor(unknownBits * LOG10_OF_2) : 0);
    }

    // The value is numerator / denominator * 10^decimalExponent, and
    // halfStep / denominator is half of the distance to the next number of
    // the format
    const fraction = Number(mantissa) / 2 ** (mantissaBits - 1);
    let decimalExponent = Math.floor((fraction - 1.5) * 0.289529654 + 0.176091259 + binaryExponent * LOG10_OF_2);
    const numeratorPower5 = Math.max(0, -decimalExponent);
    const denominatorPower5 = Math.max(0, decimalExponent);
    let numeratorPower2 = numeratorPower5 + fractionBits + binaryExponent;
    let denominatorPower2 = denominatorPower5 + fractionBits;
    let halfStepPower2 = numeratorPower2 - significantBits;
    numeratorPower2 -= mantissaBits - 1;
    const commonPower2 = Math.min(numeratorPower2, denominatorPower2);
    numeratorPower2 -= commonPower2;
    denominatorPower2 -= commonPower2;
    halfStepPower2 -= commonPower2;
    if (mantissaBits === 1) {
        // The number before a power of 2 is at half of the distance
        halfStepPower2--;
    }
    if (halfStepPower2 < 0) {
        numeratorPower2 -= halfStepPower2;
        denominatorPower2 -= halfStepPower2;
        halfStepPower2 = 0;
    }

    // The JDK uses `int` or `long` for the numbers that fit in them, but the
    // half step and the sum may overflow in the last digit, and then this
    // gives the digit of the JDK too
    const usedBits = Math.max(
        mantissaBits + numeratorPower2 + bitsOfPowerOf5(numeratorPower5),
        denominatorPower2 + 1 + bitsOfPowerOf5(denominatorPower5 + 1),
    );
    const integerBits = usedBits < 32 ? 32 : usedBits < 64 ? 64 : 0;

    let numerator = (mantissa * 5n ** BigInt(numeratorPower5)) << BigInt(numeratorPower2);
    const denominator = (5n ** BigInt(denominatorPower5)) << BigInt(denominatorPower2);
    let halfStep = (5n ** BigInt(numeratorPower5)) << BigInt(halfStepPower2);
    const tenDenominators = denominator * 10n;

    let digits = "";
    let isLow = false;
    let isHigh = false;
    let isFirst = true;
    while (isFirst || (!isLow && !isHigh)) {
        const digit = numerator / denominator;
        numerator = (numerator - digit * denominator) * 10n;
        halfStep *= 10n;
        if (integerBits !== 0) {
            halfStep = BigInt.asIntN(integerBits, halfStep);
        }
        if (halfStep <= 0n) {
            isLow = true;
            isHigh = true;
        } else {
            isLow = numerator < halfStep;
            const upper = numerator + halfStep;
            isHigh = integerBits === 0 ? upper >= tenDenominators : BigInt.asIntN(integerBits, upper) > tenDenominators;
        }
        if (isFirst && digit === 0n && !isHigh) {
            decimalExponent--;
        } else {
            digits += String(digit);
        }
        if (isFirst && (decimalExponent < -3 || decimalExponent >= 8)) {
            // At least two digits in the scientific notation
            isLow = false;
            isHigh = false;
        }
        isFirst = false;
    }

    const exponent = decimalExponent + 1;
    if (isHigh) {
        const twice = numerator * 2n;
        const isLastOdd = Number(digits.slice(-1)) % 2 === 1;
        if (!isLow || twice > tenDenominators || (twice === tenDenominators && isLastOdd)) {
            return roundUp(digits, exponent);
        }
    }
    return { digits, exponent };
}

/**
The text that `Double.toString` and `Float.toString` give in the JDK 17:
plain notation from 10^-3 (inclusive) to 10^7 (exclusive), computerized
scientific notation ("1.0E10") outside it, and always at least one digit
after the point.
@param value a number of the format
*/
export function javaDecimalText(value: number, format: BinaryFormat): string {
    if (Number.isNaN(value)) return "NaN";
    const sign = value < 0 || Object.is(value, -0) ? "-" : "";
    const magnitude = Math.abs(value);
    if (magnitude === 0) return `${sign}0.0`;
    if (magnitude === Infinity) return `${sign}Infinity`;

    const { digits, exponent } = decimalDigits(magnitude, format);
    if (exponent > 0 && exponent < 8) {
        const fractionPart = digits.slice(exponent);
        return `${sign}${digits.slice(0, exponent).padEnd(exponent, "0")}.${fractionPart === "" ? "0" : fractionPart}`;
    }
    if (exponent <= 0 && exponent > -3) {
        return `${sign}0.${"0".repeat(-exponent)}${digits}`;
    }
    const fractionPart = digits.slice(1);
    return `${sign}${digits.charAt(0)}.${fractionPart === "" ? "0" : fractionPart}E${exponent - 1}`;
}

/**
Splits the text of `Number.prototype.toExponential` into its significant
digits, without trailing zeros, and its exponent.
*/
export function splitExponential(text: string): { digits: string; exponent: number } {
    const [mantissa, exponentText] = text.split("e");
    const digits = mantissa!.replace(".", "").replace(/(?<=.)0+$/, "");
    return { digits, exponent: Number(exponentText) };
}
