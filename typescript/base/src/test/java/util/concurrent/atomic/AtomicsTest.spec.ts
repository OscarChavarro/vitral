import { describe, expect, it } from "vitest";
import { AtomicBoolean } from "java/util/concurrent/atomic/AtomicBoolean.js";
import { AtomicInteger } from "java/util/concurrent/atomic/AtomicInteger.js";
import { AtomicReference } from "java/util/concurrent/atomic/AtomicReference.js";

describe("AtomicsTest", () => {
    it("IntegerReturnsTheValueBeforeOrAfterAsTheNameSays", () => {
        const number = new AtomicInteger(5);
        expect(number.getAndIncrement()).toBe(5);
        expect(number.incrementAndGet()).toBe(7);
        expect(number.getAndDecrement()).toBe(7);
        expect(number.decrementAndGet()).toBe(5);
        expect(number.getAndAdd(10)).toBe(5);
        expect(number.addAndGet(-5)).toBe(10);
        expect(number.getAndSet(1)).toBe(10);
        expect(number.get()).toBe(1);
    });

    it("IntegerChangesOnlyTheExpectedValueAndWraps", () => {
        const number = new AtomicInteger(5);
        expect(number.compareAndSet(4, 9)).toBe(false);
        expect(number.compareAndExchange(4, 9)).toBe(5);
        expect(number.compareAndSet(5, 2147483647)).toBe(true);
        expect(number.incrementAndGet()).toBe(-2147483648);
    });

    it("BooleanStartsFalseAndExchanges", () => {
        const flag = new AtomicBoolean();
        expect(flag.get()).toBe(false);
        expect(flag.getAndSet(true)).toBe(false);
        expect(flag.compareAndSet(false, true)).toBe(false);
        expect(flag.compareAndSet(true, false)).toBe(true);
        expect(flag.get()).toBe(false);
    });

    it("ReferenceStartsNullAndComparesIdentity", () => {
        const one = { value: 1 };
        const other = { value: 1 };
        const reference = new AtomicReference<{ value: number }>();
        expect(reference.get()).toBe(null);
        expect(reference.compareAndSet(null, one)).toBe(true);
        expect(reference.compareAndSet(other, null)).toBe(false);
        expect(reference.getAndSet(other)).toBe(one);
        expect(reference.get()).toBe(other);
    });
});
