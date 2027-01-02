//= References:                                                             =
//= [TELL1991] Teller, S.; Sequin, C. "Visibility Preprocessing For       =
//=          Interactive Walkthroughs", SIGGRAPH 1991.                    =

import { ArrayList } from "../../../../../../java/util/ArrayList.js";
import { BinarySpacePartitionElement } from "./BinarySpacePartitionElement.js";
import { BinarySpacePartitionLeafMatrix } from "./BinarySpacePartitionLeafMatrix.js";
import { BinarySpacePartitionLeafSet } from "./BinarySpacePartitionLeafSet.js";
import type { BinarySpacePartitionLinks } from "./BinarySpacePartitionLinks.js";
import type { BinarySpacePartitionTree } from "./BinarySpacePartitionTree.js";
import { _BinarySpacePartitionPortal } from "./_BinarySpacePartitionPortal.js";
import { _BinarySpacePartitionPortalWalk } from "./_BinarySpacePartitionPortalWalk.js";

/**
Which leaves of a `BinarySpacePartitionTree` can be joined by a straight line
that only crosses some of its links: the ones that the program gives, as the
open ones. It is the cell to cell visibility of [TELL1991].

From each link, the search goes on through the links after it. Each one is cut by
the planes that separate the two before it from each other: what is out of them is not in any
line through both. When nothing of it is left, no line goes that way.

The result is conservative: a false is a proof that there is no line wider than the
tolerance, and a true only says that it was not discarded. It is symmetric, and
each leaf reaches itself.
Stateless.
*/
export class BinarySpacePartitionReachability {
    private constructor() {}

    /**
    @param ways the indices of the links that can be crossed
    @param tolerance of the cells, as in `BinarySpacePartitionCell`
    */
    public static findReachable(
        tree: BinarySpacePartitionTree,
        links: BinarySpacePartitionLinks,
        ways: ArrayList<number>,
        tolerance: number,
    ): BinarySpacePartitionLeafMatrix {
        const leafCount = tree.getLeafCount();
        const portals = BinarySpacePartitionReachability.listPortals(tree, links, ways);
        const exits = BinarySpacePartitionReachability.listExits(portals, leafCount);
        const candidates = new ArrayList<BinarySpacePartitionLeafSet>();
        for (let i = 0; i < portals.size(); i++) {
            candidates.add(BinarySpacePartitionReachability.flood(portals, exits, i, tolerance));
        }
        const rows = new ArrayList<BinarySpacePartitionLeafSet>();
        for (let i = 0; i < leafCount; i++) {
            rows.add(new BinarySpacePartitionLeafSet(leafCount));
            rows.get(i).add(i);
        }
        const order = BinarySpacePartitionReachability.sortByCount(candidates);
        for (let k = 0; k < order.size(); k++) {
            const i = order.get(k);
            const walk = new _BinarySpacePartitionPortalWalk(portals, exits, candidates, tolerance, leafCount);
            walk.start(i);
            rows.get(portals.get(i).getFromLeaf()).addAll(walk.getReached());
            // What was discarded from this portal is also discarded for the ones before it
            candidates.set(i, walk.getReached());
        }
        const matrix = new BinarySpacePartitionLeafMatrix(leafCount);
        for (let i = 0; i < leafCount; i++) {
            for (let j = 0; j < leafCount; j++) {
                // A line has two directions: one that discards it is enough
                if (rows.get(i).contains(j) && rows.get(j).contains(i)) {
                    matrix.add(i, j);
                }
            }
        }
        return matrix;
    }

    private static listPortals(
        tree: BinarySpacePartitionTree,
        links: BinarySpacePartitionLinks,
        ways: ArrayList<number>,
    ): ArrayList<_BinarySpacePartitionPortal> {
        const portals = new ArrayList<_BinarySpacePartitionPortal>();
        for (let i = 0; i < ways.size(); i++) {
            const link = links.getLink(ways.get(i));
            const plane = tree.getPlaneOf(BinarySpacePartitionElement.ofNode(link.getNodeIndex()));
            const length = plane.getCoefficients().length();
            const normal = plane.getCoefficients().multiply(1 / length);
            const distance = -plane.getConstantCoefficient() / length;
            portals.add(
                new _BinarySpacePartitionPortal(
                    link.getCorners(),
                    normal.multiply(-1),
                    -distance,
                    link.getLeaf(0),
                    link.getLeaf(1),
                ),
            );
            portals.add(
                new _BinarySpacePartitionPortal(link.getCorners(), normal, distance, link.getLeaf(1), link.getLeaf(0)),
            );
        }
        return portals;
    }

    /** The indices of the sets, from the one with the fewest leaves: a counting sort */
    private static sortByCount(sets: ArrayList<BinarySpacePartitionLeafSet>): ArrayList<number> {
        const byCount = new ArrayList<ArrayList<number>>();
        for (let i = 0; i < sets.size(); i++) {
            const count = sets.get(i).getCount();
            while (byCount.size() <= count) {
                byCount.add(new ArrayList<number>());
            }
            byCount.get(count).add(i);
        }
        const order = new ArrayList<number>();
        for (let i = 0; i < byCount.size(); i++) {
            for (let j = 0; j < byCount.get(i).size(); j++) {
                order.add(byCount.get(i).get(j));
            }
        }
        return order;
    }

    /** For each leaf, the portals that go out of it */
    private static listExits(
        portals: ArrayList<_BinarySpacePartitionPortal>,
        leafCount: number,
    ): ArrayList<ArrayList<number>> {
        const exits = new ArrayList<ArrayList<number>>();
        for (let i = 0; i < leafCount; i++) {
            exits.add(new ArrayList<number>());
        }
        for (let i = 0; i < portals.size(); i++) {
            exits.get(portals.get(i).getFromLeaf()).add(i);
        }
        return exits;
    }

    /** The leaves that are after a portal, through others that look to the same side */
    private static flood(
        portals: ArrayList<_BinarySpacePartitionPortal>,
        exits: ArrayList<ArrayList<number>>,
        start: number,
        tolerance: number,
    ): BinarySpacePartitionLeafSet {
        const first = portals.get(start);
        const found = new BinarySpacePartitionLeafSet(exits.size());
        const pending = new ArrayList<number>();
        found.add(first.getToLeaf());
        pending.add(first.getToLeaf());
        for (let i = 0; i < pending.size(); i++) {
            const leafExits = exits.get(pending.get(i));
            for (let j = 0; j < leafExits.size(); j++) {
                const next = portals.get(leafExits.get(j));
                if (
                    !found.contains(next.getToLeaf()) &&
                    first.hasAfter(next.getCorners(), tolerance) &&
                    next.hasBefore(first.getCorners(), tolerance)
                ) {
                    found.add(next.getToLeaf());
                    pending.add(next.getToLeaf());
                }
            }
        }
        return found;
    }
}
