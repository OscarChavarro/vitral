#ifndef __CSG_RAY_EVENT_REFERENCE__
#define __CSG_RAY_EVENT_REFERENCE__
// Indexes into the input leaf batch and that leaf's boundary array.
class CsgRayEventReference {
private:
    long int leafIndex;
    long int boundaryIndex;

public:
    // Only used by ArrayList
    CsgRayEventReference();
    CsgRayEventReference(long int leaf, long int boundary);

    long getLeafIndex() const { return leafIndex; }
    long getBoundaryIndex() const { return boundaryIndex; }
};
#endif
