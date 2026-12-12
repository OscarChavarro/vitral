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

    /**
        The same, with segments that must be edges of the result and points that
        must be vertices of it, inside of the polygon. Without constraints, the
        result is the one of `triangulate(polygon)`. Each method tells which
        constraints it supports: the ones that it does not are ignored.
    */
    PolygonTriangulation triangulate(Polygon2D polygon, TriangulationConstraints constraints);
}
