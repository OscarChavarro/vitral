package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation;

import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;

/**
Common interface of the triangulation methods. The parameters of a method, if
it has any, are given to its constructor.
*/
public interface PolygonTriangulator {
    /**
        Covers the interior of the polygon with triangles. The loops are closed
        contours, in any orientation. A contour inside of another one is a hole,
        and so on alternately. Each method tells which polygons it supports.
    */
    PolygonTriangulation triangulate(Polygon2D polygon);
}
