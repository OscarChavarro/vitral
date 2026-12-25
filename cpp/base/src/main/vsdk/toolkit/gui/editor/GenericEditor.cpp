#include "java/lang/String.h"

#include "java/lang/Double.h"
#include "java/lang/Float.h"
#include "java/lang/Integer.h"
#include "java/lang/Long.h"
#include "java/lang/NumberFormatException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/Entity.h"
#include "vsdk/toolkit/common/EntityControlAccessor.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/gui/editor/ControlSpecification.h"
#include "vsdk/toolkit/gui/editor/GenericEditor.h"
#include "vsdk/toolkit/gui/editor/GenericEditorListener.h"

namespace {

bool typeIsSupported(const java::String &type)
{
    return type.equals("double") || type.equals("float") || type.equals("int") ||
        type.equals("long");
}

/**
@return the value of the text for a supported type, as a double
@throws java::NumberFormatException if the text is not a value of the type
*/
double parseValue(const java::String &type, const java::String &text)
{
    if ( type.equals("double") ) {
        return java::Double::parseDouble(text);
    }
    if ( type.equals("float") ) {
        return java::Float::parseFloat(text);
    }
    if ( type.equals("int") ) {
        return java::Integer::parseInt(text);
    }
    if ( type.equals("long") ) {
        return (double)java::Long::parseLong(text);
    }
    throw java::NumberFormatException(java::String("Unsupported type ") + type);
}

}

GenericEditor::GenericEditor() :
    listenerRef(nullptr), entityDeleted(false), entityRef(nullptr)
{
}

GenericEditor::~GenericEditor()
{
    detach();
    clearSpecifications();
}

void
GenericEditor::setListener(GenericEditorListener *listenerRef)
{
    this->listenerRef = listenerRef;
}

void
GenericEditor::clearSpecifications()
{
    for ( long int i = 0; i < specifications.size(); i++ ) {
        delete specifications.get(i);
    }
    specifications.clear();
}

void
GenericEditor::build(Entity *entityRef)
{
    detach();
    this->entityRef = entityRef;
    clearSpecifications();

    if ( entityRef == nullptr ) {
        Logger::reportMessage("GenericEditor", Logger::WARNING,
            "GenericEditor.build",
            "Null entity received, building an empty editor.");
        beginBuild("");
        showValidationMessage("No object to edit.");
        endBuild();
        return;
    }

    entityRef->addEntityListener(this);
    entityClassName = getSimpleClassName(*entityRef);
    beginBuild(entityClassName);

    java::ArrayList<java::String> &texts = entityRef->getControlSpecifications();
    for ( long int i = 0; i < texts.size(); i++ ) {
        const java::String &text = texts.get(i);
        /// OWN: handed to list `specifications`, deleted in this function.
        ControlSpecification *specification = ControlSpecification::parse(text);
        if ( specification == nullptr ) {
            continue;
        }
        if ( !typeIsSupported(specification->getType()) ) {
            Logger::reportMessage("GenericEditor", Logger::WARNING,
                "GenericEditor.build",
                java::String("Unsupported type \"") +
                specification->getType() +
                "\" in control specification \"" + text + "\" of class " +
                entityClassName + ", control skipped.");
            delete specification;
            continue;
        }
        java::String value;
        if ( !readValue(*specification, value) ) {
            delete specification;
            continue;
        }
        specifications.add(specification);
        addControl(specification, value);
    }

    if ( specifications.size() == 0 ) {
        showValidationMessage((java::String("No editable attributes for ") +
            entityClassName).c_str());
    }
    else {
        showValidationMessage(nullptr);
    }
    endBuild();
}

void
GenericEditor::detach()
{
    if ( entityRef != nullptr ) {
        entityRef->removeEntityListener(this);
    }
    entityRef = nullptr;
    entityDeleted = false;
}

bool
GenericEditor::isEntityDeleted() const
{
    return entityDeleted;
}

void
GenericEditor::notifyEntityEvent(const EntityEvent &event)
{
    if ( event.getSource() != entityRef || entityRef == nullptr ) {
        return;
    }
    if ( event.getType() == EntityEvent::DELETED ) {
        // Also emitted by the destructor of the entity, when only its
        // Entity part is alive: the class name is the one known at build
        java::String className = entityClassName;
        entityRef->removeEntityListener(this);
        entityRef = nullptr;
        clearSpecifications();
        entityDeleted = true;
        clearControls(java::String("Entity deleted (") + className + ").");
    }
    else if ( event.getType() == EntityEvent::UPDATED ) {
        for ( long int i = 0; i < specifications.size(); i++ ) {
            java::String value;
            if ( readValue(*specifications.get(i), value) ) {
                setControlValue(specifications.get(i), value);
            }
        }
    }
}

Entity *
GenericEditor::getEntity() const
{
    return entityRef;
}

bool
GenericEditor::readValue(const ControlSpecification &specification,
                         java::String &outValue) const
{
    /// BORROW: result of `GenericEditor::findGetter`; valid in this function; never deleted here.
    const EntityControlAccessor *getterRef = findGetter(specification);
    if ( getterRef == nullptr ) {
        return false;
    }
    if ( !getterRef->readValue(*entityRef, outValue) ) {
        Logger::reportMessage("GenericEditor", Logger::WARNING,
            "GenericEditor.readValue",
            java::String("Cannot call get") + specification.getLabel() +
            "() on an object of class " + entityClassName + ".");
        return false;
    }
    return true;
}

bool
GenericEditor::updateValue(const ControlSpecification *specificationRef,
                           const java::String &text)
{
    if ( entityRef == nullptr || specificationRef == nullptr ) {
        return false;
    }

    java::String trimmed = text.trim();

    double numeric;
    try {
        numeric = parseValue(specificationRef->getType(), trimmed);
    }
    catch ( const java::NumberFormatException & ) {
        showValidationMessage((specificationRef->getLabel() + ": \"" + text +
            "\" is not a valid " + specificationRef->getType() + ".").c_str());
        return false;
    }

    if ( !specificationRef->contains(numeric) ) {
        showValidationMessage((specificationRef->getLabel() + " must be in " +
            specificationRef->getIntervalText() + ".").c_str());
        return false;
    }

    /// BORROW: result of `GenericEditor::findSetter`; valid in this function; never deleted here.
    const EntityControlAccessor *setterRef = findSetter(*specificationRef);
    if ( setterRef == nullptr ) {
        showValidationMessage((specificationRef->getLabel() +
            " cannot be changed.").c_str());
        return false;
    }
    if ( !setterRef->writeValue(*entityRef, trimmed) ) {
        Logger::reportMessage("GenericEditor", Logger::WARNING,
            "GenericEditor.updateValue",
            java::String("Cannot call set") + specificationRef->getLabel() +
            " on an object of class " + entityClassName + ".");
        showValidationMessage((specificationRef->getLabel() +
            " could not be changed.").c_str());
        return false;
    }

    showValidationMessage(nullptr);
    /// BORROW: `entityRef`; valid in this function; never deleted here.
    Entity *changedRef = entityRef;
    changedRef->update();
    if ( listenerRef != nullptr ) {
        listenerRef->notifyEntityChanged(changedRef);
    }
    return true;
}

const EntityControlAccessor *
GenericEditor::findGetter(const ControlSpecification &specification) const
{
    java::String methodName = java::String("get") + specification.getLabel();
    /// BORROW: result of `Entity::getControlAccessor`; valid in this function; never deleted here.
    const EntityControlAccessor *accessorRef =
        entityRef->getControlAccessor(specification.getName());
    if ( accessorRef == nullptr ) {
        reportMissingAccessor(specification, methodName + "()");
        return nullptr;
    }
    if ( !specification.getType().equals(accessorRef->getType()) ) {
        reportMissingAccessor(specification, methodName + "() returning " +
            specification.getType());
        return nullptr;
    }
    return accessorRef;
}

const EntityControlAccessor *
GenericEditor::findSetter(const ControlSpecification &specification) const
{
    java::String methodName = java::String("set") + specification.getLabel();
    /// BORROW: result of `Entity::getControlAccessor`; valid in this function; never deleted here.
    const EntityControlAccessor *accessorRef =
        entityRef->getControlAccessor(specification.getName());
    if ( accessorRef == nullptr ||
         !specification.getType().equals(accessorRef->getType()) ) {
        reportMissingAccessor(specification, methodName + "(" +
            specification.getType() + ")");
        return nullptr;
    }
    return accessorRef;
}

void
GenericEditor::reportMissingAccessor(const ControlSpecification &specification,
                                     const java::String &accessor) const
{
    Logger::reportMessage("GenericEditor", Logger::WARNING, "GenericEditor",
        java::String("Class ") + entityClassName +
        " declares control \"" + specification.getName() +
        "\" but registers no accessor " + accessor +
        "; register it with addControlSpecification or fix the control " +
        "specification.");
}

java::String
GenericEditor::getSimpleClassName(const Entity &entity)
{
    return entity.getClassSimpleName();
}
