package vsdk.toolkit.gui.editor;

// Java basic classes
import java.lang.reflect.InvocationTargetException;
import java.lang.reflect.Method;
import java.util.ArrayList;
import java.util.List;

// VSDK classes
import vsdk.toolkit.common.Entity;
import vsdk.toolkit.common.EntityEvent;
import vsdk.toolkit.common.EntityListener;
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.logging.Logger;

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
*/
public abstract class GenericEditor implements EntityListener
{
    /// BORROW: edited entity, of the application; set to null when the entity is released.
    protected Entity entityRef;
    /// OWN: the elements belong to this object; released with it.
    protected final List<ControlSpecification> specifications;
    /// BORROW: listener of the application, may be null; must outlive this editor or be replaced
    /// before.
    private GenericEditorListener listenerRef;
    private boolean entityDeleted;

    protected GenericEditor()
    {
        entityRef = null;
        specifications = new ArrayList<ControlSpecification>();
        listenerRef = null;
        entityDeleted = false;
    }

    /**
    @param listenerRef object notified after each accepted change, may be null
    */
    /// BORROW: `listenerRef`: kept in attribute `listenerRef` (see its owner).
    public void setListener(GenericEditorListener listenerRef)
    {
        this.listenerRef = listenerRef;
    }

    /**
    Builds the editor for the given entity: one control per supported control
    specification, or a message when there is nothing to edit.
    @param entityRef the entity to edit
    */
    /// BORROW: `entityRef`: kept in attribute `entityRef` (see its owner).
    public final void build(Entity entityRef)
    {
        detach();
        this.entityRef = entityRef;
        specifications.clear();

        if ( entityRef == null ) {
            Logger.reportMessage(this, VSDK.WARNING, "GenericEditor.build",
                "Null entity received, building an empty editor.");
            beginBuild("");
            showValidationMessage("No object to edit.");
            endBuild();
            return;
        }

        entityRef.addEntityListener(this);
        beginBuild(entityRef.getClass().getSimpleName());

        for ( String text : entityRef.getControlSpecifications() ) {
            /// OWN: handed to list `specifications`, used only in this method.
            ControlSpecification specification;
            specification = ControlSpecification.parse(text);
            if ( specification == null ) {
                continue;
            }
            if ( !typeIsSupported(specification.getType()) ) {
                Logger.reportMessage(this, VSDK.WARNING, "GenericEditor.build",
                    "Unsupported type \"" + specification.getType() +
                    "\" in control specification \"" + text + "\" of class " +
                    entityRef.getClass().getName() + ", control skipped.");
                continue;
            }
            String value = readValue(specification);
            if ( value == null ) {
                continue;
            }
            specifications.add(specification);
            addControl(specification, value);
        }

        if ( specifications.isEmpty() ) {
            showValidationMessage("No editable attributes for " +
                entityRef.getClass().getName());
        }
        else {
            showValidationMessage(null);
        }
        endBuild();
    }

    /**
    Stops listening to the entity under edition, if any. Call it when the
    editor is hidden or reused for another entity.
    */
    public void detach()
    {
        if ( entityRef != null ) {
            entityRef.removeEntityListener(this);
        }
        entityRef = null;
        entityDeleted = false;
    }

    /**
    @return true if the last entity under edition emitted `DELETED` and the
    editor is showing the "Entity deleted" message
    */
    public boolean isEntityDeleted()
    {
        return entityDeleted;
    }

    /**
    Reacts to the events of the entity under edition.
    @param event the event emitted by the entity
    */
    @Override
    public void notifyEntityEvent(EntityEvent event)
    {
        if ( event == null || event.getSource() != entityRef ) {
            return;
        }
        if ( event.getType() == EntityEvent.Type.DELETED ) {
            String className = entityRef.getClass().getSimpleName();
            entityRef.removeEntityListener(this);
            entityRef = null;
            specifications.clear();
            entityDeleted = true;
            clearControls("Entity deleted (" + className + ").");
        }
        else if ( event.getType() == EntityEvent.Type.UPDATED ) {
            /// BORROW: element of `specifications`; valid in this loop.
            for ( ControlSpecification specificationRef : specifications ) {
                String value = readValue(specificationRef);
                if ( value != null ) {
                    setControlValue(specificationRef, value);
                }
            }
        }
    }

    /**
    @return the entity under edition, or null
    */
    /// BORROW (return): attribute `entityRef`.
    public Entity getEntity()
    {
        return entityRef;
    }

    /**
    Reads the current value of an attribute through its getter.
    @param specification the attribute to read
    @return the value as text, or null if the entity has no usable getter
    */
    public String readValue(ControlSpecification specification)
    {
        /// BORROW: result of `GenericEditor.findGetter`; valid in this method.
        Method getterRef = findGetter(specification);
        if ( getterRef == null ) {
            return null;
        }
        try {
            return String.valueOf(getterRef.invoke(entityRef));
        }
        catch ( IllegalAccessException | InvocationTargetException e ) {
            Logger.reportMessage(this, VSDK.WARNING, "GenericEditor.readValue",
                "Cannot call " + getterRef + ": " + e);
            return null;
        }
    }

    /**
    Validates a value typed by the user and, if valid, writes it to the
    entity through its setter and notifies the listener. On failure, the
    reason is presented with `showValidationMessage`.
    @param specificationRef the attribute to change
    @param text the new value as typed by the user
    @return true if the value was accepted and written
    */
    /// BORROW: `specificationRef`: valid during the call.
    public boolean updateValue(ControlSpecification specificationRef, String text)
    {
        if ( entityRef == null || specificationRef == null || text == null ) {
            return false;
        }

        Object value;
        try {
            value = parseValue(specificationRef.getType(), text.trim());
        }
        catch ( NumberFormatException e ) {
            showValidationMessage(specificationRef.getLabel() + ": \"" + text +
                "\" is not a valid " + specificationRef.getType() + ".");
            return false;
        }

        double numeric = ((Number)value).doubleValue();
        if ( !specificationRef.contains(numeric) ) {
            showValidationMessage(specificationRef.getLabel() +
                " must be in " + specificationRef.getIntervalText() + ".");
            return false;
        }

        /// BORROW: result of `GenericEditor.findSetter`; valid in this method.
        Method setterRef = findSetter(specificationRef);
        if ( setterRef == null ) {
            showValidationMessage(specificationRef.getLabel() +
                " cannot be changed.");
            return false;
        }
        try {
            setterRef.invoke(entityRef, value);
        }
        catch ( IllegalAccessException | InvocationTargetException e ) {
            Logger.reportMessage(this, VSDK.WARNING,
                "GenericEditor.updateValue", "Cannot call " + setterRef + ": " + e);
            showValidationMessage(specificationRef.getLabel() +
                " could not be changed.");
            return false;
        }

        showValidationMessage(null);
        /// BORROW: `entityRef`; valid in this method.
        Entity changedRef = entityRef;
        changedRef.update();
        if ( listenerRef != null ) {
            listenerRef.notifyEntityChanged(changedRef);
        }
        return true;
    }

    /**
    Starts the presentation of a new editor, discarding any previous one.
    @param title name of the edited entity class
    */
    protected abstract void beginBuild(String title);

    /**
    Adds the control for one attribute. When the user confirms a new value,
    the subclass must call `updateValue(specification, text)`.
    @param specificationRef the attribute presented by the control
    @param value current value as text
    */
    /// BORROW: `specificationRef`: valid during the call.
    protected abstract void addControl(ControlSpecification specificationRef,
        String value);

    /**
    Finishes the presentation of the editor.
    */
    protected abstract void endBuild();

    /**
    Presents a message to the user about the last edition.
    @param message message to show, or null to clear it
    */
    protected abstract void showValidationMessage(String message);

    /**
    Shows a new value in the control of one attribute, after the entity
    emitted `UPDATED`.
    @param specificationRef the attribute whose control must change
    @param value current value as text
    */
    /// BORROW: `specificationRef`: valid during the call.
    protected abstract void setControlValue(ControlSpecification specificationRef,
        String value);

    /**
    Removes all the controls and presents only a message, used when the
    entity under edition is deleted.
    @param message message to show in place of the controls
    */
    protected abstract void clearControls(String message);

    private static boolean typeIsSupported(String type)
    {
        return accessorType(type) != null;
    }

    private static Class<?> accessorType(String type)
    {
        switch ( type ) {
            case "double":
                return double.class;
            case "float":
                return float.class;
            case "int":
                return int.class;
            case "long":
                return long.class;
            default:
                return null;
        }
    }

    private static Object parseValue(String type, String text)
    {
        switch ( type ) {
            case "double":
                return Double.parseDouble(text);
            case "float":
                return Float.parseFloat(text);
            case "int":
                return Integer.parseInt(text);
            case "long":
                return Long.parseLong(text);
            default:
                throw new NumberFormatException("Unsupported type " + type);
        }
    }

    /// BORROW (return): accessor kept by the edited entity, or null; valid while the entity lives.
    private Method findGetter(ControlSpecification specification)
    {
        String methodName = "get" + specification.getLabel();
        try {
            Method getter = entityRef.getClass().getMethod(methodName);
            if ( getter.getReturnType() != accessorType(specification.getType()) ) {
                reportMissingAccessor(specification, methodName + "() returning " +
                    specification.getType());
                return null;
            }
            return getter;
        }
        catch ( NoSuchMethodException e ) {
            reportMissingAccessor(specification, methodName + "()");
            return null;
        }
    }

    /// BORROW (return): accessor kept by the edited entity, or null; valid while the entity lives.
    private Method findSetter(ControlSpecification specification)
    {
        String methodName = "set" + specification.getLabel();
        try {
            return entityRef.getClass().getMethod(methodName,
                accessorType(specification.getType()));
        }
        catch ( NoSuchMethodException e ) {
            reportMissingAccessor(specification, methodName + "(" +
                specification.getType() + ")");
            return null;
        }
    }

    private void reportMissingAccessor(ControlSpecification specification,
        String accessor)
    {
        Logger.reportMessage(this, VSDK.WARNING, "GenericEditor",
            "Class " + entityRef.getClass().getName() + " declares control \"" +
            specification.getName() + "\" but has no public " + accessor +
            "; add it or fix the control specification.");
    }

}
