#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/OccluderIndex.h"

OccluderIndex::OccluderIndex(const java::ArrayList<PatchMesh *> *meshesRef):
    patchBoxes(),
    nodeBoxes(),
    nodeLinks(),
    items()
{
    for ( long m = 0; m < meshesRef->size(); m++ ) {
        /// BORROW: `getFace`; valid in this function; never deleted here.
        const PlanarFace *patchRef = &meshesRef->get(m)->getFace();
        double box[6];
        for ( int i = 0; i < patchRef->getNumberOfVertices(); i++ ) {
            const Vector3Dd &p = patchRef->getPosition(i);
            for ( int k = 0; k < 3; k++ ) {
                const double c = p.component(k);
                box[k] = i == 0 || c < box[k] ? c : box[k];
                box[3 + k] = i == 0 || c > box[3 + k] ? c : box[3 + k];
            }
        }
        for ( int k = 0; k < 6; k++ ) {
            patchBoxes.add(box[k]);
        }
        items.add(static_cast<int>(m));
    }
    if ( items.size() > 0 ) {
        buildNode(0, static_cast<int>(items.size()));
    }
}

/**
The node over items [first, first + count): split at the mean of the box
centres along the longest axis of their extent; in halves by position when
every centre falls on one side. Returns its index
*/
int
OccluderIndex::buildNode(int first, int count) {
    const int node = static_cast<int>(nodeLinks.size() / 4);
    double box[6];
    double centreLow[3];
    double centreHigh[3];
    for ( int i = 0; i < count; i++ ) {
        const int item = items.get(first + i);
        for ( int k = 0; k < 3; k++ ) {
            const double lo = patchBoxes.get(6 * item + k);
            const double hi = patchBoxes.get(6 * item + 3 + k);
            const double centre = 0.5 * (lo + hi);
            box[k] = i == 0 || lo < box[k] ? lo : box[k];
            box[3 + k] = i == 0 || hi > box[3 + k] ? hi : box[3 + k];
            centreLow[k] = i == 0 || centre < centreLow[k] ? centre : centreLow[k];
            centreHigh[k] = i == 0 || centre > centreHigh[k] ? centre : centreHigh[k];
        }
    }
    for ( int k = 0; k < 6; k++ ) {
        nodeBoxes.add(box[k]);
    }
    nodeLinks.add(first);
    nodeLinks.add(count);
    nodeLinks.add(-1);
    nodeLinks.add(-1);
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
        const int item = items.get(first + i);
        mean += 0.5 * (patchBoxes.get(6 * item + axis) + patchBoxes.get(6 * item + 3 + axis));
    }
    mean /= count;
    // Stable partition: the order inside each side is kept
    java::ArrayList<int> low;
    java::ArrayList<int> high;
    for ( int i = 0; i < count; i++ ) {
        const int item = items.get(first + i);
        const double centre = 0.5 * (patchBoxes.get(6 * item + axis) + patchBoxes.get(6 * item + 3 + axis));
        if ( centre < mean ) {
            low.add(item);
        } else {
            high.add(item);
        }
    }
    int lowCount = static_cast<int>(low.size());
    if ( lowCount == 0 || lowCount == count ) {
        lowCount = count / 2;
    } else {
        for ( int i = 0; i < lowCount; i++ ) {
            items.set(first + i, low.get(i));
        }
        for ( long i = 0; i < high.size(); i++ ) {
            items.set(first + lowCount + static_cast<int>(i), high.get(i));
        }
    }
    const int left = buildNode(first, lowCount);
    const int right = buildNode(first + lowCount, count - lowCount);
    nodeLinks.set(4 * node + 2, left);
    nodeLinks.set(4 * node + 3, right);
    return node;
}

bool
OccluderIndex::overlaps(const double *boxRef, const Vector3Dd &minimum, const Vector3Dd &maximum, double margin) {
    for ( int k = 0; k < 3; k++ ) {
        if ( boxRef[3 + k] < minimum.component(k) - margin || boxRef[k] > maximum.component(k) + margin ) {
            return false;
        }
    }
    return true;
}

/**
Bottom-up merge sort of the values
*/
void
OccluderIndex::sortAscending(java::ArrayList<int> *valuesRef, java::ArrayList<int> *bufferRef) {
    const long n = valuesRef->size();
    bufferRef->clear();
    for ( long i = 0; i < n; i++ ) {
        bufferRef->add(valuesRef->get(i));
    }
    /// BORROW: `toRef`, parameter `valuesRef`; valid in this function; never deleted here.
    java::ArrayList<int> *fromRef = valuesRef;
    /// BORROW: `swapRef`, parameter `bufferRef`; valid in this function; never deleted here.
    java::ArrayList<int> *toRef = bufferRef;
    for ( long width = 1; width < n; width *= 2 ) {
        for ( long low = 0; low < n; low += 2 * width ) {
            const long middle = low + width < n ? low + width : n;
            const long high = low + 2 * width < n ? low + 2 * width : n;
            long i = low;
            long j = middle;
            for ( long k = low; k < high; k++ ) {
                if ( i < middle && (j >= high || fromRef->get(i) <= fromRef->get(j)) ) {
                    toRef->set(k, fromRef->get(i++));
                } else {
                    toRef->set(k, fromRef->get(j++));
                }
            }
        }
        /// BORROW: `fromRef`; valid in this function; never deleted here.
        java::ArrayList<int> *swapRef = fromRef;
        fromRef = toRef;
        toRef = swapRef;
    }
    if ( fromRef != valuesRef ) {
        for ( long i = 0; i < n; i++ ) {
            valuesRef->set(i, fromRef->get(i));
        }
    }
}

void
OccluderIndex::query(
    const Vector3Dd &minimum,
    const Vector3Dd &maximum,
    double margin,
    java::ArrayList<int> *resultRef,
    java::ArrayList<int> *bufferRef) const
{
    resultRef->clear();
    if ( nodeLinks.size() == 0 ) {
        return;
    }
    // Depth-first, with the buffer as the stack
    bufferRef->clear();
    bufferRef->add(0);
    double box[6];
    while ( bufferRef->size() > 0 ) {
        const int node = bufferRef->get(bufferRef->size() - 1);
        bufferRef->remove(bufferRef->size() - 1);
        for ( int k = 0; k < 6; k++ ) {
            box[k] = nodeBoxes.get(6 * node + k);
        }
        if ( !overlaps(box, minimum, maximum, margin) ) {
            continue;
        }
        const int left = nodeLinks.get(4 * node + 2);
        if ( left >= 0 ) {
            bufferRef->add(nodeLinks.get(4 * node + 3));
            bufferRef->add(left);
            continue;
        }
        const int first = nodeLinks.get(4 * node);
        const int count = nodeLinks.get(4 * node + 1);
        for ( int i = 0; i < count; i++ ) {
            const int item = items.get(first + i);
            for ( int k = 0; k < 6; k++ ) {
                box[k] = patchBoxes.get(6 * item + k);
            }
            if ( overlaps(box, minimum, maximum, margin) ) {
                resultRef->add(item);
            }
        }
    }
    sortAscending(resultRef, bufferRef);
}
