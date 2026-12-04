import { describe, expect, it } from "vitest";
import { Entity } from "vsdk/toolkit/common/Entity.js";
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
});
