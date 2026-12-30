package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.reconstruction;

import java.util.ArrayList;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinVisibilityQuery;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.discontinuities.ShadowRegions;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.PatchMesh;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.TriangleElement;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.linking.TriangleLink;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.solver.WorkerScratch;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.transport.PointFormFactor;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.transport.TriangleFormFactor;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.transport.VisibilityClassifier;

/**
The radiance at a node of the local mesh ([LISC1993] section 6, figure 5):

- A: the radiance of the leaf element that contains the node, averaged over
  the leaves that share it when it lies on their boundary;
- B: E + rho sum, over the links of the leaf containing the node and of its
  ancestors, of the analytic point form factor to the link's source element
  times the visible fraction of the link times the source radiance;
- D: B, with the visibility of the links that may be partial and whose
  source is on a source polygon taken at the node from the shadow regions
  of that polygon: 1 outside its penumbra, 0 in its umbra, and in the
  penumbra (or on a region boundary) recomputed with shadow rays to
  stratified points of the source element.

Reads only data that the solve no longer changes. Stateless.
*/
public final class LinkShader {
    public enum Method {
        METHOD_A,
        METHOD_B,
        METHOD_D
    }

    // Stratified points of method D: the centroids of the 16 triangles of a 4 x 4 subdivision
    private static final int STRATIFICATION = 4;
    // Source polygons whose class at a node is remembered while shading it
    private static final int NODE_CLASS_CACHE = 8;

    private LinkShader() {
    }

    /// ARENA: `elementRef`: element of the tree of its `PatchMesh`; released with the patch mesh.
    /// BORROW: `leavesRef`: valid during the call.
    private static void collectLeaves(
        TriangleElement elementRef,
        Vector2Dd point,
        double tolerance,
        ArrayList<TriangleElement> leavesRef) {
        if ( !elementRef.contains(point, tolerance) ) {
            return;
        }
        if ( elementRef.isLeaf() ) {
            leavesRef.add(elementRef);
            return;
        }
        for ( int i = 0; i < elementRef.getNumberOfChildren(); i++ ) {
            collectLeaves(elementRef.getChild(i), point, tolerance, leavesRef);
        }
    }

    /// BORROW: `receiverRef`, `sourceRef`, `visibilityQueryRef`, `scratchRef`: valid during the
    /// call.
    private static double nodeVisibility(
        Vector3Dd point,
        TriangleElement receiverRef,
        TriangleElement sourceRef,
        GalerkinVisibilityQuery visibilityQueryRef,
        WorkerScratch scratchRef,
        double epsilon) {
        int visible = 0;
        int total = 0;
        final double step = 1.0 / STRATIFICATION;
        for ( int i = 0; i < STRATIFICATION; i++ ) {
            for ( int j = 0; i + j < STRATIFICATION; j++ ) {
                // Upward sub-triangle (i, j), (i + 1, j), (i, j + 1) and, but on the last diagonal, its downward neighbor
                for ( int k = 0; k < 2; k++ ) {
                    if ( k == 1 && i + j == STRATIFICATION - 1 ) {
                        continue;
                    }
                    final double u = k == 0 ? (i + 1.0 / 3.0) * step : (i + 2.0 / 3.0) * step;
                    final double v = k == 0 ? (j + 1.0 / 3.0) * step : (j + 2.0 / 3.0) * step;
                    total++;
                    if ( TriangleFormFactor.unoccluded(
                            point, sourceRef.spacePointAt(u, v), receiverRef, sourceRef, visibilityQueryRef, scratchRef, epsilon) ) {
                        visible++;
                    }
                }
            }
        }
        return total > 0 ? (double)visible / total : 1.0;
    }

    /**
    @param leafRef the leaf of the node, for methods B and D
    @param recomputeVisibility for method D: whether the source polygons
    have shadow regions (the solve located the events)
    */
    /// BORROW: `meshRef`, `leafRef`, `visibilityQueryRef`, `scratchRef`: valid during the call.
    public static ColorRgb radianceAt(
        Method method,
        PatchMesh meshRef,
        TriangleElement leafRef,
        Vector2Dd point,
        boolean recomputeVisibility,
        GalerkinVisibilityQuery visibilityQueryRef,
        WorkerScratch scratchRef,
        double epsilon) {
        if ( method == Method.METHOD_A ) {
            final ArrayList<TriangleElement> leaves = new ArrayList<>();
            for ( int i = 0; i < meshRef.getNumberOfRoots(); i++ ) {
                collectLeaves(meshRef.getRoot(i), point, meshRef.getLengthTolerance(), leaves);
            }
            if ( leaves.size() == 0 ) {
                return leafRef.getRadiance();
            }
            ColorRgb sum = new ColorRgb(0.0, 0.0, 0.0);
            for ( int i = 0; i < leaves.size(); i++ ) {
                sum = sum.add(leaves.get(i).getRadiance());
            }
            return sum.multiply(1.0 / (double)leaves.size());
        }

        final Vector3Dd spacePoint = meshRef.getFrame().toSpace(point);
        final Vector3Dd normal = meshRef.getFrame().getNormal();
        // Method D: the class of the node in the shadow regions of each source
        // polygon met, so that only a node in a penumbra traces shadow rays
        final int[] classifiedPolygon = new int[NODE_CLASS_CACHE];
        final ShadowRegions.Visibility[] polygonClass = new ShadowRegions.Visibility[NODE_CLASS_CACHE];
        int classifiedPolygons = 0;
        final Vector3Dd[] corners = new Vector3Dd[3];
        ColorRgb received = meshRef.getClusterNode() != null
            ? meshRef.getClusterNode().getAccumulatedReceived() : new ColorRgb();
        /// BORROW: `elementRef`: parameter `leafRef`, result of `TriangleElement.getParent`; valid
        /// in this method.
        for ( TriangleElement elementRef = leafRef; elementRef != null; elementRef = elementRef.getParent() ) {
            received = received.add(elementRef.getClusterReceived());
            for ( int i = 0; i < elementRef.getNumberOfLinks(); i++ ) {
                /// BORROW: result of `TriangleElement.getLink`; valid in this method.
                final TriangleLink linkRef = elementRef.getLink(i);
                /// BORROW: result of `TriangleLink.getSource`; valid in this method.
                final TriangleElement sourceRef = linkRef.getSource();
                for ( int k = 0; k < 3; k++ ) {
                    corners[k] = sourceRef.getSpaceVertex(k);
                }
                final double formFactor = PointFormFactor.toTriangle(
                    spacePoint, normal, corners, sourceRef.getMesh().getFrame().getNormal());
                if ( formFactor <= 0.0 ) {
                    continue;
                }
                double visibility = linkRef.getVisibleFraction();
                if ( linkRef.getVisibility() == ShadowRegions.Visibility.VISIBLE ) {
                    visibility = 1.0;
                }
                else if ( method == Method.METHOD_D && recomputeVisibility
                  && sourceRef.getMesh().getSourcePolygonIndex() >= 0 ) {
                    final int sourcePolygon = sourceRef.getMesh().getSourcePolygonIndex();
                    int c = 0;
                    while ( c < classifiedPolygons && classifiedPolygon[c] != sourcePolygon ) {
                        c++;
                    }
                    final ShadowRegions.Visibility nodeClass;
                    if ( c < classifiedPolygons ) {
                        nodeClass = polygonClass[c];
                    }
                    else {
                        nodeClass = VisibilityClassifier.classifyPoint(meshRef, sourceRef.getMesh(), point);
                        if ( classifiedPolygons < NODE_CLASS_CACHE ) {
                            classifiedPolygon[classifiedPolygons] = sourcePolygon;
                            polygonClass[classifiedPolygons] = nodeClass;
                            classifiedPolygons++;
                        }
                    }
                    if ( nodeClass == ShadowRegions.Visibility.VISIBLE ) {
                        visibility = 1.0;
                    }
                    else if ( nodeClass == ShadowRegions.Visibility.OCCLUDED ) {
                        continue;
                    }
                    else {
                        visibility = nodeVisibility(spacePoint, elementRef, sourceRef, visibilityQueryRef, scratchRef, epsilon);
                    }
                }
                received = received.addScaled(formFactor * visibility, sourceRef.getRadiance());
            }
        }
        return meshRef.getSelfEmittedRadiance().add(meshRef.getReflectance().multiply(received));
    }
}
