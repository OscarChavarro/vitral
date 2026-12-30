#include <stddef.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/statistics/GeometryStatistics.h"

// Mirrors Statistics(ArrayList<Statistics*>*): supports multi-thread ray
// tracing, where GeometryStatistics parts are totaled after all worker
// threads have been joined.
GeometryStatistics::GeometryStatistics(ArrayList<GeometryStatistics*> *partsPerThreadRef)
{
    reset();

    if (partsPerThreadRef == NULL) {
        return;
    }

    for (long i = 0; i < partsPerThreadRef->size(); ++i) {
        /// BORROW: element of `partsPerThreadRef`; valid in this function; never deleted here.
        const GeometryStatistics *partRef = partsPerThreadRef->get(i);
        if (partRef == NULL) {
            continue;
        }

        raySphereTests += partRef->raySphereTests;
        raySphereTestsSucceeded += partRef->raySphereTestsSucceeded;
        rayBoxTests += partRef->rayBoxTests;
        rayBoxTestsSucceeded += partRef->rayBoxTestsSucceeded;
        rayBlobTests += partRef->rayBlobTests;
        rayBlobTestsSucceeded += partRef->rayBlobTestsSucceeded;
        rayPlaneTests += partRef->rayPlaneTests;
        rayPlaneTestsSucceeded += partRef->rayPlaneTestsSucceeded;
        rayTriangleTests += partRef->rayTriangleTests;
        rayTriangleTestsSucceeded += partRef->rayTriangleTestsSucceeded;
        rayQuadricTests += partRef->rayQuadricTests;
        rayQuadricTestsSucceeded += partRef->rayQuadricTestsSucceeded;
        rayPolyTests += partRef->rayPolyTests;
        rayPolyTestsSucceeded += partRef->rayPolyTestsSucceeded;
        rayBicubicTests += partRef->rayBicubicTests;
        rayBicubicTestsSucceeded += partRef->rayBicubicTestsSucceeded;
        rayHtFieldTests += partRef->rayHtFieldTests;
        rayHtFieldTestsSucceeded += partRef->rayHtFieldTestsSucceeded;
        boundingRegionTests += partRef->boundingRegionTests;
        boundingRegionTestsSucceeded += partRef->boundingRegionTestsSucceeded;
        clippingRegionTests += partRef->clippingRegionTests;
        clippingRegionTestsSucceeded += partRef->clippingRegionTestsSucceeded;
    }
}

void
GeometryStatistics::reset()
{
    raySphereTests = 0L;
    raySphereTestsSucceeded = 0L;
    rayBoxTests = 0L;
    rayBoxTestsSucceeded = 0L;
    rayBlobTests = 0L;
    rayBlobTestsSucceeded = 0L;
    rayPlaneTests = 0L;
    rayPlaneTestsSucceeded = 0L;
    rayTriangleTests = 0L;
    rayTriangleTestsSucceeded = 0L;
    rayQuadricTests = 0L;
    rayQuadricTestsSucceeded = 0L;
    rayPolyTests = 0L;
    rayPolyTestsSucceeded = 0L;
    rayBicubicTests = 0L;
    rayBicubicTestsSucceeded = 0L;
    rayHtFieldTests = 0L;
    rayHtFieldTestsSucceeded = 0L;
    boundingRegionTests = 0L;
    boundingRegionTestsSucceeded = 0L;
    clippingRegionTests = 0L;
    clippingRegionTestsSucceeded = 0L;
}
