import { Double } from "../../../../java/lang/Double.js";
import { Float } from "../../../../java/lang/Float.js";
import { Integer } from "../../../../java/lang/Integer.js";
import { Long } from "../../../../java/lang/Long.js";
import type { Entity } from "../../common/Entity.js";
import { type EntityEvent, EntityEventType } from "../../common/EntityEvent.js";
import type { EntityListener } from "../../common/EntityListener.js";
import { VSDK } from "../../common/VSDK.js";
import { Logger } from "../../common/logging/Logger.js";
import { ControlSpecification } from "./ControlSpecification.js";
import type { GenericEditorListener } from "./GenericEditorListener.js";

type Accessor = (...args: unknown[]) => unknown;

/**
Builds an editor for any `Entity` from its control specifications (see
`Entity.getControlSpecifications()` and `ControlSpecification`), without
code specific to the entity class.

This class holds all the logic independent of GUI technology: it parses the
specifications, reads and writes values through the entity accessors
(reflection in Java), validates the intervals and orchestrates the
construction. Each GUI technology (Awt, Qt, Web...) provides a subclass that
only implements the presentation hooks: `beginBuild`, `addControl`,
`endBuild`, `showValidationMessage`, `setControlValue` and `clearControls`.

The editor subscribes to the entity under edition: when the entity emits
`UPDATED` the controls are refreshed, and when it emits `DELETED` the
controls are removed and an "Entity deleted" message is shown.

Java finds the accessors with reflection (`Class.getMethod`) and checks the
return type of the getter against the declared type. A JavaScript object has
its methods as properties, and every Java numeric type is a `number`: the
getter is taken if it is a function of no arguments that returns a number,
and the value is presented as Java's `String.valueOf` would (`1.0` for a
`double`, `1` for an `int`).
*/
export abstract class GenericEditor implements EntityListener {
    /// BORROW: edited entity, of the application; set to null when the entity is released
    protected entityRef: Entity | null;
    /// OWN: elements are part of this object; released with it
    protected readonly specifications: ControlSpecification[];
    /// BORROW: listener of the application, may be null; must outlive this editor or be replaced before
    private listenerRef: GenericEditorListener | null;
    private entityDeleted: boolean;

    protected constructor() {
        this.entityRef = null;
        this.specifications = [];
        this.listenerRef = null;
        this.entityDeleted = false;
    }

    /**
    @param listenerRef object notified after each accepted change, may be null
    */
    /// BORROW: `listenerRef`: kept in attribute `listenerRef`
    public setListener(listenerRef: GenericEditorListener | null): void {
        this.listenerRef = listenerRef;
    }

    /**
    Builds the editor for the given entity: one control per supported control
    specification, or a message when there is nothing to edit.
    @param entityRef the entity to edit
    */
    /// BORROW: `entityRef`: kept in attribute `entityRef`
    public build(entityRef: Entity | null): void {
        this.detach();
        this.entityRef = entityRef;
        this.specifications.length = 0;

        if (entityRef === null) {
            Logger.reportMessage(
                this,
                VSDK.WARNING,
                "GenericEditor.build",
                "Null entity received, building an empty editor.",
            );
            this.beginBuild("");
            this.showValidationMessage("No object to edit.");
            this.endBuild();
            return;
        }

        entityRef.addEntityListener(this);
        this.beginBuild(GenericEditor.simpleClassName(entityRef));

        for (const text of entityRef.getControlSpecifications()) {
            /// OWN: handed to list `specifications`
            const specification: ControlSpecification | null = ControlSpecification.parse(text);
            if (specification === null) {
                continue;
            }
            if (!GenericEditor.typeIsSupported(specification.getType())) {
                Logger.reportMessage(
                    this,
                    VSDK.WARNING,
                    "GenericEditor.build",
                    'Unsupported type "' +
                        specification.getType() +
                        '" in control specification "' +
                        text +
                        '" of class ' +
                        GenericEditor.simpleClassName(entityRef) +
                        ", control skipped.",
                );
                continue;
            }
            const value: string | null = this.readValue(specification);
            if (value === null) {
                continue;
            }
            this.specifications.push(specification);
            this.addControl(specification, value);
        }

        if (this.specifications.length === 0) {
            this.showValidationMessage("No editable attributes for " + GenericEditor.simpleClassName(entityRef));
        } else {
            this.showValidationMessage(null);
        }
        this.endBuild();
    }

    /**
    Stops listening to the entity under edition, if any. Call it when the
    editor is hidden or reused for another entity.
    */
    public detach(): void {
        if (this.entityRef !== null) {
            this.entityRef.removeEntityListener(this);
        }
        this.entityRef = null;
        this.entityDeleted = false;
    }

    /**
    @return true if the last entity under edition emitted `DELETED` and the
    editor is showing the "Entity deleted" message
    */
    public isEntityDeleted(): boolean {
        return this.entityDeleted;
    }

    /**
    Reacts to the events of the entity under edition.
    @param event the event emitted by the entity
    */
    public notifyEntityEvent(event: EntityEvent | null): void {
        if (event === null || this.entityRef === null || event.getSource() !== this.entityRef) {
            return;
        }
        if (event.getType() === EntityEventType.DELETED) {
            const className: string = GenericEditor.simpleClassName(this.entityRef);
            this.entityRef.removeEntityListener(this);
            this.entityRef = null;
            this.specifications.length = 0;
            this.entityDeleted = true;
            this.clearControls("Entity deleted (" + className + ").");
        } else if (event.getType() === EntityEventType.UPDATED) {
            /// BORROW: element of `specifications`; valid in this function
            for (const specificationRef of this.specifications) {
                const value: string | null = this.readValue(specificationRef);
                if (value !== null) {
                    this.setControlValue(specificationRef, value);
                }
            }
        }
    }

    /**
    @return the entity under edition, or null
    */
    /// BORROW (return): attribute `entityRef`
    public getEntity(): Entity | null {
        return this.entityRef;
    }

    /**
    Reads the current value of an attribute through its getter.
    @param specification the attribute to read
    @return the value as text, or null if the entity has no usable getter
    */
    public readValue(specification: ControlSpecification): string | null {
        /// BORROW: result of `GenericEditor.findGetter`; valid in this function
        const getterRef: Accessor | null = this.findGetter(specification);
        if (getterRef === null || this.entityRef === null) {
            return null;
        }
        let value: unknown;
        try {
            value = getterRef.call(this.entityRef);
        } catch (e) {
            Logger.reportMessage(
                this,
                VSDK.WARNING,
                "GenericEditor.readValue",
                "Cannot call get" + specification.getLabel() + ": " + String(e),
            );
            return null;
        }
        if (typeof value !== "number") {
            this.reportMissingAccessor(
                specification,
                "get" + specification.getLabel() + "() returning " + specification.getType(),
            );
            return null;
        }
        return GenericEditor.valueToString(specification.getType(), value);
    }

    /**
    Validates a value typed by the user and, if valid, writes it to the
    entity through its setter and notifies the listener. On failure, the
    reason is presented with `showValidationMessage`.
    @param specificationRef the attribute to change
    @param text the new value as typed by the user
    @return true if the value was accepted and written
    */
    /// BORROW: `specificationRef`: valid during the call
    public updateValue(specificationRef: ControlSpecification | null, text: string | null): boolean {
        if (this.entityRef === null || specificationRef === null || text === null) {
            return false;
        }

        let value: number;
        try {
            value = GenericEditor.parseValue(specificationRef.getType(), text.trim());
        } catch {
            this.showValidationMessage(
                specificationRef.getLabel() + ': "' + text + '" is not a valid ' + specificationRef.getType() + ".",
            );
            return false;
        }

        const numeric: number = value;
        if (!specificationRef.contains(numeric)) {
            this.showValidationMessage(
                specificationRef.getLabel() + " must be in " + specificationRef.getIntervalText() + ".",
            );
            return false;
        }

        /// BORROW: result of `GenericEditor.findSetter`; valid in this function
        const setterRef: Accessor | null = this.findSetter(specificationRef);
        if (setterRef === null) {
            this.showValidationMessage(specificationRef.getLabel() + " cannot be changed.");
            return false;
        }
        try {
            setterRef.call(this.entityRef, value);
        } catch (e) {
            Logger.reportMessage(
                this,
                VSDK.WARNING,
                "GenericEditor.updateValue",
                "Cannot call set" + specificationRef.getLabel() + ": " + String(e),
            );
            this.showValidationMessage(specificationRef.getLabel() + " could not be changed.");
            return false;
        }

        this.showValidationMessage(null);
        /// BORROW: attribute `entityRef`; valid in this function
        const changedRef: Entity = this.entityRef;
        changedRef.update();
        if (this.listenerRef !== null) {
            this.listenerRef.notifyEntityChanged(changedRef);
        }
        return true;
    }

    /**
    Starts the presentation of a new editor, discarding any previous one.
    @param title name of the edited entity class
    */
    protected abstract beginBuild(title: string): void;

    /**
    Adds the control for one attribute. When the user confirms a new value,
    the subclass must call `updateValue(specification, text)`.
    @param specificationRef the attribute presented by the control
    @param value current value as text
    */
    /// BORROW: `specificationRef`: valid during the call
    protected abstract addControl(specificationRef: ControlSpecification, value: string): void;

    /**
    Finishes the presentation of the editor.
    */
    protected abstract endBuild(): void;

    /**
    Presents a message to the user about the last edition.
    @param message message to show, or null to clear it
    */
    protected abstract showValidationMessage(message: string | null): void;

    /**
    Shows a new value in the control of one attribute, after the entity
    emitted `UPDATED`.
    @param specificationRef the attribute whose control must change
    @param value current value as text
    */
    /// BORROW: `specificationRef`: valid during the call
    protected abstract setControlValue(specificationRef: ControlSpecification, value: string): void;

    /**
    Removes all the controls and presents only a message, used when the
    entity under edition is deleted.
    @param message message to show in place of the controls
    */
    protected abstract clearControls(message: string): void;

    private static typeIsSupported(type: string): boolean {
        return type === "double" || type === "float" || type === "int" || type === "long";
    }

    private static parseValue(type: string, text: string): number {
        switch (type) {
            case "double":
                return Double.parseDouble(text);
            case "float":
                return Float.parseFloat(text);
            case "int":
                return Integer.parseInt(text);
            case "long":
                return Number(Long.parseLong(text));
            default:
                throw new RangeError("Unsupported type " + type);
        }
    }

    /**
    `String.valueOf` of the boxed value a Java getter of the given type
    returns.
    */
    private static valueToString(type: string, value: number): string {
        switch (type) {
            case "int":
            case "long":
                return String(Math.trunc(value));
            case "float":
                return Float.toString(value);
            default:
                return Double.toString(value);
        }
    }

    /// BORROW (return): accessor kept by the edited entity, or null; valid while the entity lives
    private findGetter(specification: ControlSpecification): Accessor | null {
        const methodName: string = "get" + specification.getLabel();
        const getter: unknown =
            this.entityRef === null ? undefined : (this.entityRef as unknown as Record<string, unknown>)[methodName];

        if (typeof getter !== "function" || (getter as Accessor).length !== 0) {
            this.reportMissingAccessor(specification, methodName + "()");
            return null;
        }
        return getter as Accessor;
    }

    /// BORROW (return): accessor kept by the edited entity, or null; valid while the entity lives
    private findSetter(specification: ControlSpecification): Accessor | null {
        const methodName: string = "set" + specification.getLabel();
        const setter: unknown =
            this.entityRef === null ? undefined : (this.entityRef as unknown as Record<string, unknown>)[methodName];

        if (typeof setter !== "function") {
            this.reportMissingAccessor(specification, methodName + "(" + specification.getType() + ")");
            return null;
        }
        return setter as Accessor;
    }

    private reportMissingAccessor(specification: ControlSpecification, accessor: string): void {
        Logger.reportMessage(
            this,
            VSDK.WARNING,
            "GenericEditor",
            "Class " +
                (this.entityRef === null ? "null" : GenericEditor.simpleClassName(this.entityRef)) +
                ' declares control "' +
                specification.getName() +
                '" but has no public ' +
                accessor +
                "; add it or fix the control specification.",
        );
    }

    /**
    Java's `entity.getClass().getSimpleName()`, which names the editor. A
    production bundle renames the JavaScript classes, so an application whose
    editor titles must keep the Java names installs a resolver that knows them;
    by default, the name of the JavaScript class is used.
    @param resolver gives the simple class name of an entity, or null to use the
    name of its JavaScript class
    */
    public static setSimpleClassNameResolver(resolver: ((entity: Entity) => string) | null): void {
        GenericEditor.simpleClassNameResolver = resolver;
    }

    private static simpleClassNameResolver: ((entity: Entity) => string) | null = null;

    /// BORROW: `entityRef`: valid during the call
    private static simpleClassName(entityRef: Entity): string {
        if (GenericEditor.simpleClassNameResolver !== null) {
            return GenericEditor.simpleClassNameResolver(entityRef);
        }
        return (entityRef as unknown as { constructor: { name: string } }).constructor.name;
    }
}
