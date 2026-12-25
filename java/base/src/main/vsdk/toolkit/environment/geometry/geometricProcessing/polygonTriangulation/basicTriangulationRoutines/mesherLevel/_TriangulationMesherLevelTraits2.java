// Copyright (c) 2004  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org)
//
// SPDX-License-Identifier: LGPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Laurent RINEAU

// References:
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.mesherLevel;

import java.util.ArrayList;

import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines._ConstrainedMesh;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshFaceBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._Triangulation2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._HandlePair;

public class _TriangulationMesherLevelTraits2 extends _TriangulationRefImpl {
    public _TriangulationMesherLevelTraits2(_ConstrainedMesh tr) {
        super(tr);
    }

    /**
    Zone of conflicts of a point: the triangles that its insertion removes with the Bowyer-Watson
    algorithm, and the boundary of the hole that they leave (section [SHEW2002].3.1).
    */
    public static class Zone {
        private _Triangulation2.LocateType locateType;
        private _DelaunayMeshFaceBase2 locatedFace;
        private int locatedIndex;
        /** When the refinement point is the circumcenter of a face, that member stores the face. */
        private _DelaunayMeshFaceBase2 parentFace;
        private final ArrayList<_DelaunayMeshFaceBase2> faces = new ArrayList<>();
        private final ArrayList<_HandlePair<_DelaunayMeshFaceBase2, Integer>> boundaryEdges =
            new ArrayList<>();
        private final ArrayList<_HandlePair<_DelaunayMeshFaceBase2, Integer>> edgesToFlip = new ArrayList<>();

        public _Triangulation2.LocateType getLocateType() {
            return locateType;
        }

        public void setLocateType(_Triangulation2.LocateType value) {
            locateType = value;
        }

        public _DelaunayMeshFaceBase2 getLocatedFace() {
            return locatedFace;
        }

        public void setLocatedFace(_DelaunayMeshFaceBase2 value) {
            locatedFace = value;
        }

        public int getLocatedIndex() {
            return locatedIndex;
        }

        public void setLocatedIndex(int value) {
            locatedIndex = value;
        }

        public _DelaunayMeshFaceBase2 getParentFace() {
            return parentFace;
        }

        public void setParentFace(_DelaunayMeshFaceBase2 value) {
            parentFace = value;
        }

        public ArrayList<_DelaunayMeshFaceBase2> getFaces() {
            return faces;
        }

        public ArrayList<_HandlePair<_DelaunayMeshFaceBase2, Integer>> getBoundaryEdges() {
            return boundaryEdges;
        }

        public ArrayList<_HandlePair<_DelaunayMeshFaceBase2, Integer>> getEdgesToFlip() {
            return edgesToFlip;
        }
    }
}
