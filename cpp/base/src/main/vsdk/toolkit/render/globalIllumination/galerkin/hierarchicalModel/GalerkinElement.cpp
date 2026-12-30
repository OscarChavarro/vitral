#include "java/lang/Double.h"
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/ColorRgbMath.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/QuadrilateralCubatureRule.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/TriangleCubatureRule.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinBasis.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement.h"

int GalerkinElement::numberOfElements = 0;
int GalerkinElement::numberOfClusters = 0;

/**
Orientation and position of regular sub-elements is fully determined by the following transformations.
A uniform mapping of parameter domain to the elements is supposed (in other words use uniformPoint() to map
(u,v) coordinates on the toplevel element to a 3D point on the patch). The sub-elements
have equal area. No explicit Jacobian stuff needed to compute integrals etc.
*/

/**
Up-transforms for regular quadrilateral sub-elements:

  (v)

   1 +---------+---------+
     |         |         |
     |         |         |
     | 3       | 4       |
 0.5 +---------+---------+
     |         |         |
     |         |         |
     | 1       | 2       |
   0 +---------+---------+
     0        0.5        1   (u)
*/
const Matrix2x2 GalerkinElement::quadToParentTransformMatrix[4] = {
    // 1: South-west [0, 0.5] x [0, 0.5]
    Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.0, 0.0),

    // 2: South-east [0.5, 1] x [0, 0.5]
    Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.5, 0.0),

    // 3: North-west [0, 0.5] x [0.5, 1]
    Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.0, 0.5),

    // 4: North-east [0.5, 1] x [0.5, 1]
    Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.5, 0.5)
};

/**
Up-transforms for regular triangular sub-elements:

 (v)

  1 +
    | \
    |   \
    |     \
    | 3     \
0.5 +---------+
    | \     4 | \
    |   \     |   \
    |     \   |     \
    | 1     \ | 2     \
  0 +---------+---------+
    0        0.5        1  (u)
*/
const Matrix2x2 GalerkinElement::triangleToParentTransformMatrix[4] = {
    // 1: Left [0, 0], [0.5, 0], [0, 0.5]
    Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.0, 0.0),

    // 2: Right [0.5, 0], [1, 0], [0.5, 0.5]
    Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.5, 0.0),

    // 3: Top [0, 0.5], [0.5, 0.5], [0, 1]
    Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.0, 0.5),

    // 4: Middle [0.5, 0.5], [0, 0.5], [0.5, 0]
    Matrix2x2(-0.5, 0.0, 0.0, -0.5, 0.5, 0.5)
};

/**
Private inner constructor, Use either galerkinElementCreateTopLevel() or CreateRegularSubElement().
The row (number) is reserved in the element table of the state by the caller
*/
GalerkinElement::GalerkinElement(GalerkinState *inGalerkinStateRef, int inNumber):
    faceIndex(-1),
    node(-1),
    galerkinStateRef(inGalerkinStateRef),
    tableRef(inGalerkinStateRef->getElements()),
    number(inNumber),
    linkListsRef(inGalerkinStateRef->getLinkLists()),
    id(0),
    parentRef(nullptr),
    regularSubElements(nullptr),
    irregularSubElements(nullptr),
    transformToParentRef(nullptr)
{

    linkListsRef->prepare(number);
    tableRef->attach(number, this);

    setId(numberOfElements + 1); // Let the IDs start from 1, not 0
    setPotential(0.0);
    setReceivedPotential(0.0);
    setUnShotPotential(0.0);
    setDirectPotential(0.0);
    setParent(nullptr);
    setRegularSubElements(nullptr);
    setIrregularSubElements(nullptr); // New list
    setTransformToParent(nullptr);
    setArea(0.0);
    setChildNumber(GalerkinElementRenderMode::NOT_A_REGULAR_SUB_ELEMENT);
    setBasisSize(0);
    setBasisUsed(0);
    setNumberOfPatches(1); // Correct for surface elements, it will be computed later for clusters
    setMinimumArea(java::Double::MAX_VALUE);
    setBlockerSize(0.0); // Correct eq. blocker size will be computer later on

    numberOfElements++;
}

/**
Creates the toplevel element for the face
*/
GalerkinElement *
GalerkinElement::createTopLevel(GalerkinState *inGalerkinStateRef, const int inFaceIndex) {
    /// OWN: returned to the caller.
    GalerkinElement *element = new GalerkinElement(inGalerkinStateRef, inGalerkinStateRef->prepareElements()->reserve(1));
    element->initTopLevel(inFaceIndex);
    return element;
}

void
GalerkinElement::initTopLevel(const int inFaceIndex) {
    faceIndex = inFaceIndex;
    /// BORROW: result of `GalerkinState::getFaces`; valid in this function; never deleted here.
    const GalerkinFaceTable *facesRef = galerkinStateRef->getFaces();
    setArea(facesRef->getFace(faceIndex).getArea());
    setMinimumArea(getArea());
    setBlockerSize(2.0 * static_cast<double>(java::Math::sqrt(getArea() / M_PI)));
    setDirectPotential(0.0); // Every face starts without direct potential (GalerkinDirectPotentials)

    setRd(facesRef->getRd(faceIndex));
    if ( facesRef->isLightSource(faceIndex) ) {
        setFlags(getFlags() | (GalerkinElementFlags::IS_LIGHT_SOURCE_MASK));
        setEd(facesRef->getEd(faceIndex));
        setEd(getEd().scaleInverse(M_PI));
    }

    reAllocCoefficients();
}

/**
Creates a cluster element for the given node
The average projected area still needs to be determined
*/
GalerkinElement *
GalerkinElement::createCluster(GalerkinState *inGalerkinStateRef, const int inNode) {
    /// OWN: returned to the caller.
    GalerkinElement *element = new GalerkinElement(inGalerkinStateRef, inGalerkinStateRef->prepareElements()->reserve(1));
    element->initCluster(inNode);
    return element;
}

void
GalerkinElement::initCluster(const int inNode) {
    node = inNode;
    setArea(0.0); // Needs to be computed after the whole cluster hierarchy has been constructed
    setFlags(getFlags() | (GalerkinElementFlags::IS_CLUSTER_MASK));
    reAllocCoefficients();

    setRd(ColorRgb(1.0, 1.0, 1.0));

    // Whether the cluster contains light sources or not is also determined after the hierarchy is constructed
    numberOfClusters++;
}

GalerkinElement::~GalerkinElement() {
    for ( int i = 0; i < getNumberOfInteractions(); i++ ) {
        Interaction::release(getInteraction(i));
    }
    linkListsRef->release(number);

    if ( getRegularSubElements() != nullptr ) {
        for ( int i = 0; i < 4; i++) {
            delete getRegularSubElements()[i];
        }
        delete[] getRegularSubElements();
    }
    delete irregularSubElements;

    const bool cluster = isCluster();
    tableRef->release(number);
    numberOfElements--;
    if ( cluster ) {
        numberOfClusters--;
    }
}

void
GalerkinElement::setParent(GalerkinElement *valueRef) {
    parentRef = valueRef;
    tableRef->setParent(number, valueRef == nullptr ? -1 : valueRef->getNumber());
}

void
GalerkinElement::setRegularSubElements(GalerkinElement **value) {
    regularSubElements = value;
    tableRef->setFirstRegularChild(number, value == nullptr ? -1 : value[0]->getNumber());
}

/**
Computes the transform relating a surface element to the top-level element of
its face by concatenating the up-transforms of the element and of all its
parent elements. A top-level element needs no transform: nullptr is returned
and nothing is written in transform. Otherwise the composed transform is
written in transform, which is returned
*/
Matrix2x2 *
GalerkinElement::topTransform(Matrix2x2 *transformRef) const {
    if ( transformToParentRef == nullptr ) {
        return nullptr;
    }
    /// BORROW: `parentRef`, this object; valid in this function; never deleted here.
    const GalerkinElement *windowRef = this;
    *transformRef = *windowRef->transformToParentRef;
    do {
        windowRef = windowRef->parentRef;
        if ( windowRef != nullptr && windowRef->transformToParentRef != nullptr ) {
            *transformRef = windowRef->transformToParentRef->multiply(*transformRef);
        }
    } while ( windowRef != nullptr && windowRef->transformToParentRef != nullptr );
    return transformRef;
}

/**
Returns the total number of elements in use
*/
int
GalerkinElement::getNumberOfElements() {
    return numberOfElements;
}

int
GalerkinElement::getNumberOfClusters() {
    return numberOfClusters;
}

int
GalerkinElement::getNumberOfSurfaceElements() {
    return numberOfElements - numberOfClusters;
}

GalerkinElement *
GalerkinElement::fromFaceIndex(const GalerkinState *galerkinStateRef, const int faceIndex) {
    /// BORROW: result of `GalerkinState::topLevelElementOrNull`; valid in this function; never
    /// deleted here.
    GalerkinElement *elementRef = galerkinStateRef->topLevelElementOrNull(faceIndex);
    if ( elementRef == nullptr ) {
        java::System::err.printf("Fatal: Trying to access as GalerkinElement on a face without element\n");
        java::System::exit(1);
    }
    return elementRef;
}

/**
Re-sizes the coefficients that represent radiance, received radiance and
un-shot radiance on the element. They live in the element table, with room
for the largest basis of the basis type: the coefficients of the previous size
are kept, the new ones are cleared
*/
void
GalerkinElement::reAllocCoefficients() {
    char localBasisSize = 0;

    if ( isCluster() ) {
        // We always use a constant basis on cluster elements
        localBasisSize = 1;
    } else {
        switch ( galerkinStateRef->getBasisType() ) {
            case GalerkinBasisType::GALERKIN_CONSTANT:
                localBasisSize = 1;
                break;
            case GalerkinBasisType::GALERKIN_LINEAR:
                localBasisSize = 3;
                break;
            case GalerkinBasisType::GALERKIN_QUADRATIC:
                localBasisSize = 6;
                break;
            case GalerkinBasisType::GALERKIN_CUBIC:
                localBasisSize = 10;
                break;
            default:
                Logger::reportMessage("GalerkinElement", Logger::FATAL_ERROR, "galerkinElementReAllocCoefficients", java::String::format("Invalid basis type %d", galerkinStateRef->getBasisType()));
        }
    }
    if ( localBasisSize > tableRef->getCoefficientsPerElement() ) {
        Logger::reportMessage("GalerkinElement", Logger::FATAL_ERROR, "reAllocCoefficients", "More radiance coefficients than the element table holds");
    }

    const char keptBasisSize = java::Math::min(getBasisSize(), localBasisSize);

    /// BORROW: result of `GalerkinElement::getRadiance`; valid in this function; never deleted
    /// here.
    ColorRgb *radianceRef = getRadiance();
    ColorRgbMath::arrayClear(radianceRef + keptBasisSize, localBasisSize - keptBasisSize);

    /// BORROW: result of `GalerkinElement::getReceivedRadiance`; valid in this function; never
    /// deleted here.
    ColorRgb *receivedRadianceRef = getReceivedRadiance();
    ColorRgbMath::arrayClear(receivedRadianceRef + keptBasisSize, localBasisSize - keptBasisSize);

    if ( galerkinStateRef->getGalerkinIterationMethod() == GalerkinIterationMethod::SOUTH_WELL ) {
        if ( isCluster() ) {
            // A new cleared array, as the previous one was replaced by a cleared one
            tableRef->setHasUnShotRadiance(number, false);
            tableRef->setHasUnShotRadiance(number, true);
        } else if ( getUnShotRadiance() != nullptr ) {
            ColorRgbMath::arrayClear(getUnShotRadiance() + keptBasisSize, localBasisSize - keptBasisSize);
        } else {
            tableRef->setHasUnShotRadiance(number, true);
            // While a top-level element is being constructed it is not in the
            // scene's element table yet, and it is its face's top-level element
            // (a patch without material has a black Ed)
            /// BORROW: result of `GalerkinState::topLevelElement`, this object; valid in this
            /// function; never deleted here.
            const GalerkinElement *topLevelElementRef = getParent() == nullptr ? this : galerkinStateRef->topLevelElement(faceIndex);
            getUnShotRadiance()[0] = topLevelElementRef->getEd();
        }
    } else {
        tableRef->setHasUnShotRadiance(number, false);
    }

    setBasisSize(localBasisSize);
    if ( getBasisUsed() > getBasisSize() ) {
        setBasisUsed(getBasisSize());
    }
}

/**
Regularly subdivides the given element. A pointer to an array of 4 pointers to sub-elements is returned.

Only applicable to surface elements.
*/
void
GalerkinElement::regularSubDivide(double epsilon) {
    if ( isCluster() ) {
        Logger::reportMessage("GalerkinElement", Logger::FATAL_ERROR, "galerkinElementRegularSubDivide", "Cannot regularly subdivide cluster elements");
    }

    if ( getRegularSubElements() != nullptr ) {
        return;
    }

    /// OWN: handed to `regularSubElements`.
    GalerkinElement **new4ChildrenSet = new GalerkinElement *[4];
    // The four children have consecutive numbers
    const int firstChildNumber = tableRef->reserve(4);

    for ( int i = 0; i < 4; i++ ) {
        /// OWN: new element; ownership passes to `regularSubElements` of this element.
        GalerkinElement *child = new GalerkinElement(galerkinStateRef, firstChildNumber + i);
        child->faceIndex = faceIndex;
        child->setParent(this);
        child->setTransformToParent(
            getFace().getNumberOfVertices() == 3 ?
            &triangleToParentTransformMatrix[i] :
            &quadToParentTransformMatrix[i]);
        child->setArea(0.25 * getArea());  // Uniform mapping is always used
        child->setBlockerSize(2.0 * static_cast<double>(java::Math::sqrt(child->getArea() / M_PI)));
        child->setChildNumber(static_cast<GalerkinElementRenderMode>(i));
        child->reAllocCoefficients();

        GalerkinBasis::push(this, getRadiance(), child, child->getRadiance(), epsilon);

        child->setPotential(getPotential());
        child->setDirectPotential(getDirectPotential());

        if ( galerkinStateRef->getGalerkinIterationMethod() == SOUTH_WELL ) {
            GalerkinBasis::push(this, getUnShotRadiance(), child, child->getUnShotRadiance(), epsilon);
            child->setUnShotPotential(getUnShotPotential());
        }

        child->setFlags(child->getFlags() | ((getFlags() & GalerkinElementFlags::IS_LIGHT_SOURCE_MASK)));

        child->setRd(getRd());
        child->setEd(getEd());

        new4ChildrenSet[i] = child;
    }

    setRegularSubElements(new4ChildrenSet);
}

/**
Determines the regular sub-element at point (u,v) of the given element.
Returns the element itself if there are no regular sub-elements.
The point is transformed to the corresponding point on the sub-element
*/
GalerkinElement *
GalerkinElement::regularSubElementAtPoint(double *uRef, double *vRef) {
    if ( isCluster() || !getRegularSubElements() ) {
        return this;
    }

    // Have a look at the drawings above to understand what is done exactly
    /// BORROW: element of `getRegularSubElements`; valid in this function; never deleted here.
    GalerkinElement *childElementRef = nullptr;
    double _u = *uRef;
    double _v = *vRef;
    switch ( getFace().getNumberOfVertices() ) {
        case 3:
            if ( _u + _v <= 0.5 ) {
                childElementRef = getRegularSubElements()[0];
                *uRef = _u * 2.0;
                *vRef = _v * 2.0;
            } else if ( _u > 0.5 ) {
                childElementRef = getRegularSubElements()[1];
                *uRef = (_u - 0.5) * 2.0;
                *vRef = _v * 2.0;
            } else if ( _v > 0.5 ) {
                childElementRef = getRegularSubElements()[2];
                *uRef = _u * 2.0;
                *vRef = (_v - 0.5) * 2.0;
            } else {
                childElementRef = getRegularSubElements()[3];
                *uRef = (0.5 - _u) * 2.0;
                *vRef = (0.5 - _v) * 2.0;
            }
            break;
        case 4:
            if ( _v <= 0.5 ) {
                if ( _u < 0.5 ) {
                    childElementRef = getRegularSubElements()[0];
                    *uRef = _u * 2.0;
                } else {
                    childElementRef = getRegularSubElements()[1];
                    *uRef = (_u - 0.5) * 2.0;
                }
                *vRef = _v * 2.0;
            } else {
                if ( _u < 0.5 ) {
                    childElementRef = getRegularSubElements()[2];
                    *uRef = _u * 2.0;
                } else {
                    childElementRef = getRegularSubElements()[3];
                    *uRef = (_u - 0.5) * 2.0;
                }
                *vRef = (_v - 0.5) * 2.0;
            }
            break;
        default:
            Logger::reportMessage("GalerkinElement", Logger::FATAL_ERROR, "galerkinElementRegularSubElementAtPoint", "Can handle only triangular or quadrilateral elements");
    }

    return dynamic_cast<GalerkinElement *>(childElementRef);
}

/**
Returns the leaf regular sub-element of 'element' at the point (u,v) (uniform
coordinates!). (u,v) is transformed to the coordinates of the corresponding
point on the leaf element. 'element' is a surface element, not a cluster
*/
GalerkinElement *
GalerkinElement::regularLeafAtPoint(double *uRef, double *vRef) {
    // Find leaf element of 'element' at (u, v)
    /// BORROW: result of `GalerkinElement::regularSubElementAtPoint`, this object; valid in this
    /// function; never deleted here.
    GalerkinElement *leafRef = this;
    while ( leafRef->getRegularSubElements() ) {
        leafRef = leafRef->regularSubElementAtPoint(uRef, vRef);
    }
    return leafRef;
}

/**
Computes the vertices of a surface element (3 or 4 vertices) or
cluster element (8 vertices). The number of vertices is returned
*/
int
GalerkinElement::vertices(Vector3Dd *pRef) const {
    if ( isCluster() ) {
        AxisAlignedBoundingBox boundingBox = AxisAlignedBoundingBox::empty();
        bounds(&boundingBox);

        boundingBox.corners(pRef);

        return 8;
    } else {
        const PlanarFace &face = getFace();
        Matrix2x2 topTrans{};
        Vector2Dd uv;

        if ( getTransformToParent() != nullptr ) {
            topTransform(&topTrans);
        }

        uv = Vector2Dd(0.0, 0.0);
        if ( getTransformToParent() != nullptr ) {
            uv = topTrans.transformPoint(uv);
        }
        pRef[0] = face.uniformPointAt(uv.x(), uv.y());

        uv = Vector2Dd(1.0, 0.0);
        if ( getTransformToParent() != nullptr ) {
            uv = topTrans.transformPoint(uv);
        }
        pRef[1] = face.uniformPointAt(uv.x(), uv.y());

        if ( face.getNumberOfVertices() == 4 ) {
            uv = Vector2Dd(1.0, 1.0);
            if ( getTransformToParent() != nullptr ) {
                uv = topTrans.transformPoint(uv);
            }
            pRef[2] = face.uniformPointAt(uv.x(), uv.y());

            uv = Vector2Dd(0.0, 1.0);
            if ( getTransformToParent() != nullptr ) {
                uv = topTrans.transformPoint(uv);
            }
            pRef[3] = face.uniformPointAt(uv.x(), uv.y());
        } else {
            uv = Vector2Dd(0.0, 1.0);
            if ( getTransformToParent() != nullptr ) {
                uv = topTrans.transformPoint(uv);
            }
            pRef[2] = face.uniformPointAt(uv.x(), uv.y());
            pRef[3] = Vector3Dd(0.0, 0.0, 0.0);
        }

        return face.getNumberOfVertices();
    }
}

/**
Evaluates the radiance of a surface element at its vertices, in the order of
vertices(), adding the ambient term when the state uses ambient radiance.
Returns the number of vertices: 3 or 4
*/
int
GalerkinElement::vertexRadiances(ColorRgb *radiancesRef) const {
    const int numberOfVertices = getFace().getNumberOfVertices();

    if ( numberOfVertices == 3 ) {
        radiancesRef[0] = GalerkinBasis::radianceAtPoint(this, getRadiance(), 0.0, 0.0);
        radiancesRef[1] = GalerkinBasis::radianceAtPoint(this, getRadiance(), 1.0, 0.0);
        radiancesRef[2] = GalerkinBasis::radianceAtPoint(this, getRadiance(), 0.0, 1.0);
    } else {
        radiancesRef[0] = GalerkinBasis::radianceAtPoint(this, getRadiance(), 0.0, 0.0);
        radiancesRef[1] = GalerkinBasis::radianceAtPoint(this, getRadiance(), 1.0, 0.0);
        radiancesRef[2] = GalerkinBasis::radianceAtPoint(this, getRadiance(), 1.0, 1.0);
        radiancesRef[3] = GalerkinBasis::radianceAtPoint(this, getRadiance(), 0.0, 1.0);
    }

    if ( galerkinStateRef->getUseAmbientRadiance() ) {
        const ColorRgb &reflectivity = galerkinStateRef->getFaces()->getRd(faceIndex);
        const ColorRgb &ambientRadiance = galerkinStateRef->getAmbientRadiance();
        const ColorRgb ambient(reflectivity.getR() * ambientRadiance.getR(),
                               reflectivity.getG() * ambientRadiance.getG(),
                               reflectivity.getB() * ambientRadiance.getB());
        for ( int i = 0; i < numberOfVertices; i++ ) {
            radiancesRef[i] = radiancesRef[i].add(ambient);
        }
    }

    return numberOfVertices;
}

/**
Computes the midpoint of the element
*/
Vector3Dd
GalerkinElement::midPoint() const {
    if ( isCluster() ) {
        return getClusterBounds().centroid();
    } else {
        Vector3Dd p[8];
        int numberOfVertices = vertices(p);

        Vector3Dd c(0.0, 0.0, 0.0);

        for ( int i = 0; i < numberOfVertices; i++ ) {
            c = c.add(p[i]);
        }

        c = c.multiply(1.0 / static_cast<double>(numberOfVertices));
        return c;
    }
}

/**
Computes a bounding box for the element
*/
AxisAlignedBoundingBox *
GalerkinElement::bounds(AxisAlignedBoundingBox *boundingBoxRef) const {
    if ( isCluster() ) {
        *boundingBoxRef = getClusterBounds();
    } else {
        Vector3Dd p[4];

        const int numberOfVertices = vertices(p);

        for ( int i = 0; i < numberOfVertices; i++ ) {
            *boundingBoxRef = boundingBoxRef->expandedBy(p[i]);
        }
    }

    return boundingBoxRef;
}

/**
Computes a polygon description for shaft culling for the surface
element. Cannot be used for clusters
*/
void
GalerkinElement::initPolygon(ShaftPolygon *polygonRef) const {
    if ( isCluster() ) {
        Logger::reportMessage("GalerkinElement", Logger::FATAL_ERROR, "galerkinElementPolygon", "Cannot use this function for cluster elements");
    }

    const PlanarFace &face = getFace();
    polygonRef->setPlane(face.getNormal(), face.getPlaneConstant());
    Vector3Dd p[4];
    const int numberOfVertices = vertices(p);
    polygonRef->setVertices(p, numberOfVertices);
}

void
GalerkinElement::initializeBasis() {
    const QuadrilateralCubatureRule quadrilateralRule(CubatureDegree::DEGREE_8, CubatureFamily::NON_PRODUCT);
    const TriangleCubatureRule triangleRule(CubatureDegree::DEGREE_8, CubatureFamily::NON_PRODUCT);
    GalerkinBasis::computeRegularFilterCoefficients(
        GalerkinBasis::mutableBasisForVertexCount(4),
        quadToParentTransformMatrix,
        &quadrilateralRule);
    GalerkinBasis::computeRegularFilterCoefficients(
        GalerkinBasis::mutableBasisForVertexCount(3),
        triangleToParentTransformMatrix,
        &triangleRule);
}
