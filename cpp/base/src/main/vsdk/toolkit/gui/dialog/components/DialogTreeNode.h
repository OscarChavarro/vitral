#ifndef __DIALOG_TREE_NODE__
#define __DIALOG_TREE_NODE__

#include "java/util/ArrayList.h"

#include "java/lang/String.h"

/**
A hierarchy row with identity separate from its display label: the
content of the `tree` elements of the dialog definitions, built by the
application and shown by each GUI technology.

C++ port note: the identity is an untyped pointer (an `Object` in Java),
not owned by the node, and the children are kept by value.
*/
class DialogTreeNode {
private:
    java::String label;
    /// BORROW: object of the application that the row stands for, may be null; never used nor
    /// deleted here.
    const void* identityRef;
    java::ArrayList<DialogTreeNode> children;

public:
    // Default constructible, as the elements of `java::ArrayList`
    DialogTreeNode() : identityRef(nullptr) {}

    /**
    @param label text of the row
    @param identityRef what the row stands for, for the application (not
    owned), or null for rows that only group others
    */
    /// BORROW: `identityRef`: kept in attribute `identityRef` (see its owner); never deleted here.
    DialogTreeNode(const java::String& label, const void* identityRef);

    const java::String& getLabel() const;
    /// BORROW (return): attribute `identityRef`; never deleted by the caller.
    const void* getIdentity() const;
    const java::ArrayList<DialogTreeNode>& getChildren() const;

    /**
    @return the child added (a copy of the given node)
    */
    DialogTreeNode& add(const DialogTreeNode& child);
    java::String toString() const;
};

#endif
