#ifndef __WRL_PROTOTYPE_EXPANDER__
#define __WRL_PROTOTYPE_EXPANDER__

#include "vsdk/toolkit/common/VSDK.h"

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
    enum { MAXIMUM_DEPTH = 64 };

    typedef HashMap<const WrlNode *, const WrlNode *> NodeCopies;

    WrlResourceProvider *provider;
    ArrayList<WrlDiagnostic> *diagnostics;
    ArrayList<WrlNode *> nodes;
    ArrayList<WrlRoute *> routes;
    ArrayList<WrlNode *> instances;
    ArrayList<WrlDocument *> libraries;
    HashMap<String, const WrlDocument *> librariesByUrl;
    HashMap<const WrlPrototype *, String> baseUrls;
    HashMap<const WrlPrototype *, const WrlPrototype *> resolutions;

    WrlPrototypeExpander(WrlResourceProvider *inProvider, ArrayList<WrlDiagnostic> *inDiagnostics);

    void report(WrlDiagnosticSeverity severity, int line, const String &message);
    void registerPrototypes(const WrlDocument &document, const String &url);
    const WrlDocument *loadLibrary(const String &url, int line);
    const WrlPrototype *resolve(const WrlPrototype *external, int line);

    const WrlNode *copyNode(
        const WrlNode *node, const WrlNode *instance, NodeCopies *copies, int depth,
        const String &rename);
    const WrlNode *copyBuiltIn(
        const WrlNode *node, const WrlNode *instance, NodeCopies *copies, int depth,
        const String &rename);
    const WrlNode *expandInstance(
        const WrlNode *node, const WrlNode *instance, NodeCopies *copies, int depth,
        const String &rename);
    WrlFieldValue copyValue(const WrlFieldValue &value, const WrlNode *instance, NodeCopies *copies, int depth);
    WrlRoute *copyRoute(const WrlRoute *route, NodeCopies *copies);

  public:
    ~WrlPrototypeExpander();
  private:
    WrlPrototypeExpander(const WrlPrototypeExpander &);
    WrlPrototypeExpander &operator=(const WrlPrototypeExpander &);
  public:

    /**
    @param baseUrl the URL of the document, to resolve the relative URLs of
    its EXTERNPROTOs
    @param provider may be nullptr: then no EXTERNPROTO is expanded
    @param diagnostics where problems are added; may be nullptr
    @return the expanded document, to be deleted by the caller; it shares
    nothing with the given one
    */
    static WrlDocument *expand(
        const WrlDocument &document,
        const String &baseUrl,
        WrlResourceProvider *provider,
        ArrayList<WrlDiagnostic> *diagnostics);
};

#endif
