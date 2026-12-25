#ifndef __WRL_DOCUMENT__
#define __WRL_DOCUMENT__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlNode.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlPrototype.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlRoute.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlStatement.h"

/**
A VRML 97 document: its header line and its statements in order (root
nodes, PROTO and EXTERNPROTO declarations, ROUTEs). It owns every node,
prototype and route of the file, including the ones inside PROTO bodies and
field values, and deletes them. It is built whole, by `ReaderWrl` or by an
exporter, and does not change afterwards.
*/
class WrlDocument {
  private:
    /// BORROW: string constant; never deleted.
    static const char *const DEFAULT_HEADER;

    java::String header;
    java::ArrayList<WrlStatement> statements;
    /// OWN: elements deleted in `WrlDocument::~WrlDocument`.
    java::ArrayList<WrlNode *> nodes;
    /// OWN: elements deleted in `WrlDocument::~WrlDocument`.
    java::ArrayList<WrlPrototype *> prototypes;
    /// OWN: elements deleted in `WrlDocument::~WrlDocument`.
    java::ArrayList<WrlRoute *> routes;

  public:
    /**
    Takes the ownership of every node, prototype and route of the lists.
    @param inHeader the first line; empty for "#VRML V2.0 utf8"
    */
    WrlDocument(
        const java::String &inHeader,
        const java::ArrayList<WrlStatement> &inStatements,
        const java::ArrayList<WrlNode *> &inNodes,
        const java::ArrayList<WrlPrototype *> &inPrototypes,
        const java::ArrayList<WrlRoute *> &inRoutes);
    ~WrlDocument();
    WrlDocument(const WrlDocument &) = delete;
    WrlDocument &operator=(const WrlDocument &) = delete;

    const java::String &getHeader() const;
    int getStatementCount() const;
    const WrlStatement &getStatement(int index) const;

    /// Every node of the document, in the order they were completed
    int getNodeCount() const;
    /// ARENA (return): node of the `nodes` table; valid while this document lives; never deleted by
    /// the caller.
    const WrlNode *getNode(int index) const;
    int getPrototypeCount() const;
    /// ARENA (return): prototype of the `prototypes` table; valid while this document lives; never
    /// deleted by the caller.
    const WrlPrototype *getPrototype(int index) const;
    int getRouteCount() const;
    /// ARENA (return): route of the `routes` table; valid while this document lives; never deleted
    /// by the caller.
    const WrlRoute *getRoute(int index) const;

    /// The root nodes: the node statements of the file, in order
    java::ArrayList<const WrlNode *> getRootNodes() const;

    /// BORROW (return): string constant; never deleted.
    static const char *getDefaultHeader();
};

#endif
