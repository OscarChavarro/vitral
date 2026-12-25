#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/ReaderWrl.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlPrototypeExpander.h"

WrlPrototypeExpander::WrlPrototypeExpander(
    WrlResourceProvider *inProviderRef,
    java::ArrayList<WrlDiagnostic> *inDiagnosticsRef):
    providerRef(inProviderRef),
    diagnosticsRef(inDiagnosticsRef),
    nodes(),
    routes(),
    instances(),
    libraries(),
    librariesByUrl(),
    baseUrls(),
    resolutions()
{
}

WrlPrototypeExpander::~WrlPrototypeExpander()
{
    for ( long i = 0; i < routes.size(); i++ ) {
        delete routes.get(i);
    }
    for ( long i = 0; i < nodes.size(); i++ ) {
        delete nodes.get(i);
    }
    for ( long i = 0; i < instances.size(); i++ ) {
        delete instances.get(i);
    }
    for ( long i = 0; i < libraries.size(); i++ ) {
        delete libraries.get(i);
    }
}

WrlDocument *
WrlPrototypeExpander::expand(
    const WrlDocument &document,
    const java::String &baseUrl,
    WrlResourceProvider *providerRef,
    java::ArrayList<WrlDiagnostic> *diagnosticsRef)
{
    WrlPrototypeExpander expander(providerRef, diagnosticsRef);
    expander.registerPrototypes(document, baseUrl);
    NodeCopies copies;
    java::ArrayList<WrlStatement> statements;
    for ( int i = 0; i < document.getStatementCount(); i++ ) {
        const WrlStatement &statement = document.getStatement(i);
        if ( statement.getKind() == WRL_NODE_STATEMENT ) {
            /// ARENA: node of the `nodes` list of the expander; deleted with the expanded document.
            const WrlNode *copyRef = expander.copyNode(statement.getNode(), nullptr, &copies, 0, java::String());
            if ( copyRef != nullptr ) {
                statements.add(WrlStatement::ofNode(copyRef));
            }
        } else if ( statement.getKind() == WRL_ROUTE_STATEMENT ) {
            /// ARENA: route of the `routes` list of the expander; deleted with the expanded
            /// document; null if left out.
            WrlRoute *routeRef = expander.copyRoute(statement.getRoute(), &copies);
            if ( routeRef != nullptr ) {
                statements.add(WrlStatement::ofRoute(routeRef));
            }
        }
    }
    /// OWN: returned to the caller.
    WrlDocument *expanded = new WrlDocument(document.getHeader(), statements, expander.nodes,
        java::ArrayList<WrlPrototype *>(), expander.routes);
    expander.nodes.clear();
    expander.routes.clear();
    return expanded;
}

void
WrlPrototypeExpander::report(WrlDiagnosticSeverity severity, int line, const java::String &message)
{
    if ( diagnosticsRef != nullptr ) {
        diagnosticsRef->add(WrlDiagnostic(severity, line, message));
    }
}

/// The prototypes of a document resolve their EXTERNPROTO URLs against its URL
void
WrlPrototypeExpander::registerPrototypes(const WrlDocument &document, const java::String &url)
{
    for ( int i = 0; i < document.getPrototypeCount(); i++ ) {
        baseUrls.put(document.getPrototype(i), url);
    }
}

/**
A document named by an EXTERNPROTO, read once; nullptr when it can not be
had or is not VRML 97 (a warning, since another URL may follow). Its
problems are reported on `line`, the one of the instance that needed it,
with their line in that document
*/
const WrlDocument *
WrlPrototypeExpander::loadLibrary(const java::String &url, int line)
{
    /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
    const WrlDocument *const *knownRef = librariesByUrl.get(url);
    if ( knownRef != nullptr ) {
        return *knownRef;
    }
    librariesByUrl.put(url, nullptr);
    /// OWN: deleted in this function after the read.
    PersistenceElement *source = providerRef == nullptr ? nullptr : providerRef->open(url);
    if ( source == nullptr ) {
        return nullptr;
    }
    java::ArrayList<WrlDiagnostic> found;
    /// OWN: handed to list `libraries`, handed to list `librariesByUrl`, returned to the caller.
    WrlDocument *library = ReaderWrl::readDocument(source, &found);
    delete source;
    if ( library == nullptr ) {
        // As a missing file: the next URL is tried (4.9.2)
        java::String reason = found.size() > 0 ? found.get(found.size() - 1).toString() : java::String();
        report(WRL_WARNING, line, url + " is not read as VRML 97 (" + reason + ")");
        return nullptr;
    }
    for ( long i = 0; i < found.size(); i++ ) {
        report(found.get(i).getSeverity(), line, java::String("in \"") + url + "\", line " +
            java::String::valueOf(found.get(i).getLine()) + ": " + found.get(i).getMessage());
    }
    libraries.add(library);
    librariesByUrl.put(url, library);
    registerPrototypes(*library, url);
    return library;
}

/**
The PROTO an EXTERNPROTO names (4.9.2): from the first of its URLs that
can be read, the PROTO named by the fragment, or the first PROTO of the
file without fragment. Its interface must hold the EXTERNPROTO's.
*/
const WrlPrototype *
WrlPrototypeExpander::resolve(const WrlPrototype *externalRef, int line)
{
    /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
    const WrlPrototype *const *knownRef = resolutions.get(externalRef);
    if ( knownRef != nullptr ) {
        return *knownRef;
    }
    /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
    const java::String *baseRef = baseUrls.get(externalRef);
    /// BORROW: result of `WrlStatement::getPrototype`; valid in this function; never deleted here.
    const WrlPrototype *foundRef = nullptr;
    for ( int i = 0; i < externalRef->getUrlCount() && foundRef == nullptr; i++ ) {
        const java::String &url = externalRef->getUrl(i);
        /// BORROW: document of the `libraries` list, deleted with this expander; null when it can
        /// not be read.
        const WrlDocument *libraryRef = loadLibrary(
            WrlResourceProvider::resolve(url, baseRef == nullptr ? java::String() : *baseRef), line);
        java::String name = WrlResourceProvider::getFragment(url);
        for ( int j = 0; libraryRef != nullptr && j < libraryRef->getStatementCount() && foundRef == nullptr; j++ ) {
            const WrlStatement &statement = libraryRef->getStatement(j);
            if ( statement.getKind() == WRL_PROTO_STATEMENT && !statement.getPrototype()->isExternal() &&
                 (name.isEmpty() || statement.getPrototype()->getName().equals(name)) ) {
                foundRef = statement.getPrototype();
            }
        }
    }
    if ( foundRef == nullptr ) {
        report(WRL_WARNING, line, java::String("EXTERNPROTO ") + externalRef->getName() +
            " is not found at any of its URLs; its instances are left out");
    } else {
        /// BORROW: result of `WrlPrototype::getNodeType`; valid in this function; never deleted
        /// here.
        const WrlNodeType *outerRef = externalRef->getNodeType();
        for ( int i = 0; i < outerRef->getDeclarationCount(); i++ ) {
            const WrlFieldDeclaration &declaration = outerRef->getDeclaration(i);
            /// BORROW: result of `WrlNodeType::findDeclaration`; valid in this function; never
            /// deleted here.
            const WrlFieldDeclaration *innerRef = foundRef->getNodeType()->findDeclaration(declaration.getName());
            if ( innerRef == nullptr || innerRef->getType() != declaration.getType() ||
                 innerRef->getAccess() != declaration.getAccess() ) {
                report(WRL_WARNING, line, java::String("EXTERNPROTO ") + externalRef->getName() + " declares " +
                    declaration.getName() + ", which its PROTO does not declare the same way");
            }
        }
    }
    resolutions.put(externalRef, foundRef);
    return foundRef;
}

/**
The copy of a node, once per node and expansion scope, so that USE gives
the same copy as its DEF; nullptr for a node that is left out
*/
const WrlNode *
WrlPrototypeExpander::copyNode(
    const WrlNode *nodeRef,
    const WrlNode *instanceRef,
    NodeCopies *copiesRef,
    int depth,
    const java::String &rename)
{
    /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
    const WrlNode *const *knownRef = copiesRef->get(nodeRef);
    if ( knownRef != nullptr ) {
        return *knownRef;
    }
    /// ARENA: node of the `nodes` list of the expander; deleted with the expanded document.
    const WrlNode *copyRef = nodeRef->getType()->getPrototype() != nullptr ?
        expandInstance(nodeRef, instanceRef, copiesRef, depth, rename) :
        copyBuiltIn(nodeRef, instanceRef, copiesRef, depth, rename);
    copiesRef->put(nodeRef, copyRef);
    return copyRef;
}

const WrlNode *
WrlPrototypeExpander::copyBuiltIn(
    const WrlNode *nodeRef,
    const WrlNode *instanceRef,
    NodeCopies *copiesRef,
    int depth,
    const java::String &rename)
{
    java::ArrayList<WrlNodeField> fields;
    for ( int i = 0; i < nodeRef->getFieldCount(); i++ ) {
        const WrlNodeField &field = nodeRef->getField(i);
        if ( !field.isMapped() ) {
            fields.add(WrlNodeField(field.getName(), copyValue(field.getValue(), instanceRef, copiesRef, depth)));
            continue;
        }
        // An IS of a field takes the value of the instance; an IS of an event has nothing to copy
        /// BORROW: result of `WrlNode::findDeclaration`; valid in this function; never deleted
        /// here.
        const WrlFieldDeclaration *declarationRef = nodeRef->findDeclaration(field.getName());
        if ( declarationRef != nullptr && declarationRef->holdsValue() && instanceRef != nullptr ) {
            WrlFieldValue value = instanceRef->getValue(field.getIsTarget());
            if ( value.isKnown() ) {
                fields.add(WrlNodeField(field.getName(), value));
            }
        }
    }

    java::ArrayList<WrlFieldDeclaration> interfaceDeclarations;
    for ( int i = 0; i < nodeRef->getInterfaceDeclarationCount(); i++ ) {
        const WrlFieldDeclaration &declaration = nodeRef->getInterfaceDeclaration(i);
        WrlFieldValue value;
        bool withValue = false;
        if ( declaration.isMapped() ) {
            if ( declaration.holdsValue() && instanceRef != nullptr ) {
                value = instanceRef->getValue(declaration.getIsTarget());
                withValue = value.isKnown();
            }
        } else if ( declaration.hasValue() ) {
            value = copyValue(declaration.getValue(), instanceRef, copiesRef, depth);
            withValue = true;
        }
        interfaceDeclarations.add(WrlFieldDeclaration(declaration.getAccess(), declaration.getType(),
            declaration.getName(), withValue, value, java::String()));
    }

    // Routes written among fields are kept outside PROTO bodies only
    java::ArrayList<WrlStatement> statements;
    for ( int i = 0; i < nodeRef->getStatementCount() && instanceRef == nullptr; i++ ) {
        const WrlStatement &statement = nodeRef->getStatement(i);
        if ( statement.getKind() == WRL_ROUTE_STATEMENT ) {
            /// ARENA: route of the `routes` list of the expander; deleted with the expanded
            /// document; null if left out.
            WrlRoute *routeRef = copyRoute(statement.getRoute(), copiesRef);
            if ( routeRef != nullptr ) {
                statements.add(WrlStatement::ofRoute(routeRef));
            }
        }
    }

    /// OWN: handed to list `nodes`, returned to the caller.
    WrlNode *copy = new WrlNode(nodeRef->getType(), rename.isEmpty() ? nodeRef->getDefName() : rename,
        fields, interfaceDeclarations, statements, nodeRef->getLine());
    nodes.add(copy);
    return copy;
}

/**
A PROTO instance: its values, IS and defaults resolved first, then the first
node of the body copied with them, in a new scope of names
*/
const WrlNode *
WrlPrototypeExpander::expandInstance(
    const WrlNode *nodeRef,
    const WrlNode *instanceRef,
    NodeCopies *copiesRef,
    int depth,
    const java::String &rename)
{
    if ( depth >= MAXIMUM_DEPTH ) {
        report(WRL_ERROR, nodeRef->getLine(), java::String("prototypes nest more than ") +
            java::String::valueOf(MAXIMUM_DEPTH) + " deep at " + nodeRef->getTypeName() +
            "; the instance is left out");
        return nullptr;
    }
    /// BORROW: result of `WrlNodeType::getPrototype`, result of `WrlPrototypeExpander::resolve`;
    /// valid in this function; never deleted here.
    const WrlPrototype *prototypeRef = nodeRef->getType()->getPrototype();
    if ( prototypeRef->isExternal() ) {
        prototypeRef = resolve(prototypeRef, nodeRef->getLine());
    }
    if ( prototypeRef == nullptr || prototypeRef->getFirstNode() == nullptr ) {
        return nullptr;
    }

    /// BORROW: result of `WrlPrototype::getNodeType`; valid in this function; never deleted here.
    const WrlNodeType *typeRef = prototypeRef->getNodeType();
    java::ArrayList<WrlNodeField> values;
    for ( int i = 0; i < typeRef->getDeclarationCount(); i++ ) {
        const WrlFieldDeclaration &declaration = typeRef->getDeclaration(i);
        if ( !declaration.holdsValue() ) {
            continue;
        }
        /// BORROW: result of `WrlNode::findField`; valid in this function; never deleted here.
        const WrlNodeField *fieldRef = nodeRef->findField(declaration.getName());
        WrlFieldValue value;
        if ( fieldRef == nullptr ) {
            NodeCopies defaults;
            value = copyValue(declaration.getValue(), nullptr, &defaults, depth + 1);
        } else if ( fieldRef->isMapped() ) {
            value = instanceRef == nullptr ? WrlFieldValue() : instanceRef->getValue(fieldRef->getIsTarget());
        } else if ( fieldRef->getValue().getType() == declaration.getType() ) {
            value = copyValue(fieldRef->getValue(), instanceRef, copiesRef, depth);
        }
        if ( value.isKnown() ) {
            values.add(WrlNodeField(declaration.getName(), value));
        }
    }
    /// OWN: handed to list `instances`.
    WrlNode *resolved = new WrlNode(typeRef, java::String(), values, java::ArrayList<WrlFieldDeclaration>(),
        java::ArrayList<WrlStatement>(), nodeRef->getLine());
    instances.add(resolved);

    NodeCopies body;
    return copyNode(prototypeRef->getFirstNode(), resolved, &body, depth + 1,
        nodeRef->hasDefName() ? nodeRef->getDefName() : rename);
}

WrlFieldValue
WrlPrototypeExpander::copyValue(const WrlFieldValue &value, const WrlNode *instanceRef, NodeCopies *copiesRef, int depth)
{
    if ( value.getNodeCount() == 0 ) {
        return value;
    }
    java::ArrayList<const WrlNode *> copied;
    for ( int i = 0; i < value.getNodeCount(); i++ ) {
        /// ARENA: node of the `nodes` list of the expander; deleted with the expanded document.
        const WrlNode *copyRef = copyNode(value.getNode(i), instanceRef, copiesRef, depth, java::String());
        if ( copyRef != nullptr ) {
            copied.add(copyRef);
        }
    }
    return WrlFieldValue::ofNodes(value.getType(), copied);
}

/// The route between the copies of its nodes; nullptr when a node is left out or is a PROTO instance
WrlRoute *
WrlPrototypeExpander::copyRoute(const WrlRoute *routeRef, NodeCopies *copiesRef)
{
    /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
    const WrlNode *const *fromRef = copiesRef->get(routeRef->getFromNode());
    /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
    const WrlNode *const *toRef = copiesRef->get(routeRef->getToNode());
    if ( fromRef == nullptr || toRef == nullptr || *fromRef == nullptr || *toRef == nullptr ||
         routeRef->getFromNode()->getType()->getPrototype() != nullptr ||
         routeRef->getToNode()->getType()->getPrototype() != nullptr ) {
        report(WRL_WARNING, routeRef->getLine(), java::String("ROUTE ") + routeRef->getFromEvent() + " TO " +
            routeRef->getToEvent() + " involves a PROTO instance or a left out node, and is left out");
        return nullptr;
    }
    /// OWN: handed to list `routes`, returned to the caller.
    WrlRoute *copy = new WrlRoute(*fromRef, routeRef->getFromEvent(), *toRef, routeRef->getToEvent(), routeRef->getLine());
    routes.add(copy);
    return copy;
}
