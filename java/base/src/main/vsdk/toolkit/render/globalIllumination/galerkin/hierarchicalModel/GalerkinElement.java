/**
Galerkin finite elements: one structure for both surface and cluster elements
*/

package vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel;

import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import java.util.ArrayList;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.color.ColorRgbCell;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix2x2;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.PlanarFace;
import vsdk.toolkit.mathCore.numericalAnalysis.cubatureRules.CubatureDegree;
import vsdk.toolkit.mathCore.numericalAnalysis.cubatureRules.CubatureFamily;
import vsdk.toolkit.mathCore.numericalAnalysis.cubatureRules.QuadrilateralCubatureRule;
import vsdk.toolkit.mathCore.numericalAnalysis.cubatureRules.TriangleCubatureRule;
import vsdk.toolkit.render.globalIllumination.galerkin.configuration.GalerkinElementRenderMode;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.ShaftPolygon;
import vsdk.toolkit.render.globalIllumination.galerkin.configuration.GalerkinIterationMethod;

/**
The Galerkin radiosity specific data to be kept with every surface or
cluster element. A flag indicates whether a given element is a cluster or
surface elements. There are only a few differences between surface and cluster
elements: cluster elements always have a constant basis on them, they hold
the index of the node of the GalerkinGeometryTable to which they are
associated, while a surface element holds the index of the face of the
GalerkinFaceTable to which it belongs, they have only irregular sub-elements,
and no up trans

The element is the handle of one row of the GalerkinElementTable of its
state. The handle keeps the data that cannot be a flat column yet: the face
or node index, the state, the id, the up-transform, the parent and child
references and the irregular sub-element list. The list of its links lives
in the GalerkinLinkListTable of the state.
*/
public final class GalerkinElement {
    private static int numberOfElements = 0;
    private static int numberOfClusters = 0;

    // What stays in the handle: references and variable-length data, which
    // cannot be columns of a flat (shareable) table yet
    private int faceIndex; // The face of a surface element in the face table of the state, -1 for a cluster
    private int node; // The node of a cluster element in the geometry table of the state, -1 for a surface element
    /// BORROW: state of the solver; outlives its elements.
    private final GalerkinState galerkinStateRef;
    /// BORROW: element table of the state; outlives its elements.
    private final GalerkinElementTable tableRef; // The element table of galerkinState, where the row lives
    private final int number; // The row of the element in the table
    // The rows, in the link table of the state, of the links with other
    // elements are kept in the link list table of the state (getLinkLists),
    // under the number of the element: when using a shooting algorithm, the
    // links are kept with the source element. When doing gathering, the links
    // are kept with the receiver element.
    /// BORROW: link list table of the state; outlives its elements.
    private final GalerkinLinkListTable linkListsRef;
    private int id; // Unique id of the element, from 1
    /// ARENA: parent in the element or cluster tree of the solver, or null.
    private GalerkinElement parentRef; // Parent element in the hierarchy, or null
    // The four regular sub-elements of a surface element (triangles and
    // quadrilaterals are subdivided in four), or null when not subdivided
    /// OWN: array and its 4 elements; released with this object.
    private GalerkinElement[] regularSubElements;
    /// OWN: list released by `ClusterCreationStrategy.destroyClusterHierarchy`; its surface
    /// elements belong to the state.
    private ArrayList<GalerkinElement> irregularSubElements; // Sub-elements of a cluster, or null
    // Relates the (u, v) parameters of a regular sub-element to those of its
    // parent, null for a top-level element
    /// BORROW: entry of the static transform tables of this class, or null.
    private Matrix2x2 transformToParentRef;
    // Views of the colour cells of the row in the table, made once (the Java
    // counterpart of the ColorRgb objects that C++ places over the columns):
    // getCoefficientsPerElement coefficients each, as the rows of the table
    private final ColorRgbCell[] radianceViews;
    private final ColorRgbCell[] receivedRadianceViews;
    private ColorRgbCell[] unShotRadianceViews; // Made when the row first has un-shot radiance
    private final ColorRgbCell edView;
    private final ColorRgbCell rdView;

    private static final Matrix2x2[] quadToParentTransformMatrix = buildQuadTransforms();
    private static final Matrix2x2[] triangleToParentTransformMatrix = buildTriangleTransforms();

    private static Matrix2x2[] buildQuadTransforms() {
        return new Matrix2x2[] {
            new Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.0, 0.0),
            new Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.5, 0.0),
            new Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.0, 0.5),
            new Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.5, 0.5)
        };
    }

    private static Matrix2x2[] buildTriangleTransforms() {
        return new Matrix2x2[] {
            new Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.0, 0.0),
            new Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.5, 0.0),
            new Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.0, 0.5),
            new Matrix2x2(-0.5, 0.0, 0.0, -0.5, 0.5, 0.5)
        };
    }

    /**
    Private inner constructor; the row (number) is reserved in the element
    table of the state by the caller
    */
    /// BORROW: `inGalerkinStateRef`: kept in attribute `galerkinStateRef` (see its owner).
    private GalerkinElement(GalerkinState inGalerkinStateRef, int inNumber) {
        faceIndex = -1;
        node = -1;
        galerkinStateRef = inGalerkinStateRef;
        tableRef = inGalerkinStateRef.getElements();
        number = inNumber;
        linkListsRef = inGalerkinStateRef.getLinkLists();
        id = 0;
        parentRef = null;
        regularSubElements = null;
        irregularSubElements = null;
        transformToParentRef = null;
        radianceViews = makeViews(tableRef.getRadianceCells(number));
        receivedRadianceViews = makeViews(tableRef.getReceivedRadianceCells(number));
        unShotRadianceViews = null;
        edView = new ColorRgbCell(tableRef.getEdCells(number), tableRef.getColorOffset(number));
        rdView = new ColorRgbCell(tableRef.getRdCells(number), tableRef.getColorOffset(number));

        linkListsRef.prepare(number);
        tableRef.attach(number, this);

        setId(numberOfElements + 1); // Let the IDs start from 1, not 0
        setPotential(0.0);
        setReceivedPotential(0.0);
        setUnShotPotential(0.0);
        setDirectPotential(0.0);
        setParent(null);
        setRegularSubElements(null);
        setIrregularSubElements(null);
        setTransformToParent(null);
        setArea(0.0);
        setChildNumber(GalerkinElementRenderMode.NOT_A_REGULAR_SUB_ELEMENT.getValue());
        setBasisSize((byte)0);
        setBasisUsed((byte)0);
        setNumberOfPatches(1); // Correct for surface elements, it will be computed later for clusters
        setMinimumArea(Double.MAX_VALUE);
        setBlockerSize(0.0); // Correct eq. blocker size will be computer later on

        numberOfElements++;
    }

    /** The views of the coefficients of the row in a colour column */
    private ColorRgbCell[] makeViews(double[] cells) {
        final int coefficients = tableRef.getCoefficientsPerElement();
        final int first = tableRef.getCoefficientOffset(number);
        ColorRgbCell[] views = new ColorRgbCell[coefficients];
        for ( int i = 0; i < coefficients; i++ ) {
            views[i] = new ColorRgbCell(cells, first + 3 * i);
        }
        return views;
    }

    /** Creates the top-level (surface) element of a face of the face table of the state */
    /// BORROW: `inGalerkinStateRef`: kept in attribute `galerkinStateRef` (see its owner).
    /// OWN (return): new object; the caller holds it.
    public static GalerkinElement createTopLevel(GalerkinState inGalerkinStateRef, int inFaceIndex) {
        /// OWN: returned to the caller.
        GalerkinElement element = new GalerkinElement(inGalerkinStateRef, inGalerkinStateRef.prepareElements().reserve(1));
        element.initTopLevel(inFaceIndex);
        return element;
    }

    private void initTopLevel(int inFaceIndex) {
        faceIndex = inFaceIndex;
        /// BORROW: result of `GalerkinState.getFaces`; valid in this method.
        final GalerkinFaceTable facesRef = galerkinStateRef.getFaces();
        setArea(facesRef.getFace(faceIndex).getArea());
        setMinimumArea(getArea());
        setBlockerSize(2.0 * (double)Math.sqrt(getArea() / Math.PI));
        setDirectPotential(0.0); // Every face starts without direct potential (GalerkinDirectPotentials)

        setRd(facesRef.getRd(faceIndex));
        if ( facesRef.isLightSource(faceIndex) ) {
            setFlags(getFlags() | (GalerkinElementFlags.IS_LIGHT_SOURCE_MASK));
            setEd(facesRef.getEd(faceIndex));
            setEd(getEd().scaleInverse(Math.PI));
        }

        reAllocCoefficients();
    }

    /**
    Creates the cluster element of a node of the geometry table of the state;
    its area still needs to be determined
    */
    /// BORROW: `inGalerkinStateRef`: kept in attribute `galerkinStateRef` (see its owner).
    /// OWN (return): new object; the caller holds it.
    public static GalerkinElement createCluster(GalerkinState inGalerkinStateRef, int inNode) {
        /// OWN: returned to the caller.
        GalerkinElement element = new GalerkinElement(inGalerkinStateRef, inGalerkinStateRef.prepareElements().reserve(1));
        element.initCluster(inNode);
        return element;
    }

    private void initCluster(int inNode) {
        node = inNode;
        setArea(0.0); // Needs to be computed after the whole cluster hierarchy has been constructed
        setFlags(getFlags() | (GalerkinElementFlags.IS_CLUSTER_MASK));
        reAllocCoefficients();

        setRd(new ColorRgb(1.0, 1.0, 1.0));

        // Whether the cluster contains light sources or not is also determined after the hierarchy is constructed
        numberOfClusters++;
    }

    /**
    Java counterpart of the C++ destructor: gives back the link table rows of
    the interactions of the element and then its link list, destroys its
    regular sub-elements,
    releases its row of the element table and takes the element out of the
    element counters. Java: a handle whose row was already released (a second
    call, which in C++ would be a double delete) is left alone.
    */
    public void destroy() {
        if ( tableRef.getElement(number) != this ) {
            return;
        }
        for ( int i = 0; i < getNumberOfInteractions(); i++ ) {
            Interaction.release(getInteraction(i));
        }
        linkListsRef.release(number);

        GalerkinElement[] children = getRegularSubElements();
        if ( children != null ) {
            for ( int i = 0; i < 4; i++ ) {
                children[i].destroy();
            }
        }

        final boolean cluster = isCluster();
        tableRef.release(number);
        numberOfElements--;
        if ( cluster ) {
            numberOfClusters--;
        }
    }

    public static int getNumberOfElements() {
        return numberOfElements;
    }

    public static int getNumberOfClusters() {
        return numberOfClusters;
    }

    public static int getNumberOfSurfaceElements() {
        return numberOfElements - numberOfClusters;
    }

    /** The top-level element of a face; a missing element is a fatal error */
    /// BORROW: `galerkinStateRef`: valid during the call.
    /// ARENA (return): element of the `GalerkinElementTable` of the state; released with its tree
    /// by the solver.
    public static GalerkinElement fromFaceIndex(GalerkinState galerkinStateRef, int faceIndex) {
        /// BORROW: result of `GalerkinState.topLevelElementOrNull`; valid in this method.
        final GalerkinElement elementRef = galerkinStateRef.topLevelElementOrNull(faceIndex);
        if ( elementRef == null ) {
            System.err.printf("Fatal: Trying to access as GalerkinElement on a face without element\n");
            System.exit(1);
        }
        return elementRef;
    }

    public static void initializeBasis() {
        final QuadrilateralCubatureRule quadrilateralRule = new QuadrilateralCubatureRule(CubatureDegree.DEGREE_8, CubatureFamily.NON_PRODUCT);
        final TriangleCubatureRule triangleRule = new TriangleCubatureRule(CubatureDegree.DEGREE_8, CubatureFamily.NON_PRODUCT);
        GalerkinBasis.computeRegularFilterCoefficients(
            GalerkinBasis.mutableBasisForVertexCount(4),
            quadToParentTransformMatrix,
            quadrilateralRule);
        GalerkinBasis.computeRegularFilterCoefficients(
            GalerkinBasis.mutableBasisForVertexCount(3),
            triangleToParentTransformMatrix,
            triangleRule);
    }

    public void regularSubDivide(double epsilon) {
        if ( isCluster() ) {
            Logger.reportMessage(null, Logger.FATAL_ERROR, "galerkinElementRegularSubDivide", "Cannot regularly subdivide cluster elements");
        }

        if ( getRegularSubElements() != null ) {
            return;
        }

        GalerkinElement[] children = new GalerkinElement[4];
        // The four children have consecutive numbers
        final int firstChildNumber = tableRef.reserve(4);
        for ( int i = 0; i < 4; i++ ) {
            /// OWN: new element; ownership passes to `regularSubElements` of this element.
            GalerkinElement child = new GalerkinElement(galerkinStateRef, firstChildNumber + i);
            child.faceIndex = faceIndex;
            child.setParent(this);
            child.setTransformToParent((getFace().getNumberOfVertices() == 3)
                ? triangleToParentTransformMatrix[i]
                : quadToParentTransformMatrix[i]);
            child.setArea(0.25 * getArea());
            child.setBlockerSize(2.0 * (double)Math.sqrt(child.getArea() / Math.PI));
            child.setChildNumber(i);
            child.reAllocCoefficients();
            GalerkinBasis.push(this, getRadiance(), child, child.getRadiance(), epsilon);
            child.setPotential(getPotential());
            child.setDirectPotential(getDirectPotential());
            if ( galerkinStateRef.getGalerkinIterationMethod() == GalerkinIterationMethod.SOUTH_WELL ) {
                GalerkinBasis.push(this, getUnShotRadiance(), child, child.getUnShotRadiance(), epsilon);
                child.setUnShotPotential(getUnShotPotential());
            }
            child.setFlags(child.getFlags() | ((getFlags() & GalerkinElementFlags.IS_LIGHT_SOURCE_MASK)));
            child.setRd(getRd());
            child.setEd(getEd());
            children[i] = child;
        }
        setRegularSubElements(children);
    }

    /// BORROW: `uRef`, `vRef`: valid during the call.
    /// ARENA (return): element of the `GalerkinElementTable` of the state; released with its tree
    /// by the solver.
    private GalerkinElement regularSubElementAtPoint(double[] uRef, double[] vRef) {
        if ( isCluster() || getRegularSubElements() == null ) {
            return this;
        }

        /// BORROW: element of `getRegularSubElements`; valid in this method.
        GalerkinElement childElementRef = null;
        double uu = uRef[0];
        double vv = vRef[0];
        switch ( getFace().getNumberOfVertices() ) {
            case 3:
                if ( uu + vv <= 0.5 ) {
                    childElementRef = getRegularSubElements()[0];
                    uRef[0] = uu * 2.0;
                    vRef[0] = vv * 2.0;
                } else if ( uu > 0.5 ) {
                    childElementRef = getRegularSubElements()[1];
                    uRef[0] = (uu - 0.5) * 2.0;
                    vRef[0] = vv * 2.0;
                } else if ( vv > 0.5 ) {
                    childElementRef = getRegularSubElements()[2];
                    uRef[0] = uu * 2.0;
                    vRef[0] = (vv - 0.5) * 2.0;
                } else {
                    childElementRef = getRegularSubElements()[3];
                    uRef[0] = (0.5 - uu) * 2.0;
                    vRef[0] = (0.5 - vv) * 2.0;
                }
                break;
            case 4:
                if ( vv <= 0.5 ) {
                    if ( uu < 0.5 ) {
                        childElementRef = getRegularSubElements()[0];
                        uRef[0] = uu * 2.0;
                    } else {
                        childElementRef = getRegularSubElements()[1];
                        uRef[0] = (uu - 0.5) * 2.0;
                    }
                    vRef[0] = vv * 2.0;
                } else {
                    if ( uu < 0.5 ) {
                        childElementRef = getRegularSubElements()[2];
                        uRef[0] = uu * 2.0;
                    } else {
                        childElementRef = getRegularSubElements()[3];
                        uRef[0] = (uu - 0.5) * 2.0;
                    }
                    vRef[0] = (vv - 0.5) * 2.0;
                }
                break;
            default:
                Logger.reportMessage(null, Logger.FATAL_ERROR, "galerkinElementRegularSubElementAtPoint", "Can handle only triangular or quadrilateral elements");
        }
        return childElementRef;
    }

    /// BORROW: `uRef`, `vRef`: valid during the call.
    /// ARENA (return): element of the `GalerkinElementTable` of the state; released with its tree
    /// by the solver.
    public GalerkinElement regularLeafAtPoint(double[] uRef, double[] vRef) {
        /// BORROW: result of `GalerkinElement.regularSubElementAtPoint`, this object; valid in this
        /// method.
        GalerkinElement leafRef = this;
        while ( leafRef.getRegularSubElements() != null ) {
            leafRef = leafRef.regularSubElementAtPoint(uRef, vRef);
        }
        return leafRef;
    }

    /// BORROW: `pRef`: valid during the call.
    public int vertices(Vector3Dd[] pRef) {
        if ( isCluster() ) {
            AxisAlignedBoundingBox boundingBox = AxisAlignedBoundingBox.empty();
            boundingBox = bounds(boundingBox);
            boundingBox.corners(pRef);
            return 8;
        }

        final PlanarFace face = getFace();
        Matrix2x2 topTrans = null;
        Vector2Dd uv;
        if ( getTransformToParent() != null ) {
            topTrans = topTransform();
        }

        uv = new Vector2Dd(0.0, 0.0);
        if ( getTransformToParent() != null ) uv = topTrans.transformPoint(uv);
        pRef[0] = face.uniformPointAt(uv.x(), uv.y());

        uv = new Vector2Dd(1.0, 0.0);
        if ( getTransformToParent() != null ) uv = topTrans.transformPoint(uv);
        pRef[1] = face.uniformPointAt(uv.x(), uv.y());

        if ( face.getNumberOfVertices() == 4 ) {
            uv = new Vector2Dd(1.0, 1.0);
            if ( getTransformToParent() != null ) uv = topTrans.transformPoint(uv);
            pRef[2] = face.uniformPointAt(uv.x(), uv.y());

            uv = new Vector2Dd(0.0, 1.0);
            if ( getTransformToParent() != null ) uv = topTrans.transformPoint(uv);
            pRef[3] = face.uniformPointAt(uv.x(), uv.y());
        }
        else {
            uv = new Vector2Dd(0.0, 1.0);
            if ( getTransformToParent() != null ) uv = topTrans.transformPoint(uv);
            pRef[2] = face.uniformPointAt(uv.x(), uv.y());
            pRef[3] = new Vector3Dd(0.0, 0.0, 0.0);
        }

        return face.getNumberOfVertices();
    }

    /**
    Computes a bounding box for the element: the cluster's box, or the given
    box enlarged to the vertices of a surface element. AxisAlignedBoundingBox
    is an immutable value, so the box is returned
    */
    /// BORROW: `boundingBoxRef`: can be returned to the caller.
    /// BORROW (return): parameter `boundingBoxRef`.
    public AxisAlignedBoundingBox bounds(AxisAlignedBoundingBox boundingBoxRef) {
        if ( isCluster() ) {
            return getClusterBounds();
        }

        Vector3Dd[] p = new Vector3Dd[] {new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd()};
        int numberOfVertices = vertices(p);
        for ( int i = 0; i < numberOfVertices; i++ ) {
            boundingBoxRef = boundingBoxRef.expandedBy(p[i]);
        }
        return boundingBoxRef;
    }

    /**
    Evaluates the radiance of a surface element at its vertices, in the order of
    vertices(), adding the ambient term when the state uses ambient radiance.
    Returns the number of vertices: 3 or 4
    */
    /// BORROW: `radiancesRef`: valid during the call.
    public int vertexRadiances(ColorRgb[] radiancesRef) {
        final int numberOfVertices = getFace().getNumberOfVertices();

        if ( numberOfVertices == 3 ) {
            radiancesRef[0] = GalerkinBasis.radianceAtPoint(this, getRadiance(), 0.0, 0.0);
            radiancesRef[1] = GalerkinBasis.radianceAtPoint(this, getRadiance(), 1.0, 0.0);
            radiancesRef[2] = GalerkinBasis.radianceAtPoint(this, getRadiance(), 0.0, 1.0);
        } else {
            radiancesRef[0] = GalerkinBasis.radianceAtPoint(this, getRadiance(), 0.0, 0.0);
            radiancesRef[1] = GalerkinBasis.radianceAtPoint(this, getRadiance(), 1.0, 0.0);
            radiancesRef[2] = GalerkinBasis.radianceAtPoint(this, getRadiance(), 1.0, 1.0);
            radiancesRef[3] = GalerkinBasis.radianceAtPoint(this, getRadiance(), 0.0, 1.0);
        }

        if ( galerkinStateRef.getUseAmbientRadiance() != 0 ) {
            final ColorRgb reflectivity = galerkinStateRef.getFaces().getRd(faceIndex);
            final ColorRgb ambientRadiance = galerkinStateRef.getAmbientRadiance();
            final ColorRgb ambient = new ColorRgb(reflectivity.getR() * ambientRadiance.getR(),
                                                  reflectivity.getG() * ambientRadiance.getG(),
                                                  reflectivity.getB() * ambientRadiance.getB());
            for ( int i = 0; i < numberOfVertices; i++ ) {
                radiancesRef[i] = radiancesRef[i].add(ambient);
            }
        }

        return numberOfVertices;
    }

    public Vector3Dd midPoint() {
        if ( isCluster() ) {
            return getClusterBounds().centroid();
        }

        Vector3Dd[] p = new Vector3Dd[] {new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd()};
        int numberOfVertices = vertices(p);
        Vector3Dd c = new Vector3Dd();
        for ( int i = 0; i < numberOfVertices; i++ ) {
            c = c.add(p[i]);
        }
        c = c.multiply(1.0 / (double)numberOfVertices);
        return c;
    }

    /**
    Initializes the polygon with the plane and the vertices of a surface
    element. Cannot be used for clusters
    */
    /// BORROW: `polygonRef`: valid during the call.
    public void initPolygon(ShaftPolygon polygonRef) {
        if ( isCluster() ) {
            Logger.reportMessage(null, Logger.FATAL_ERROR, "galerkinElementPolygon", "Cannot use this function for cluster elements");
        }
        final PlanarFace face = getFace();
        polygonRef.setPlane(face.getNormal(), face.getPlaneConstant());
        Vector3Dd[] p = new Vector3Dd[] {new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd()};
        final int numberOfVertices = vertices(p);
        polygonRef.setVertices(p, numberOfVertices);
    }

    public void reAllocCoefficients() {
        byte localBasisSize = 0;

        if ( isCluster() ) {
            // We always use a constant basis on cluster elements
            localBasisSize = 1;
        }
        else {
            switch ( galerkinStateRef.getBasisType() ) {
                case GALERKIN_CONSTANT:
                    localBasisSize = 1;
                    break;
                case GALERKIN_LINEAR:
                    localBasisSize = 3;
                    break;
                case GALERKIN_QUADRATIC:
                    localBasisSize = 6;
                    break;
                case GALERKIN_CUBIC:
                    localBasisSize = 10;
                    break;
                default:
                    Logger.reportMessage(null, Logger.FATAL_ERROR, "galerkinElementReAllocCoefficients", String.format("Invalid basis type %s", galerkinStateRef.getBasisType()));
                    break;
            }
        }

        if ( localBasisSize > tableRef.getCoefficientsPerElement() ) {
            Logger.reportMessage(this, Logger.FATAL_ERROR, "reAllocCoefficients", "More radiance coefficients than the element table holds");
        }

        // In place, as C++: the coefficients of the previous size are kept,
        // the new ones are cleared
        final int keptBasisSize = Math.min(getBasisSize(), localBasisSize);

        ColorRgbMath.arrayClear(getRadiance(), keptBasisSize, localBasisSize - keptBasisSize);
        ColorRgbMath.arrayClear(getReceivedRadiance(), keptBasisSize, localBasisSize - keptBasisSize);

        if ( galerkinStateRef.getGalerkinIterationMethod() == GalerkinIterationMethod.SOUTH_WELL ) {
            if ( isCluster() ) {
                // A new cleared array, as the previous one was replaced by a cleared one
                tableRef.setHasUnShotRadiance(number, false);
                tableRef.setHasUnShotRadiance(number, true);
            }
            else if ( getUnShotRadiance() != null ) {
                ColorRgbMath.arrayClear(getUnShotRadiance(), keptBasisSize, localBasisSize - keptBasisSize);
            }
            else {
                tableRef.setHasUnShotRadiance(number, true);
                // While a top-level element is being constructed it is not in the
                // scene's element table yet, and it is its face's top-level element
                // (a patch without material has a black Ed)
                /// BORROW: result of `GalerkinState.topLevelElement`, this object; valid in this
                /// method.
                final GalerkinElement topLevelElementRef = getParent() == null ? this : galerkinStateRef.topLevelElement(faceIndex);
                getUnShotRadiance()[0].set(topLevelElementRef.getEd());
            }
        }
        else {
            tableRef.setHasUnShotRadiance(number, false);
        }

        setBasisSize(localBasisSize);
        if ( getBasisUsed() > getBasisSize() ) {
            setBasisUsed(getBasisSize());
        }
    }

    /** Number (row) of the element in the GalerkinElementTable of its state */
    public int getNumber() {
        return number;
    }

    // Element data kept in the table
    /** The view of the Ed cells of the row (C++ returns a reference to them) */
    public ColorRgbCell getEd() {
        return edView;
    }

    /** Copies the colour into the Ed cells of the row */
    public void setEd(ColorRgb value) {
        edView.set(value);
    }

    public void setEd(ColorRgbCell value) {
        edView.set(value);
    }

    /** The view of the Rd cells of the row (C++ returns a reference to them) */
    public ColorRgbCell getRd() {
        return rdView;
    }

    /** Copies the colour into the Rd cells of the row */
    public void setRd(ColorRgb value) {
        rdView.set(value);
    }

    public void setRd(ColorRgbCell value) {
        rdView.set(value);
    }

    /**
    Radiance coefficients, in the table: views of the getCoefficientsPerElement
    coefficients of the row (the basis size of the element are used)
    */
    /// BORROW (return): result of `GalerkinElementTable.getRadiance`.
    public ColorRgbCell[] getRadiance() {
        return radianceViews;
    }

    /// BORROW (return): result of `GalerkinElementTable.getReceivedRadiance`.
    public ColorRgbCell[] getReceivedRadiance() {
        return receivedRadianceViews;
    }

    /** Un-shot radiance coefficients, or null when the iteration method has none */
    /// BORROW (return): result of `GalerkinElementTable.getUnShotRadiance`.
    public ColorRgbCell[] getUnShotRadiance() {
        final double[] cells = tableRef.getUnShotRadianceCells(number);
        if ( cells == null ) {
            return null;
        }
        if ( unShotRadianceViews == null ) {
            unShotRadianceViews = makeViews(cells);
        }
        return unShotRadianceViews;
    }

    public double getArea() {
        return tableRef.getArea(number);
    }

    public void setArea(double value) {
        tableRef.setArea(number, value);
    }

    public int getFlags() {
        return tableRef.getFlags(number);
    }

    public void setFlags(int value) {
        tableRef.setFlags(number, value);
    }

    public boolean isCluster() {
        return (tableRef.getFlags(number) & GalerkinElementFlags.IS_CLUSTER_MASK) != 0;
    }

    public int getId() {
        return id;
    }

    public void setId(int value) {
        id = value;
    }

    /// ARENA (return): element of the `GalerkinElementTable` of the state; released with its tree
    /// by the solver.
    public GalerkinElement getParent() {
        return parentRef;
    }

    /** Sets the parent reference and the parent number column */
    /// ARENA: `valueRef`: element of the `GalerkinElementTable` of the state; released with its
    /// tree by the solver.
    public void setParent(GalerkinElement valueRef) {
        parentRef = valueRef;
        tableRef.setParent(number, valueRef == null ? -1 : valueRef.getNumber());
    }

    /// BORROW (return): attribute `regularSubElements`.
    public GalerkinElement[] getRegularSubElements() {
        return regularSubElements;
    }

    /** Sets the children references and the first regular child number column */
    /// OWN: `value`: array and its 4 elements; ownership passes to this element; released with it.
    public void setRegularSubElements(GalerkinElement[] value) {
        regularSubElements = value;
        tableRef.setFirstRegularChild(number, value == null ? -1 : value[0].getNumber());
    }

    /// BORROW (return): attribute `irregularSubElements`.
    public ArrayList<GalerkinElement> getIrregularSubElements() {
        return irregularSubElements;
    }

    /// OWN: `value`: list; ownership passes to this element; released by
    /// `ClusterCreationStrategy.destroyClusterHierarchy`.
    public void setIrregularSubElements(ArrayList<GalerkinElement> value) {
        irregularSubElements = value;
    }

    /// BORROW (return): attribute `transformToParentRef`.
    public Matrix2x2 getTransformToParent() {
        return transformToParentRef;
    }

    /// BORROW: `valueRef`: kept in attribute `transformToParentRef` (see its owner).
    public void setTransformToParent(Matrix2x2 valueRef) {
        transformToParentRef = valueRef;
    }

    /**
    The transform from the (u, v) parameters of the element to those of its
    top-level element, composed by concatenating the up-transforms of the
    element and of all its parent elements; null for a top-level element
    (Matrix2x2 is immutable, so the composed transform is returned)
    */
    /// BORROW (return): parameter `transform`.
    public Matrix2x2 topTransform() {
        if ( transformToParentRef == null ) {
            return null;
        }
        /// BORROW: `parentRef`, this object; valid in this method.
        GalerkinElement windowRef = this;
        Matrix2x2 transform = windowRef.transformToParentRef;
        do {
            windowRef = windowRef.parentRef;
            if ( windowRef != null && windowRef.transformToParentRef != null ) {
                transform = windowRef.transformToParentRef.multiply(transform);
            }
        } while ( windowRef != null && windowRef.transformToParentRef != null );
        return transform;
    }

    /** Number of the parent, or -1 */
    public int getParentNumber() {
        return tableRef.getParent(number);
    }

    /** Number of the first of the four (consecutive) regular children, or -1 */
    public int getFirstRegularChildNumber() {
        return tableRef.getFirstRegularChild(number);
    }

    // Galerkin data kept in the table
    public double getPotential() {
        return tableRef.getPotential(number);
    }

    public void setPotential(double value) {
        tableRef.setPotential(number, value);
    }

    public double getReceivedPotential() {
        return tableRef.getReceivedPotential(number);
    }

    public void setReceivedPotential(double value) {
        tableRef.setReceivedPotential(number, value);
    }

    public double getUnShotPotential() {
        return tableRef.getUnShotPotential(number);
    }

    public void setUnShotPotential(double value) {
        tableRef.setUnShotPotential(number, value);
    }

    public double getDirectPotential() {
        return tableRef.getDirectPotential(number);
    }

    public void setDirectPotential(double value) {
        tableRef.setDirectPotential(number, value);
    }

    /** Equal to area for a surface element or the area of the smallest surface element in a cluster */
    public double getMinimumArea() {
        return tableRef.getMinimumArea(number);
    }

    public void setMinimumArea(double value) {
        tableRef.setMinimumArea(number, value);
    }

    /** Equivalent blocker size for multi-resolution visibility */
    public double getBlockerSize() {
        return tableRef.getBlockerSize(number);
    }

    public void setBlockerSize(double value) {
        tableRef.setBlockerSize(number, value);
    }

    /** Number of patches in a cluster */
    public int getNumberOfPatches() {
        return tableRef.getNumberOfPatches(number);
    }

    public void setNumberOfPatches(int value) {
        tableRef.setNumberOfPatches(number, value);
    }

    /** Rang nr of regular sub-element in parent */
    public int getChildNumber() {
        return tableRef.getChildNumber(number);
    }

    public void setChildNumber(int value) {
        tableRef.setChildNumber(number, value);
    }

    /** Number of coefficients to represent radiance */
    public byte getBasisSize() {
        return tableRef.getBasisSize(number);
    }

    public void setBasisSize(byte value) {
        tableRef.setBasisSize(number, value);
    }

    /** Number of coefficients effectively used (<=basis_size) */
    public byte getBasisUsed() {
        return tableRef.getBasisUsed(number);
    }

    public void setBasisUsed(byte value) {
        tableRef.setBasisUsed(number, value);
    }

    // The links of the element, kept as rows of the link table of the state
    public int getNumberOfInteractions() {
        return linkListsRef.getSize(number);
    }

    /// ARENA (return): link of the `GalerkinLinkTable` of the state; its row is given back with
    /// `Interaction.release`.
    public Interaction getInteraction(int index) {
        return galerkinStateRef.getLinks().getLink(linkListsRef.get(number, index));
    }

    /** Appends the link to the list */
    /// BORROW: `linkRef`: valid during the call.
    public void addInteraction(Interaction linkRef) {
        linkListsRef.add(number, linkRef.getRow());
    }

    /** Replaces the link at the index */
    /// BORROW: `linkRef`: valid during the call.
    public void setInteraction(int index, Interaction linkRef) {
        linkListsRef.set(number, index, linkRef.getRow());
    }

    /** Removes the links from the index on */
    public void truncateInteractions(int size) {
        linkListsRef.truncate(number, size);
    }

    /// BORROW (return): attribute `galerkinStateRef`.
    public GalerkinState getGalerkinState() {
        return galerkinStateRef;
    }

    /** The face of a surface element in the face table of the state, -1 for a cluster */
    public int getFaceIndex() {
        return faceIndex;
    }

    /** The geometry of the face of a surface element (its row of the face table) */
    public PlanarFace getFace() {
        return galerkinStateRef.getFaces().getFace(faceIndex);
    }

    /** The node of a cluster element in the geometry table of the state, -1 for a surface element */
    public int getNode() {
        return node;
    }

    /** The bounding box of the node of a cluster element */
    public AxisAlignedBoundingBox getClusterBounds() {
        return galerkinStateRef.getGeometries().getBounds(node);
    }
}

