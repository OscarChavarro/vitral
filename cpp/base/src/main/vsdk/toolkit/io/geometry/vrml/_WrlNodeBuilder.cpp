#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/WrlBuiltInNodeTypes.h"
#include "vsdk/toolkit/io/geometry/vrml/_WrlNodeBuilder.h"

_WrlNodeBuilder::_WrlNodeBuilder(const char *typeNameRef, bool inOmittingDefaults):
    typeRef(WrlBuiltInNodeTypes::find(typeNameRef)),
    defName(),
    fields(),
    omittingDefaults(inOmittingDefaults)
{
}

void
_WrlNodeBuilder::setDefName(const java::String &name)
{
    defName = name;
}

const WrlFieldDeclaration *
_WrlNodeBuilder::declarationOf(const char *fieldRef) const
{
    return typeRef == nullptr ? nullptr : typeRef->findDeclaration(fieldRef);
}

void
_WrlNodeBuilder::addValue(const char *fieldRef, const WrlFieldValue &value)
{
    /// BORROW: result of `_WrlNodeBuilder::declarationOf`; valid in this function; never deleted
    /// here.
    const WrlFieldDeclaration *declarationRef = declarationOf(fieldRef);
    if ( declarationRef == nullptr ) {
        return;
    }
    WrlFieldValue typed;
    if ( value.getNodeCount() > 0 ) {
        java::ArrayList<const WrlNode *> nodes;
        for ( int i = 0; i < value.getNodeCount(); i++ ) {
            nodes.add(value.getNode(i));
        }
        typed = WrlFieldValue::ofNodes(declarationRef->getType(), nodes);
    } else if ( value.getStringCount() > 0 ) {
        java::ArrayList<java::String> strings;
        for ( int i = 0; i < value.getStringCount(); i++ ) {
            strings.add(value.getString(i));
        }
        typed = WrlFieldValue::ofStrings(declarationRef->getType(), strings);
    } else {
        java::ArrayList<double> numbers;
        for ( int i = 0; i < value.getNumberCount(); i++ ) {
            numbers.add(value.getNumber(i));
        }
        typed = WrlFieldValue::ofNumbers(declarationRef->getType(), numbers);
    }
    if ( omittingDefaults && declarationRef->hasValue() && declarationRef->getValue().equals(typed) ) {
        return;
    }
    fields.add(WrlNodeField(java::String(fieldRef), typed));
}

void
_WrlNodeBuilder::addBoolean(const char *fieldRef, bool value)
{
    addValue(fieldRef, WrlFieldValue::ofBoolean(value));
}

void
_WrlNodeBuilder::addNumber(const char *fieldRef, double value)
{
    addValue(fieldRef, WrlFieldValue::ofNumber(WRL_SFFLOAT, value));
}

void
_WrlNodeBuilder::addNumbers(const char *fieldRef, const java::ArrayList<double> &numbers)
{
    addValue(fieldRef, WrlFieldValue::ofNumbers(WRL_MFFLOAT, numbers));
}

void
_WrlNodeBuilder::addVector(const char *fieldRef, const Vector3Dd &value)
{
    java::ArrayList<double> numbers;
    numbers.add(value.x());
    numbers.add(value.y());
    numbers.add(value.z());
    addNumbers(fieldRef, numbers);
}

void
_WrlNodeBuilder::addRotation(const char *fieldRef, const Vector3Dd &axis, double angle)
{
    java::ArrayList<double> numbers;
    numbers.add(axis.x());
    numbers.add(axis.y());
    numbers.add(axis.z());
    numbers.add(angle);
    addNumbers(fieldRef, numbers);
}

void
_WrlNodeBuilder::addString(const char *fieldRef, const java::String &value)
{
    addValue(fieldRef, WrlFieldValue::ofString(value));
}

void
_WrlNodeBuilder::addStrings(const char *fieldRef, const java::ArrayList<java::String> &values)
{
    addValue(fieldRef, WrlFieldValue::ofStrings(WRL_MFSTRING, values));
}

void
_WrlNodeBuilder::addNode(const char *fieldRef, const WrlNode *nodeRef)
{
    if ( nodeRef != nullptr ) {
        java::ArrayList<const WrlNode *> nodes;
        nodes.add(nodeRef);
        addValue(fieldRef, WrlFieldValue::ofNodes(WRL_SFNODE, nodes));
    }
}

void
_WrlNodeBuilder::addNodes(const char *fieldRef, const java::ArrayList<const WrlNode *> &nodes)
{
    if ( nodes.size() > 0 ) {
        addValue(fieldRef, WrlFieldValue::ofNodes(WRL_MFNODE, nodes));
    }
}

const WrlNode *
_WrlNodeBuilder::build(java::ArrayList<WrlNode *> *ownerRef) const
{
    /// OWN: handed to list `owner`, returned to the caller.
    WrlNode *node = new WrlNode(typeRef, defName, fields, java::ArrayList<WrlFieldDeclaration>(),
        java::ArrayList<WrlStatement>(), 0);
    ownerRef->add(node);
    return node;
}
