import { describe, expect, it } from "vitest";
import { NullPointerException } from "java/lang/NullPointerException.js";
import { BiConsumer } from "java/util/function/BiConsumer.js";
import { BooleanSupplier } from "java/util/function/BooleanSupplier.js";
import { Consumer } from "java/util/function/Consumer.js";
import { Function } from "java/util/function/Function.js";
import { Predicate } from "java/util/function/Predicate.js";
import { Supplier } from "java/util/function/Supplier.js";
import { ToDoubleFunction } from "java/util/function/ToDoubleFunction.js";

const NOTHING = null as never;

describe("FunctionsTest", () => {
    it("LambdasAndObjectsAreCalled", () => {
        expect(Supplier.of(() => "a").get()).toBe("a");
        expect(BooleanSupplier.of(() => true).getAsBoolean()).toBe(true);
        expect(ToDoubleFunction.of((text: string) => text.length / 2).applyAsDouble("abc")).toBe(1.5);

        class Counter extends Supplier<number> {
            private count = 0;
            public override get(): number {
                return ++this.count;
            }
        }
        const counter = Supplier.of(new Counter());
        counter.get();
        expect(counter.get()).toBe(2);
        expect(() => Supplier.of(NOTHING)).toThrow(NullPointerException);
    });

    it("FunctionsCompose", () => {
        const increment = Function.of((value: number) => value + 1);
        const twice = Function.of((value: number) => value * 2);
        expect(increment.andThen(twice).apply(3)).toBe(8);
        expect(increment.compose(twice).apply(3)).toBe(7);
        expect(Function.identity<string>().apply("x")).toBe("x");
        expect(() => increment.andThen(NOTHING)).toThrow(NullPointerException);
        expect(() => increment.compose(NOTHING)).toThrow(NullPointerException);
    });

    it("PredicatesShortCircuit", () => {
        const calls: string[] = [];
        const no = Predicate.of((value: number) => (calls.push("no" + value), false));
        const yes = Predicate.of((value: number) => (calls.push("yes" + value), true));
        expect(no.and(yes).test(1)).toBe(false);
        expect(yes.or(no).test(2)).toBe(true);
        expect(calls).toEqual(["no1", "yes2"]);
        expect(yes.and(yes).test(3)).toBe(true);
        expect(no.or(no).test(3)).toBe(false);
        expect(no.negate().test(3)).toBe(true);
        expect(Predicate.not(yes).test(3)).toBe(false);
        expect(Predicate.isEqual<string | null>("a").test("a")).toBe(true);
        expect(Predicate.isEqual<string | null>(null).test(null)).toBe(true);
        expect(() => yes.and(NOTHING)).toThrow(NullPointerException);
        expect(() => yes.or(NOTHING)).toThrow(NullPointerException);
        expect(() => Predicate.not(NOTHING)).toThrow(NullPointerException);
    });

    it("ConsumersRunInOrder", () => {
        const calls: string[] = [];
        const first = Consumer.of((value: string) => void calls.push("1" + value));
        const second = Consumer.of((value: string) => void calls.push("2" + value));
        first.andThen(second).accept("a");
        const one = BiConsumer.of((key: string, value: number) => void calls.push(key + value));
        const other = BiConsumer.of((key: string, value: number) => void calls.push(value + key));
        one.andThen(other).accept("k", 7);
        expect(calls).toEqual(["1a", "2a", "k7", "7k"]);
        expect(() => first.andThen(NOTHING)).toThrow(NullPointerException);
        expect(() => one.andThen(NOTHING)).toThrow(NullPointerException);
    });
});
