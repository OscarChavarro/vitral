import type { Polygon2D } from "../../surface/polygon/Polygon2D.js";
import type { PolygonTriangulation } from "./PolygonTriangulation.js";

/**
Common interface of the triangulation methods. The parameters of a method, if
it has any, are given to its constructor.
*/
export interface PolygonTriangulator {
    /**
    Covers the interior of the polygon with triangles. The loops are closed
    contours, in any orientation. A contour inside of another one is a hole,
    and so on alternately. Each method tells which polygons it supports.
    */
    triangulate(polygon: Polygon2D): PolygonTriangulation;
}
