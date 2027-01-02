import { describe, expect, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import { Random } from "java/util/Random.js";
import { VSDKFatalException } from "vsdk/toolkit/common/VSDKFatalException.js";
import { _CircularDoubleLinkedList } from "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/genericPolygonClipper/_CircularDoubleLinkedList.js";

function build(...values: number[]): _CircularDoubleLinkedList<number> {
    const list = new _CircularDoubleLinkedList<number>();
    for (const value of values) {
        list.add(value);
    }
    return list;
}

/** The data of the list, after checking the links and the mark of the head. */
function read(list: _CircularDoubleLinkedList<number>): ArrayList<number> {
    const data = new ArrayList<number>();
    let node = list.getHead();
    let linked = true;
    if (node !== null) {
        do {
            linked = linked && node.isHead() === (node === list.getHead());
            linked = linked && node.getNext().getPrevious() === node;
            data.add(node.getData());
            node = node.getNext();
        } while (node !== list.getHead());
    }
    expect(linked).toBe(true);
    expect(list.size()).toBe(data.size());
    return data;
}

describe("_CircularDoubleLinkedListTest", () => {
    it("given_randomOperations_when_applied_then_theListIsAsAnArrayList", () => {
        // 1. Arrange
        const random = new Random(1);
        const list = build();
        const model = new ArrayList<number>();

        for (let i = 0; i < 2000; i++) {
            // Action
            const position = random.nextInt(model.size() + 1);
            switch (random.nextInt(4)) {
                case 0:
                    list.add(i);
                    model.add(i);
                    break;
                case 1:
                    list.add(position, i);
                    model.add(position, i);
                    break;
                case 2:
                    if (position < model.size()) {
                        let node = list.getHead();
                        for (let j = 0; j < position; j++) {
                            node = node!.getNext();
                        }
                        expect(list.insertBefore(i, node!)!.getData()).toBe(i);
                        model.add(position, i);
                    }
                    break;
                default:
                    if (position < model.size()) {
                        list.remove(position);
                        model.remove(position);
                    }
                    break;
            }

            // Assert
            expect(read(list).toArray()).toEqual(model.toArray());
        }
    });

    it("given_anIndexAfterTheEnd_when_addedOrRemoved_then_itIsAppendedOrAnError", () => {
        // 1. Arrange
        const list = build(1, 2);

        // Action
        list.add(10, 3);

        // Assert
        expect(read(list).toArray()).toEqual([1, 2, 3]);
        expect(() => list.remove(3)).toThrow(VSDKFatalException);
        expect(read(list).toArray()).toEqual([1, 2, 3]);
    });

    it("given_theHeadOfAnotherList_when_insertingBeforeIt_then_itIsAnError", () => {
        // 1. Arrange
        const list = build(1, 2);
        const other = build(3);

        // Action and Assert
        expect(() => list.insertBefore(4, other.getHead()!)).toThrow(VSDKFatalException);
        expect(read(list).toArray()).toEqual([1, 2]);
        expect(read(other).toArray()).toEqual([3]);
    });
});
