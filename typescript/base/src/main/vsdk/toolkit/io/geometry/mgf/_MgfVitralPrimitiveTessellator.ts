import { VSDK } from "../../../common/VSDK.js";
import { Vector2Dd } from "../../../mathCore/linealAlgebra/Vector2Dd.js";
import { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";
import { Cone } from "../../../environment/geometry/volume/Cone.js";
import { Prism } from "../../../environment/geometry/volume/Prism.js";
import { Sphere } from "../../../environment/geometry/volume/Sphere.js";
import { Torus } from "../../../environment/geometry/volume/Torus.js";
import { Tube } from "../../../environment/geometry/volume/Tube.js";
import type { PolyhedralBoundedSolid } from "../../../environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { MgfError } from "./MgfError.js";
import { MgfMaterialComponent } from "./MgfMaterialComponent.js";
import { _MgfBoundaryFaceEmitter } from "./_MgfBoundaryFaceEmitter.js";
import { _MgfEntity } from "./_MgfEntity.js";
import { _MgfEntityControl } from "./_MgfEntityControl.js";
import { _MgfMaterialEntitySupport } from "./_MgfMaterialEntitySupport.js";
import type { _MgfReaderState } from "./_MgfReaderState.js";
import { _MgfSurfaceNormalModel } from "./_MgfSurfaceNormalModel.js";
import { _MgfTessellationMath } from "./_MgfTessellationMath.js";
import { _MgfTokenValidator } from "./_MgfTokenValidator.js";
import type { _MgfVertexContext } from "./_MgfVertexContext.js";
import { _MgfVertexFaceEntitySupport } from "./_MgfVertexFaceEntitySupport.js";

/**
Handlers of the MGF surface primitives (`sph`, `cyl`, `cone`, `torus`,
`ring` and `prism`) that build each one as the matching VITRAL geometry
(`Sphere`, `Cone`, `Torus`, `Tube.createWasherLamina` and `Prism`),
export it to a `PolyhedralBoundedSolid` and turn its faces into MGF faces
(see `_MgfBoundaryFaceEmitter`).
The tessellation follows the classic MGF one: 4 * n divisions around each
circle and 2 * n along the meridians of the sphere, for n quarter circle
divisions, quadrilaterals with triangle fans at the poles and apexes, open
cones and cylinders, and the vertex normals of `_MgfSurfaceNormalModel`.
The local frame of each primitive is the one of the classic tessellation
(`_MgfTessellationMath.mgfMakeAxes` on the axis of the primitive), so the
vertices are at the same angles.
VITRAL primitives have positive sizes: an MGF primitive with negative radii
(whose surface faces inwards) is built with the absolute values and its
faces are turned inside out.

The primitives of an emitting material (lights) take the quarter circle
divisions of the lights, the others (reflectors) the ones of the
reflectors. A light tessellated with other divisions than the reflectors
keeps the power it has with those: its faces get a material of their own,
the current one with the emittance scaled by the area of the faces with the
reflectors' divisions over the area of its faces, named after it with
LIGHT_MATERIAL_SUFFIX. With equal divisions nothing changes.
*/
export class _MgfVitralPrimitiveTessellator {
    private static readonly LIGHT_MATERIAL_SUFFIX = " (tessellated light)";

    private constructor() {}

    /// BORROW: `stateRef`: valid during the call
    private static currentMaterialEmits(stateRef: _MgfReaderState): boolean {
        return stateRef.getMaterials().getCurrentMaterialContext()!.getMaterial().getDiffuseEmission().getValue() > 0.0;
    }

    /**
    Divisions of a circle of the primitive being read: those of the lights or
    of the reflectors, by its material
    */
    /// BORROW: `stateRef`: valid during the call
    private static circleDivisions(stateRef: _MgfReaderState): number {
        const configuration = stateRef.getConfiguration();
        const quarter = _MgfVitralPrimitiveTessellator.currentMaterialEmits(stateRef)
            ? configuration.getLightQuarterCircleDivs()
            : configuration.getReflectorQuarterCircleDivs();
        return 4 * Math.max(1, quarter);
    }

    /**
    Divisions of a circle of the tessellation whose area a light keeps: those
    of the reflectors when the primitive being read is a light with other
    divisions, otherwise 0 (nothing to keep)
    */
    /// BORROW: `stateRef`: valid during the call
    private static referenceDivisions(stateRef: _MgfReaderState): number {
        const reflectors = 4 * Math.max(1, stateRef.getConfiguration().getReflectorQuarterCircleDivs());
        if (
            !_MgfVitralPrimitiveTessellator.currentMaterialEmits(stateRef) ||
            _MgfVitralPrimitiveTessellator.circleDivisions(stateRef) === reflectors
        ) {
            return 0;
        }
        return reflectors;
    }

    /**
    Emits the faces of `solidRef`. A light with a `referenceRef` (the primitive with
    the reflectors' divisions) emits them with a material of its own, whose
    emittance keeps the power of the reference. The surface of the primitive is
    open and its material is taken now (the scene builder takes the selected
    material when the surface ends); afterwards the current material context is
    as written, marked as changed, so that the next surface defines it again
    */
    /// BORROW: `solidRef`, `referenceRef`, `stateRef`: valid during the call
    private static emitPrimitive(
        emitter: _MgfBoundaryFaceEmitter,
        solidRef: PolyhedralBoundedSolid,
        referenceRef: PolyhedralBoundedSolid | null,
        model: _MgfSurfaceNormalModel,
        stateRef: _MgfReaderState,
        epsilon: number,
    ): number {
        const area = referenceRef === null ? 0.0 : _MgfBoundaryFaceEmitter.emittedArea(solidRef, model, epsilon);
        if (area <= 0.0) {
            return emitter.emitSolid(solidRef, model, stateRef, epsilon);
        }
        const factor = _MgfBoundaryFaceEmitter.emittedArea(referenceRef!, model, epsilon) / area;

        /// BORROW: result of `_MgfMaterialRegistry.getCurrentMaterialContext`; valid in this function
        const contextRef = stateRef.getMaterials().getCurrentMaterialContext()!;
        const selection = stateRef.getMaterialSelection();
        const name = selection.getCurrentMaterialName();
        const emittance = contextRef.getMaterial().getDiffuseEmission();

        // Another name: a later lookup of the material by its name never finds
        // the scaled one
        contextRef
            .getMaterial()
            .setDiffuseEmission(
                new MgfMaterialComponent(emittance.getValue() * factor, emittance.getColor(), emittance.getRoughness()),
            );
        contextRef.markChanged();
        selection.setCurrentMaterialName(
            (name.length === 0 ? "unnamed" : name) + _MgfVitralPrimitiveTessellator.LIGHT_MATERIAL_SUFFIX,
        );
        _MgfMaterialEntitySupport.mgfGetCurrentMaterial(stateRef.getConfiguration().isSingleSided(), stateRef);
        const errorCode = emitter.emitSolid(solidRef, model, stateRef, epsilon);

        contextRef.getMaterial().setDiffuseEmission(emittance);
        contextRef.markChanged();
        selection.setCurrentMaterialName(name);
        return errorCode;
    }

    /**
    sph center radius
    */
    /// BORROW: `stateRef`: valid during the call
    public static handleSphere(argumentValues: ArrayList<string>, stateRef: _MgfReaderState): number {
        const argumentCount = argumentValues.size();
        if (argumentCount !== 3) {
            return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        /// BORROW: result of `_MgfVertexFaceEntitySupport.getNamedVertex`; valid in this function
        const centerRef = _MgfVertexFaceEntitySupport.getNamedVertex(argumentValues.get(1), stateRef);
        if (centerRef === null) {
            return MgfError.MGF_ERROR_UNDEFINED_REFERENCE;
        }
        if (!_MgfTokenValidator.isFloat(argumentValues.get(2))) {
            return MgfError.MGF_ERROR_ARGUMENT_TYPE;
        }
        const radius = _MgfTokenValidator.parseFloat(argumentValues.get(2));
        if (Math.abs(radius) <= VSDK.EPSILON) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }

        // As the classic tessellation, the axis of the sphere is +Z
        const w = new Vector3Dd(0.0, 0.0, 1.0);
        const axes = _MgfTessellationMath.mgfMakeAxes(w, VSDK.EPSILON);

        const n = _MgfVitralPrimitiveTessellator.circleDivisions(stateRef);
        const r = _MgfVitralPrimitiveTessellator.referenceDivisions(stateRef);
        const sphere = new Sphere(Math.abs(radius));
        /// OWN: released at the end of this function
        const solid = sphere.exportToPolyhedralBoundedSolid(n, Math.trunc(n / 2));
        /// OWN: released at the end of this function
        const reference = r > 0 ? sphere.exportToPolyhedralBoundedSolid(r, Math.trunc(r / 2)) : null;
        const emitter = new _MgfBoundaryFaceEmitter(centerRef.getPoint(), axes[0]!, axes[1]!, w, radius < 0.0);
        return _MgfVitralPrimitiveTessellator.emitPrimitive(
            emitter,
            solid,
            reference,
            _MgfSurfaceNormalModel.sphere(),
            stateRef,
            VSDK.EPSILON,
        );
    }

    /**
    cyl bottomCenter radius topCenter: a cone with equal radii
    */
    /// BORROW: `stateRef`: valid during the call
    public static handleCylinder(argumentValues: ArrayList<string>, stateRef: _MgfReaderState): number {
        const argumentCount = argumentValues.size();
        if (argumentCount !== 4) {
            return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        const coneArguments = new ArrayList<string>(5);
        coneArguments.add(_MgfEntity.name(_MgfEntity.CONE));
        coneArguments.add(argumentValues.get(1));
        coneArguments.add(argumentValues.get(2));
        coneArguments.add(argumentValues.get(3));
        coneArguments.add(argumentValues.get(2));
        return _MgfVitralPrimitiveTessellator.handleCone(coneArguments, stateRef);
    }

    /**
    cone center1 radius1 center2 radius2: the open lateral surface of a cone.
    Radii of opposite signs are illegal, one radius may be 0 (the apex) and
    negative radii turn the surface inwards
    */
    /// BORROW: `stateRef`: valid during the call
    public static handleCone(argumentValues: ArrayList<string>, stateRef: _MgfReaderState): number {
        const argumentCount = argumentValues.size();
        if (argumentCount !== 5) {
            return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        /// BORROW: result of `_MgfVertexFaceEntitySupport.getNamedVertex`; valid in this function
        const v1ContextRef = _MgfVertexFaceEntitySupport.getNamedVertex(argumentValues.get(1), stateRef);
        /// BORROW: result of `_MgfVertexFaceEntitySupport.getNamedVertex`; valid in this function
        const v2ContextRef = _MgfVertexFaceEntitySupport.getNamedVertex(argumentValues.get(3), stateRef);
        if (v1ContextRef === null || v2ContextRef === null) {
            return MgfError.MGF_ERROR_UNDEFINED_REFERENCE;
        }
        if (!_MgfTokenValidator.isFloat(argumentValues.get(2)) || !_MgfTokenValidator.isFloat(argumentValues.get(4))) {
            return MgfError.MGF_ERROR_ARGUMENT_TYPE;
        }
        let radius1 = _MgfTokenValidator.parseFloat(argumentValues.get(2));
        radius1 = _MgfTessellationMath.roundDeltaToZero(radius1, VSDK.EPSILON);
        let radius2 = _MgfTokenValidator.parseFloat(argumentValues.get(4));
        radius2 = _MgfTessellationMath.roundDeltaToZero(radius2, VSDK.EPSILON);
        if (radius1 === 0.0 && radius2 === 0.0) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        if (radius1 !== 0.0 && radius2 !== 0.0 && radius1 < 0.0 !== radius2 < 0.0) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        // The base of the VITRAL cone is the end with the non zero radius,
        // the classic tessellation took the end 2 when it could
        if (radius2 === 0.0) {
            return _MgfVitralPrimitiveTessellator.emitCone(
                v1ContextRef.getPoint(),
                radius1,
                v2ContextRef.getPoint(),
                radius2,
                stateRef,
                VSDK.EPSILON,
            );
        }
        return _MgfVitralPrimitiveTessellator.emitCone(
            v2ContextRef.getPoint(),
            radius2,
            v1ContextRef.getPoint(),
            radius1,
            stateRef,
            VSDK.EPSILON,
        );
    }

    /// BORROW: `stateRef`: valid during the call
    private static emitCone(
        bottomCenter: Vector3Dd,
        bottomRadius: number,
        topCenter: Vector3Dd,
        topRadius: number,
        stateRef: _MgfReaderState,
        epsilon: number,
    ): number {
        const w = [
            new Vector3Dd(
                topCenter.x() - bottomCenter.x(),
                topCenter.y() - bottomCenter.y(),
                topCenter.z() - bottomCenter.z(),
            ),
        ];
        const height = _MgfTessellationMath.normalizeAndGivePreviousNorm(w, epsilon);
        if (_MgfTessellationMath.doubleEqual(height, 0.0, epsilon)) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        const axes = _MgfTessellationMath.mgfMakeAxes(w[0]!, epsilon);
        const inwards = bottomRadius < 0.0;
        const bottom = Math.abs(bottomRadius);
        const top = Math.abs(topRadius);
        const r = _MgfVitralPrimitiveTessellator.referenceDivisions(stateRef);
        const cone = new Cone(bottom, top, height);
        /// OWN: released at the end of this function
        const solid = cone.exportToPolyhedralBoundedSolid(
            _MgfVitralPrimitiveTessellator.circleDivisions(stateRef),
            1,
            false,
        );
        /// OWN: released at the end of this function
        const reference = r > 0 ? cone.exportToPolyhedralBoundedSolid(r, 1, false) : null;
        const emitter = new _MgfBoundaryFaceEmitter(bottomCenter, axes[0]!, axes[1]!, w[0]!, inwards);
        return _MgfVitralPrimitiveTessellator.emitPrimitive(
            emitter,
            solid,
            reference,
            _MgfSurfaceNormalModel.coneLamina(bottom, top, height),
            stateRef,
            epsilon,
        );
    }

    /**
    torus center minorRadius maxRadius: the center vertex gives the axis as its
    normal. The distance from the axis goes from the first radius to the second
    one; both negative turn the surface inwards
    */
    /// BORROW: `stateRef`: valid during the call
    public static handleTorus(argumentValues: ArrayList<string>, stateRef: _MgfReaderState): number {
        const argumentCount = argumentValues.size();
        if (argumentCount !== 4) {
            return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        /// BORROW: result of `_MgfVertexFaceEntitySupport.getNamedVertex`; valid in this function
        const centerRef = _MgfVertexFaceEntitySupport.getNamedVertex(argumentValues.get(1), stateRef);
        if (centerRef === null) {
            return MgfError.MGF_ERROR_UNDEFINED_REFERENCE;
        }
        if (_MgfTessellationMath.isNull(centerRef.getNormal(), VSDK.EPSILON)) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        if (!_MgfTokenValidator.isFloat(argumentValues.get(2)) || !_MgfTokenValidator.isFloat(argumentValues.get(3))) {
            return MgfError.MGF_ERROR_ARGUMENT_TYPE;
        }
        let minRadius = _MgfTokenValidator.parseFloat(argumentValues.get(2));
        minRadius = _MgfTessellationMath.roundDeltaToZero(minRadius, VSDK.EPSILON);
        const maxRadius = _MgfTokenValidator.parseFloat(argumentValues.get(3));
        if (minRadius === 0.0 || (minRadius > 0.0 ? maxRadius - minRadius : minRadius - maxRadius) <= 0.0) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        const axes = _MgfTessellationMath.mgfMakeAxes(centerRef.getNormal(), VSDK.EPSILON);
        const majorRadius = Math.abs(0.5 * (minRadius + maxRadius));
        const tubeRadius = Math.abs(0.5 * (maxRadius - minRadius));
        const n = _MgfVitralPrimitiveTessellator.circleDivisions(stateRef);
        const r = _MgfVitralPrimitiveTessellator.referenceDivisions(stateRef);
        const torus = new Torus(majorRadius, tubeRadius);
        /// OWN: new solid; released at the end of this function
        const solid = torus.exportToPolyhedralBoundedSolid(n, n);
        /// OWN: new solid, or null without reference divisions; released at the end of this function
        const reference = r > 0 ? torus.exportToPolyhedralBoundedSolid(r, r) : null;
        const emitter = new _MgfBoundaryFaceEmitter(
            centerRef.getPoint(),
            axes[0]!,
            axes[1]!,
            centerRef.getNormal(),
            minRadius < 0.0,
        );
        return _MgfVitralPrimitiveTessellator.emitPrimitive(
            emitter,
            solid,
            reference,
            _MgfSurfaceNormalModel.torus(majorRadius),
            stateRef,
            VSDK.EPSILON,
        );
    }

    /**
    ring center innerRadius outerRadius: a planar disk (inner radius 0) or
    annulus facing the normal of the center vertex
    */
    /// BORROW: `stateRef`: valid during the call
    public static handleRing(argumentValues: ArrayList<string>, stateRef: _MgfReaderState): number {
        const argumentCount = argumentValues.size();
        if (argumentCount !== 4) {
            return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        /// BORROW: result of `_MgfVertexFaceEntitySupport.getNamedVertex`; valid in this function
        const centerRef = _MgfVertexFaceEntitySupport.getNamedVertex(argumentValues.get(1), stateRef);
        if (centerRef === null) {
            return MgfError.MGF_ERROR_UNDEFINED_REFERENCE;
        }
        if (_MgfTessellationMath.isNull(centerRef.getNormal(), VSDK.EPSILON)) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        if (!_MgfTokenValidator.isFloat(argumentValues.get(2)) || !_MgfTokenValidator.isFloat(argumentValues.get(3))) {
            return MgfError.MGF_ERROR_ARGUMENT_TYPE;
        }
        let minRadius = _MgfTokenValidator.parseFloat(argumentValues.get(2));
        minRadius = _MgfTessellationMath.roundDeltaToZero(minRadius, VSDK.EPSILON);
        const maxRadius = _MgfTokenValidator.parseFloat(argumentValues.get(3));
        if (minRadius < 0.0 || maxRadius <= minRadius) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        const axes = _MgfTessellationMath.mgfMakeAxes(centerRef.getNormal(), VSDK.EPSILON);
        const innerRadius = _MgfTessellationMath.doubleEqual(minRadius, 0.0, VSDK.EPSILON) ? 0.0 : minRadius;
        const r = _MgfVitralPrimitiveTessellator.referenceDivisions(stateRef);
        /// OWN: new solid; released at the end of this function
        const solid = Tube.createWasherLamina(
            innerRadius,
            maxRadius,
            0.0,
            _MgfVitralPrimitiveTessellator.circleDivisions(stateRef),
            true,
        );
        /// OWN: new solid, or null without reference divisions; released at the end of this function
        const reference = r > 0 ? Tube.createWasherLamina(innerRadius, maxRadius, 0.0, r, true) : null;
        const emitter = new _MgfBoundaryFaceEmitter(
            centerRef.getPoint(),
            axes[0]!,
            axes[1]!,
            centerRef.getNormal(),
            false,
        );
        return _MgfVitralPrimitiveTessellator.emitPrimitive(
            emitter,
            solid,
            reference,
            _MgfSurfaceNormalModel.flatLamina(),
            stateRef,
            VSDK.EPSILON,
        );
    }

    /**
    prism v1 v2 ... vn length: the polygon v1 .. vn (counterclockwise around its
    normal) extruded `length` units against its normal; a negative length
    extrudes it along the normal, with the surface facing inwards. The walls
    take the normals of the vertices of the polygon, if any of them has one
    */
    /// BORROW: `stateRef`: valid during the call
    public static handlePrism(argumentValues: ArrayList<string>, stateRef: _MgfReaderState): number {
        const argumentCount = argumentValues.size();
        const maximumVertices = _MgfBoundaryFaceEmitter.MAXIMUM_FACE_VERTICES;
        /// ARENA: elements are named vertices of the vertex registry, which owns them
        const polygonRef: _MgfVertexContext[] = [];
        if (argumentCount < 5 || argumentCount - 2 > maximumVertices) {
            return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        if (!_MgfTokenValidator.isFloat(argumentValues.get(argumentCount - 1))) {
            return MgfError.MGF_ERROR_ARGUMENT_TYPE;
        }
        const length = _MgfTokenValidator.parseFloat(argumentValues.get(argumentCount - 1));
        if (length <= VSDK.EPSILON && length >= -VSDK.EPSILON) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }

        // Normal of the polygon, as the classic tessellation
        const numberOfVertices = argumentCount - 2;
        let hasNormals = false;
        const normal = [new Vector3Dd(0.0, 0.0, 0.0)];
        let previous = new Vector3Dd(0.0, 0.0, 0.0);
        for (let i = 0; i < numberOfVertices; i++) {
            /// ARENA: result of `_MgfVertexFaceEntitySupport.getNamedVertex`; valid in this function
            const vertexRef = _MgfVertexFaceEntitySupport.getNamedVertex(argumentValues.get(i + 1), stateRef);
            if (vertexRef === null) {
                return MgfError.MGF_ERROR_UNDEFINED_REFERENCE;
            }
            polygonRef[i] = vertexRef;
            if (i === 0) {
                continue;
            }
            if (!_MgfTessellationMath.isNull(vertexRef.getNormal(), VSDK.EPSILON)) {
                hasNormals = true;
            }
            const current = vertexRef.getPoint().subtract(polygonRef[0]!.getPoint());
            normal[0] = normal[0]!.add(previous.crossProduct(current));
            previous = current;
        }
        if (_MgfTessellationMath.normalizeAndGivePreviousNorm(normal, VSDK.EPSILON) === 0.0) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }

        // Local frame: the polygon on z = 0, extruded along +Z
        const w = length > 0.0 ? normal[0]!.multiply(-1.0) : normal[0]!;
        const axes = _MgfTessellationMath.mgfMakeAxes(w, VSDK.EPSILON);
        const u = axes[0]!;
        const v = axes[1]!;
        const emitter = new _MgfBoundaryFaceEmitter(polygonRef[0]!.getPoint(), u, v, w, length < 0.0);

        const base = new ArrayList<Vector2Dd>();
        for (let i = 0; i < numberOfVertices; i++) {
            const d = polygonRef[i]!.getPoint().subtract(polygonRef[0]!.getPoint());
            base.add(new Vector2Dd(d.dotProduct(u), d.dotProduct(v)));
        }
        const prism = new Prism(base, Math.abs(length));
        if (!prism.hasValidParameters()) {
            _MgfEntityControl.doWarning("prism base is not a simple polygon", stateRef);
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        /// OWN: new solid; released at the end of this function
        const solid = prism.exportToPolyhedralBoundedSolid();

        const points: Vector3Dd[] = [];
        const normals: Vector3Dd[] = [];
        let errorCode = MgfError.MGF_OK;
        for (let f = 0; f < solid.getPolygonsList().size() && errorCode === MgfError.MGF_OK; f++) {
            const faceSize = _MgfBoundaryFaceEmitter.faceVertices(solid, f, points, maximumVertices);
            if (faceSize < 3) {
                errorCode = MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
                break;
            }
            const faceNormal = _MgfBoundaryFaceEmitter.polygonNormal(faceSize, points);
            const wall = Math.abs(faceNormal.z()) < 0.5 * faceNormal.length();
            let faceNormals: Vector3Dd[] | null = null;
            if (hasNormals && wall) {
                // Each wall vertex takes the normal of its polygon vertex
                for (let k = 0; k < faceSize; k++) {
                    let closest = 0;
                    let closestDistance = -1.0;
                    for (let i = 0; i < numberOfVertices; i++) {
                        const dx = points[k]!.x() - base.get(i).x();
                        const dy = points[k]!.y() - base.get(i).y();
                        const distance = dx * dx + dy * dy;
                        if (closestDistance < 0.0 || distance < closestDistance) {
                            closest = i;
                            closestDistance = distance;
                        }
                    }
                    // The classic tessellation kept them as given, also when
                    // the faces are reversed (and so their normals negated)
                    normals[k] =
                        length < 0.0
                            ? polygonRef[closest]!.getNormal().multiply(-1.0)
                            : polygonRef[closest]!.getNormal();
                }
                faceNormals = normals;
            }
            errorCode = emitter.emitFace(faceSize, points, faceNormals, stateRef);
        }
        return errorCode;
    }
}
