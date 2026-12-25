#ifndef __WRL_PROTOTYPE_EXPANDER__
#define __WRL_PROTOTYPE_EXPANDER__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlDiagnostic.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlDocument.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlResourceProvider.h"

/**
Expansion of the prototypes of a VRML 97 document (4.8, 4.9): gives a new
document with the same scene and only built-in node types. Each PROTO
instance becomes a copy of the first node of its body, with every `IS`
replaced by the value of the instance (or the default of the interface),
and the DEF name of the instance when it has one. EXTERNPROTO instances are
expanded from the PROTO their URLs name, read through a
`WrlResourceProvider`.

What the expansion leaves out, as VRML draws nothing of it: PROTO
declarations; the other nodes and the routes of PROTO bodies; `IS`
mappings of events; instances of an EXTERNPROTO that can not be read; and
routes to or from a PROTO instance. Each of the last two gives a warning.
*/
class WrlPrototypeExpander {
  private:
    static const int MAXIMUM_DEPTH = 64;

    typedef java::HashMap<const WrlNode *, const WrlNode *> NodeCopies;

    /// BORROW: provider of the caller of `expand`, or null; valid during the expansion; never
    /// deleted here.
    WrlResourceProvider *providerRef;
    /// BORROW: list of the caller, where the problems are added; may be null; never deleted here.
    java::ArrayList<WrlDiagnostic> *diagnosticsRef;
    /// OWN: elements handed by `expand` to the expanded document; the rest deleted in the
    /// destructor.
    java::ArrayList<WrlNode *> nodes;
    /// OWN: elements handed by `expand` to the expanded document; the rest deleted in the
    /// destructor.
    java::ArrayList<WrlRoute *> routes;
    /// OWN: elements deleted in `WrlPrototypeExpander::~WrlPrototypeExpander`.
    java::ArrayList<WrlNode *> instances;
    /// OWN: elements deleted in `WrlPrototypeExpander::~WrlPrototypeExpander`.
    java::ArrayList<WrlDocument *> libraries;
    /// BORROW: elements owned by the `libraries` list; null for a document that can not be read.
    java::HashMap<java::String, const WrlDocument *> librariesByUrl;
    /// BORROW: prototypes owned by the document of the caller or by those of `libraries`; never deleted
    /// here.
    java::HashMap<const WrlPrototype *, java::String> baseUrls;
    /// BORROW: elements owned by the documents of `libraries`; null for a prototype not found.
    java::HashMap<const WrlPrototype *, const WrlPrototype *> resolutions;

    /// BORROW: `inProviderRef`: provider of the caller of `expand`, or null; must outlive this
    /// expander; never deleted here.
    /// BORROW: `inDiagnosticsRef`: list of the caller, where the problems are added; may be null;
    /// never deleted here.
    WrlPrototypeExpander(WrlResourceProvider *inProviderRef, java::ArrayList<WrlDiagnostic> *inDiagnosticsRef);

    void report(WrlDiagnosticSeverity severity, int line, const java::String &message);
    void registerPrototypes(const WrlDocument &document, const java::String &url);
    /// BORROW (return): document of the `libraries` list, or null; valid while this expander lives;
    /// never deleted by the caller.
    const WrlDocument *loadLibrary(const java::String &url, int line);
    /// BORROW: `externalRef`: prototype owned by its document; also a key of `resolutions` during
    /// the expansion.
    /// BORROW (return): prototype of a document of `libraries`, or null; valid while this expander
    /// lives; never deleted by the caller.
    const WrlPrototype *resolve(const WrlPrototype *externalRef, int line);

    /// ARENA: `nodeRef`: node of the source document, or of a document of `libraries`; valid during
    /// the expansion.
    /// BORROW: `instanceRef`, `copiesRef`: valid during the call; never deleted here.
    /// ARENA (return): node of the `nodes` list of the expander; deleted with the expanded
    /// document; may be null.
    const WrlNode *copyNode(
        const WrlNode *nodeRef, const WrlNode *instanceRef, NodeCopies *copiesRef, int depth,
        const java::String &rename);
    /// BORROW: `nodeRef`, `instanceRef`, `copiesRef`: valid during the call; never deleted here.
    /// ARENA (return): node of the `nodes` list of the expander; deleted with the expanded
    /// document.
    const WrlNode *copyBuiltIn(
        const WrlNode *nodeRef, const WrlNode *instanceRef, NodeCopies *copiesRef, int depth,
        const java::String &rename);
    /// BORROW: `nodeRef`, `instanceRef`, `copiesRef`: valid during the call; never deleted here.
    /// ARENA (return): node of the `nodes` list of the expander; deleted with the expanded
    /// document; may be null.
    const WrlNode *expandInstance(
        const WrlNode *nodeRef, const WrlNode *instanceRef, NodeCopies *copiesRef, int depth,
        const java::String &rename);
    /// BORROW: `instanceRef`, `copiesRef`: valid during the call; never deleted here.
    WrlFieldValue copyValue(const WrlFieldValue &value, const WrlNode *instanceRef, NodeCopies *copiesRef, int depth);
    /// BORROW: `routeRef`, `copiesRef`: valid during the call; never deleted here.
    /// ARENA (return): route of the `routes` list; deleted with the expanded document; null if left
    /// out.
    WrlRoute *copyRoute(const WrlRoute *routeRef, NodeCopies *copiesRef);

  public:
    ~WrlPrototypeExpander();
    WrlPrototypeExpander(const WrlPrototypeExpander &) = delete;
    WrlPrototypeExpander &operator=(const WrlPrototypeExpander &) = delete;

    /**
    @param baseUrl the URL of the document, to resolve the relative URLs of
    its EXTERNPROTOs
    @param providerRef may be nullptr: then no EXTERNPROTO is expanded
    @param diagnosticsRef where problems are added; may be nullptr
    @return the expanded document, to be deleted by the caller; it shares
    nothing with the given one
    */
    /// BORROW: `providerRef`: provider of the caller, or null; valid during the expansion; never
    /// deleted here.
    /// BORROW: `diagnosticsRef`: list of the caller, where the problems are added; may be null;
    /// never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static WrlDocument *expand(
        const WrlDocument &document,
        const java::String &baseUrl,
        WrlResourceProvider *providerRef,
        java::ArrayList<WrlDiagnostic> *diagnosticsRef);
};

#endif
