import { describe, expect, it } from "vitest";
import { NullPointerException } from "java/lang/NullPointerException.js";
import { NoSuchElementException } from "java/util/NoSuchElementException.js";
import { Optional } from "java/util/Optional.js";

describe("OptionalTest", () => {
    it("EmptyHasNoValue", () => {
        const empty = Optional.empty<number>();
        expect(empty.isPresent()).toBe(false);
        expect(empty.isEmpty()).toBe(true);
        expect(() => empty.get()).toThrow(NoSuchElementException);
        expect(() => empty.orElseThrow(() => new NullPointerException())).toThrow(NullPointerException);
        expect(empty.orElse(7)).toBe(7);
        expect(empty.orElseGet(() => 8)).toBe(8);
        expect(empty.hashCode()).toBe(0);
    });

    it("PresentValue", () => {
        const optional = Optional.of(0);
        expect(optional.isPresent()).toBe(true);
        expect(optional.get()).toBe(0);
        expect(optional.orElse(7)).toBe(0);
        expect(Optional.of(3).hashCode()).toBe(3);
    });

    it("NullsAreNotValues", () => {
        expect(() => Optional.of(null)).toThrow(NullPointerException);
        expect(Optional.ofNullable<number>(null).isEmpty()).toBe(true);
        expect(
            Optional.of(1)
                .map(() => null)
                .isEmpty(),
        ).toBe(true);
    });

    it("FunctionsAreCalledOnlyWhenThereIsAValue", () => {
        const optional = Optional.of(4);
        const empty = Optional.empty<number>();
        const calls: number[] = [];
        optional.ifPresent((value) => calls.push(value));
        empty.ifPresent((value) => calls.push(value));
        optional.ifPresentOrElse(
            (value) => calls.push(value + 1),
            () => calls.push(-1),
        );
        empty.ifPresentOrElse(
            (value) => calls.push(value),
            () => calls.push(-2),
        );
        expect(calls).toEqual([4, 5, -2]);
        expect(optional.map((value) => "" + value).get()).toBe("4");
        expect(optional.flatMap((value) => Optional.of(value * 2)).get()).toBe(8);
        expect(empty.map((value) => value * 2).isEmpty()).toBe(true);
        expect(optional.filter((value) => value > 3).isPresent()).toBe(true);
        expect(optional.filter((value) => value > 4).isEmpty()).toBe(true);
    });

    it("EqualsComparesTheValues", () => {
        expect(Optional.of("a").equals(Optional.of("a"))).toBe(true);
        expect(Optional.of("a").equals(Optional.of("b"))).toBe(false);
        expect(Optional.of("a").equals(Optional.empty<string>())).toBe(false);
        expect(Optional.empty<string>().equals(Optional.ofNullable<string>(null))).toBe(true);
    });
});
