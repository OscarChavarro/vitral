#ifndef __WRL_NODE_BUILDER__
#define __WRL_NODE_BUILDER__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlNode.h"

/**
Collects the fields of one built-in node, each with the type its
declaration gives, and builds the immutable `WrlNode` at once. Fields
equal to their default are left out when asked. Private to the package:
the exporters use it.
*/
class _WrlNodeBuilder {
  private:
    /// BORROW: built-in type of `WrlBuiltInNodeTypes`, or null; valid until the program ends.
    const WrlNodeType *typeRef;
    java::String defName;
    java::ArrayList<WrlNodeField> fields;
    bool omittingDefaults;

    /// BORROW: `fieldRef`: valid during the call; never deleted here.
    /// BORROW (return): declaration held by value in the built-in type; valid until the program
    /// ends; null when not found.
    const WrlFieldDeclaration *declarationOf(const char *fieldRef) const;

  public:
    /// @param typeName a built-in node type
    /// BORROW: `typeNameRef`: valid during the call; never deleted here.
    _WrlNodeBuilder(const char *typeNameRef, bool omittingDefaults);

    void setDefName(const java::String &name);

    /// The numbers, strings or nodes of the value, with the declared type of the field
    /// BORROW: `fieldRef`: valid during the call; never deleted here.
    void addValue(const char *fieldRef, const WrlFieldValue &value);
    /// BORROW: `fieldRef`: valid during the call; never deleted here.
    void addBoolean(const char *fieldRef, bool value);
    /// BORROW: `fieldRef`: valid during the call; never deleted here.
    void addNumber(const char *fieldRef, double value);
    /// BORROW: `fieldRef`: valid during the call; never deleted here.
    void addNumbers(const char *fieldRef, const java::ArrayList<double> &numbers);
    /// An SFVec3f or an SFColor
    /// BORROW: `fieldRef`: valid during the call; never deleted here.
    void addVector(const char *fieldRef, const Vector3Dd &value);
    /// BORROW: `fieldRef`: valid during the call; never deleted here.
    void addRotation(const char *fieldRef, const Vector3Dd &axis, double angle);
    /// An SFString, or an MFString with one string
    /// BORROW: `fieldRef`: valid during the call; never deleted here.
    void addString(const char *fieldRef, const java::String &value);
    /// BORROW: `fieldRef`: valid during the call; never deleted here.
    void addStrings(const char *fieldRef, const java::ArrayList<java::String> &values);
    /// Nothing for a null node
    /// BORROW: `fieldRef`: valid during the call; never deleted here.
    /// ARENA: `nodeRef`: node of the `nodes` list; deleted with the exported document; may be null.
    void addNode(const char *fieldRef, const WrlNode *nodeRef);
    /// BORROW: `fieldRef`: valid during the call; never deleted here.
    void addNodes(const char *fieldRef, const java::ArrayList<const WrlNode *> &nodes);

    /// The node, added to the list that owns it
    /// BORROW: `ownerRef`: valid during the call; never deleted here.
    /// ARENA (return): new node of the list given; deleted by the owner of that list.
    const WrlNode *build(java::ArrayList<WrlNode *> *ownerRef) const;
};

#endif
