#ifndef __WRL_NODE__
#define __WRL_NODE__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlFieldDeclaration.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlNodeField.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlNodeType.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlStatement.h"

/**
A node of a VRML document: its type, the name `DEF` gave it (if any), and
the fields written in its body, in order. Fields not written take the
default of the declaration (`getValue`). A Script node also has its own
interface declarations; any node body may hold PROTO and ROUTE statements
(VRML 97, A.3), kept in order. A node can be the child of several parents
(`USE`): it belongs to the `WrlDocument`, which deletes it.
*/
class WrlNode {
  private:
    /// BORROW: built-in type, never deleted, or the type inside a `WrlPrototype`, which must
    /// outlive this node.
    const WrlNodeType *typeRef;
    java::String defName;
    java::ArrayList<WrlNodeField> fields;
    java::ArrayList<WrlFieldDeclaration> interfaceDeclarations;
    java::ArrayList<WrlStatement> statements;
    int line;

  public:
    /// BORROW: `inTypeRef`: built-in type, or the type inside a `WrlPrototype`; must outlive this
    /// node; never deleted here.
    WrlNode(
        const WrlNodeType *inTypeRef,
        const java::String &inDefName,
        const java::ArrayList<WrlNodeField> &inFields,
        const java::ArrayList<WrlFieldDeclaration> &inInterfaceDeclarations,
        const java::ArrayList<WrlStatement> &inStatements,
        int inLine);
    WrlNode(const WrlNode &) = delete;
    WrlNode &operator=(const WrlNode &) = delete;

    /// BORROW (return): built-in type, or the type inside a `WrlPrototype`; never deleted by the
    /// caller.
    const WrlNodeType *getType() const;
    const java::String &getTypeName() const;
    bool hasDefName() const;
    const java::String &getDefName() const;
    /// Line of the type name in the file, 0 for a node not read from text
    int getLine() const;

    int getFieldCount() const;
    const WrlNodeField &getField(int index) const;
    /// The field written with that name (the last one, if written twice), or nullptr
    /// BORROW (return): field held by value in this node; valid while it lives; null when not
    /// found.
    const WrlNodeField *findField(const java::String &fieldName) const;

    int getInterfaceDeclarationCount() const;
    const WrlFieldDeclaration &getInterfaceDeclaration(int index) const;

    int getStatementCount() const;
    const WrlStatement &getStatement(int index) const;

    /// The declaration of a field of the type or of the node's own interface
    /// BORROW (return): declaration held by value in the node or its type; valid while they live;
    /// null when not found.
    const WrlFieldDeclaration *findDeclaration(const java::String &fieldName) const;
    /// BORROW (return): declaration held by value in the node or its type; valid while they live;
    /// null when not found.
    const WrlFieldDeclaration *findEventIn(const java::String &eventName) const;
    /// BORROW (return): declaration held by value in the node or its type; valid while they live;
    /// null when not found.
    const WrlFieldDeclaration *findEventOut(const java::String &eventName) const;

    /**
    The value of a field: the one written, or the default of its
    declaration. An unknown value (`isKnown` false) when the field does not
    exist, is `IS`-mapped, or is declared without a value.
    */
    WrlFieldValue getValue(const java::String &fieldName) const;
};

#endif
