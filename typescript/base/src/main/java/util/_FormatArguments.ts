/** What each conversion of `_CFormatter` takes. */
interface ConversionArguments {
    d: number | bigint;
    o: number | bigint;
    x: number | bigint;
    X: number | bigint;
    f: number;
    e: number;
    E: number;
    g: number;
    G: number;
    c: number | string;
    b: unknown;
    B: unknown;
    s: unknown;
    S: unknown;
}

type FormatFlag = "-" | "#" | "+" | " " | "0" | "," | "(" | "." | "1" | "2" | "3" | "4" | "5" | "6" | "7" | "8" | "9";

/** The arguments of a format, from the text that follows a `%`. */
type ConversionTail<F extends string> = F extends `${infer First}${infer Rest}`
    ? First extends FormatFlag
        ? ConversionTail<Rest>
        : First extends "%" | "n"
          ? _FormatArguments<Rest>
          : First extends keyof ConversionArguments
            ? [ConversionArguments[First], ..._FormatArguments<Rest>]
            : never
    : never;

/**
The arguments that a format takes, so that the compiler compares them with its
conversions, as the C++ port asks with the `format` attribute. It is `never`
for a conversion that `_CFormatter` does not have, and anything for a text that
is not known until the program runs.
*/
export type _FormatArguments<F extends string> = string extends F
    ? unknown[]
    : F extends `${string}%${infer Rest}`
      ? ConversionTail<Rest>
      : [];
