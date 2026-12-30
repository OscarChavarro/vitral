import { ColorRgb } from "../../common/color/ColorRgb.js";
import { Matrix4x4d } from "../../mathCore/linealAlgebra/Matrix4x4d.js";
import type { Geometry } from "../../environment/geometry/Geometry.js";
import { SimpleMaterial } from "../../environment/material/SimpleMaterial.js";
import { SimpleBody } from "../../environment/scene/SimpleBody.js";

/**
Port of `vsdk.toolkit.io.geometry._ImportedBody`: the bodies that geometry
readers add to a scene, with the material they give to geometry that brings
none.
*/
export class _ImportedBody {
    private constructor() {}

    /** Light green, with white highlights. */
    public static defaultMaterial(doubleSided: boolean): SimpleMaterial {
        return new SimpleMaterial()
            .withAmbient(new ColorRgb(0.2, 0.2, 0.2))
            .withDiffuse(new ColorRgb(0.5, 0.9, 0.5))
            .withSpecular(new ColorRgb(1, 1, 1))
            .withDoubleSided(doubleSided);
    }

    /**
    A body with the geometry at the origin, without rotation, or placed by
    the transformation, which has a translation and a rotation.
    */
    /// BORROW: `geometryRef`: valid during the call
    /// OWN (return): new object; the caller owns it
    public static create(geometryRef: Geometry, material: SimpleMaterial): SimpleBody;
    /// BORROW: `geometryRef`: valid during the call
    /// OWN (return): new object; the caller owns it
    public static create(geometryRef: Geometry, placement: Matrix4x4d, material: SimpleMaterial): SimpleBody;
    public static create(
        geometryRef: Geometry,
        placementOrMaterial: Matrix4x4d | SimpleMaterial,
        material?: SimpleMaterial,
    ): SimpleBody {
        const placement = placementOrMaterial instanceof Matrix4x4d ? placementOrMaterial : new Matrix4x4d();
        const bodyMaterial = material ?? (placementOrMaterial as SimpleMaterial);
        /// OWN: returned to the caller
        const body = new SimpleBody();
        const rotation = placement.withoutTranslation();

        body.setGeometry(geometryRef);
        body.setPosition(placement.extractTranslation());
        body.setRotation(rotation);
        body.setRotationInverse(rotation.inverse());
        body.setMaterial(bodyMaterial);
        return body;
    }
}
