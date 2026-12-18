import { describe, expect, it } from "vitest";
import { Float } from "java/lang/Float.js";
import { Entity } from "vsdk/toolkit/common/Entity.js";
import { EntityEvent, EntityEventType } from "vsdk/toolkit/common/EntityEvent.js";
import { Cone } from "vsdk/toolkit/environment/geometry/volume/Cone.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import { ControlSpecification } from "vsdk/toolkit/gui/editor/ControlSpecification.js";
import { GenericEditor } from "vsdk/toolkit/gui/editor/GenericEditor.js";

/** Records the presentation hooks instead of creating widgets. */
class RecordingEditor extends GenericEditor {
    public readonly controls: string[] = [];
    public message: string | null = null;
    public clearedMessage: string | null = null;

    public constructor() {
        super();
    }

    protected beginBuild(_title: string): void {
        this.controls.length = 0;
    }

    protected addControl(specification: ControlSpecification, value: string): void {
        this.controls.push(specification.getLabel() + "=" + value);
    }

    protected endBuild(): void {}

    protected showValidationMessage(message: string | null): void {
        this.message = message;
    }

    protected setControlValue(specification: ControlSpecification, value: string): void {
        for (let i = 0; i < this.controls.length; i++) {
            if (this.controls[i]!.startsWith(specification.getLabel() + "=")) {
                this.controls[i] = specification.getLabel() + "=" + value;
            }
        }
    }

    protected clearControls(message: string): void {
        this.controls.length = 0;
        this.clearedMessage = message;
    }

    public first(): ControlSpecification {
        return this.specifications[0]!;
    }

    /** Java reads the package-private `specifications` list directly. */
    public specificationAt(index: number): ControlSpecification {
        return this.specifications[index]!;
    }
}

/**
Entity with accessors of every supported type, and specifications that
the editor skips: an attribute without accessors, an unsupported type and a
malformed specification.

TypeScript port note: every Java numeric type is a `number`, so the editor
cannot see that a getter returns another type than the declared one; the
Java "int;weight" specification of a double attribute is not declared here.
*/
class Counters extends Entity {
    private count: number;
    private total: number;
    private ratio: number;
    private weight: number;

    public constructor() {
        super();
        this.count = 1;
        this.total = 10;
        this.ratio = Float.parseFloat("0.1");
        this.weight = 0.0;
        this.getControlSpecifications().push("int;count;[1, 10]");
        this.getControlSpecifications().push("long;total");
        this.getControlSpecifications().push("float;ratio;[0, 1]");
        this.getControlSpecifications().push("double;missing");
        this.getControlSpecifications().push("string;label");
        this.getControlSpecifications().push("double");
    }

    public getCount(): number {
        return this.count;
    }
    public setCount(value: number): void {
        this.count = value;
    }
    public getTotal(): number {
        return this.total;
    }
    public setTotal(value: number): void {
        this.total = value;
    }
    public getRatio(): number {
        return this.ratio;
    }
    public setRatio(value: number): void {
        this.ratio = value;
    }
    public getWeight(): number {
        return this.weight;
    }
    public setWeight(value: number): void {
        this.weight = value;
    }
}

describe("GenericEditorTest", () => {
    it("parsesOpenAndClosedIntervals", () => {
        // 1. Arrange
        const open = ControlSpecification.parse("double;radius;(0, INFINITE)");

        // Action
        const isFirstContained = open!.contains(0.0);
        const isSecondContained = open!.contains(-1.0);
        const isThirdContained = open!.contains(1e-9);
        const isFourthContained = open!.contains(1e300);

        const closed = ControlSpecification.parse("int;count;[1, 10]");
        const isFifthContained = closed!.contains(1);
        const isSixthContained = closed!.contains(10);
        const isSeventhContained = closed!.contains(0);
        const isEighthContained = closed!.contains(11);

        const unbounded = ControlSpecification.parse("double;offset");
        const isNinthContained = unbounded!.contains(-1e300);

        // Assert
        expect(open).not.toBeNull();
        expect(open!.getType()).toBe("double");
        expect(open!.getName()).toBe("radius");
        expect(open!.getLabel()).toBe("Radius");
        expect(isFirstContained).toBe(false);
        expect(isSecondContained).toBe(false);
        expect(isThirdContained).toBe(true);
        expect(isFourthContained).toBe(true);
        expect(closed).not.toBeNull();
        expect(isFifthContained).toBe(true);
        expect(isSixthContained).toBe(true);
        expect(isSeventhContained).toBe(false);
        expect(isEighthContained).toBe(false);
        expect(unbounded).not.toBeNull();
        expect(isNinthContained).toBe(true);
    });

    it("rejectsMalformedSpecifications", () => {
        // Action
        const firstSpecification = ControlSpecification.parse("double");
        const secondSpecification = ControlSpecification.parse("double;radius;0, 1");
        const thirdSpecification = ControlSpecification.parse("double;radius;(1, 0)");
        const fourthSpecification = ControlSpecification.parse("double;radius;(a, 1)");

        // Assert
        expect(firstSpecification).toBeNull();
        expect(secondSpecification).toBeNull();
        expect(thirdSpecification).toBeNull();
        expect(fourthSpecification).toBeNull();
    });

    it("editsSphereRadiusThroughAccessors", () => {
        // 1. Arrange
        const sphere = new Sphere(1.0);
        const editor = new RecordingEditor();
        const changed: Entity[] = [];
        editor.setListener({ notifyEntityChanged: (entity: Entity) => changed.push(entity) });

        // Action
        editor.build(sphere);

        // Assert
        expect(editor.controls).toEqual(["Radius=1.0"]);

        // Action
        const isFirstUpdated = editor.updateValue(editor.first(), "2.5");

        // Assert
        expect(isFirstUpdated).toBe(true);
        expect(sphere.getRadius()).toBe(2.5);
        expect(sphere.getRadiusSquared()).toBe(6.25);
        expect(changed.length).toBe(1);
        expect(editor.message).toBeNull();

        // Action
        const isSecondUpdated = editor.updateValue(editor.first(), "0");
        const isThirdUpdated = editor.updateValue(editor.first(), "-3");
        const isFourthUpdated = editor.updateValue(editor.first(), "abc");

        // Assert
        expect(isSecondUpdated).toBe(false);
        expect(isThirdUpdated).toBe(false);
        expect(isFourthUpdated).toBe(false);
        expect(sphere.getRadius()).toBe(2.5);
        expect(changed.length).toBe(1);
        expect(editor.message).not.toBeNull();
    });

    it("editsConeAttributesThroughAccessors", () => {
        // 1. Arrange
        const cone = new Cone(1.0, 0.0, 2.0);
        const editor = new RecordingEditor();

        // Action
        editor.build(cone);

        // Assert
        expect(editor.controls).toEqual(["BottomRadius=1.0", "TopRadius=0.0", "Height=2.0"]);

        // Action
        const bottom = editor.specificationAt(0);
        const top = editor.specificationAt(1);
        const height = editor.specificationAt(2);
        const isBottomUpdated = editor.updateValue(bottom, "0");
        const isSecondUpdated = editor.updateValue(top, "0");
        const isThirdUpdated = editor.updateValue(top, "0.5");
        const isFourthUpdated = editor.updateValue(height, "0");
        const isFifthUpdated = editor.updateValue(height, "3");

        // Assert
        expect(isBottomUpdated).toBe(false);
        expect(isSecondUpdated).toBe(true);
        expect(isThirdUpdated).toBe(true);
        expect(isFourthUpdated).toBe(false);
        expect(isFifthUpdated).toBe(true);
        expect(cone.getBottomRadius()).toBe(1.0);
        expect(cone.getTopRadius()).toBe(0.5);
        expect(cone.getHeight()).toBe(3.0);
    });

    it("refreshesControlsWhenEntityIsUpdated", () => {
        // 1. Arrange
        const sphere = new Sphere(1.0);
        const editor = new RecordingEditor();
        editor.build(sphere);

        // A change made by another tool, announced with update()
        sphere.setRadius(4.0);

        // Action
        sphere.update();

        // Assert
        expect(editor.controls).toEqual(["Radius=4.0"]);
    });

    it("clearsControlsWhenEntityIsDisposed", () => {
        // 1. Arrange
        const sphere = new Sphere(1.0);
        const editor = new RecordingEditor();
        editor.build(sphere);

        // Action
        sphere.dispose();

        // Assert
        expect(editor.isEntityDeleted()).toBe(true);
        expect(editor.getEntity()).toBeNull();
        expect(editor.controls.length).toBe(0);
        expect(editor.clearedMessage).toBe("Entity deleted (Sphere).");

        // Action
        const isUpdated = editor.updateValue(ControlSpecification.parse("double;radius;(0, INFINITE)"), "2");

        // Assert
        expect(isUpdated).toBe(false);
    });

    it("stopsListeningToPreviousEntity", () => {
        // 1. Arrange
        const first = new Sphere(1.0);
        const second = new Sphere(2.0);
        const editor = new RecordingEditor();
        editor.build(first);
        editor.build(second);

        // Action
        first.dispose();

        // Assert
        expect(editor.isEntityDeleted()).toBe(false);
        expect(editor.controls).toEqual(["Radius=2.0"]);
    });

    it("reportsEntitiesWithoutSpecifications", () => {
        // 1. Arrange
        const editor = new RecordingEditor();

        // Action
        editor.build(new Entity());

        // Assert
        expect(editor.controls.length).toBe(0);
        expect(editor.message).not.toBeNull();
    });

    it("rejectsMoreMalformedSpecifications", () => {
        // Action
        const nullParsed = ControlSpecification.parse(null);
        const fourParts = ControlSpecification.parse("double;radius;[0, 1];x");
        const emptyType = ControlSpecification.parse(" ;radius");
        const emptyName = ControlSpecification.parse("double; ;[0, 1]");
        const oneLimit = ControlSpecification.parse("double;radius;(0)");
        const threeLimits = ControlSpecification.parse("double;radius;[0, 1, 2]");

        // Assert
        expect(nullParsed).toBeNull();
        expect(fourParts).toBeNull();
        expect(emptyType).toBeNull();
        expect(emptyName).toBeNull();
        expect(oneLimit).toBeNull();
        expect(threeLimits).toBeNull();
    });

    it("acceptsNegativeInfinityAndRejectsNotANumber", () => {
        // Action
        const below = ControlSpecification.parse("double;offset;[-INFINITE, 0]");
        const above = ControlSpecification.parse("double;offset;(0, +INFINITE)");
        const unbounded = ControlSpecification.parse("double;offset;");

        // Assert
        expect(below).not.toBeNull();
        expect(below!.getIntervalText()).toBe("[-INFINITE, 0]");
        expect(below!.contains(-1e300)).toBe(true);
        expect(below!.contains(0)).toBe(true);
        expect(below!.contains(1)).toBe(false);
        expect(below!.contains(Number.NaN)).toBe(false);
        expect(above).not.toBeNull();
        expect(above!.contains(1e300)).toBe(true);
        expect(unbounded).not.toBeNull();
        expect(unbounded!.getIntervalText()).toBe("");
        expect(unbounded!.contains(Number.NaN)).toBe(false);
    });

    it("editsEveryAccessorType", () => {
        // 1. Arrange
        const counters = new Counters();
        const editor = new RecordingEditor();

        // Action
        editor.build(counters);

        // Assert
        expect(editor.controls).toEqual(["Count=1", "Total=10", "Ratio=0.1"]);

        // Action
        const updated1 = editor.updateValue(editor.specificationAt(0), " 7 ");
        const updated2 = editor.updateValue(editor.specificationAt(0), "11");
        const outOfInterval = editor.message;
        const updated3 = editor.updateValue(editor.specificationAt(0), "2.5");
        const notAnInt = editor.message;
        const updated4 = editor.updateValue(editor.specificationAt(1), "-9000000000");
        const updated5 = editor.updateValue(editor.specificationAt(2), "0.25");
        const updated6 = editor.updateValue(editor.specificationAt(2), "2");

        // Assert
        expect(updated1).toBe(true);
        expect(updated2).toBe(false);
        expect(outOfInterval).toBe("Count must be in [1, 10].");
        expect(updated3).toBe(false);
        expect(notAnInt).toBe('Count: "2.5" is not a valid int.');
        expect(updated4).toBe(true);
        expect(updated5).toBe(true);
        expect(updated6).toBe(false);
        expect(counters.getCount()).toBe(7);
        expect(counters.getTotal()).toBe(-9000000000);
        expect(counters.getRatio()).toBe(0.25);
        expect(editor.controls).toEqual(["Count=7", "Total=-9000000000", "Ratio=0.25"]);
    });

    it("buildsAnEmptyEditorForANullEntity", () => {
        // 1. Arrange
        const editor = new RecordingEditor();

        // Action
        editor.build(null);

        // Assert
        expect(editor.controls.length).toBe(0);
        expect(editor.message).toBe("No object to edit.");
        expect(editor.getEntity()).toBeNull();
    });

    it("reportsAttributesThatCannotBeChanged", () => {
        // 1. Arrange
        const sphere = new Sphere(1.0);
        const editor = new RecordingEditor();
        editor.build(sphere);

        // Action
        const withoutSetter = editor.updateValue(ControlSpecification.parse("double;mass;[0, 10]"), "1");
        const message = editor.message;
        const withoutSpecification = editor.updateValue(null, "1");
        const withoutText = editor.updateValue(editor.first(), null);

        // Assert
        expect(withoutSetter).toBe(false);
        expect(message).toBe("Mass cannot be changed.");
        expect(withoutSpecification).toBe(false);
        expect(withoutText).toBe(false);
        expect(sphere.getRadius()).toBe(1.0);
    });

    it("ignoresEventsOfOtherEntities", () => {
        // 1. Arrange
        const sphere = new Sphere(1.0);
        const other = new Sphere(2.0);
        const editor = new RecordingEditor();
        editor.build(sphere);

        // Action
        editor.notifyEntityEvent(null);
        editor.notifyEntityEvent(new EntityEvent(other, EntityEventType.DELETED));

        // Assert
        expect(editor.isEntityDeleted()).toBe(false);
        expect(editor.getEntity()).toBe(sphere);
        expect(editor.controls).toEqual(["Radius=1.0"]);
    });
});
