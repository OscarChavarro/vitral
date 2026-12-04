import { describe, expect, it } from "vitest";
import { ArrayDeque } from "java/util/ArrayDeque.js";
import { PriorityQueue } from "java/util/PriorityQueue.js";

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

describe("JdkQueuesApiTest", () => {
    it("ArrayDequeGrowsFromBothEnds", () => {
        // 1. Arrange
        const stack = new ArrayDeque<number>();

        const deque = new ArrayDeque<number>();

        for (let i = 0; i < 100; i++) {
            // Action
            stack.push(i);

            // Assert
            expect(stack.size()).toBe(i + 1);
            expect(stack.peekFirst()).toBe(i);
            expect(stack.peekLast()).toBe(0);
        }

        for (let i = 99; i >= 0; i--) {
            // Action
            const popped = stack.pop();

            // Assert
            expect(popped).toBe(i);
        }

        // Action
        for (let i = 1; i <= 100; i++) {
            deque.addFirst(-i);
            deque.addLast(i);
        }

        // Assert
        expect(stack.isEmpty()).toBe(true);
        expect(deque.size()).toBe(200);

        for (let i = 100; i >= 1; i--) {
            // Action
            const removedFirst = deque.removeFirst();
            const removedLast = deque.removeLast();

            // Assert
            expect(removedFirst).toBe(-i);
            expect(removedLast).toBe(i);
        }

        // Assert
        expect(deque.isEmpty()).toBe(true);
    });

    it("ArrayDequeCopiesWrappedElements", () => {
        // 1. Arrange
        // After push the elements wrap around the end of the array
        const original = new ArrayDeque<number>();
        original.addLast(3);

        // Action
        original.push(2);
        original.push(1);

        const copy = new ArrayDeque<number>(original);

        // The copy does not share storage with the original
        original.push(0);

        // Assert
        expect(original.size()).toBe(4);

        expect(copy.size()).toBe(3);

        for (let i = 1; i <= 3; i++) {
            // Action
            const popped = copy.pop();

            // Assert
            expect(popped).toBe(i);
        }

        // Action
        // The copies keep working when they grow
        const empty = new ArrayDeque<number>(copy);

        // Assert
        expect(copy.isEmpty()).toBe(true);
        expect(empty.isEmpty()).toBe(true);

        // 1. Arrange
        for (let i = 0; i < 100; i++) {
            copy.push(i);
        }
        const large = new ArrayDeque<number>(copy);

        for (let i = 99; i >= 0; i--) {
            // Action
            const largePopped = large.pop();

            // Assert
            expect(largePopped).toBe(i);
        }
    });

    it("PriorityQueueGrowsReadingOnlyItsElements", () => {
        // 1. Arrange
        const queue = new PriorityQueue<QueuedElement>(1);

        for (let i = 0; i < 101; i++) {
            // Action
            queue.add(new QueuedElement((i * 37) % 101));

            // Assert
            expect(queue.size()).toBe(i + 1);
        }

        for (let i = 0; i < 101; i++) {
            // Action
            const polled = queue.poll();

            // Assert
            expect(polled!.getValue()).toBe(i);
        }

        // Assert
        expect(queue.size()).toBe(0);
    });

    it("ArrayDequeAndPriorityQueueIterators", () => {
        // 1. Arrange
        const deque = new ArrayDeque<number>();
        deque.addLast(2);
        deque.addFirst(1);
        deque.addLast(3);
        const dequeIterator = deque.iterator();
        let expected = 1;

        const queue = new PriorityQueue<number>();
        let sum = 0;
        let count = 0;

        while (dequeIterator.hasNext()) {
            // Action
            const nextValue = dequeIterator.next();

            // Assert
            expect(nextValue).toBe(expected++);
        }

        // Action
        queue.add(5);
        queue.add(1);
        queue.add(3);
        const queueIterator = queue.iterator();
        while (queueIterator.hasNext()) {
            sum += queueIterator.next();
            count++;
        }

        // Assert
        expect(expected).toBe(4);
        expect(count).toBe(3);
        expect(sum).toBe(9);
        expect(queue.peek()).toBe(1);
    });
});
