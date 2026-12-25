#include <stddef.h>
#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Double.h"
#include "java/lang/Float.h"
#include "java/lang/Integer.h"
#include "java/lang/Long.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/Entity.h"
#include "vsdk/toolkit/common/EntityControlAccessor.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/gui/editor/ControlSpecification.h"
#include "vsdk/toolkit/gui/editor/GenericEditor.h"
#include "vsdk/toolkit/gui/editor/GenericEditorListener.h"


static BOOLEAN typeIsSupported(const String &type)
{
    return type.equals("double") || type.equals("float") || type.equals("int") ||
        type.equals("long");
}

/**
Reads the value of a text for a supported type.
C++ port note: an invalid text is reported with the result instead of a
java::NumberFormatException, as Turbo C++ 3.0 has no exceptions (there a
throw would end the program).
@param outValueRef the value, as a double
@return false if the text is not a value of the type
*/
/// BORROW: `outValueRef`: valid during the call; never deleted here.
static BOOLEAN parseValue(const String &type, const String &text,
    double *outValueRef)
{
    if ( type.equals("double") ) {
        return Double::parseDouble(text, outValueRef);
    }
    if ( type.equals("float") ) {
        float value = 0.0f;
        if ( !Float::parseFloat(text, &value) ) {
            return FALSE;
        }
        *outValueRef = value;
        return TRUE;
    }
    if ( type.equals("int") ) {
        int value = 0;
        if ( !Integer::parseInt(text, &value) ) {
            return FALSE;
        }
        *outValueRef = value;
        return TRUE;
    }
    if ( type.equals("long") ) {
        long long value = 0;
        if ( !Long::parseLong(text, &value) ) {
            return FALSE;
        }
        *outValueRef = (double)value;
        return TRUE;
    }
    return FALSE;
}


GenericEditor::GenericEditor() :
    listenerRef(NULL), entityDeleted(FALSE), entityRef(NULL)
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

    if ( entityRef == NULL ) {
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

    ArrayList<String> &texts = entityRef->getControlSpecifications();
    for ( long int i = 0; i < texts.size(); i++ ) {
        const String &text = texts.get(i);
        /// OWN: handed to list `fieldSpecifications`, handed to list `specifications`, deleted in
        /// this function.
        ControlSpecification *specification = ControlSpecification::parse(text);
        if ( specification == NULL ) {
            continue;
        }
        if ( !typeIsSupported(specification->getType()) ) {
            Logger::reportMessage("GenericEditor", Logger::WARNING,
                "GenericEditor.build",
                String("Unsupported type \"") +
                specification->getType() +
                "\" in control specification \"" + text + "\" of class " +
                entityClassName + ", control skipped.");
            delete specification;
            continue;
        }
        String value;
        if ( !readValue(*specification, value) ) {
            delete specification;
            continue;
        }
        specifications.add(specification);
        addControl(specification, value);
    }

    if ( specifications.size() == 0 ) {
        showValidationMessage((String("No editable attributes for ") +
            entityClassName).c_str());
    }
    else {
        showValidationMessage(NULL);
    }
    endBuild();
}

void
GenericEditor::detach()
{
    if ( entityRef != NULL ) {
        entityRef->removeEntityListener(this);
    }
    entityRef = NULL;
    entityDeleted = FALSE;
}

BOOLEAN
GenericEditor::isEntityDeleted() const
{
    return entityDeleted;
}

void
GenericEditor::notifyEntityEvent(const EntityEvent &event)
{
    if ( event.getSource() != entityRef || entityRef == NULL ) {
        return;
    }
    if ( event.getType() == EntityEvent::DELETED ) {
        // Also emitted by the destructor of the entity, when only its
        // Entity part is alive: the class name is the one known at build
        String className = entityClassName;
        entityRef->removeEntityListener(this);
        entityRef = NULL;
        clearSpecifications();
        entityDeleted = TRUE;
        clearControls(String("Entity deleted (") + className + ").");
    }
    else if ( event.getType() == EntityEvent::UPDATED ) {
        for ( long int i = 0; i < specifications.size(); i++ ) {
            String value;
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

BOOLEAN
GenericEditor::readValue(const ControlSpecification &specification,
                         String &outValue) const
{
    /// BORROW: result of `GenericEditor::findGetter`; valid in this function; never deleted here.
    const EntityControlAccessor *getterRef = findGetter(specification);
    if ( getterRef == NULL ) {
        return FALSE;
    }
    if ( !getterRef->readValue(*entityRef, outValue) ) {
        Logger::reportMessage("GenericEditor", Logger::WARNING,
            "GenericEditor.readValue",
            String("Cannot call get") + specification.getLabel() +
            "() on an object of class " + entityClassName + ".");
        return FALSE;
    }
    return TRUE;
}

BOOLEAN
GenericEditor::updateValue(const ControlSpecification *specificationRef,
                           const String &text)
{
    if ( entityRef == NULL || specificationRef == NULL ) {
        return FALSE;
    }

    int begin = 0;
    int end = text.length();
    while ( begin < end && strchr(" \t\n\r\f\v", text.charAt(begin)) != NULL ) {
        begin++;
    }
    while ( end > begin && strchr(" \t\n\r\f\v", text.charAt(end - 1)) != NULL ) {
        end--;
    }
    String trimmed = text.substring(begin, end);

    double numeric = 0.0;
    if ( !parseValue(specificationRef->getType(), trimmed, &numeric) ) {
        showValidationMessage((specificationRef->getLabel() + ": \"" + text +
            "\" is not a valid " + specificationRef->getType() + ".").c_str());
        return FALSE;
    }

    if ( !specificationRef->contains(numeric) ) {
        showValidationMessage((specificationRef->getLabel() + " must be in " +
            specificationRef->getIntervalText() + ".").c_str());
        return FALSE;
    }

    /// BORROW: result of `GenericEditor::findSetter`; valid in this function; never deleted here.
    const EntityControlAccessor *setterRef = findSetter(*specificationRef);
    if ( setterRef == NULL ) {
        showValidationMessage((specificationRef->getLabel() +
            " cannot be changed.").c_str());
        return FALSE;
    }
    if ( !setterRef->writeValue(*entityRef, trimmed) ) {
        Logger::reportMessage("GenericEditor", Logger::WARNING,
            "GenericEditor.updateValue",
            String("Cannot call set") + specificationRef->getLabel() +
            " on an object of class " + entityClassName + ".");
        showValidationMessage((specificationRef->getLabel() +
            " could not be changed.").c_str());
        return FALSE;
    }

    showValidationMessage(NULL);
    /// BORROW: `entityRef`; valid in this function; never deleted here.
    Entity *changedRef = entityRef;
    changedRef->update();
    if ( listenerRef != NULL ) {
        listenerRef->notifyEntityChanged(changedRef);
    }
    return TRUE;
}

const EntityControlAccessor *
GenericEditor::findGetter(const ControlSpecification &specification) const
{
    String methodName = String("get") + specification.getLabel();
    /// BORROW: result of `Entity::getControlAccessor`; valid in this function; never deleted here.
    const EntityControlAccessor *accessorRef =
        entityRef->getControlAccessor(specification.getName());
    if ( accessorRef == NULL ) {
        reportMissingAccessor(specification, methodName + "()");
        return NULL;
    }
    if ( !specification.getType().equals(accessorRef->getType()) ) {
        reportMissingAccessor(specification, methodName + "() returning " +
            specification.getType());
        return NULL;
    }
    return accessorRef;
}

const EntityControlAccessor *
GenericEditor::findSetter(const ControlSpecification &specification) const
{
    String methodName = String("set") + specification.getLabel();
    /// BORROW: result of `Entity::getControlAccessor`; valid in this function; never deleted here.
    const EntityControlAccessor *accessorRef =
        entityRef->getControlAccessor(specification.getName());
    if ( accessorRef == NULL ||
         !specification.getType().equals(accessorRef->getType()) ) {
        reportMissingAccessor(specification, methodName + "(" +
            specification.getType() + ")");
        return NULL;
    }
    return accessorRef;
}

void
GenericEditor::reportMissingAccessor(const ControlSpecification &specification,
                                     const String &accessor) const
{
    Logger::reportMessage("GenericEditor", Logger::WARNING, "GenericEditor",
        String("Class ") + entityClassName +
        " declares control \"" + specification.getName() +
        "\" but registers no accessor " + accessor +
        "; register it with addControlSpecification or fix the control " +
        "specification.");
}

String
GenericEditor::getSimpleClassName(const Entity &entity)
{
    return entity.getClassSimpleName();
}
