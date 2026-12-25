#ifndef __GENERIC_EDITOR__
#define __GENERIC_EDITOR__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/EntityListener.h"

class ControlSpecification;
class Entity;
class EntityControlAccessor;
class GenericEditorListener;

/**
Builds an editor for any `Entity` from its control specifications (see
`Entity::getControlSpecifications()` and `ControlSpecification`), without
code specific to the entity class.

This class holds all the logic independent of GUI technology: it parses the
specifications, reads and writes values through the entity accessors (the
pointers to member functions registered with
`Entity::addControlSpecification`, the C++ replacement of Java reflection),
validates the intervals and orchestrates the construction. Each GUI
technology (Xt, Qt, Web...) provides a subclass that only implements the
presentation hooks: `beginBuild`, `addControl`, `endBuild`,
`showValidationMessage`, `setControlValue` and `clearControls`.

The editor subscribes to the entity under edition: when the entity emits
`UPDATED` the controls are refreshed, and when it emits `DELETED` the
controls are removed and an "Entity deleted" message is shown.
*/
class GenericEditor : public EntityListener {
private:
    /// BORROW: listener of the application, may be null; must outlive this editor or be replaced
    /// before; never deleted here.
    GenericEditorListener *listenerRef;
    bool entityDeleted;
    /// Class of the entity under edition, known while it is fully alive
    java::String entityClassName;

    GenericEditor(const GenericEditor &other);
    GenericEditor &operator=(const GenericEditor &other);

    void clearSpecifications();
    /// BORROW (return): accessor kept by the edited entity, or null; valid while the entity lives;
    /// never deleted by the caller.
    const EntityControlAccessor *findGetter(
        const ControlSpecification &specification) const;
    /// BORROW (return): accessor kept by the edited entity, or null; valid while the entity lives;
    /// never deleted by the caller.
    const EntityControlAccessor *findSetter(
        const ControlSpecification &specification) const;
    void reportMissingAccessor(const ControlSpecification &specification,
                               const java::String &accessor) const;

protected:
    /// BORROW: edited entity, of the application; set to null when the entity is deleted; never
    /// deleted here.
    Entity *entityRef;
    /// Specifications with a control, in presentation order (owned)
    /// OWN: elements deleted in `GenericEditor::clearSpecifications`.
    java::ArrayList<ControlSpecification *> specifications;

    GenericEditor();

    /**
    Starts the presentation of a new editor, discarding any previous one.
    @param title name of the edited entity class
    */
    virtual void beginBuild(const java::String &title) = 0;

    /**
    Adds the control for one attribute. When the user confirms a new value,
    the subclass must call `updateValue(specification, text)`.
    @param specificationRef the attribute presented by the control (owned by
    the editor, valid until the next `build` or `detach`)
    @param value current value as text
    */
    /// BORROW: `specificationRef`: valid during the call; never deleted here.
    virtual void addControl(const ControlSpecification *specificationRef,
                            const java::String &value) = 0;

    /**
    Finishes the presentation of the editor.
    */
    virtual void endBuild() = 0;

    /**
    Presents a message to the user about the last edition.
    @param messageRef message to show, or null to clear it
    */
    /// BORROW: `messageRef`: valid during the call; never deleted here.
    virtual void showValidationMessage(const char *messageRef) = 0;

    /**
    Shows a new value in the control of one attribute, after the entity
    emitted `UPDATED`.
    @param specificationRef the attribute whose control must change
    @param value current value as text
    */
    /// BORROW: `specificationRef`: valid during the call; never deleted here.
    virtual void setControlValue(const ControlSpecification *specificationRef,
                                 const java::String &value) = 0;

    /**
    Removes all the controls and presents only a message, used when the
    entity under edition is deleted.
    @param message message to show in place of the controls
    */
    virtual void clearControls(const java::String &message) = 0;

public:
    /**
    Stops listening to the entity under edition.
    */
    virtual ~GenericEditor();

    /**
    @param listenerRef object notified after each accepted change (referenced,
    not owned), may be null
    */
    /// BORROW: `listenerRef`: kept in attribute `listenerRef` (see its owner); never deleted here.
    void setListener(GenericEditorListener *listenerRef);

    /**
    Builds the editor for the given entity: one control per supported control
    specification, or a message when there is nothing to edit.
    @param entityRef the entity to edit
    */
    /// BORROW: `entityRef`: kept in attribute `entityRef` (see its owner); never deleted here.
    void build(Entity *entityRef);

    /**
    Stops listening to the entity under edition, if any. Call it when the
    editor is hidden or reused for another entity.
    */
    void detach();

    /**
    @return true if the last entity under edition emitted `DELETED` and the
    editor is showing the "Entity deleted" message
    */
    bool isEntityDeleted() const;

    /**
    Reacts to the events of the entity under edition.
    @param event the event emitted by the entity
    */
    virtual void notifyEntityEvent(const EntityEvent &event) override;

    /**
    @return the entity under edition, or null
    */
    /// BORROW (return): attribute `entityRef`; never deleted by the caller.
    Entity *getEntity() const;

    /**
    Reads the current value of an attribute through its getter.
    @param specification the attribute to read
    @param outValue the value as text
    @return false if the entity has no usable getter
    */
    bool readValue(const ControlSpecification &specification,
                   java::String &outValue) const;

    /**
    Validates a value typed by the user and, if valid, writes it to the
    entity through its setter and notifies the listener. On failure, the
    reason is presented with `showValidationMessage`.
    @param specificationRef the attribute to change
    @param text the new value as typed by the user
    @return true if the value was accepted and written
    */
    /// BORROW: `specificationRef`: valid during the call; never deleted here.
    bool updateValue(const ControlSpecification *specificationRef,
                     const java::String &text);

    /**
    @param entity any entity
    @return the name of the class of the entity, without namespaces (as
    Java `getClass().getSimpleName()`)
    */
    static java::String getSimpleClassName(const Entity &entity);
};

#endif
