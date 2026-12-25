#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/WrlNode.h"

WrlNode::WrlNode(
    const WrlNodeType *inTypeRef,
    const java::String &inDefName,
    const java::ArrayList<WrlNodeField> &inFields,
    const java::ArrayList<WrlFieldDeclaration> &inInterfaceDeclarations,
    const java::ArrayList<WrlStatement> &inStatements,
    int inLine):
    typeRef(inTypeRef),
    defName(inDefName),
    fields(inFields),
    interfaceDeclarations(inInterfaceDeclarations),
    statements(inStatements),
    line(inLine)
{
}

const WrlNodeType *
WrlNode::getType() const
{
    return typeRef;
}

const java::String &
WrlNode::getTypeName() const
{
    return typeRef->getName();
}

bool
WrlNode::hasDefName() const
{
    return !defName.isEmpty();
}

const java::String &
WrlNode::getDefName() const
{
    return defName;
}

int
WrlNode::getLine() const
{
    return line;
}

int
WrlNode::getFieldCount() const
{
    return static_cast<int>(fields.size());
}

const WrlNodeField &
WrlNode::getField(int index) const
{
    return fields.get(index);
}

const WrlNodeField *
WrlNode::findField(const java::String &fieldName) const
{
    for ( long i = fields.size() - 1; i >= 0; i-- ) {
        if ( fields.get(i).getName().equals(fieldName) ) {
            return &fields.get(i);
        }
    }
    return nullptr;
}

int
WrlNode::getInterfaceDeclarationCount() const
{
    return static_cast<int>(interfaceDeclarations.size());
}

const WrlFieldDeclaration &
WrlNode::getInterfaceDeclaration(int index) const
{
    return interfaceDeclarations.get(index);
}

int
WrlNode::getStatementCount() const
{
    return static_cast<int>(statements.size());
}

const WrlStatement &
WrlNode::getStatement(int index) const
{
    return statements.get(index);
}

const WrlFieldDeclaration *
WrlNode::findDeclaration(const java::String &fieldName) const
{
    /// BORROW: result of `WrlNodeType::findDeclaration`, result of `WrlNodeType::findIn`; valid in
    /// this function; never deleted here.
    const WrlFieldDeclaration *declarationRef = typeRef->findDeclaration(fieldName);
    if ( declarationRef == nullptr ) {
        declarationRef = WrlNodeType::findIn(interfaceDeclarations, fieldName);
    }
    return declarationRef;
}

const WrlFieldDeclaration *
WrlNode::findEventIn(const java::String &eventName) const
{
    /// BORROW: result of `WrlNodeType::findEventIn`, result of `WrlNodeType::findEventInIn`; valid
    /// in this function; never deleted here.
    const WrlFieldDeclaration *declarationRef = typeRef->findEventIn(eventName);
    if ( declarationRef == nullptr ) {
        declarationRef = WrlNodeType::findEventInIn(interfaceDeclarations, eventName);
    }
    return declarationRef;
}

const WrlFieldDeclaration *
WrlNode::findEventOut(const java::String &eventName) const
{
    /// BORROW: result of `WrlNodeType::findEventOut`, result of `WrlNodeType::findEventOutIn`;
    /// valid in this function; never deleted here.
    const WrlFieldDeclaration *declarationRef = typeRef->findEventOut(eventName);
    if ( declarationRef == nullptr ) {
        declarationRef = WrlNodeType::findEventOutIn(interfaceDeclarations, eventName);
    }
    return declarationRef;
}

WrlFieldValue
WrlNode::getValue(const java::String &fieldName) const
{
    /// BORROW: result of `WrlNode::findField`; valid in this function; never deleted here.
    const WrlNodeField *fieldRef = findField(fieldName);
    if ( fieldRef != nullptr ) {
        return fieldRef->getValue();
    }
    /// BORROW: result of `WrlNode::findDeclaration`; valid in this function; never deleted here.
    const WrlFieldDeclaration *declarationRef = findDeclaration(fieldName);
    if ( declarationRef != nullptr && declarationRef->hasValue() && !declarationRef->isMapped() ) {
        return declarationRef->getValue();
    }
    return WrlFieldValue();
}
