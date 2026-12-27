#ifndef GALERKIN_TRANSPORT_TABLES_GLSL
#define GALERKIN_TRANSPORT_TABLES_GLSL

#include "common/real.glsl"

// The tables of VulkanLightTransport: the elements of a Galerkin solve with
// their radiance (VulkanElementTable), its links and the lists of them.
//
// The sums are the ones of the host, in its order, with `precise`, so that in
// double precision they are the same.

layout(local_size_x = 64) in;

// VulkanElementTable: see computeShaders/galerkinLinks.comp
layout(std430, set = 0, binding = 0) readonly buffer SettingsTable {
    real settings[];
};
layout(std430, set = 0, binding = 1) readonly buffer ElementNumbers {
    real elementNumbers[];
};
layout(std430, set = 0, binding = 2) readonly buffer ElementIntegers {
    int elementIntegers[];
};
// Of each surface element, its coefficients. Of each cluster, the maximum
// radiance below it and its own
layout(std430, set = 0, binding = 3) buffer RadianceTable {
    real radiances[];
};
// The light that each element gets, as its radiance without the maximum
layout(std430, set = 0, binding = 4) buffer ReceivedTable {
    real received[];
};
// Of each element: parent, child number, first child and number of children
layout(std430, set = 0, binding = 5) buffer HierarchyIntegers {
    int hierarchyIntegers[];
};
// Of each element: inverse of its area, its area over the one of its parent,
// self emitted radiance
layout(std430, set = 0, binding = 6) readonly buffer HierarchyNumbers {
    real hierarchyNumbers[];
};
layout(std430, set = 0, binding = 7) readonly buffer ClusterChildren {
    int clusterChildren[];
};
// The elements, from the top cluster to the leaves
layout(std430, set = 0, binding = 8) readonly buffer LevelTable {
    int elementsByLevel[];
};
// For triangles and quadrilaterals, and each child of an element: a matrix of
// the coefficients of the parent (rows) and the child
layout(std430, set = 0, binding = 9) readonly buffer FilterTable {
    real filters[];
};
// Of each link: receiver and source
layout(std430, set = 0, binding = 10) buffer LinkElements {
    int linkElements[];
};
// Of each link: error and coupling coefficients
layout(std430, set = 0, binding = 11) buffer LinkNumbers {
    real linkNumbers[];
};
// The links of each item
layout(std430, set = 0, binding = 12) readonly buffer ItemTable {
    int linkOfItem[];
};
// Of each group: element, first item, number of items, first reordered item
// and number of them
layout(std430, set = 0, binding = 13) readonly buffer GroupTable {
    int groups[];
};
// Four bits for each item: its InteractionEvaluationCode
layout(std430, set = 0, binding = 14) writeonly buffer DecisionTable {
    uint decisions[];
};
// New links: row, receiver and source, and as linkNumbers
layout(std430, set = 0, binding = 15) readonly buffer NewLinkIntegers {
    int newLinkIntegers[];
};
layout(std430, set = 0, binding = 16) readonly buffer NewLinkNumbers {
    real newLinkNumbers[];
};

layout(push_constant) uniform TransportConstants {
    int first;              // Of the rows that the stage does
    int count;
    int coefficients;       // Of each surface element
    int radianceStride;
    int elementStride;
    int linkStride;         // In linkNumbers[]
    int operation;          // Of galerkinHierarchy.comp; or whether to use the reordered items
    uint options;
    uint minimumAreaHigh;
    uint minimumAreaLow;
} transport;

const int THRESHOLD = 2;             // In settings[]
const int REFLECTIVITY = 4;          // In elementNumbers[]
const int INTEGERS_PER_ELEMENT = 7;
const int AREA_BITS = 5;             // In elementIntegers[]
const int HIERARCHY_INTEGERS = 4;
const int HIERARCHY_NUMBERS = 5;
const int INTEGERS_PER_GROUP = 5;
const int INTEGERS_PER_NEW_LINK = 3;
const int MAXIMUM_BASIS = 10;

const int CLUSTER = 1024;            // In the description of an element
const int LIGHT_SOURCE = 2048;

int descriptionOf(int element)
{
    return elementIntegers[INTEGERS_PER_ELEMENT * element];
}

bool isCluster(int element)
{
    return (descriptionOf(element) & CLUSTER) != 0;
}

int basisSizeOf(int description)
{
    return (description >> 6) & 15;
}

// Place in radiances[] and received[] of the first coefficient of its own
int firstRadianceOf(int element, int description)
{
    return transport.radianceStride * element + ((description & CLUSTER) != 0 ? 3 : 0);
}

#define VECTOR_AT(table, index) rvec3(table[index], table[(index) + 1], table[(index) + 2])

#endif
