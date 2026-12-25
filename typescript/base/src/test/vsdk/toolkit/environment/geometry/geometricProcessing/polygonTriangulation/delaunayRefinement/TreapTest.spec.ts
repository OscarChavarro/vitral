import { describe, expect, it } from "vitest";
import { Random } from "java/util/Random";
import { _Treap } from "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/_Treap";

function isLess(a: number, b: number): boolean {
    return a < b;
}

describe("TreapTest", () => {
    // Compares the tree with a sorted list, after additions and removals.
    it("hasTheSequenceOfASortedList", () => {
        // 1. Arrange
        const tree = new _Treap<number>();
        const expected: _Treap.Node<number>[] = [];
        const random = new Random(7);

        // Action
        for (let step = 0; step < 3000; ++step) {
            const operation = random.nextInt(4);
            if (operation === 0 && expected.length > 0) {
                const position = random.nextInt(expected.length);
                tree.remove(expected[position]!);
                expected.splice(position, 1);
            } else if (operation === 1 && expected.length > 0) {
                const position = random.nextInt(expected.length);
                const node = expected[position]!;
                expected.splice(position, 0, tree.addBefore(node.getValue()!, node));
            } else {
                const value = random.nextInt(50);
                let position = 0;
                while (position < expected.length && expected[position]!.getValue()! <= value) {
                    ++position;
                }
                expected.splice(position, 0, tree.add(value, isLess));
            }
        }

        let isEqual = !tree.isEmpty() && expected.length > 0;
        let node: _Treap.Node<number> | null = isEqual ? tree.first() : null;
        for (let i = 0; i < expected.length; ++i) {
            isEqual = isEqual && node === expected[i];
            node = node === null ? null : tree.next(node);
        }

        // Assert
        expect(isEqual && node === null, "wrong sequence").toBe(true);
    });
});
