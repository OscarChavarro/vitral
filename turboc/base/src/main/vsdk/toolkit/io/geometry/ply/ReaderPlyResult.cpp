#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/io/geometry/ply/ReaderPlyResult.h"

ReaderPlyResult::ReaderPlyResult()
    : triangleMesh(0), pointCloud()
{
}

ReaderPlyResult::~ReaderPlyResult()
{
    if ( triangleMesh != 0 ) {
        delete triangleMesh;
        triangleMesh = 0;
    }
}

void ReaderPlyResult::setTriangleMesh(TriangleMesh *value)
{
    if ( value != triangleMesh ) {
        delete triangleMesh;
        triangleMesh = value;
    }
}

TriangleMesh* ReaderPlyResult::detachTriangleMesh()
{
    /// BORROW: `triangleMesh`; valid in this function; never deleted here.
    TriangleMesh* outRef = triangleMesh;
    triangleMesh = 0;
    return outRef;
}
