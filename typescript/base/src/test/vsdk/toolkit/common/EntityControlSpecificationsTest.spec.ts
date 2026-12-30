import { describe, expect, it } from "vitest";
import type { Entity } from "vsdk/toolkit/common/Entity.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Arrow } from "vsdk/toolkit/environment/geometry/volume/Arrow.js";
import { BlobSolid } from "vsdk/toolkit/environment/geometry/volume/BlobSolid.js";
import { Box } from "vsdk/toolkit/environment/geometry/volume/Box.js";
import { Cone } from "vsdk/toolkit/environment/geometry/volume/Cone.js";
import { PlanarHalfSpace } from "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.js";
import { Prism } from "vsdk/toolkit/environment/geometry/volume/Prism.js";
import { QuadricSurface } from "vsdk/toolkit/environment/geometry/volume/QuadricSurface.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import { Torus } from "vsdk/toolkit/environment/geometry/volume/Torus.js";
import { ControlSpecification } from "vsdk/toolkit/gui/editor/ControlSpecification.js";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";

/**
Guard for the naming rule of control specifications: each declared attribute
"type;name;interval" must have `getName()` returning the type and
`setName(type)`, so generic editors can read and write it.

Translation of the Java `EntityControlSpecificationsTest`. Java compares the
getter's reflected return type with the declared primitive; TypeScript keeps
no return types at run time, so the getter's value is checked instead: a
number for every primitive, and an integral one for `int` and `long`. Java's
`getMethod("set" + label, type)` becomes the presence of the setter.
*/
describe("EntityControlSpecificationsTest", () => {
    const SAMPLES: Entity[] = [
        new Sphere(1.0),
        new Cone(1.0, 0.0, 2.0),
        new Box(1.0, 2.0, 3.0),
        new Arrow(1.0, 0.5, 0.1, 0.2),
        new Torus(1.0, 0.25),
        new PlanarHalfSpace(0.0, 0.0, 1.0, 0.0),
        new QuadricSurface(new Vector3Dd(1, 1, 1), new Vector3Dd(), new Vector3Dd(), -1.0),
        new BlobSolid(0.5, false),
        new Prism(6, 1.0, 2.0),
    ];

    it("everyControlSpecificationHasMatchingAccessors", () => {
        // Action / Assert
        for (const entity of SAMPLES) {
            for (const text of entity.getControlSpecifications()) {
                const specification = ControlSpecification.parse(text);
                expect(specification, "Malformed specification " + text).not.toBeNull();
                const type = primitive(specification!.getType());
                const methods = entity as unknown as Record<string, unknown>;
                const getterName = "get" + specification!.getLabel();
                const getter = methods[getterName];
                expect(typeof getter, entity.constructor.name + "." + getterName).toBe("function");
                const value = (getter as () => unknown).call(entity);
                expect(typeof value, entity.constructor.name + "." + getterName).toBe("number");
                if (type === "int" || type === "long") {
                    expect(Number.isInteger(value), entity.constructor.name + "." + getterName).toBe(true);
                }
                expect(typeof methods["set" + specification!.getLabel()]).toBe("function");
            }
        }
    });

    function primitive(type: string): string {
        switch (type) {
            case "double":
                return "double";
            case "float":
                return "float";
            case "int":
                return "int";
            case "long":
                return "long";
            default:
                throw new IllegalArgumentException("Unsupported type " + type);
        }
    }
});
