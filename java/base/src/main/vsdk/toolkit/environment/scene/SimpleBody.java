package vsdk.toolkit.environment.scene;

// Java
import java.io.Serial;

// Vitral
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Quaterniond;
import vsdk.toolkit.environment.geometry.RayQueryWorkspace;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
import vsdk.toolkit.media.image.Image;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.image.NormalMap;
import vsdk.toolkit.media.image.NormalMapTexture;
import vsdk.toolkit.environment.material.Material;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.geometricProcessing.SurfaceRayIntersection;
import vsdk.toolkit.environment.geometry.volume.Sphere;

/**
The VITRAL scene body: a `SceneSolid` whose placement is edited either as
position, rotation and scale or as an arbitrary affine map, with VITRAL
appearance (material, texture, normal map) and first hit fast paths for
identity and translation-only placements.
*/
public class SimpleBody extends SceneSolid {
    @Serial private static final long serialVersionUID = 20060502L;

    private AffinePlacement affinePlacement;
    private boolean explicitAffinePlacement;
    private Vector3Dd position;
    private Vector3Dd scale;
    private Matrix4x4d rotation;
    private Matrix4x4d rotationInverse;
    private Quaterniond rotationQuaternion;
    private Quaterniond rotationInverseQuaternion;
    private Vector3Dd inverseScale;
    private boolean hasInvertibleScale;
    private boolean hasIdentityRotation;
    private boolean hasUnitScale;
    private boolean hasZeroTranslation;
    private boolean hasTranslationOnlyTransform;
    private boolean hasIdentityTransform;

    /// BORROW: material in use, or null: held by this body when it was given to `setMaterial`, or
    /// by the caller of `setMaterialReference`.
    private SimpleMaterial materialRef;
    /// BORROW: texture in use, or null: held by this body when it was given to `setTexture`, or by
    /// the caller of `setTextureReference`.
    private Image textureRef;
    /// BORROW: normal map in use, or null: held by this body when it was given to `setNormalMap`,
    /// or by the caller of `setNormalMapReference`.
    private NormalMap normalMapRef;
    /// OWN: part of this object; released with it, or in `SimpleBody.setNormalMap`,
    /// `SimpleBody.setNormalMapReference`.
    private RGBImageUncompressed normalMapRgb;

    private enum QueryPlacementStatus { Valid, Invalid, Indeterminate }

    public SimpleBody()
    {
        super();
        affinePlacement = new AffinePlacement();
        explicitAffinePlacement = false;
        position = new Vector3Dd(0, 0, 0);
        scale = new Vector3Dd(1, 1, 1);
        rotation = new Matrix4x4d();
        rotationInverse = new Matrix4x4d();
        rotationQuaternion = rotation.exportToQuaternion();
        rotationInverseQuaternion = rotationInverse.exportToQuaternion();
        inverseScale = new Vector3Dd(1, 1, 1);
        hasInvertibleScale = true;
        hasIdentityRotation = true;
        hasUnitScale = true;
        hasZeroTranslation = true;
        hasTranslationOnlyTransform = true;
        hasIdentityTransform = true;
        // Java keeps its historic default material; cpp starts with none.
        materialRef = new SimpleMaterial();
        textureRef = null;
        normalMapRef = null;
        normalMapRgb = null;
    }

    /// Only plain SimpleBody instances; subclasses opt in themselves
    @Override
    protected boolean denotesPlacedGeometry() { return getClass() == SimpleBody.class; }

    public boolean supportsDecomposedPlacement() { return !explicitAffinePlacement; }

    private static boolean isIdentityRotation(Matrix4x4d matrix)
    {
        return
            Math.abs(matrix.get(0, 0) - 1.0) <= VSDK.EPSILON &&
            Math.abs(matrix.get(0, 1)) <= VSDK.EPSILON &&
            Math.abs(matrix.get(0, 2)) <= VSDK.EPSILON &&
            Math.abs(matrix.get(1, 0)) <= VSDK.EPSILON &&
            Math.abs(matrix.get(1, 1) - 1.0) <= VSDK.EPSILON &&
            Math.abs(matrix.get(1, 2)) <= VSDK.EPSILON &&
            Math.abs(matrix.get(2, 0)) <= VSDK.EPSILON &&
            Math.abs(matrix.get(2, 1)) <= VSDK.EPSILON &&
            Math.abs(matrix.get(2, 2) - 1.0) <= VSDK.EPSILON;
    }

    private void updateTransformFlags()
    {
        hasIdentityRotation = isIdentityRotation(rotation);
        hasUnitScale =
            Math.abs(scale.x() - 1.0) <= VSDK.EPSILON &&
            Math.abs(scale.y() - 1.0) <= VSDK.EPSILON &&
            Math.abs(scale.z() - 1.0) <= VSDK.EPSILON;
        hasZeroTranslation =
            Math.abs(position.x()) <= VSDK.EPSILON &&
            Math.abs(position.y()) <= VSDK.EPSILON &&
            Math.abs(position.z()) <= VSDK.EPSILON;
        hasTranslationOnlyTransform = hasIdentityRotation && hasUnitScale;
        hasIdentityTransform = hasTranslationOnlyTransform && hasZeroTranslation;
    }

    private void updateDecomposedPlacement()
    {
        final Matrix4x4d forward = new Matrix4x4d().translation(position)
            .multiply(rotation.multiply(new Matrix4x4d().scale(scale)));
        final Matrix4x4d inverse = new Matrix4x4d().scale(inverseScale)
            .multiply(rotationInverse).multiply(new Matrix4x4d().translation(position.multiply(-1)));
        affinePlacement.assign(forward, inverse);
    }

    public Matrix4x4d getRotation()
    {
        if (explicitAffinePlacement) throw new IllegalStateException("Rotation is not defined for an arbitrary affine placement");
        return rotation;
    }

    public void setRotation(Matrix4x4d r)
    {
        if (explicitAffinePlacement) throw new IllegalStateException("Cannot decompose an arbitrary affine placement");
        Matrix4x4d sanitized = r.withoutTranslation();
        rotationQuaternion = sanitized.exportToQuaternion().normalized();
        rotation = sanitized;
        rotationInverseQuaternion = rotationQuaternion.conjugated();
        rotationInverse = new Matrix4x4d().importFromQuaternion(rotationInverseQuaternion);
        updateTransformFlags();
        updateDecomposedPlacement();
        markModified();
    }

    public Matrix4x4d getRotationInverse()
    {
        if (explicitAffinePlacement) throw new IllegalStateException("Rotation is not defined for an arbitrary affine placement");
        return rotationInverse;
    }

    public void setRotationInverse(Matrix4x4d ri)
    {
        if (explicitAffinePlacement) throw new IllegalStateException("Cannot decompose an arbitrary affine placement");
        Matrix4x4d sanitized = ri.withoutTranslation();
        rotationInverseQuaternion = sanitized.exportToQuaternion().normalized();
        rotationInverse = sanitized;
        rotationQuaternion = rotationInverseQuaternion.conjugated();
        rotation = new Matrix4x4d().importFromQuaternion(rotationQuaternion);
        updateTransformFlags();
        updateDecomposedPlacement();
        markModified();
    }

    /// BORROW (return): attribute `materialRef`.
    public SimpleMaterial getMaterial() { return materialRef; }

    /// BORROW (return): attribute `materialRef`.
    @Override
    public Material getSurfaceMaterial() { return materialRef; }

    /**
    The appearances of the surfaces of this body, numbered from 0: the
    material index of its hits (`RayHit.getMaterialIndex`) is one of these
    numbers. A plain body has one; a body made of parts, its own (0) and
    those of its parts.
    */
    public int getNumberOfAppearances() { return 1; }

    public SurfaceAppearance getAppearance(int index)
    {
        return new SurfaceAppearance(materialRef, textureRef, normalMapRef);
    }

    /**
    Sets the material, taking its ownership (it is deleted with this body or
    when replaced).
    @param m new material, or null
    */
    /// OWN: `m`: ownership passes to this body; released when it is replaced, or with it.
    public void setMaterial(SimpleMaterial m)
    {
        materialRef = m;
        markModified();
    }

    /**
    Sets a material shared with other owners: this body does not delete it. If
    it is the material that this body already owns, the body keeps its ownership.
    @param mRef shared material, or null
    */
    /// BORROW: `mRef`: material of another owner; must outlive this body or be replaced before.
    public void setMaterialReference(SimpleMaterial mRef)
    {
        materialRef = mRef;
        markModified();
    }

    /// BORROW (return): attribute `textureRef`.
    public Image getTexture() { return textureRef; }

    /**
    Sets the texture, taking its ownership (it is deleted with this body or
    when replaced).
    @param in new texture, or null
    */
    /// OWN: `in`: ownership passes to this body; released when it is replaced, or with it.
    public void setTexture(Image in)
    {
        textureRef = in;
        markModified();
    }

    /**
    Sets a texture shared with other owners, such as a scene resource
    (`SimpleScene.addImage`): this body does not delete it. If it is the
    texture that this body already owns, the body keeps its ownership.
    @param inRef shared texture, or null
    */
    /// BORROW: `inRef`: image of another owner, as `SimpleScene.addImage`; must outlive this body.
    public void setTextureReference(Image inRef)
    {
        textureRef = inRef;
        markModified();
    }

    /// BORROW (return): attribute `normalMapRef`.
    public NormalMap getNormalMap() { return normalMapRef; }

    /// BORROW (return): attribute `normalMapRgb`.
    public RGBImageUncompressed getNormalMapRgb() { return normalMapRgb; }

    /**
    Sets the normal map, taking its ownership.
    @param in new normal map, or null
    */
    /// OWN: `in`: ownership passes to this body; released when it is replaced, or with it.
    public void setNormalMap(NormalMap in)
    {
        normalMapRef = in;
        normalMapRgb = in != null ? new NormalMapTexture(in) : null;
        markModified();
    }

    /**
    Sets a normal map shared with other owners, such as a scene resource
    (`SimpleScene.addNormalMap`): this body does not delete it. If it is the
    normal map that this body already owns, the body keeps its ownership. The
    body keeps its own RGB encoding of the map.
    @param inRef shared normal map, or null
    */
    /// BORROW: `inRef`: normal map of another owner, as `SimpleScene.addNormalMap`; must outlive
    /// this body.
    public void setNormalMapReference(NormalMap inRef)
    {
        normalMapRef = inRef;
        normalMapRgb = inRef != null ? new NormalMapTexture(inRef) : null;
        markModified();
    }

    public Vector3Dd getPosition()
    {
        return explicitAffinePlacement ? affinePlacement.getForward().extractTranslation() : position;
    }

    public void setPosition(Vector3Dd p)
    {
        if (explicitAffinePlacement) {
            final Matrix4x4d forward = affinePlacement.getForward().withTranslation(p);
            final Vector3Dd inverseTranslation = affinePlacement.getInverse().withoutTranslation().multiply(p).multiply(-1);
            final Matrix4x4d inverse = affinePlacement.getInverse().withTranslation(inverseTranslation);
            AffinePlacement candidate = new AffinePlacement();
            if (candidate.assign(forward,inverse) != AffinePlacementStatus.Valid)
                throw new IllegalStateException("Invalid affine translation");
            affinePlacement = candidate;
            markModified();
            return;
        }
        position = p; updateTransformFlags(); updateDecomposedPlacement(); markModified();
    }

    public Vector3Dd getScale()
    {
        if (explicitAffinePlacement) throw new IllegalStateException("Scale is not defined for an arbitrary affine placement");
        return scale;
    }

    public Matrix4x4d getTransformationMatrix() { return affinePlacement.getForward(); }

    @Override
    public Matrix4x4d getAffinePlacement() { return affinePlacement.getForward(); }

    @Override
    public AffinePlacementStatus setAffinePlacement(Matrix4x4d forward, Matrix4x4d inverse)
    {
        AffinePlacement candidate = new AffinePlacement();
        final AffinePlacementStatus status = candidate.assign(forward,inverse);
        if (status != AffinePlacementStatus.Valid) return status;
        affinePlacement = candidate;
        explicitAffinePlacement = true;
        markModified();
        return status;
    }

    // Reset to identity and re-enable decomposed editing.
    @Override
    public void resetAffinePlacement()
    {
        explicitAffinePlacement = false;
        position = new Vector3Dd(); scale = new Vector3Dd(1,1,1); inverseScale = new Vector3Dd(1,1,1);
        rotation = Matrix4x4d.identityMatrix(); rotationInverse = rotation;
        rotationQuaternion = rotation.exportToQuaternion(); rotationInverseQuaternion = rotationQuaternion;
        hasInvertibleScale = true;
        updateTransformFlags(); updateDecomposedPlacement(); markModified();
    }

    public void setScale(Vector3Dd s)
    {
        if (explicitAffinePlacement) throw new IllegalStateException("Cannot decompose an arbitrary affine placement");
        scale = s;
        hasInvertibleScale =
            Math.abs(scale.x()) > VSDK.EPSILON &&
            Math.abs(scale.y()) > VSDK.EPSILON &&
            Math.abs(scale.z()) > VSDK.EPSILON;

        if ( hasInvertibleScale ) {
            inverseScale = new Vector3Dd(
                1.0 / scale.x(),
                1.0 / scale.y(),
                1.0 / scale.z());
        }
        else {
            inverseScale = new Vector3Dd();
        }
        updateTransformFlags();
        updateDecomposedPlacement();
        markModified();
    }

    /**
    Java-only helper (kept from the previous Java port, used by the hidden
    line renderer): object-space normal to unit world-space normal.
    */
    public Vector3Dd transformNormalToWorld(Vector3Dd normal)
    {
        if (explicitAffinePlacement) {
            final Matrix4x4d inverse = affinePlacement.getInverse();
            return normalizeIfPossible(new Vector3Dd(
                inverse.get(0,0)*normal.x()+inverse.get(1,0)*normal.y()+inverse.get(2,0)*normal.z(),
                inverse.get(0,1)*normal.x()+inverse.get(1,1)*normal.y()+inverse.get(2,1)*normal.z(),
                inverse.get(0,2)*normal.x()+inverse.get(1,2)*normal.y()+inverse.get(2,2)*normal.z()));
        }
        Vector3Dd scaledNormal = scaleComponents(normal, inverseScale);
        return normalizeIfPossible(rotationQuaternion.rotate(scaledNormal));
    }

    /**
    Java-only helper (kept from the previous Java port): object-space point
    to world space.
    */
    public Vector3Dd transformPointToWorld(Vector3Dd point)
    {
        if (explicitAffinePlacement) return affinePlacement.getForward().multiply(point);
        Vector3Dd scaledPoint = scaleComponents(point, scale);
        return rotationQuaternion.rotate(scaledPoint).add(position);
    }

    /// OWN (return): new object; the caller holds it.
    public Ray doIntersectionFirstHit(Ray inRay)
    {
        RayHit hit = new RayHit();
        if ( !doIntersectionFirstHit(inRay, hit) || hit.getRay() == null ) {
            return null;
        }
        return hit.getRay();
    }

    /**
    Whether the first-hit query of this body, without surface detail, is the
    one of a sphere in world coordinates.
    @param centerAndRadiusRef receives the four values when it is
    */
    /// BORROW: `centerAndRadiusRef`: valid during the call.
    public boolean queryTranslatedSphere(double[] centerAndRadiusRef)
    {
        // A subclass may answer the ray queries in another way
        if ( getClass() != SimpleBody.class || geometry == null || explicitAffinePlacement || !hasInvertibleScale ||
             !hasTranslationOnlyTransform || !hasSphereGeometry() ) {
            return false;
        }
        centerAndRadiusRef[0] = position.x();
        centerAndRadiusRef[1] = position.y();
        centerAndRadiusRef[2] = position.z();
        centerAndRadiusRef[3] = ((Sphere)geometry).getRadius();
        return true;
    }

    /// BORROW: `outHitRef`: valid during the call.
    private boolean doIntersectionWithTranslationOnlySphereFastPath(Ray inOutRay, RayHit outHitRef)
    {
        /// BORROW: `geometry`; valid in this method.
        final Sphere sphereRef = (Sphere)geometry;
        double[] t = {0}, farT = {0};
        if (Sphere.intersectionRoots(inOutRay.getOrigin().subtract(position),
                inOutRay.getDirection(), sphereRef.getRadius(),
                new RayCrossingQuery(0, Double.POSITIVE_INFINITY), t, farT) == 0) {
            return false;
        }

        if ( outHitRef != null ) {
            if ( outHitRef.shouldStoreRay() ) {
                outHitRef.setRay(inOutRay.withT(t[0]));
            }
            else {
                outHitRef.setHitDistance(t[0]);
            }
        }
        return true;
    }

    /// BORROW: `outHitRef`: valid during the call.
    @Override
    public boolean doIntersectionFirstHit(Ray inOutRay, RayHit outHitRef)
    {
        return doIntersectionFirstHit(inOutRay, outHitRef, null);
    }

    /// BORROW: `outHitRef`: valid during the call.
    /// BORROW: `workspaceRef`: workspace of the calling thread, may be null; valid during this
    /// call.
    @Override
    public boolean doIntersectionFirstHit(Ray inOutRay, RayHit outHitRef,
        RayQueryWorkspace workspaceRef)
    {
        if ( geometry == null || (!explicitAffinePlacement && !hasInvertibleScale) ) {
            return false;
        }
        if (explicitAffinePlacement) return doIntersectionWithAffinePlacement(inOutRay, outHitRef, workspaceRef);

        final int requestedDetailMask = outHitRef != null ? outHitRef.getRequiredDetailMask() : RayHit.DETAIL_NONE;

        if ( hasTranslationOnlyTransform && requestedDetailMask == RayHit.DETAIL_NONE && hasSphereGeometry() ) {
            return doIntersectionWithTranslationOnlySphereFastPath(inOutRay, outHitRef);
        }

        if ( hasIdentityTransform ) {
            if ( !SurfaceRayIntersection.doIntersectionFirstHit(geometry, hasBoundsTestedGeometry(), inOutRay, outHitRef, workspaceRef) ) {
                return false;
            }
            if ( requestedDetailMask != RayHit.DETAIL_NONE ) {
                outHitRef.setObjectPoint(outHitRef.getPoint());
                outHitRef.setMaterialIndex(0);
            }
            return true;
        }

        if ( hasTranslationOnlyTransform ) {
            return doIntersectionWithTranslationOnly(inOutRay, outHitRef, requestedDetailMask, workspaceRef);
        }

        Vector3Dd translatedOrigin = inOutRay.getOrigin().subtract(position);
        Vector3Dd rotatedOrigin = rotationInverseQuaternion.rotate(translatedOrigin);
        Vector3Dd localOrigin = new Vector3Dd(
            rotatedOrigin.x() * inverseScale.x(),
            rotatedOrigin.y() * inverseScale.y(),
            rotatedOrigin.z() * inverseScale.z());

        Vector3Dd rotatedDirection = rotationInverseQuaternion.rotate(inOutRay.getDirection());
        Vector3Dd localDirection = new Vector3Dd(
            rotatedDirection.x() * inverseScale.x(),
            rotatedDirection.y() * inverseScale.y(),
            rotatedDirection.z() * inverseScale.z());
        final double localDirectionLength = localDirection.length();
        if ( localDirectionLength <= VSDK.EPSILON ) {
            return false;
        }
        localDirection = localDirection.multiply(1.0 / localDirectionLength);

        double localRayT = inOutRay.getT();
        if ( localRayT >= Double.MAX_VALUE / localDirectionLength ) {
            localRayT = Double.MAX_VALUE;
        }
        else {
            localRayT *= localDirectionLength;
        }

        Ray localRay = new Ray(localOrigin, localDirection, localRayT);
        final boolean requestedStoreRay = outHitRef != null ? outHitRef.shouldStoreRay() : false;

        if ( outHitRef != null ) {
            outHitRef.setStoreRay(false);
            outHitRef.resetForDistanceOnly();
            if ( !SurfaceRayIntersection.doIntersectionFirstHit(geometry, hasBoundsTestedGeometry(), localRay, outHitRef, workspaceRef) ) {
                outHitRef.setStoreRay(requestedStoreRay);
                outHitRef.setRequiredDetailMask(requestedDetailMask);
                return false;
            }
        }
        else {
            RayHit localHitStorage = new RayHit();
            localHitStorage.setStoreRay(false);
            localHitStorage.resetForDistanceOnly();
            if ( !SurfaceRayIntersection.doIntersectionFirstHit(geometry, hasBoundsTestedGeometry(), localRay, localHitStorage, workspaceRef) ) {
                return false;
            }
        }

        if ( outHitRef != null ) {
            double localHitT;
            if ( outHitRef.getRay() != null ) {
                localHitT = outHitRef.getRay().getT();
            }
            else if ( outHitRef.hasHitDistance() ) {
                localHitT = outHitRef.getHitDistance();
            }
            else {
                return false;
            }

            double worldT = localHitT / localDirectionLength;

            outHitRef.setStoreRay(requestedStoreRay);
            outHitRef.setRequiredDetailMask(requestedDetailMask);
            if ( requestedStoreRay || requestedDetailMask != RayHit.DETAIL_NONE ) {
                Ray worldRay = inOutRay.withT(worldT);
                outHitRef.setRay(worldRay);
                if ( requestedDetailMask != RayHit.DETAIL_NONE ) {
                    doExtraInformation(worldRay, worldT, outHitRef);
                }
            }
            else {
                outHitRef.setHitDistance(worldT);
            }
        }
        return true;
    }

    /// BORROW: `outHitRef`: valid during the call.
    /// BORROW: `workspaceRef`: workspace of the calling thread, may be null; valid during this
    /// call.
    private boolean doIntersectionWithAffinePlacement(Ray ray, RayHit outHitRef,
        RayQueryWorkspace workspaceRef)
    {
        final Matrix4x4d inverse = affinePlacement.getInverse();
        final Vector3Dd origin = inverse.multiply(ray.getOrigin());
        final Vector3Dd direction = inverse.withoutTranslation().multiply(ray.getDirection());
        final double length = direction.length();
        if (!Double.isFinite(length) || length <= VSDK.EPSILON) return false;
        double localT = ray.getT();
        if (localT >= Double.MAX_VALUE / length) localT = Double.MAX_VALUE; else localT *= length;
        final Ray localRay = new Ray(origin, direction, localT);
        RayHit localHit = new RayHit(RayHit.DETAIL_NONE, false);
        if (!SurfaceRayIntersection.doIntersectionFirstHit(geometry, hasBoundsTestedGeometry(), localRay, localHit, workspaceRef)) return false;
        final double distance = localHit.getRay() != null ? localHit.getRay().getT() : localHit.getHitDistance();
        if (localHit.getRay() == null && !localHit.hasHitDistance()) return false;
        final double worldT = distance / length;
        if (!Double.isFinite(worldT)) return false;
        if (outHitRef != null) {
            outHitRef.setMeshIndex(localHit.getMeshIndex());
            outHitRef.setTriangleIndex(localHit.getTriangleIndex());
            if (outHitRef.shouldStoreRay() || outHitRef.needsAnySurfaceData()) {
                final Ray worldRay = ray.withT(worldT);
                outHitRef.setRay(worldRay);
                if (outHitRef.needsAnySurfaceData()) doExtraInformationWithAffinePlacement(worldRay, worldT, outHitRef);
            } else outHitRef.setHitDistance(worldT);
        }
        return true;
    }

    /// BORROW: `hitRef`: valid during the call.
    private void doExtraInformationWithAffinePlacement(Ray ray, double t, RayHit hitRef)
    {
        final Matrix4x4d forward = affinePlacement.getForward();
        final Matrix4x4d inverse = affinePlacement.getInverse();
        final Vector3Dd origin = inverse.multiply(ray.getOrigin());
        final Vector3Dd rawDirection = inverse.withoutTranslation().multiply(ray.getDirection());
        final double length = rawDirection.length();
        if (!Double.isFinite(length) || length <= VSDK.EPSILON) return;
        final Ray localRay = new Ray(origin, rawDirection, t*length);
        geometry.doExtraInformation(localRay, t*length, hitRef);
        if (hitRef.needsPoint()) {
            hitRef.setObjectPoint(hitRef.getPoint());
            hitRef.setPoint(forward.multiply(hitRef.getPoint()));
        }
        if (hitRef.needsNormal()) {
            final Vector3Dd n = hitRef.getNormal();
            hitRef.setNormal(new Vector3Dd(
                inverse.get(0,0)*n.x()+inverse.get(1,0)*n.y()+inverse.get(2,0)*n.z(),
                inverse.get(0,1)*n.x()+inverse.get(1,1)*n.y()+inverse.get(2,1)*n.z(),
                inverse.get(0,2)*n.x()+inverse.get(1,2)*n.y()+inverse.get(2,2)*n.z()).normalized());
        }
        if (hitRef.needsTangent()) hitRef.setTangent(forward.withoutTranslation().multiply(hitRef.getTangent()).normalized());
        hitRef.setMaterialIndex(0);
        hitRef.setRay(ray.withT(t));
    }

    /// BORROW: `outHitRef`: valid during the call.
    /// BORROW: `workspaceRef`: workspace of the calling thread, may be null; valid during this
    /// call.
    private boolean doIntersectionWithTranslationOnly(
        Ray inOutRay,
        RayHit outHitRef,
        int requiredDetailMask,
        RayQueryWorkspace workspaceRef)
    {
        Ray localRay = inOutRay.withOrigin(inOutRay.getOrigin().subtract(position));

        RayHit localHitStorage = new RayHit();
        /// BORROW: parameter `outHitRef`, `localHitStorage`; valid in this method.
        RayHit hitRef = outHitRef != null ? outHitRef : localHitStorage;

        if ( requiredDetailMask == RayHit.DETAIL_NONE ) {
            hitRef.resetForDistanceOnly();
        }
        else {
            hitRef.reset(requiredDetailMask);
        }

        if ( !SurfaceRayIntersection.doIntersectionFirstHit(geometry, hasBoundsTestedGeometry(), localRay, hitRef, workspaceRef) ) {
            return false;
        }

        double localHitT;
        if ( hitRef.getRay() != null ) {
            localHitT = hitRef.getRay().getT();
        }
        else if ( hitRef.hasHitDistance() ) {
            localHitT = hitRef.getHitDistance();
        }
        else {
            return false;
        }

        if ( outHitRef != null ) {
            if ( outHitRef.shouldStoreRay() || outHitRef.needsAnySurfaceData() ) {
                outHitRef.setRay(inOutRay.withT(localHitT));
            }
            else {
                outHitRef.setHitDistance(localHitT);
            }
            if ( outHitRef.needsPoint() ) {
                outHitRef.setObjectPoint(hitRef.getPoint());
                outHitRef.setPoint(hitRef.getPoint().add(position));
            }
            if ( outHitRef.needsNormal() ) {
                outHitRef.setNormal(hitRef.getNormal());
            }
            if ( outHitRef.needsTextureCoordinates() ) {
                outHitRef.setU(hitRef.getU());
                outHitRef.setV(hitRef.getV());
            }
            if ( outHitRef.needsTangent() ) {
                outHitRef.setTangent(hitRef.getTangent());
            }
            outHitRef.setMaterialIndex(0);
        }

        return true;
    }

    public int computeQuantitativeInvisibility(Vector3Dd origin, Vector3Dd p)
    {
        if ( geometry == null || (!explicitAffinePlacement && !hasInvertibleScale) ) {
            return 0;
        }
        if (explicitAffinePlacement) return geometry.computeQuantitativeInvisibility(
            affinePlacement.getInverse().multiply(origin), affinePlacement.getInverse().multiply(p));

        Vector3Dd translatedOrigin = origin.subtract(position);
        Vector3Dd rotatedOrigin = rotationInverseQuaternion.rotate(translatedOrigin);
        Vector3Dd myOrigin = new Vector3Dd(
            rotatedOrigin.x() * inverseScale.x(),
            rotatedOrigin.y() * inverseScale.y(),
            rotatedOrigin.z() * inverseScale.z());

        Vector3Dd translatedPoint = p.subtract(position);
        Vector3Dd rotatedPoint = rotationInverseQuaternion.rotate(translatedPoint);
        Vector3Dd myPoint = new Vector3Dd(
            rotatedPoint.x() * inverseScale.x(),
            rotatedPoint.y() * inverseScale.y(),
            rotatedPoint.z() * inverseScale.z());

        return geometry.computeQuantitativeInvisibility(myOrigin, myPoint);
    }

    /// BORROW: `outDataRef`: valid during the call.
    @Override
    public void doExtraInformation(Ray inRay, double inT, RayHit outDataRef)
    {
        if ( outDataRef == null || geometry == null || (!explicitAffinePlacement && !hasInvertibleScale) ) return;
        if (explicitAffinePlacement) {
            if (outDataRef.getRay() != null) doExtraInformationWithAffinePlacement(outDataRef.getRay(), outDataRef.getRay().getT(), outDataRef);
            return;
        }

        /// BORROW: result of `RayHit.getRay`; valid in this method.
        final Ray worldRayPtrRef = outDataRef.getRay();
        if ( worldRayPtrRef == null ) {
            outDataRef.setMaterialIndex(0);
            return;
        }

        final Ray worldRay = worldRayPtrRef;
        final double worldT = worldRay.getT();

        Vector3Dd translatedOrigin = worldRay.getOrigin().subtract(position);
        Vector3Dd rotatedOrigin = rotationInverseQuaternion.rotate(translatedOrigin);
        Vector3Dd localOrigin = new Vector3Dd(
            rotatedOrigin.x() * inverseScale.x(),
            rotatedOrigin.y() * inverseScale.y(),
            rotatedOrigin.z() * inverseScale.z());

        Vector3Dd rotatedDirection = rotationInverseQuaternion.rotate(worldRay.getDirection());
        Vector3Dd localDirection = new Vector3Dd(
            rotatedDirection.x() * inverseScale.x(),
            rotatedDirection.y() * inverseScale.y(),
            rotatedDirection.z() * inverseScale.z());
        double localDirLength = localDirection.length();
        if ( localDirLength <= VSDK.EPSILON ) {
            outDataRef.setMaterialIndex(0);
            return;
        }
        localDirection = localDirection.multiply(1.0 / localDirLength);
        double localT = worldT * localDirLength;
        Ray localRay = new Ray(localOrigin, localDirection, localT);

        geometry.doExtraInformation(localRay, localT, outDataRef);

        if ( outDataRef.needsPoint() ) {
            outDataRef.setObjectPoint(outDataRef.getPoint());
            Vector3Dd worldPoint = rotation.multiply(new Vector3Dd(
                outDataRef.getPoint().x() * scale.x(),
                outDataRef.getPoint().y() * scale.y(),
                outDataRef.getPoint().z() * scale.z())).add(position);
            outDataRef.setPoint(worldPoint);
        }

        if ( outDataRef.needsNormal() ) {
            Vector3Dd worldNormal = rotation.multiply(new Vector3Dd(
                outDataRef.getNormal().x() * inverseScale.x(),
                outDataRef.getNormal().y() * inverseScale.y(),
                outDataRef.getNormal().z() * inverseScale.z())).normalized();
            outDataRef.setNormal(worldNormal);
        }

        if ( outDataRef.needsTangent() ) {
            Vector3Dd worldTangent = rotation.multiply(new Vector3Dd(
                outDataRef.getTangent().x() * scale.x(),
                outDataRef.getTangent().y() * scale.y(),
                outDataRef.getTangent().z() * scale.z())).normalized();
            outDataRef.setTangent(worldTangent);
        }

        outDataRef.setMaterialIndex(0);
        outDataRef.setRay(worldRay.withT(worldT));
    }

    private QueryPlacementStatus queryPlacementStatus()
    {
        if (!Double.isFinite(position.x()) || !Double.isFinite(position.y()) ||
            !Double.isFinite(position.z()) || !Double.isFinite(scale.x()) ||
            !Double.isFinite(scale.y()) || !Double.isFinite(scale.z()) ||
            scale.x() == 0 || scale.y() == 0 || scale.z() == 0) return QueryPlacementStatus.Invalid;
        if (!hasInvertibleScale) return QueryPlacementStatus.Indeterminate;
        // This scene type promises a decomposed rotation, not a general affine matrix.
        // Reject non-orthogonal or inconsistent matrices rather than silently using
        // the quaternion-derived inverse as if it were the inverse of a shear.
        for (int row = 0; row < 3; row++) {
            for (int column = 0; column < 3; column++) {
                double product = 0, orthogonal = 0;
                for (int k = 0; k < 3; k++) {
                    final double a = rotation.get(row,k), inv = rotationInverse.get(k,column);
                    final double x = rotation.get(k,row), y = rotation.get(k,column);
                    if (!Double.isFinite(a) || !Double.isFinite(inv) ||
                        !Double.isFinite(x) || !Double.isFinite(y)) return QueryPlacementStatus.Invalid;
                    product += a * inv;
                    orthogonal += x * y;
                }
                final double expected = row == column ? 1.0 : 0.0;
                if (!Double.isFinite(product) || !Double.isFinite(orthogonal) ||
                    Math.abs(product - expected) > 1e-8 ||
                    Math.abs(orthogonal - expected) > 1e-8) return QueryPlacementStatus.Indeterminate;
            }
        }
        return QueryPlacementStatus.Valid;
    }

    @Override
    public AffinePlacementStatus queryAffinePlacement(Matrix4x4d[] forward, Matrix4x4d[] inverse)
    {
        if (explicitAffinePlacement) {
            forward[0] = affinePlacement.getForward(); inverse[0] = affinePlacement.getInverse();
            return affinePlacement.getStatus();
        }
        final QueryPlacementStatus status = queryPlacementStatus();
        if (status == QueryPlacementStatus.Invalid) return AffinePlacementStatus.Invalid;
        if (status == QueryPlacementStatus.Indeterminate) return AffinePlacementStatus.Indeterminate;
        forward[0] = affinePlacement.getForward(); inverse[0] = affinePlacement.getInverse();
        return affinePlacement.getStatus();
    }

    private static Vector3Dd scaleComponents(Vector3Dd value, Vector3Dd factors)
    {
        return new Vector3Dd(
            value.x() * factors.x(),
            value.y() * factors.y(),
            value.z() * factors.z());
    }

    private static Vector3Dd normalizeIfPossible(Vector3Dd vector)
    {
        if ( vector.length() <= VSDK.EPSILON ) {
            return vector;
        }
        return vector.normalized();
    }
}
