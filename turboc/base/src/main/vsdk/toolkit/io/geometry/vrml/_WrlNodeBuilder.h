#ifndef __WRL_NODE_BUILDER__
#define __WRL_NODE_BUILDER__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlNode.h"

/**
Collects the fields of one built-in node, each with the type its
declaration gives, and builds the immutable `WrlNode` at once. Fields
equal to their default are left out when asked. Private to the package:
the exporters use it.
*/
class _WrlNodeBuilder {
  private:
    const WrlNodeType *type;
    String defName;
    ArrayList<WrlNodeField> fields;
    BOOLEAN omittingDefaults;

    const WrlFieldDeclaration *declarationOf(const char *field) const;

  public:
    /// @param typeName a built-in node type
    _WrlNodeBuilder(const char *typeName, BOOLEAN omittingDefaults);

    void setDefName(const String &name);

    /// The numbers, strings or nodes of the value, with the declared type of the field
    void addValue(const char *field, const WrlFieldValue &value);
    void addBoolean(const char *field, BOOLEAN value);
    void addNumber(const char *field, double value);
    void addNumbers(const char *field, const ArrayList<double> &numbers);
    /// An SFVec3f or an SFColor
    void addVector(const char *field, const Vector3Dd &value);
    void addRotation(const char *field, const Vector3Dd &axis, double angle);
    /// An SFString, or an MFString with one string
    void addString(const char *field, const String &value);
    void addStrings(const char *field, const ArrayList<String> &values);
    /// Nothing for a null node
    void addNode(const char *field, const WrlNode *node);
    void addNodes(const char *field, const ArrayList<const WrlNode *> &nodes);

    /// The node, added to the list that owns it
    const WrlNode *build(ArrayList<WrlNode *> *owner) const;
};

#endif
