package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.discontinuities;

import java.util.ArrayList;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.PlanarFace;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.PatchMesh;

/**
A bounding box tree over the patches of the scene, for the discontinuity
location: the patches whose box meets a query box (the box of a source
polygon and a receiver, or of a receiver), in ascending patch order, so
that the location sees its candidates in the same order as a scan of every
patch. Replaces the scan of every patch for every (receiver, source) pair,
O(patches) per pair, by O(log patches + candidates)
(doc/discontinuityMeshing.md, decision 15). Built once before the location,
read-only afterwards: the workers share it.
*/
public final class OccluderIndex {
    // Patches per leaf
    private static final int LEAF_SIZE = 8;

    // Per patch: its box (6 doubles: minimum x y z, maximum x y z)
    private final double[] patchBoxes;
    // Per node: its box (6 doubles)
    private final ArrayList<Double> nodeBoxesList;
    private final double[] nodeBoxes;
    // Per node: first item, item count (leaves), left and right child (-1 in a leaf)
    private final ArrayList<Integer> nodeLinksList;
    private final int[] nodeLinks;
    // Patch positions, grouped by leaf
    private final int[] items;

    /// BORROW: `meshesRef`: valid during the call.
    public OccluderIndex(ArrayList<PatchMesh> meshesRef) {
        final int numberOfPatches = meshesRef.size();
        patchBoxes = new double[6 * numberOfPatches];
        items = new int[numberOfPatches];
        nodeBoxesList = new ArrayList<>();
        nodeLinksList = new ArrayList<>();
        final double[] box = new double[6];
        for ( int m = 0; m < numberOfPatches; m++ ) {
            /// BORROW: element of `meshesRef`; valid in this method.
            final PlanarFace patchRef = meshesRef.get(m).getFace();
            for ( int i = 0; i < patchRef.getNumberOfVertices(); i++ ) {
                final Vector3Dd p = patchRef.getPosition(i);
                for ( int k = 0; k < 3; k++ ) {
                    final double c = p.component(k);
                    box[k] = i == 0 || c < box[k] ? c : box[k];
                    box[3 + k] = i == 0 || c > box[3 + k] ? c : box[3 + k];
                }
            }
            System.arraycopy(box, 0, patchBoxes, 6 * m, 6);
            items[m] = m;
        }
        if ( numberOfPatches > 0 ) {
            buildNode(0, numberOfPatches);
        }
        nodeBoxes = new double[nodeBoxesList.size()];
        for ( int i = 0; i < nodeBoxes.length; i++ ) {
            nodeBoxes[i] = nodeBoxesList.get(i);
        }
        nodeLinks = new int[nodeLinksList.size()];
        for ( int i = 0; i < nodeLinks.length; i++ ) {
            nodeLinks[i] = nodeLinksList.get(i);
        }
        nodeBoxesList.clear();
        nodeLinksList.clear();
    }

    /**
    The node over items [first, first + count): split at the mean of the box
    centres along the longest axis of their extent; in halves by position when
    every centre falls on one side. Returns its index
    */
    private int buildNode(int first, int count) {
        final int node = nodeLinksList.size() / 4;
        final double[] box = new double[6];
        final double[] centreLow = new double[3];
        final double[] centreHigh = new double[3];
        for ( int i = 0; i < count; i++ ) {
            final int item = items[first + i];
            for ( int k = 0; k < 3; k++ ) {
                final double lo = patchBoxes[6 * item + k];
                final double hi = patchBoxes[6 * item + 3 + k];
                final double centre = 0.5 * (lo + hi);
                box[k] = i == 0 || lo < box[k] ? lo : box[k];
                box[3 + k] = i == 0 || hi > box[3 + k] ? hi : box[3 + k];
                centreLow[k] = i == 0 || centre < centreLow[k] ? centre : centreLow[k];
                centreHigh[k] = i == 0 || centre > centreHigh[k] ? centre : centreHigh[k];
            }
        }
        for ( int k = 0; k < 6; k++ ) {
            nodeBoxesList.add(box[k]);
        }
        nodeLinksList.add(first);
        nodeLinksList.add(count);
        nodeLinksList.add(-1);
        nodeLinksList.add(-1);
        if ( count <= LEAF_SIZE ) {
            return node;
        }
        int axis = 0;
        for ( int k = 1; k < 3; k++ ) {
            if ( centreHigh[k] - centreLow[k] > centreHigh[axis] - centreLow[axis] ) {
                axis = k;
            }
        }
        double mean = 0.0;
        for ( int i = 0; i < count; i++ ) {
            final int item = items[first + i];
            mean += 0.5 * (patchBoxes[6 * item + axis] + patchBoxes[6 * item + 3 + axis]);
        }
        mean /= count;
        // Stable partition: the order inside each side is kept
        final int[] low = new int[count];
        final int[] high = new int[count];
        int lowCount = 0;
        int highCount = 0;
        for ( int i = 0; i < count; i++ ) {
            final int item = items[first + i];
            final double centre = 0.5 * (patchBoxes[6 * item + axis] + patchBoxes[6 * item + 3 + axis]);
            if ( centre < mean ) {
                low[lowCount++] = item;
            }
            else {
                high[highCount++] = item;
            }
        }
        if ( lowCount == 0 || lowCount == count ) {
            lowCount = count / 2;
        }
        else {
            for ( int i = 0; i < lowCount; i++ ) {
                items[first + i] = low[i];
            }
            for ( int i = 0; i < highCount; i++ ) {
                items[first + lowCount + i] = high[i];
            }
        }
        final int left = buildNode(first, lowCount);
        final int right = buildNode(first + lowCount, count - lowCount);
        nodeLinksList.set(4 * node + 2, left);
        nodeLinksList.set(4 * node + 3, right);
        return node;
    }

    /// BORROW: `boxRef`: valid during the call.
    private static boolean overlaps(double[] boxRef, int offset, Vector3Dd minimum, Vector3Dd maximum, double margin) {
        for ( int k = 0; k < 3; k++ ) {
            if ( boxRef[offset + 3 + k] < minimum.component(k) - margin
              || boxRef[offset + k] > maximum.component(k) + margin ) {
                return false;
            }
        }
        return true;
    }

    /**
    Bottom-up merge sort of the values
    */
    /// BORROW: `valuesRef`, `bufferRef`: valid during the call.
    private static void sortAscending(ArrayList<Integer> valuesRef, ArrayList<Integer> bufferRef) {
        final int n = valuesRef.size();
        bufferRef.clear();
        bufferRef.addAll(valuesRef);
        /// BORROW: `toRef`, parameter `valuesRef`; valid in this method.
        ArrayList<Integer> fromRef = valuesRef;
        /// BORROW: `swapRef`, parameter `bufferRef`; valid in this method.
        ArrayList<Integer> toRef = bufferRef;
        for ( int width = 1; width < n; width *= 2 ) {
            for ( int low = 0; low < n; low += 2 * width ) {
                final int middle = low + width < n ? low + width : n;
                final int high = low + 2 * width < n ? low + 2 * width : n;
                int i = low;
                int j = middle;
                for ( int k = low; k < high; k++ ) {
                    if ( i < middle && (j >= high || fromRef.get(i).intValue() <= fromRef.get(j).intValue()) ) {
                        toRef.set(k, fromRef.get(i++));
                    }
                    else {
                        toRef.set(k, fromRef.get(j++));
                    }
                }
            }
            /// BORROW: `fromRef`; valid in this method.
            final ArrayList<Integer> swapRef = fromRef;
            fromRef = toRef;
            toRef = swapRef;
        }
        if ( fromRef != valuesRef ) {
            for ( int i = 0; i < n; i++ ) {
                valuesRef.set(i, fromRef.get(i));
            }
        }
    }

    /**
    The positions in the patch list of the patches whose box meets the query
    box enlarged by margin, ascending
    @param bufferRef scratch space of the caller
    */
    /// BORROW: `resultRef`, `bufferRef`: valid during the call.
    public void query(
        Vector3Dd minimum,
        Vector3Dd maximum,
        double margin,
        ArrayList<Integer> resultRef,
        ArrayList<Integer> bufferRef) {
        resultRef.clear();
        if ( nodeLinks.length == 0 ) {
            return;
        }
        // Depth-first, with the buffer as the stack
        bufferRef.clear();
        bufferRef.add(0);
        while ( bufferRef.size() > 0 ) {
            final int node = bufferRef.remove(bufferRef.size() - 1);
            if ( !overlaps(nodeBoxes, 6 * node, minimum, maximum, margin) ) {
                continue;
            }
            final int left = nodeLinks[4 * node + 2];
            if ( left >= 0 ) {
                bufferRef.add(nodeLinks[4 * node + 3]);
                bufferRef.add(left);
                continue;
            }
            final int first = nodeLinks[4 * node];
            final int count = nodeLinks[4 * node + 1];
            for ( int i = 0; i < count; i++ ) {
                final int item = items[first + i];
                if ( overlaps(patchBoxes, 6 * item, minimum, maximum, margin) ) {
                    resultRef.add(item);
                }
            }
        }
        sortAscending(resultRef, bufferRef);
    }
}
