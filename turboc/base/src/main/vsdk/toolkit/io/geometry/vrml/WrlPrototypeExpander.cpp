#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/ReaderWrl.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlPrototypeExpander.h"

WrlPrototypeExpander::WrlPrototypeExpander(
    WrlResourceProvider *inProvider,
    ArrayList<WrlDiagnostic> *inDiagnostics):
    provider(inProvider),
    diagnostics(inDiagnostics),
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
    long i;
    for ( i = 0; i < routes.size(); i++ ) {
        delete routes.get(i);
    }
    for ( i = 0; i < nodes.size(); i++ ) {
        delete nodes.get(i);
    }
    for ( i = 0; i < instances.size(); i++ ) {
        delete instances.get(i);
    }
    for ( i = 0; i < libraries.size(); i++ ) {
        delete libraries.get(i);
    }
}

WrlDocument *
WrlPrototypeExpander::expand(
    const WrlDocument &document,
    const String &baseUrl,
    WrlResourceProvider *provider,
    ArrayList<WrlDiagnostic> *diagnostics)
{
    WrlPrototypeExpander expander(provider, diagnostics);
    expander.registerPrototypes(document, baseUrl);
    NodeCopies copies;
    ArrayList<WrlStatement> statements;
    for ( int i = 0; i < document.getStatementCount(); i++ ) {
        const WrlStatement &statement = document.getStatement(i);
        if ( statement.getKind() == WRL_NODE_STATEMENT ) {
            const WrlNode *copy = expander.copyNode(statement.getNode(), NULL, &copies, 0, String());
            if ( copy != NULL ) {
                statements.add(WrlStatement::ofNode(copy));
            }
        } else if ( statement.getKind() == WRL_ROUTE_STATEMENT ) {
            WrlRoute *route = expander.copyRoute(statement.getRoute(), &copies);
            if ( route != NULL ) {
                statements.add(WrlStatement::ofRoute(route));
            }
        }
    }
    WrlDocument *expanded = new WrlDocument(document.getHeader(), statements, expander.nodes,
        ArrayList<WrlPrototype *>(), expander.routes);
    expander.nodes.clear();
    expander.routes.clear();
    return expanded;
}

void
WrlPrototypeExpander::report(WrlDiagnosticSeverity severity, int line, const String &message)
{
    if ( diagnostics != NULL ) {
        diagnostics->add(WrlDiagnostic(severity, line, message));
    }
}

/// The prototypes of a document resolve their EXTERNPROTO URLs against its URL
void
WrlPrototypeExpander::registerPrototypes(const WrlDocument &document, const String &url)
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
WrlPrototypeExpander::loadLibrary(const String &url, int line)
{
    const WrlDocument *const *known = librariesByUrl.get(url);
    if ( known != NULL ) {
        return *known;
    }
    librariesByUrl.put(url, (const WrlDocument *)NULL);
    PersistenceElement *source = provider == NULL ? NULL : provider->open(url);
    if ( source == NULL ) {
        return NULL;
    }
    ArrayList<WrlDiagnostic> found;
    WrlDocument *library = ReaderWrl::readDocument(source, &found);
    delete source;
    if ( library == NULL ) {
        // As a missing file: the next URL is tried (4.9.2)
        String reason;
        if ( found.size() > 0 ) {
            reason = found.get(found.size() - 1).toString();
        }
        report(WRL_WARNING, line, url + " is not read as VRML 97 (" + reason + ")");
        return NULL;
    }
    for ( long i = 0; i < found.size(); i++ ) {
        report(found.get(i).getSeverity(), line, String("in \"") + url + "\", line " +
            String::valueOf(found.get(i).getLine()) + ": " + found.get(i).getMessage());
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
WrlPrototypeExpander::resolve(const WrlPrototype *external, int line)
{
    const WrlPrototype *const *known = resolutions.get(external);
    if ( known != NULL ) {
        return *known;
    }
    const String *base = baseUrls.get(external);
    const WrlPrototype *found = NULL;
    for ( int i = 0; i < external->getUrlCount() && found == NULL; i++ ) {
        const String &url = external->getUrl(i);
        String baseUrl;
        if ( base != NULL ) {
            baseUrl = *base;
        }
        const WrlDocument *library = loadLibrary(
            WrlResourceProvider::resolve(url, baseUrl), line);
        String name = WrlResourceProvider::getFragment(url);
        for ( int j = 0; library != NULL && j < library->getStatementCount() && found == NULL; j++ ) {
            const WrlStatement &statement = library->getStatement(j);
            if ( statement.getKind() == WRL_PROTO_STATEMENT && !statement.getPrototype()->isExternal() &&
                 (name.isEmpty() || statement.getPrototype()->getName().equals(name)) ) {
                found = statement.getPrototype();
            }
        }
    }
    if ( found == NULL ) {
        report(WRL_WARNING, line, String("EXTERNPROTO ") + external->getName() +
            " is not found at any of its URLs; its instances are left out");
    } else {
        const WrlNodeType *outer = external->getNodeType();
        for ( int i = 0; i < outer->getDeclarationCount(); i++ ) {
            const WrlFieldDeclaration &declaration = outer->getDeclaration(i);
            const WrlFieldDeclaration *inner = found->getNodeType()->findDeclaration(declaration.getName());
            if ( inner == NULL || inner->getType() != declaration.getType() ||
                 inner->getAccess() != declaration.getAccess() ) {
                report(WRL_WARNING, line, String("EXTERNPROTO ") + external->getName() + " declares " +
                    declaration.getName() + ", which its PROTO does not declare the same way");
            }
        }
    }
    resolutions.put(external, found);
    return found;
}

/**
The copy of a node, once per node and expansion scope, so that USE gives
the same copy as its DEF; nullptr for a node that is left out
*/
const WrlNode *
WrlPrototypeExpander::copyNode(
    const WrlNode *node,
    const WrlNode *instance,
    NodeCopies *copies,
    int depth,
    const String &rename)
{
    const WrlNode *const *known = copies->get(node);
    if ( known != NULL ) {
        return *known;
    }
    const WrlNode *copy = node->getType()->getPrototype() != NULL ?
        expandInstance(node, instance, copies, depth, rename) :
        copyBuiltIn(node, instance, copies, depth, rename);
    copies->put(node, copy);
    return copy;
}

const WrlNode *
WrlPrototypeExpander::copyBuiltIn(
    const WrlNode *node,
    const WrlNode *instance,
    NodeCopies *copies,
    int depth,
    const String &rename)
{
    ArrayList<WrlNodeField> fields;
    int i;
    for ( i = 0; i < node->getFieldCount(); i++ ) {
        const WrlNodeField &field = node->getField(i);
        if ( !field.isMapped() ) {
            fields.add(WrlNodeField(field.getName(), copyValue(field.getValue(), instance, copies, depth)));
            continue;
        }
        // An IS of a field takes the value of the instance; an IS of an event has nothing to copy
        const WrlFieldDeclaration *declaration = node->findDeclaration(field.getName());
        if ( declaration != NULL && declaration->holdsValue() && instance != NULL ) {
            WrlFieldValue value = instance->getValue(field.getIsTarget());
            if ( value.isKnown() ) {
                fields.add(WrlNodeField(field.getName(), value));
            }
        }
    }

    ArrayList<WrlFieldDeclaration> interfaceDeclarations;
    for ( i = 0; i < node->getInterfaceDeclarationCount(); i++ ) {
        const WrlFieldDeclaration &declaration = node->getInterfaceDeclaration(i);
        WrlFieldValue value;
        BOOLEAN withValue = FALSE;
        if ( declaration.isMapped() ) {
            if ( declaration.holdsValue() && instance != NULL ) {
                value = instance->getValue(declaration.getIsTarget());
                withValue = value.isKnown();
            }
        } else if ( declaration.hasValue() ) {
            value = copyValue(declaration.getValue(), instance, copies, depth);
            withValue = TRUE;
        }
        interfaceDeclarations.add(WrlFieldDeclaration(declaration.getAccess(), declaration.getType(),
            declaration.getName(), withValue, value, String()));
    }

    // Routes written among fields are kept outside PROTO bodies only
    ArrayList<WrlStatement> statements;
    for ( i = 0; i < node->getStatementCount() && instance == NULL; i++ ) {
        const WrlStatement &statement = node->getStatement(i);
        if ( statement.getKind() == WRL_ROUTE_STATEMENT ) {
            WrlRoute *route = copyRoute(statement.getRoute(), copies);
            if ( route != NULL ) {
                statements.add(WrlStatement::ofRoute(route));
            }
        }
    }

    WrlNode *copy = new WrlNode(node->getType(), rename.isEmpty() ? node->getDefName() : rename,
        fields, interfaceDeclarations, statements, node->getLine());
    nodes.add(copy);
    return copy;
}

/**
A PROTO instance: its values, IS and defaults resolved first, then the first
node of the body copied with them, in a new scope of names
*/
const WrlNode *
WrlPrototypeExpander::expandInstance(
    const WrlNode *node,
    const WrlNode *instance,
    NodeCopies *copies,
    int depth,
    const String &rename)
{
    if ( depth >= MAXIMUM_DEPTH ) {
        report(WRL_ERROR, node->getLine(), String("prototypes nest more than ") +
            String::valueOf(MAXIMUM_DEPTH) + " deep at " + node->getTypeName() +
            "; the instance is left out");
        return NULL;
    }
    const WrlPrototype *prototype = node->getType()->getPrototype();
    if ( prototype->isExternal() ) {
        prototype = resolve(prototype, node->getLine());
    }
    if ( prototype == NULL || prototype->getFirstNode() == NULL ) {
        return NULL;
    }

    const WrlNodeType *type = prototype->getNodeType();
    ArrayList<WrlNodeField> values;
    for ( int i = 0; i < type->getDeclarationCount(); i++ ) {
        const WrlFieldDeclaration &declaration = type->getDeclaration(i);
        if ( !declaration.holdsValue() ) {
            continue;
        }
        const WrlNodeField *field = node->findField(declaration.getName());
        WrlFieldValue value;
        if ( field == NULL ) {
            NodeCopies defaults;
            value = copyValue(declaration.getValue(), NULL, &defaults, depth + 1);
        } else if ( field->isMapped() ) {
            if ( instance == NULL ) {
                value = WrlFieldValue();
            } else {
                value = instance->getValue(field->getIsTarget());
            }
        } else if ( field->getValue().getType() == declaration.getType() ) {
            value = copyValue(field->getValue(), instance, copies, depth);
        }
        if ( value.isKnown() ) {
            values.add(WrlNodeField(declaration.getName(), value));
        }
    }
    WrlNode *resolved = new WrlNode(type, String(), values, ArrayList<WrlFieldDeclaration>(),
        ArrayList<WrlStatement>(), node->getLine());
    instances.add(resolved);

    NodeCopies body;
    return copyNode(prototype->getFirstNode(), resolved, &body, depth + 1,
        node->hasDefName() ? node->getDefName() : rename);
}

WrlFieldValue
WrlPrototypeExpander::copyValue(const WrlFieldValue &value, const WrlNode *instance, NodeCopies *copies, int depth)
{
    if ( value.getNodeCount() == 0 ) {
        return value;
    }
    ArrayList<const WrlNode *> copied;
    for ( int i = 0; i < value.getNodeCount(); i++ ) {
        const WrlNode *copy = copyNode(value.getNode(i), instance, copies, depth, String());
        if ( copy != NULL ) {
            copied.add(copy);
        }
    }
    return WrlFieldValue::ofNodes(value.getType(), copied);
}

/// The route between the copies of its nodes; nullptr when a node is left out or is a PROTO instance
WrlRoute *
WrlPrototypeExpander::copyRoute(const WrlRoute *route, NodeCopies *copies)
{
    const WrlNode *const *from = copies->get(route->getFromNode());
    const WrlNode *const *to = copies->get(route->getToNode());
    if ( from == NULL || to == NULL || *from == NULL || *to == NULL ||
         route->getFromNode()->getType()->getPrototype() != NULL ||
         route->getToNode()->getType()->getPrototype() != NULL ) {
        report(WRL_WARNING, route->getLine(), String("ROUTE ") + route->getFromEvent() + " TO " +
            route->getToEvent() + " involves a PROTO instance or a left out node, and is left out");
        return NULL;
    }
    WrlRoute *copy = new WrlRoute(*from, route->getFromEvent(), *to, route->getToEvent(), route->getLine());
    routes.add(copy);
    return copy;
}
