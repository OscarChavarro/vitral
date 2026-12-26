import { describe, expect, it } from "vitest";
import { AtomicBoolean } from "java/util/concurrent/atomic/AtomicBoolean.js";
import { AtomicInteger } from "java/util/concurrent/atomic/AtomicInteger.js";
import { AtomicLong } from "java/util/concurrent/atomic/AtomicLong.js";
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

    it("LongReadsWhatIsWrittenWithEachModeOfAccess", () => {
        const number = new AtomicLong(5n);
        expect(number.getPlain()).toBe(5n);
        number.setPlain(1n << 40n);
        expect(number.getPlain()).toBe(1n << 40n);
        number.setOpaque(-2n);
        expect(number.getOpaque()).toBe(-2n);
        number.setRelease(7n);
        expect(number.getAcquire()).toBe(7n);
        expect(number.get()).toBe(7n);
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

    it("IntegerReadsWhatIsWrittenWithEachModeOfAccess", () => {
        const number = new AtomicInteger();
        number.setPlain(-2);
        expect(number.getPlain()).toBe(-2);
        number.setOpaque(2147483647);
        expect(number.getOpaque()).toBe(2147483647);
        number.setRelease(-2);
        expect(number.getAcquire()).toBe(-2);
        number.lazySet(2147483647);
        expect(number.get()).toBe(2147483647);
    });

    it("IntegerChangesOnlyTheExpectedValueWithEachModeOfAccess", () => {
        const number = new AtomicInteger();
        number.set(-2);
        expect(number.weakCompareAndSetPlain(2147483647, 2147483647)).toBe(false);
        expect(number.weakCompareAndSetPlain(-2, 2147483647)).toBe(true);
        expect(number.get()).toBe(2147483647);
        expect(number.weakCompareAndSetVolatile(-2, -2)).toBe(false);
        expect(number.weakCompareAndSetVolatile(2147483647, -2)).toBe(true);
        expect(number.get()).toBe(-2);
        expect(number.weakCompareAndSetAcquire(2147483647, 2147483647)).toBe(false);
        expect(number.weakCompareAndSetAcquire(-2, 2147483647)).toBe(true);
        expect(number.get()).toBe(2147483647);
        expect(number.weakCompareAndSetRelease(-2, -2)).toBe(false);
        expect(number.weakCompareAndSetRelease(2147483647, -2)).toBe(true);
        expect(number.get()).toBe(-2);
        expect(number.compareAndExchangeAcquire(2147483647, 2147483647)).toBe(-2);
        expect(number.compareAndExchangeAcquire(-2, 2147483647)).toBe(-2);
        expect(number.get()).toBe(2147483647);
        expect(number.compareAndExchangeRelease(-2, -2)).toBe(2147483647);
        expect(number.compareAndExchangeRelease(2147483647, -2)).toBe(2147483647);
        expect(number.get()).toBe(-2);
    });

    it("BooleanReadsWhatIsWrittenWithEachModeOfAccess", () => {
        const flag = new AtomicBoolean();
        flag.setPlain(true);
        expect(flag.getPlain()).toBe(true);
        flag.setOpaque(false);
        expect(flag.getOpaque()).toBe(false);
        flag.setRelease(true);
        expect(flag.getAcquire()).toBe(true);
        flag.lazySet(false);
        expect(flag.get()).toBe(false);
    });

    it("BooleanChangesOnlyTheExpectedValueWithEachModeOfAccess", () => {
        const flag = new AtomicBoolean();
        flag.set(true);
        expect(flag.weakCompareAndSetPlain(false, false)).toBe(false);
        expect(flag.weakCompareAndSetPlain(true, false)).toBe(true);
        expect(flag.get()).toBe(false);
        expect(flag.weakCompareAndSetVolatile(true, true)).toBe(false);
        expect(flag.weakCompareAndSetVolatile(false, true)).toBe(true);
        expect(flag.get()).toBe(true);
        expect(flag.weakCompareAndSetAcquire(false, false)).toBe(false);
        expect(flag.weakCompareAndSetAcquire(true, false)).toBe(true);
        expect(flag.get()).toBe(false);
        expect(flag.weakCompareAndSetRelease(true, true)).toBe(false);
        expect(flag.weakCompareAndSetRelease(false, true)).toBe(true);
        expect(flag.get()).toBe(true);
        expect(flag.compareAndExchangeAcquire(false, false)).toBe(true);
        expect(flag.compareAndExchangeAcquire(true, false)).toBe(true);
        expect(flag.get()).toBe(false);
        expect(flag.compareAndExchangeRelease(true, true)).toBe(false);
        expect(flag.compareAndExchangeRelease(false, true)).toBe(false);
        expect(flag.get()).toBe(true);
    });

    it("ReferenceReadsWhatIsWrittenWithEachModeOfAccess", () => {
        const one = { value: 1 };
        const other = { value: 1 };
        const reference = new AtomicReference<{ value: number }>();
        reference.setPlain(one);
        expect(reference.getPlain()).toBe(one);
        reference.setOpaque(other);
        expect(reference.getOpaque()).toBe(other);
        reference.setRelease(one);
        expect(reference.getAcquire()).toBe(one);
        reference.lazySet(other);
        expect(reference.get()).toBe(other);
    });

    it("ReferenceChangesOnlyTheExpectedValueWithEachModeOfAccess", () => {
        const one = { value: 1 };
        const other = { value: 1 };
        const reference = new AtomicReference<{ value: number }>();
        reference.set(one);
        expect(reference.weakCompareAndSetPlain(other, other)).toBe(false);
        expect(reference.weakCompareAndSetPlain(one, other)).toBe(true);
        expect(reference.get()).toBe(other);
        expect(reference.weakCompareAndSetVolatile(one, one)).toBe(false);
        expect(reference.weakCompareAndSetVolatile(other, one)).toBe(true);
        expect(reference.get()).toBe(one);
        expect(reference.weakCompareAndSetAcquire(other, other)).toBe(false);
        expect(reference.weakCompareAndSetAcquire(one, other)).toBe(true);
        expect(reference.get()).toBe(other);
        expect(reference.weakCompareAndSetRelease(one, one)).toBe(false);
        expect(reference.weakCompareAndSetRelease(other, one)).toBe(true);
        expect(reference.get()).toBe(one);
        expect(reference.compareAndExchangeAcquire(other, other)).toBe(one);
        expect(reference.compareAndExchangeAcquire(one, other)).toBe(one);
        expect(reference.get()).toBe(other);
        expect(reference.compareAndExchangeRelease(one, one)).toBe(other);
        expect(reference.compareAndExchangeRelease(other, one)).toBe(other);
        expect(reference.get()).toBe(one);
    });
});
