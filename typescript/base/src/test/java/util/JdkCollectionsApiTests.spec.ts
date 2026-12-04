import { describe, expect, it } from "vitest";
import { String as JavaString } from "java/lang/String.js";
import { ArrayDeque } from "java/util/ArrayDeque.js";
import { ArrayList } from "java/util/ArrayList.js";
import { Collections } from "java/util/Collections.js";
import type { Comparator } from "java/util/Comparator.js";
import { HashMap } from "java/util/HashMap.js";
import type { Iterator } from "java/util/Iterator.js";
import { NoSuchElementException } from "java/util/NoSuchElementException.js";
import { Objects } from "java/util/Objects.js";
import { PriorityQueue } from "java/util/PriorityQueue.js";
import { TreeMap } from "java/util/TreeMap.js";
import { TreeSet } from "java/util/TreeSet.js";

class Point {
    public constructor(public readonly x: number) {}

    public equals(other: Point): boolean {
        return this.x === other.x;
    }
}

class QueuedElement {
    private readonly value: number;

    public constructor(value: number) {
        this.value = value;
    }

    public getValue(): number {
        return this.value;
    }

    public compareTo(other: QueuedElement): number {
        return this.value - other.value;
    }
}

describe("JdkObjectsTest", () => {
    it("EqualsUsesEqualsMethodOrIdentity", () => {
        expect(Objects.equals(new JavaString("a"), new JavaString("a"))).toBe(true);
        expect(Objects.equals(new JavaString("a"), new JavaString("b"))).toBe(false);
        expect(Objects.equals(new Point(3), new Point(3))).toBe(true);
        expect(Objects.equals(4, 4)).toBe(true);
        const value = { v: 1 };
        const other = { v: 1 };
        expect(Objects.equals(value, value)).toBe(true);
        expect(Objects.equals(value, other)).toBe(false);
    });
});

describe("JdkArrayListApiTest", () => {
    it("StringElementsAreComparedWithEquals", () => {
        const list = new ArrayList<JavaString>();
        list.add(new JavaString("one"));
        list.add(new JavaString("two"));
        expect(list.indexOf(new JavaString("two"))).toBe(1);
        expect(list.contains(new JavaString("one"))).toBe(true);
        expect(list.removeElement(new JavaString("one"))).toBe(true);
        expect(list.removeElement(new JavaString("one"))).toBe(false);
        expect(list.size()).toBe(1);
    });

    it("SortNullUsesCompareTo", () => {
        const list = new ArrayList<JavaString>();
        list.add(new JavaString("pear"));
        list.add(new JavaString("apple"));
        list.add(new JavaString("fig"));
        list.sort(null);
        expect(list.get(0).toString()).toBe("apple");
        expect(list.get(1).toString()).toBe("fig");
        expect(list.get(2).toString()).toBe("pear");
    });

    it("SortWithComparatorAndLambda", () => {
        class Descending implements Comparator<number> {
            public compare(a: number, b: number): number {
                return b - a;
            }
        }
        const list = new ArrayList<number>();
        list.add(2);
        list.add(5);
        list.add(1);
        list.sort(new Descending());
        expect(list.get(0)).toBe(5);
        expect(list.get(2)).toBe(1);
        list.sort({ compare: (a, b) => a - b });
        expect(list.get(0)).toBe(1);
        expect(list.get(2)).toBe(5);
    });
});

describe("JdkCollectionsApiTest", () => {
    it("SwapExchangesTwoPositions", () => {
        const list = new ArrayList<number>();
        list.add(1);
        list.add(2);
        list.add(3);
        Collections.swap(list, 0, 2);
        expect(list.get(0)).toBe(3);
        expect(list.get(2)).toBe(1);
    });
});

describe("JdkTreeSetApiTest", () => {
    it("IteratorFirstLastAndCopyToList", () => {
        const set = new TreeSet<number>();
        set.add(30);
        set.add(10);
        set.add(20);
        expect(set.first()).toBe(10);
        expect(set.last()).toBe(30);
        const iterator: Iterator<number> = set.iterator();
        let expected = 10;
        while (iterator.hasNext()) {
            expect(iterator.next()).toBe(expected);
            expected += 10;
        }
        expect(() => iterator.next()).toThrow(NoSuchElementException);

        const values = new TreeSet<number>();
        values.add(2.5);
        values.add(-1.0);
        const list = new ArrayList<number>(values);
        expect(list.size()).toBe(2);
        expect(list.get(0)).toBe(-1.0);
        expect(list.get(1)).toBe(2.5);

        const empty = new TreeSet<number>();
        expect(() => empty.first()).toThrow(NoSuchElementException);
    });
});

describe("JdkTreeMapApiTest", () => {
    it("KeySetAndValuesFollowKeyOrder", () => {
        const map = new TreeMap<JavaString, number>();
        map.put(new JavaString("b"), 2);
        map.put(new JavaString("c"), 3);
        map.put(new JavaString("a"), 1);
        const keys = new ArrayList<JavaString>(map.keySet());
        const values: number[] = map.values();
        expect(keys.size()).toBe(3);
        expect(keys.get(0).toString()).toBe("a");
        expect(keys.get(2).toString()).toBe("c");
        expect(values[0]).toBe(1);
        expect(values[2]).toBe(3);
        expect(map.get(new JavaString("b"))).toBe(2);
    });
});

describe("JdkHashMapApiTest", () => {
    it("StringKeysAreComparedWithEquals", () => {
        const map = new HashMap<JavaString, number>();
        const key = new JavaString("key");
        map.put(key, 7);
        expect(map.containsKey(new JavaString("key"))).toBe(true);
        expect(map.get(new JavaString("key"))).toBe(7);
    });
});

describe("JdkQueuesApiTest", () => {
    it("ArrayDequeGrowsFromBothEnds", () => {
        const stack = new ArrayDeque<number>();
        for (let i = 0; i < 100; i++) {
            stack.push(i);
            expect(stack.size()).toBe(i + 1);
            expect(stack.peekFirst()).toBe(i);
            expect(stack.peekLast()).toBe(0);
        }
        for (let i = 99; i >= 0; i--) {
            expect(stack.pop()).toBe(i);
        }
        expect(stack.isEmpty()).toBe(true);

        const deque = new ArrayDeque<number>();
        for (let i = 1; i <= 100; i++) {
            deque.addFirst(-i);
            deque.addLast(i);
        }
        expect(deque.size()).toBe(200);
        for (let i = 100; i >= 1; i--) {
            expect(deque.removeFirst()).toBe(-i);
            expect(deque.removeLast()).toBe(i);
        }
        expect(deque.isEmpty()).toBe(true);
    });

    it("ArrayDequeCopiesWrappedElements", () => {
        // After push the elements wrap around the end of the array
        const original = new ArrayDeque<number>();
        original.addLast(3);
        original.push(2);
        original.push(1);

        const copy = new ArrayDeque<number>(original);

        // The copy does not share storage with the original
        original.push(0);
        expect(original.size()).toBe(4);

        expect(copy.size()).toBe(3);
        for (let i = 1; i <= 3; i++) {
            expect(copy.pop()).toBe(i);
        }
        expect(copy.isEmpty()).toBe(true);

        // The copies keep working when they grow
        const empty = new ArrayDeque<number>(copy);
        expect(empty.isEmpty()).toBe(true);
        for (let i = 0; i < 100; i++) {
            copy.push(i);
        }
        const large = new ArrayDeque<number>(copy);
        for (let i = 99; i >= 0; i--) {
            expect(large.pop()).toBe(i);
        }
    });

    it("PriorityQueueGrowsReadingOnlyItsElements", () => {
        const queue = new PriorityQueue<QueuedElement>(1);
        for (let i = 0; i < 101; i++) {
            queue.add(new QueuedElement((i * 37) % 101));
            expect(queue.size()).toBe(i + 1);
        }
        for (let i = 0; i < 101; i++) {
            expect(queue.poll()!.getValue()).toBe(i);
        }
        expect(queue.size()).toBe(0);
    });

    it("ArrayDequeAndPriorityQueueIterators", () => {
        const deque = new ArrayDeque<number>();
        deque.addLast(2);
        deque.addFirst(1);
        deque.addLast(3);
        const dequeIterator = deque.iterator();
        let expected = 1;
        while (dequeIterator.hasNext()) {
            expect(dequeIterator.next()).toBe(expected++);
        }
        expect(expected).toBe(4);

        const queue = new PriorityQueue<number>();
        queue.add(5);
        queue.add(1);
        queue.add(3);
        const queueIterator = queue.iterator();
        let sum = 0;
        let count = 0;
        while (queueIterator.hasNext()) {
            sum += queueIterator.next();
            count++;
        }
        expect(count).toBe(3);
        expect(sum).toBe(9);
        expect(queue.peek()).toBe(1);
    });
});
