// Support code shared by the tests of this package and the ones of the classes that use it.
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import { SimpleMaterial } from "vsdk/toolkit/environment/material/SimpleMaterial.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";

export function createSphere(position: Vector3Dd, material: SimpleMaterial): SimpleBody {
    const body = new SimpleBody();
    body.setGeometry(new Sphere(1.0));
    body.setPosition(position);
    body.setRotation(new Matrix4x4d());
    body.setRotationInverse(new Matrix4x4d());
    body.setMaterial(new SimpleMaterial(material));
    return body;
}

export function glass(kt: number): SimpleMaterial {
    const m = new SimpleMaterial();
    return m.withRefractionCoefficient(kt).withIndexOfRefraction(1.5);
}
