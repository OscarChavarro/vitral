import { IllegalArgumentException } from "../lang/IllegalArgumentException.js";
import { Date } from "../util/Date.js";
import { ParseException } from "./ParseException.js";

const MONTHS = [
    "January",
    "February",
    "March",
    "April",
    "May",
    "June",
    "July",
    "August",
    "September",
    "October",
    "November",
    "December",
];
const DAY = 24 * 60 * 60 * 1000;

/** The fields of a local time; they can be out of their ranges */
interface LocalTime {
    year: number;
    month: number;
    day: number;
    hour: number;
    minute: number;
    second: number;
    millis: number;
}

/** A field of a pattern, or a text that is written as it is */
interface PatternPart {
    letter: string;
    count: number;
    literal: string;
}

/**
 * `java.text.SimpleDateFormat`, in the local time and with the names of the
 * English language: writes and reads the dates with a pattern.
 *
 * The letters of the patterns are `y`, `M` (from three on, the name of the
 * month), `d`, `H`, `m`, `s` and `S`, and the calendar is the Gregorian one
 * also before 1582.
 */
export class SimpleDateFormat {
    /// OWN: made in the constructor
    private readonly parts: PatternPart[] = [];

    /** @throws IllegalArgumentException when the pattern has a letter, out of single quotes, that is not one of the above */
    public constructor(pattern: string) {
        let isQuoted = false;
        let i = 0;
        while (i < pattern.length) {
            const symbol = pattern.charAt(i);
            if (symbol === "'") {
                const isDouble = pattern.charAt(i + 1) === "'";
                if (isDouble) this.parts.push({ letter: "", count: 0, literal: "'" });
                else isQuoted = !isQuoted;
                i += isDouble ? 2 : 1;
                continue;
            }
            if (isQuoted || !/[A-Za-z]/.test(symbol)) {
                this.parts.push({ letter: "", count: 0, literal: symbol });
                i++;
                continue;
            }
            if (!"yMdHmsS".includes(symbol)) {
                const kind = "GYLwWDFEuakKhzZX".includes(symbol) ? "Unsupported" : "Illegal";
                throw new IllegalArgumentException(`${kind} pattern character '${symbol}'`);
            }
            let count = 0;
            while (pattern.charAt(i + count) === symbol) count++;
            this.parts.push({ letter: symbol, count, literal: "" });
            i += count;
        }
        if (isQuoted) throw new IllegalArgumentException("Unterminated quote");
    }

    public format(date: Date | globalThis.Date): string {
        const value = new globalThis.Date(date.getTime());
        let text = "";
        for (const { letter, count, literal } of this.parts) {
            if (letter === "") text += literal;
            else if (letter === "M" && count >= 3) {
                const name = MONTHS[value.getMonth()] ?? "";
                text += count === 3 ? name.slice(0, 3) : name;
            } else {
                text += globalThis.String(SimpleDateFormat.fieldOf(value, letter, count)).padStart(count, "0");
            }
        }
        return text;
    }

    /// BORROW: `value`: valid during the call
    private static fieldOf(value: globalThis.Date, letter: string, count: number): number {
        switch (letter) {
            case "y":
                return count === 2 ? value.getFullYear() % 100 : value.getFullYear();
            case "M":
                return value.getMonth() + 1;
            case "d":
                return value.getDate();
            case "H":
                return value.getHours();
            case "m":
                return value.getMinutes();
            case "s":
                return value.getSeconds();
            default:
                return value.getMilliseconds();
        }
    }

    /**
     * Reads the date at the start of the text; what is after it is not looked
     * at. As in Java, a number out of its range changes the next field (the
     * month 13 is the January of the next year), and the fields that are not in
     * the pattern are the ones of the start of 1970.
     * @throws ParseException when the text does not have the format
     */
    public parse(text: string): Date {
        const fields: LocalTime = { year: 1970, month: 0, day: 1, hour: 0, minute: 0, second: 0, millis: 0 };
        // The years of two digits are the ones from 80 years ago on
        const century = SimpleDateFormat.localTimeOf(new globalThis.Date());
        century.year -= 80;
        const centuryStart = SimpleDateFormat.toInstant(century);
        let isAmbiguousYear = false;

        let at = 0;
        const failAt = (offset: number): never => {
            throw new ParseException(`Unparseable date: "${text}"`, offset);
        };
        for (const [i, { letter, count, literal }] of this.parts.entries()) {
            if (letter === "") {
                if (text.charAt(at) !== literal) failAt(at);
                at++;
                continue;
            }
            // The blanks count as part of the field
            const fieldStart = at;
            while (text.charAt(at) === " " || text.charAt(at) === "\t") at++;
            if (at >= text.length) failAt(fieldStart);
            if (letter === "M" && count >= 3) {
                const [month, length] = SimpleDateFormat.findMonth(text.slice(fieldStart));
                if (month < 0) failAt(at);
                fields.month = month;
                at = fieldStart + length;
                continue;
            }

            // Next to another number, this one has only the places of the pattern
            const next = this.parts[i + 1];
            const isLimited = next !== undefined && next.letter !== "" && !(next.letter === "M" && next.count >= 3);
            const end = isLimited ? fieldStart + count : text.length;
            const found = /^-?\d+/.exec(text.slice(at, globalThis.Math.max(at, end)));
            if (found === null || end > text.length) return failAt(at);
            const number = found[0];
            at += number.length;
            const value = Number(number);
            if (letter === "y") {
                fields.year = value;
                if (count <= 2 && /^\d\d$/.test(number)) {
                    const first = century.year % 100;
                    fields.year = century.year - first + value + (value < first ? 100 : 0);
                    isAmbiguousYear = value === first;
                }
            } else if (letter === "M") fields.month = value - 1;
            else if (letter === "d") fields.day = value;
            else if (letter === "H") fields.hour = value;
            else if (letter === "m") fields.minute = value;
            else if (letter === "s") fields.second = value;
            else fields.millis = value;
        }

        const { millis } = fields;
        fields.millis = 0;
        let instant = SimpleDateFormat.toInstant(fields);
        if (isAmbiguousYear && instant < centuryStart) {
            fields.year += 100;
            instant = SimpleDateFormat.toInstant(fields);
        }
        return new Date(instant + millis);
    }

    /** @returns the month whose name, or its first three letters, starts the text, or -1, and the length of the name */
    private static findMonth(text: string): [number, number] {
        const lower = text.toLowerCase();
        let found: [number, number] = [-1, 0];
        for (const [i, month] of MONTHS.entries()) {
            for (const name of [month.toLowerCase(), month.slice(0, 3).toLowerCase()]) {
                if (lower.startsWith(name) && name.length > found[1]) found = [i, name.length];
            }
        }
        return found;
    }

    /// OWN (return): new object; the caller owns it
    /// BORROW: `value`: valid during the call
    private static localTimeOf(value: globalThis.Date): LocalTime {
        return {
            year: value.getFullYear(),
            month: value.getMonth(),
            day: value.getDate(),
            hour: value.getHours(),
            minute: value.getMinutes(),
            second: value.getSeconds(),
            millis: value.getMilliseconds(),
        };
    }

    /** @returns the milliseconds from the start of 1970 to a local time, as if it was UTC */
    /// BORROW: `local`: valid during the call
    private static countMillis(local: LocalTime): number {
        // `Date.UTC` takes the years from 0 to 99 for the ones of the twentieth century
        const day = new globalThis.Date(0).setUTCFullYear(local.year, local.month, local.day);
        return day + ((local.hour * 60 + local.minute) * 60 + local.second) * 1000 + local.millis;
    }

    private static offsetAt(instant: number): number {
        return SimpleDateFormat.countMillis(SimpleDateFormat.localTimeOf(new globalThis.Date(instant))) - instant;
    }

    /**
     * @returns the instant of a local time, as Java chooses it when the clocks
     * change: the second one of a time that happened twice, and one hour later
     * for a time that did not exist
     */
    /// BORROW: `local`: valid during the call
    private static toInstant(local: LocalTime): number {
        const wanted = SimpleDateFormat.countMillis(local);
        const after = SimpleDateFormat.offsetAt(wanted + DAY);
        if (SimpleDateFormat.offsetAt(wanted - after) === after) return wanted - after;
        return wanted - SimpleDateFormat.offsetAt(wanted - DAY);
    }
}
