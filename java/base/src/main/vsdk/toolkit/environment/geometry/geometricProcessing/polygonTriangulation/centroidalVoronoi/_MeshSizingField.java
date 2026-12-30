// Copyright (c) 2013 INRIA Sophia-Antipolis (France),
//               2014-2015 GeometryFactory (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s) : Jane Tournois, Pierre Alliez
//

// References:
// [TOUR2010b] Tournois, J., Alliez, P. and Devillers, O. "2D Centroidal Voronoi
//     Tessellations with Constraints". Numerical Mathematics: Theory, Methods
//     and Applications 3(2), 2010, pp. 212-222.

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.centroidalVoronoi;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines._ConstrainedMesh;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshFaceBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshVertexBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarConstructions;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._FilterIterator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._HandlePair;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._TriangulationCwCcw2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._TriangulationDsEdgeCirculator2;

/**
Sizing function of a mesh, that keeps the size that it has at the beginning. The size of a
vertex is the mean length of its incident edges in the domain, and it is interpolated in the
faces. It has the role of the sizing function μ in section [TOUR2010b].3. The one that section
[TOUR2010b].4 uses is different: it is obtained from the sizes at the boundary of the domain.
*/
public class _MeshSizingField extends _SizingField2 {
    /** The triangulation */
    private final _ConstrainedMesh triangulation;
    /** A face that is used to accelerate location queries */
    private _DelaunayMeshFaceBase2 lastFace;

    public _MeshSizingField(_ConstrainedMesh triangulation) {
        this.triangulation = triangulation;
        lastFace = null;
        init();
    }

    /** Returns size at point `p`. */
    @Override
    public double apply(Vector2Dd p) {
        return apply(p, lastFace);
    }

    /** Returns size at point `p`. */
    public double apply(Vector2Dd p, _DelaunayMeshFaceBase2 c) {
        _DelaunayMeshFaceBase2 fh = triangulation.locate(p, c);
        lastFace = fh;

        if (!triangulation.isInfinite(fh))
            return interpolateOnFaceVertices(p, fh);
        else
            return interpolateOnEdgeVertices(p, fh);
    }

    /** Fill sizing field with actual size inside the triangulation */
    public void init() {
        _FilterIterator<_DelaunayMeshVertexBase2> end = triangulation.finiteVerticesEnd();
        for (_FilterIterator<_DelaunayMeshVertexBase2> vit = triangulation.finiteVerticesBegin();
             !vit.equals(end); vit.increment()) {
            vit.get().setSizingInfo(averageIncidentEdgeLength(vit.get()));
        }
    }

    /** Returns size at point `p`, by interpolation inside facet. */
    private double interpolateOnFaceVertices(Vector2Dd p, _DelaunayMeshFaceBase2 f) {
        // Interpolate value using tet vertices values
        double sa = f.vertex(0).getSizingInfo();
        double sb = f.vertex(1).getSizingInfo();
        double sc = f.vertex(2).getSizingInfo();

        return ((sa + sb + sc) / 3.);
    }

    /**
    Returns size at point `p`, by interpolation inside edge
    (`f` is assumed to be an infinite face)
    */
    private double interpolateOnEdgeVertices(Vector2Dd p, _DelaunayMeshFaceBase2 f) {
        int finiteI = -1;
        for (int i = 0; i < 3; ++i) {
            if (!triangulation.isInfinite(f, i))
                finiteI = i;
        }

        double sa = f.vertex(_TriangulationCwCcw2.cw(finiteI)).getSizingInfo();
        double sb = f.vertex(_TriangulationCwCcw2.ccw(finiteI)).getSizingInfo();

        return 0.5 * (sa + sb);
    }

    private double averageIncidentEdgeLength(_DelaunayMeshVertexBase2 v) {
        _TriangulationDsEdgeCirculator2 ec = triangulation.incidentEdges(v);
        _TriangulationDsEdgeCirculator2 end = new _TriangulationDsEdgeCirculator2(ec);

        double sumOfLengths = 0.;
        int nb = 0;
        do {
            _HandlePair<_DelaunayMeshFaceBase2, Integer> e = ec.get();
            ec.increment();
            if (triangulation.isInfinite(e))
                continue;

            _DelaunayMeshFaceBase2 f1 = e.getFirst();
            _DelaunayMeshFaceBase2 f2 = e.getFirst().neighbor(e.getSecond());
            if (f1.isInDomain() || f2.isInDomain()) {
                sumOfLengths += length(e);
                ++nb;
            }
        } while (!ec.equals(end));
        // nb == 0 could happen if there is an isolated point.
        if (0 != nb)
            return sumOfLengths / nb;
        else
            // Use outside faces to compute size of point
            return 1.; // todo
    }

    private double length(_HandlePair<_DelaunayMeshFaceBase2, Integer> e) {
        Vector2Dd p1 = e.getFirst().vertex(_TriangulationCwCcw2.cw(e.getSecond())).point();
        Vector2Dd p2 = e.getFirst().vertex(_TriangulationCwCcw2.ccw(e.getSecond())).point();
        return Math.sqrt(_PlanarConstructions.squaredDistance(p1, p2));
    }
}
