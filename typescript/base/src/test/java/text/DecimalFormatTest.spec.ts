import { describe, expect, it } from "vitest";
import { Class } from "java/lang/Class.js";
import { ClassLoader } from "java/lang/ClassLoader.js";
import { ClassNotFoundException } from "java/lang/ClassNotFoundException.js";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { StackTraceElement } from "java/lang/StackTraceElement.js";
import { StringBuffer } from "java/lang/StringBuffer.js";
import { DecimalFormat } from "java/text/DecimalFormat.js";
import { FieldPosition } from "java/text/FieldPosition.js";
import { ParseException } from "java/text/ParseException.js";
import { SimpleDateFormat } from "java/text/SimpleDateFormat.js";
import { Date } from "java/util/Date.js";

// The expected values are those of the JDK 17
describe("DecimalFormatTest", () => {
    it("HalvesGoToTheEvenDigit", () => {
        const format = (pattern: string, value: number): unknown => new DecimalFormat(pattern).format(value);
        expect(format("0", 0.5)).toBe("0");
        expect(format("0", 1.5)).toBe("2");
        expect(format("0", 2.5)).toBe("2");
        expect(format("0.00", 0.125)).toBe("0.12");
        expect(format("#0.###", 1234567.0625)).toBe("1234567.062");
        expect(format("#.##", -0.001)).toBe("-0");
    });

    it("ZerosAreIntegerDigits", () => {
        expect(new DecimalFormat("000.0").format(1.5)).toBe("001.5");
        expect(new DecimalFormat("#,##0.0").format(1234567.0625)).toBe("1,234,567.1");
    });
});

describe("DecimalFormatPatternsTest", () => {
    it("PatternsAsInJava", () => {
        const format = (pattern: string, value: number): unknown => new DecimalFormat(pattern).format(value);
        expect(format("#,##0", 1e23)).toBe("99,999,999,999,999,990,000,000");
        expect(format(".##", 0.5)).toBe(".5");
        expect(format("0.", 2.5)).toBe("2.");
        expect(format("", 1e-7)).toBe(".0000001");
        expect(format("##,#0,0.0", 1234567.891)).toBe("1,2,3,4,5,6,7.9");
        expect(format("0", -Infinity)).toBe("-\u221e");
        expect(new DecimalFormat().format(1 / 3)).toBe("0.333");
        expect(new DecimalFormat("#,##0.0").format(-1234567890123n)).toBe("-1,234,567,890,123.0");
        for (const bad of ["#,", "0#", "0.#0", "#0#", "0,", "0.0.0", "0%"]) {
            expect(() => new DecimalFormat(bad)).toThrow(IllegalArgumentException);
        }
    });

    it("PlaceOfTheFields", () => {
        const out = new StringBuffer("xy");
        const integer = new FieldPosition(DecimalFormat.INTEGER_FIELD);
        new DecimalFormat("#,##0.0#").format(-1234.5, out, integer);
        expect(out.toString()).toBe("xy-1,234.5");
        expect([integer.getBeginIndex(), integer.getEndIndex()]).toEqual([3, 8]);
    });
});

describe("SimpleDateFormatTest", () => {
    it("WritesAsInJava", () => {
        const date = new Date(new globalThis.Date(2009, 1, 13, 23, 31, 30, 123).getTime());
        const write = (pattern: string): string => new SimpleDateFormat(pattern).format(date);
        expect(write("yyyy-MM-dd'T'HH:mm:ss.SSS")).toBe("2009-02-13T23:31:30.123");
        expect(write("yy y yyyyy M MMM MMMM ddd S")).toBe("09 2009 02009 2 Feb February 013 123");
        expect(write("''yy'' 'o''clock'")).toBe("'09' o'clock");
        expect(() => new SimpleDateFormat("'a")).toThrow(IllegalArgumentException);
        expect(() => new SimpleDateFormat("x")).toThrow(IllegalArgumentException);
    });

    it("ReadsAsInJava", () => {
        const read = (pattern: string, text: string): number => new SimpleDateFormat(pattern).parse(text).getTime();
        const local = (year: number, month: number, day: number): number =>
            new globalThis.Date(year, month - 1, day).getTime();
        expect(read("yyyy-MM-dd", " 2009-02-13")).toBe(local(2009, 2, 13));
        expect(read("yyyy-MM-dd", "2009-2-3xx")).toBe(local(2009, 2, 3));
        expect(read("yyyy-MM-dd", "2009-14-35")).toBe(local(2010, 3, 7));
        expect(read("yyyyMMdd", "20090213")).toBe(local(2009, 2, 13));
        expect(read("yy", "99")).toBe(local(1999, 1, 1));
        expect(read("yyyy MMM", "2009 FEBRUARY")).toBe(local(2009, 2, 1));
        // The blanks before a number take places of its field
        expect(read("yyMMdd", "91 1026")).toBe(local(1991, 1, 26));
        expect(read("yyyyMMdd", "2009 213")).toBe(local(2009, 2, 13));
        expect(read("yyyyMMMdd", "2009Feb13")).toBe(local(2009, 2, 13));
        expect(() => read("dMMM", "4 Feb")).toThrow(ParseException);
        expect(() => read("yyyyMMdd", "200902")).toThrow(ParseException);
        try {
            read("yyyy-MM-dd", "2009-02");
            expect.unreachable();
        } catch (error) {
            expect(error).toBeInstanceOf(ParseException);
            expect((error as ParseException).getErrorOffset()).toBe(7);
        }
    });
});

describe("ClassLoaderTest", () => {
    it("OnlyTheRegisteredClasses", () => {
        const loader = new ClassLoader();
        const type = new Class(Date);
        loader.register("Date", type);
        expect(loader.loadClass("Date")).toBe(type);
        expect(() => loader.loadClass("no.Such")).toThrow(ClassNotFoundException);
        expect(ClassLoader.getSystemClassLoader()).toBe(ClassLoader.getSystemClassLoader());
    });
});

describe("StackTraceElementTest", () => {
    it("TextOfThePlace", () => {
        expect(new StackTraceElement("A", "m", "f.java", -2).toString()).toBe("A.m(Native Method)");
        expect(new StackTraceElement("A", "m", undefined, 3).toString()).toBe("A.m(Unknown Source)");
        expect(new StackTraceElement("A", "m", "f", -1).toString()).toBe("A.m(f)");
        expect(new StackTraceElement("A", "m", "f", 0).toString()).toBe("A.m(f:0)");
    });
});

describe("DateTest", () => {
    it("HashCodeOfInstantsBefore1970", () => {
        expect(new Date(-1).hashCode()).toBe(0);
        expect(new Date(1700000000000).hashCode()).toBe(-807048821);
    });
});
