#ifndef BODY_GLSL
#define BODY_GLSL

#include "geometry/geometryDispatch.glsl"

// Placed geometries, as `SimpleBody`, and constructive solids, as `CsgBody`.
//
// Expression of a CSG body, from integers[bodyRecords[body].csg]:
//   evaluator, number of leaves n, index of the first leaf in bodyRecords[],
//   place and size of the membership code (`CsgMembershipCode`),
//   place of its regions (`sdf/csgRegions.glsl`) or -1,
//   then for each leaf: 1 when a boundary of the leaf turns its normal,
//   place and number of its conditions
// Condition (crossing membership evaluator): bits CSG_MUST_CONTAIN (the
// sibling must contain the event, or else must not) and CSG_SINGLE_LEAF (the
// sibling is a leaf, whose exact boundary satisfies both); place and size of
// the code of the sibling

const int CSG_ROTH = 0;
const int CSG_CROSSING_MEMBERSHIP = 1;
const int CSG_HEADER_SIZE = 6;
const int CSG_LEAF_SIZE = 3;
const int CSG_CONDITION_SIZE = 3;
// The evaluators that keep the crossings of all the leaves, and a bit for each
// one, serve up to this size; the ones of larger solids keep only the
// crossings of one leaf
const int CSG_MAXIMUM_LEAVES = 32;
const int CSG_MUST_CONTAIN = 1;
const int CSG_SINGLE_LEAF = 2;
const int CSG_UNION = -1;
const int CSG_INTERSECTION = -2;
const int CSG_DIFFERENCE = -3;
const int CSG_COMPLEMENT = -4; // Only in the regions: the sign of the last value changes

// Constructive solids of the scene: 0 none, 1 all with at most
// CSG_MAXIMUM_LEAVES, 2 of any size
layout(constant_id = 1) const int CSG_BODIES = 2;
const bool HAS_CSG_BODIES = CSG_BODIES > 0;
const bool HAS_LARGE_CSG_BODIES = CSG_BODIES > 1;

struct BodyHit {
    GeometryHit hit; // t along the world ray
    int body;
    int leaf; // Of a CSG body
    bool reversed; // The normal of the leaf points into the body
};

rvec3 toLocalPoint(int placement, rvec3 p)
{
    rvec4 h = rvec4(p, real(1.0));
    return rvec3(dot(readNumbers4(placement), h), dot(readNumbers4(placement + 4), h),
        dot(readNumbers4(placement + 8), h));
}

rvec3 toLocalDirection(int placement, rvec3 d)
{
    return rvec3(dot(readNumbers3(placement), d), dot(readNumbers3(placement + 4), d),
        dot(readNumbers3(placement + 8), d));
}

rvec3 toOuterPoint(int placement, rvec3 p)
{
    return toLocalPoint(placement + 12, p);
}

rvec3 toOuterDirection(int placement, rvec3 d)
{
    return toLocalDirection(placement + 12, d);
}

// By the inverse transpose
rvec3 toOuterNormal(int placement, rvec3 n)
{
    return normalize(n.x * readNumbers3(placement) + n.y * readNumbers3(placement + 4) +
        n.z * readNumbers3(placement + 8));
}

// Ray in the coordinates of a placed geometry, with a unit direction;
// returns the length that multiplies the distances
real toLocalRay(int placement, rvec3 o, rvec3 d, out rvec3 localOrigin, out rvec3 localDirection)
{
    localOrigin = toLocalPoint(placement, o);
    localDirection = toLocalDirection(placement, d);
    real size = length(localDirection);
    if ( size > real(0) ) localDirection /= size;
    return size;
}

real scaleDistance(real t, real size)
{
    return t >= REAL_MAX ? REAL_MAX : t * size;
}

// Constructive solids --------------------------------------------------------

bool evaluateMembership(int code, int codeSize, uint states)
{
    uint stack = 0u;
    for ( int i = 0; i < codeSize; i++ ) {
        int operation = integers[code + i];
        if ( operation >= 0 ) {
            stack = (stack << 1) | ((states >> operation) & 1u);
            continue;
        }
        uint top = stack & 1u;
        stack >>= 1;
        if ( operation == CSG_UNION ) stack |= top;
        else if ( operation == CSG_INTERSECTION ) stack &= ~1u | top;
        else stack &= ~top;
    }
    return (stack & 1u) != 0u;
}

int csgLeafCount;
int csgFirstLeaf;
int leafFirstCrossing[CSG_MAXIMUM_LEAVES];
int leafCrossingEnd[CSG_MAXIMUM_LEAVES];

// Crossings of all the leaves from t = 0, at distances along (o, d); returns
// the bits of the leaves that contain the origin
uint collectLeafCrossings(rvec3 o, rvec3 d)
{
    uint states = 0u;
    clearCrossings();
    for ( int i = 0; i < csgLeafCount; i++ ) {
        BodyRecord leaf = bodyRecords[csgFirstLeaf + i];
        rvec3 localOrigin;
        rvec3 localDirection;
        real size = toLocalRay(leaf.placement, o, d, localOrigin, localDirection);
        leafFirstCrossing[i] = crossingCount;
        if ( size > real(0) &&
             geometryCollectCrossings(leaf.geometry, localOrigin, localDirection, real(0)) ) {
            states |= 1u << i;
        }
        for ( int k = leafFirstCrossing[i]; k < crossingCount; k++ ) crossingT[k] /= size;
        leafCrossingEnd[i] = crossingCount;
    }
    return states;
}

void acceptCsgHit(int crossing, int leaf, bool reversed, inout BodyHit hit)
{
    hit.hit.t = crossingT[crossing];
    hit.hit.u = real(0);
    hit.hit.v = real(0);
    hit.hit.element = crossingElement[crossing];
    hit.leaf = leaf;
    hit.reversed = reversed;
}

// `CsgRothRayClassifier`: the leaves that change at one distance change
// together, and the owner is the first one that explains the new state
bool intersectRoth(int csg, rvec3 o, rvec3 d, real tMin, real tMax, inout BodyHit hit)
{
    int code = integers[csg + 3];
    int codeSize = integers[csg + 4];
    uint states = collectLeafCrossings(o, d);
    if ( crossingOverflow ) return false;
    bool inside = evaluateMembership(code, codeSize, states);
    int cursors[CSG_MAXIMUM_LEAVES];
    for ( int i = 0; i < csgLeafCount; i++ ) cursors[i] = leafFirstCrossing[i];

    while ( true ) {
        real t = REAL_MAX;
        for ( int i = 0; i < csgLeafCount; i++ ) {
            if ( cursors[i] < leafCrossingEnd[i] ) t = min(t, crossingT[cursors[i]]);
        }
        if ( t >= tMax ) return false;
        uint previous = states;
        for ( int i = 0; i < csgLeafCount; i++ ) {
            while ( cursors[i] < leafCrossingEnd[i] && crossingT[cursors[i]] == t ) {
                states = crossingEntering[cursors[i]] ? states | (1u << i) : states & ~(1u << i);
                cursors[i]++;
            }
        }
        bool next = evaluateMembership(code, codeSize, states);
        if ( next == inside ) continue;
        inside = next;
        if ( !(t > tMin) ) continue;
        uint changed = states ^ previous;
        int owner = -1;
        for ( int i = 0; i < csgLeafCount && owner < 0; i++ ) {
            if ( (changed & (1u << i)) != 0u &&
                 evaluateMembership(code, codeSize, previous ^ (1u << i)) == next ) owner = i;
        }
        for ( int i = 0; i < csgLeafCount && owner < 0; i++ ) {
            bool reversed = integers[csg + CSG_HEADER_SIZE + CSG_LEAF_SIZE * i] != 0;
            if ( (changed & (1u << i)) != 0u && (((states >> i) & 1u) != 0u) != reversed == next ) owner = i;
        }
        if ( owner < 0 ) return false;
        acceptCsgHit(cursors[owner] - 1, owner,
            integers[csg + CSG_HEADER_SIZE + CSG_LEAF_SIZE * owner] != 0, hit);
        return true;
    }
    return false;
}

int classifyLeaf(int leaf, rvec3 p)
{
    BodyRecord record = bodyRecords[csgFirstLeaf + leaf];
    return geometryClassify(record.geometry, toLocalPoint(record.placement, p));
}

bool isKept(int leafData, rvec3 p)
{
    int condition = integers[leafData + 1];
    int end = condition + CSG_CONDITION_SIZE * integers[leafData + 2];
    for ( ; condition < end; condition += CSG_CONDITION_SIZE ) {
        int flags = integers[condition];
        int code = integers[condition + 1];
        int codeSize = integers[condition + 2];
        uint states = 0u;
        bool onBoundary = false;
        for ( int i = 0; i < codeSize; i++ ) {
            int leaf = integers[code + i];
            if ( leaf < 0 ) continue;
            int side = classifyLeaf(leaf, p);
            if ( side != CLASSIFY_OUTSIDE ) states |= 1u << leaf;
            onBoundary = side == CLASSIFY_BOUNDARY;
        }
        if ( onBoundary && (flags & CSG_SINGLE_LEAF) != 0 ) continue;
        if ( evaluateMembership(code, codeSize, states) != ((flags & CSG_MUST_CONTAIN) != 0) ) return false;
    }
    return true;
}

// `CsgCrossingMembershipFilter`: each crossing of a leaf is a surface when
// its siblings agree, whatever the crossings before it are
bool intersectCrossingMembership(int csg, rvec3 o, rvec3 d, real tMin, real tMax, inout BodyHit hit)
{
    collectLeafCrossings(o, d);
    if ( crossingOverflow ) return false;
    real best = tMax;
    bool found = false;
    for ( int i = 0; i < csgLeafCount; i++ ) {
        int leafData = csg + CSG_HEADER_SIZE + CSG_LEAF_SIZE * i;
        for ( int k = leafFirstCrossing[i]; k < leafCrossingEnd[i]; k++ ) {
            real t = crossingT[k];
            if ( !(t > tMin && t < best) || !isKept(leafData, o + t * d) ) continue;
            best = t;
            found = true;
            acceptCsgHit(k, i, integers[leafData] != 0, hit);
        }
    }
    return found;
}

// Constructive solids of any size --------------------------------------------
//
// Nothing is stored for each leaf: every crossing that may be the nearest hit
// asks where its point is, against the leaves that can change the answer.

// Half of the distance between the two points that see both sides of a
// boundary, relative to the coordinates: more than the rounding of a crossing
#ifdef DOUBLE_PRECISION
const real CSG_SIDE_STEP = 1.0e-11LF;
#else
const real CSG_SIDE_STEP = 4.0e-6;
#endif

// Whether the next leaf of the code cannot change the value on the top of the
// stack, `CsgMembershipRule::isDecided`
bool isDecided(int code, int codeSize, int i, uint stack)
{
    if ( i == 0 || i + 1 >= codeSize ) return false;
    int next = integers[code + i + 1];
    if ( next >= 0 ) return false;
    return ((stack & 1u) != 0u) == (next == CSG_UNION);
}

uint combineTop(uint stack, int operation)
{
    uint top = stack & 1u;
    stack >>= 1;
    if ( operation == CSG_UNION ) return stack | top;
    if ( operation == CSG_INTERSECTION ) return stack & (~1u | top);
    return stack & ~top;
}

// `evaluateMembership` at a point
bool isInsideAt(int code, int codeSize, rvec3 p, out bool onBoundary)
{
    uint stack = 0u;
    onBoundary = false;
    for ( int i = 0; i < codeSize; i++ ) {
        int operation = integers[code + i];
        if ( operation < 0 ) {
            stack = combineTop(stack, operation);
            continue;
        }
        bool inside = false;
        if ( !isDecided(code, codeSize, i, stack) ) {
            int side = classifyLeaf(operation, p);
            inside = side != CLASSIFY_OUTSIDE;
            onBoundary = side == CLASSIFY_BOUNDARY;
        }
        else {
            // The value that leaves the top as it is
            inside = integers[code + i + 1] == CSG_INTERSECTION;
        }
        stack = (stack << 1) | (inside ? 1u : 0u);
    }
    return (stack & 1u) != 0u;
}

// `isKept` for solids of any size
bool isKeptAt(int leafData, rvec3 p)
{
    int condition = integers[leafData + 1];
    int end = condition + CSG_CONDITION_SIZE * integers[leafData + 2];
    for ( ; condition < end; condition += CSG_CONDITION_SIZE ) {
        int flags = integers[condition];
        bool onBoundary;
        bool inside = isInsideAt(integers[condition + 1], integers[condition + 2], p, onBoundary);
        if ( onBoundary && (flags & CSG_SINGLE_LEAF) != 0 ) continue;
        if ( inside != ((flags & CSG_MUST_CONTAIN) != 0) ) return false;
    }
    return true;
}

// Whether the solid begins or ends where `owner` changes between two points,
// one at each side: the leaves with a boundary there change with it, as in
// `CsgRothRayClassifier`
bool isSolidBoundary(int code, int codeSize, int owner, bool entering, rvec3 before, rvec3 after)
{
    uint stackBefore = 0u;
    uint stackAfter = 0u;
    for ( int i = 0; i < codeSize; i++ ) {
        int operation = integers[code + i];
        if ( operation < 0 ) {
            stackBefore = combineTop(stackBefore, operation);
            stackAfter = combineTop(stackAfter, operation);
            continue;
        }
        bool insideBefore = !entering;
        bool insideAfter = entering;
        if ( operation != owner ) {
            bool neutral = i + 1 < codeSize && integers[code + i + 1] == CSG_INTERSECTION;
            insideBefore = isDecided(code, codeSize, i, stackBefore) ? neutral :
                classifyLeaf(operation, before) != CLASSIFY_OUTSIDE;
            insideAfter = isDecided(code, codeSize, i, stackAfter) ? neutral :
                classifyLeaf(operation, after) != CLASSIFY_OUTSIDE;
        }
        stackBefore = (stackBefore << 1) | (insideBefore ? 1u : 0u);
        stackAfter = (stackAfter << 1) | (insideAfter ? 1u : 0u);
    }
    return ((stackBefore ^ stackAfter) & 1u) != 0u;
}

bool intersectLargeCsg(int csg, rvec3 o, rvec3 d, real tMin, real tMax, inout BodyHit hit)
{
    int code = integers[csg + 3];
    int codeSize = integers[csg + 4];
    bool isRoth = integers[csg] == CSG_ROTH;
    real directionSize = length(d);
    if ( !(directionSize > real(0)) ) return false;
    real originSize = length(o) / directionSize;
    real best = tMax;
    bool found = false;
    for ( int i = 0; i < csgLeafCount; i++ ) {
        BodyRecord leaf = bodyRecords[csgFirstLeaf + i];
        int leafData = csg + CSG_HEADER_SIZE + CSG_LEAF_SIZE * i;
        rvec3 localOrigin;
        rvec3 localDirection;
        real size = toLocalRay(leaf.placement, o, d, localOrigin, localDirection);
        if ( !(size > real(0)) ) continue;
        clearCrossings();
        geometryCollectCrossings(leaf.geometry, localOrigin, localDirection, real(0));
        if ( crossingOverflow ) return false;
        for ( int k = 0; k < crossingCount; k++ ) {
            real t = crossingT[k] / size;
            if ( !(t > tMin && t < best) ) continue;
            if ( isRoth ) {
                real side = CSG_SIDE_STEP * (originSize + t);
                if ( !isSolidBoundary(code, codeSize, i, crossingEntering[k], o + (t - side) * d,
                         o + (t + side) * d) ) continue;
            }
            else if ( !isKeptAt(leafData, o + t * d) ) continue;
            best = t;
            found = true;
            acceptCsgHit(k, i, integers[leafData] != 0, hit);
            hit.hit.t = t;
        }
    }
    return found;
}

bool intersectCsg(int csg, rvec3 o, rvec3 d, real tMin, real tMax, inout BodyHit hit)
{
    csgLeafCount = integers[csg + 1];
    csgFirstLeaf = integers[csg + 2];
    if ( HAS_LARGE_CSG_BODIES && csgLeafCount > CSG_MAXIMUM_LEAVES ) {
        return intersectLargeCsg(csg, o, d, tMin, tMax, hit);
    }
    if ( integers[csg] == CSG_ROTH ) return intersectRoth(csg, o, d, tMin, tMax, hit);
    return intersectCrossingMembership(csg, o, d, tMin, tMax, hit);
}

// Bodies ---------------------------------------------------------------------

// Nearest hit of a body with tMin < t < tMax
bool bodyIntersectClosest(int body, rvec3 o, rvec3 d, real tMin, real tMax, inout BodyHit hit)
{
    BodyRecord record = bodyRecords[body];
    if ( HAS_CSG_BODIES && record.csg >= 0 ) {
        // The distances of a constructive solid are those of the world ray
        if ( !intersectCsg(record.csg, toLocalPoint(record.placement, o), toLocalDirection(record.placement, d),
                 tMin, tMax, hit) ) return false;
        hit.body = body;
        return true;
    }
    rvec3 localOrigin;
    rvec3 localDirection;
    real size = toLocalRay(record.placement, o, d, localOrigin, localDirection);
    GeometryHit local;
    local.u = real(0);
    local.v = real(0);
    local.element = 0;
    if ( !(size > real(0)) || !geometryIntersectClosest(record.geometry, localOrigin, localDirection,
             tMin * size, scaleDistance(tMax, size), local) ) return false;
    hit.hit = local;
    hit.hit.t = local.t / size;
    hit.body = body;
    hit.leaf = -1;
    hit.reversed = false;
    return true;
}

bool bodyIntersectAny(int body, rvec3 o, rvec3 d, real tMin, real tMax)
{
    BodyRecord record = bodyRecords[body];
    if ( HAS_CSG_BODIES && record.csg >= 0 ) {
        BodyHit hit;
        return bodyIntersectClosest(body, o, d, tMin, tMax, hit);
    }
    rvec3 localOrigin;
    rvec3 localDirection;
    real size = toLocalRay(record.placement, o, d, localOrigin, localDirection);
    return size > real(0) && geometryIntersectAny(record.geometry, localOrigin, localDirection,
        tMin * size, scaleDistance(tMax, size));
}

real placementReach(int placement)
{
    return max(abs(numbers[placement + 15]), max(abs(numbers[placement + 19]), abs(numbers[placement + 23])));
}

void placedSurfaceDetail(BodyRecord record, rvec3 o, rvec3 d, GeometryHit hit, inout SurfaceDetail detail)
{
    rvec3 localOrigin;
    rvec3 localDirection;
    real size = toLocalRay(record.placement, o, d, localOrigin, localDirection);
    hit.t *= size;
    geometrySurfaceDetail(record.geometry, localOrigin, localDirection, hit, detail);
    detail.objectPoint = localOrigin + hit.t * localDirection;
    detail.normal = toOuterNormal(record.placement, detail.normal);
    rvec3 tangent = toOuterDirection(record.placement, detail.tangent);
    real tangentLength = length(tangent);
    detail.tangent = tangentLength > real(0) ? tangent / tangentLength : tangent;
}

SurfaceDetail bodySurfaceDetail(BodyHit hit, rvec3 o, rvec3 d)
{
    SurfaceDetail detail;
    detail.normal = rvec3(0);
    detail.tangent = rvec3(0);
    detail.u = real(0);
    detail.v = real(0);
    BodyRecord record = bodyRecords[hit.body];
    detail.appearance = record.appearance;
    detail.placementReach = placementReach(record.placement);
    if ( HAS_CSG_BODIES && record.csg >= 0 ) {
        BodyRecord leaf = bodyRecords[integers[record.csg + 2] + hit.leaf];
        placedSurfaceDetail(leaf, toLocalPoint(record.placement, o), toLocalDirection(record.placement, d),
            hit.hit, detail);
        detail.normal = toOuterNormal(record.placement, hit.reversed ? -detail.normal : detail.normal);
        rvec3 tangent = toOuterDirection(record.placement, detail.tangent);
        real tangentLength = length(tangent);
        detail.tangent = tangentLength > real(0) ? tangent / tangentLength : tangent;
        detail.appearance = leaf.appearance;
        detail.placementReach = max(detail.placementReach, placementReach(leaf.placement));
    }
    else {
        placedSurfaceDetail(record, o, d, hit.hit, detail);
    }
    detail.point = o + hit.hit.t * d;
    return detail;
}

#endif
