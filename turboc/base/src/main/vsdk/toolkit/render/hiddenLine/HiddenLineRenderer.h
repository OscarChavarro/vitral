#ifndef __HIDDEN_LINE_RENDERER__
#define __HIDDEN_LINE_RENDERER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/RenderingElement.h"
class Camera;
class Calligraphic2DBuffer;
class Calligraphic3DBuffer;
class SimpleBody;
class PolyhedralBoundedSolid;
class _PolyhedralBoundedSolidFace;

class HiddenLineQuerySolid {
private:
    /// BORROW: body of the scene of the caller; must outlive the rendering; never deleted here.
    SimpleBody* bodyRef;
    /// BORROW: geometry of the body or solid of the list `ownedSolids` of
    /// `HiddenLineRenderer::runAppelAlgorithm`; must outlive the rendering; never deleted here.
    PolyhedralBoundedSolid* solidRef;

public:
    HiddenLineQuerySolid()
        : bodyRef(0), solidRef(0)
    {
    }

    /// BORROW (return): attribute `bodyRef`; never deleted by the caller.
    SimpleBody *getBody() const { return bodyRef; }
    /// BORROW: `valueRef`: kept in attribute `bodyRef` (see its owner); never deleted here.
    void setBody(SimpleBody *valueRef) { bodyRef = valueRef; }
    /// BORROW (return): attribute `solidRef`; never deleted by the caller.
    PolyhedralBoundedSolid *getSolid() const { return solidRef; }
    /// BORROW: `valueRef`: kept in attribute `solidRef` (see its owner); never deleted here.
    void setSolid(PolyhedralBoundedSolid *valueRef) { solidRef = valueRef; }
};

class HiddenLineRenderer : public RenderingElement {
private:
    /// BORROW: `inCameraRef`, `outVisibleContourLineSetRef`, `outVisibleNonContourLineSetRef`,
    /// `outHiddenLineSetRef`, `inFreeLineSetsRef`, `outVisibleFreeLineSetsRef`,
    /// `outHiddenFreeLineSetsRef`: valid during the call; never deleted here.
    static void runAppelAlgorithm(
        ArrayList<SimpleBody*>& inSimpleBodyArray,
        const Camera* inCameraRef,
        Calligraphic2DBuffer* outVisibleContourLineSetRef,
        Calligraphic2DBuffer* outVisibleNonContourLineSetRef,
        Calligraphic2DBuffer* outHiddenLineSetRef,
        ArrayList<Calligraphic3DBuffer*>* inFreeLineSetsRef,
        ArrayList<Calligraphic2DBuffer*>* outVisibleFreeLineSetsRef,
        ArrayList<Calligraphic2DBuffer*>* outHiddenFreeLineSetsRef);

public:
    /// BORROW: `faceRef`, `cameraRef`: valid during the call; never deleted here.
    static int isFaceVisibleFromCamera(
        _PolyhedralBoundedSolidFace* faceRef,
        const Camera* cameraRef);

    /// BORROW: `inCameraRef`, `outVisibleContourLineSetRef`, `outVisibleNonContourLineSetRef`,
    /// `outHiddenLineSetRef`: valid during the call; never deleted here.
    static void executeAppelAlgorithm(
        ArrayList<SimpleBody*>& inSimpleBodyArray,
        const Camera* inCameraRef,
        Calligraphic2DBuffer* outVisibleContourLineSetRef,
        Calligraphic2DBuffer* outVisibleNonContourLineSetRef,
        Calligraphic2DBuffer* outHiddenLineSetRef);

    /**
    As `executeAppelAlgorithm`, also presenting sets of free lines: lines
    that are not edges of the solids (i.e. curves, or a reference grid), given
    in world coordinates, which are hidden by the solids but do not hide
    anything. The visible and hidden parts of the lines of
    `inFreeLineSets[i]` are reported in `outVisibleFreeLineSets[i]` and
    `outHiddenFreeLineSets[i]`, so each set can be drawn with its own
    style.
    */
    /// BORROW: `inCameraRef`, `outVisibleContourLineSetRef`, `outVisibleNonContourLineSetRef`,
    /// `outHiddenLineSetRef`: valid during the call; never deleted here.
    static void executeAppelAlgorithm(
        ArrayList<SimpleBody*>& inSimpleBodyArray,
        const Camera* inCameraRef,
        Calligraphic2DBuffer* outVisibleContourLineSetRef,
        Calligraphic2DBuffer* outVisibleNonContourLineSetRef,
        Calligraphic2DBuffer* outHiddenLineSetRef,
        ArrayList<Calligraphic3DBuffer*>& inFreeLineSets,
        ArrayList<Calligraphic2DBuffer*>& outVisibleFreeLineSets,
        ArrayList<Calligraphic2DBuffer*>& outHiddenFreeLineSets);
};

#endif
