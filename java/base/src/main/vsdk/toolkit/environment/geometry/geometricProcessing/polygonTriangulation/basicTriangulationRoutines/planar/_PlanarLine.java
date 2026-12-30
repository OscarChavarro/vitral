// Copyright (c) 2000-2004
// Utrecht University (The Netherlands),
// ETH Zurich (Switzerland),
// INRIA Sophia-Antipolis (France),
// Max-Planck-Institute Saarbruecken (Germany),
// and Tel-Aviv University (Israel).  All rights reserved.
//
// This file is based on the 2D kernel of CGAL (www.cgal.org)
//
// SPDX-License-Identifier: LGPL-3.0-or-later
//
// Author(s) of the original code: Herve Bronnimann, Andreas Fabri,
// Geert-Jan Giezeman, Sylvain Pion, Stefan Schirra, Sven Schoenherr

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;

/**
Line xCoefficient*x + yCoefficient*y + constantCoefficient = 0 through two points.
Its coefficients are rounded.
*/
public class _PlanarLine {
    private double xCoefficient;
    private double yCoefficient;
    private double constantCoefficient;

    public _PlanarLine(Vector2Dd p, Vector2Dd q) {
        xCoefficient = 0.0;
        yCoefficient = 0.0;
        constantCoefficient = 0.0;

        // Horizontal and vertical lines have exact coefficients, so that the
        // intersections with them keep the coordinate they share.
        if (p.y() == q.y()) {
            if (q.x() > p.x()) {
                yCoefficient = 1.0;
                constantCoefficient = -p.y();
            } else if (q.x() < p.x()) {
                yCoefficient = -1.0;
                constantCoefficient = p.y();
            }
        } else if (p.x() == q.x()) {
            if (q.y() > p.y()) {
                xCoefficient = -1.0;
                constantCoefficient = p.x();
            } else {
                xCoefficient = 1.0;
                constantCoefficient = -p.x();
            }
        } else {
            xCoefficient = p.y() - q.y();
            yCoefficient = q.x() - p.x();
            constantCoefficient = -p.x() * xCoefficient - p.y() * yCoefficient;
        }
    }

    public double getXCoefficient() {
        return xCoefficient;
    }

    public double getYCoefficient() {
        return yCoefficient;
    }

    public double getConstantCoefficient() {
        return constantCoefficient;
    }
}
