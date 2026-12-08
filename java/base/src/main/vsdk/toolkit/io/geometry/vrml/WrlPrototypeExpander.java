package vsdk.toolkit.io.geometry.vrml;

import java.io.IOException;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.IdentityHashMap;
import vsdk.toolkit.io.PersistenceElement;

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
public class WrlPrototypeExpander {
    private static final int MAXIMUM_DEPTH = 64;


    private WrlResourceProvider provider;

    private ArrayList<WrlDiagnostic> diagnostics;

    private ArrayList<WrlNode> nodes;

    private ArrayList<WrlRoute> routes;

    private ArrayList<WrlNode> instances;

    private ArrayList<WrlDocument> libraries;

    private HashMap<String, WrlDocument> librariesByUrl;

    private IdentityHashMap<WrlPrototype, String> baseUrls;

    private IdentityHashMap<WrlPrototype, WrlPrototype> resolutions;

    private WrlPrototypeExpander(WrlResourceProvider inProvider, ArrayList<WrlDiagnostic> inDiagnostics)
    {
        this.provider = inProvider;
        this.diagnostics = inDiagnostics;
        this.nodes = new ArrayList<WrlNode>();
        this.routes = new ArrayList<WrlRoute>();
        this.instances = new ArrayList<WrlNode>();
        this.libraries = new ArrayList<WrlDocument>();
        this.librariesByUrl = new HashMap<String, WrlDocument>();
        this.baseUrls = new IdentityHashMap<WrlPrototype, String>();
        this.resolutions = new IdentityHashMap<WrlPrototype, WrlPrototype>();
        
    }

    private void report(WrlDiagnosticSeverity severity, int line, String message)
    {
        if ( diagnostics != null ) {
            diagnostics.add(new WrlDiagnostic(severity, line, message));
        }
    }

    /**
    The prototypes of a document resolve their EXTERNPROTO URLs against its URL
    */
    private void registerPrototypes(WrlDocument document, String url)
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
    private WrlDocument loadLibrary(String url, int line)
    {
        if ( librariesByUrl.containsKey(url) ) {
            return librariesByUrl.get(url);
        }
        librariesByUrl.put(url, null);
        PersistenceElement source = provider == null ? null : provider.open(url);
        if ( source == null ) {
            return null;
        }
        ArrayList<WrlDiagnostic> found = new ArrayList<WrlDiagnostic>();
        WrlDocument library = ReaderWrl.readDocument(source, found);
        try {
            source.close();
        }
        catch ( IOException e ) {
            // The library is read already
        }
        if ( library == null ) {
            // As a missing file: the next URL is tried (4.9.2)
            String reason = found.size() > 0 ? found.get(found.size() - 1).toString() : "";
            report(WrlDiagnosticSeverity.WRL_WARNING, line, url + " is not read as VRML 97 (" + reason + ")");
            return null;
        }
        for ( int i = 0; i < found.size(); i++ ) {
            report(found.get(i).getSeverity(), line, String.valueOf("in \"") + url + "\", line " +
                String.valueOf(found.get(i).getLine()) + ": " + found.get(i).getMessage());
        }
        libraries.add(library);
        librariesByUrl.put(url, library);
        registerPrototypes(library, url);
        return library;
    }

    /**
    The PROTO an EXTERNPROTO names (4.9.2): from the first of its URLs that
    can be read, the PROTO named by the fragment, or the first PROTO of the
    file without fragment. Its interface must hold the EXTERNPROTO's.
    */
    private WrlPrototype resolve(WrlPrototype external, int line)
    {
        if ( resolutions.containsKey(external) ) {
            return resolutions.get(external);
        }
        String base = baseUrls.get(external);
        WrlPrototype found = null;
        for ( int i = 0; i < external.getUrlCount() && found == null; i++ ) {
            String url = external.getUrl(i);
            WrlDocument library = loadLibrary(
                WrlResourceProvider.resolve(url, base == null ? "" : base), line);
            String name = WrlResourceProvider.getFragment(url);
            for ( int j = 0; library != null && j < library.getStatementCount() && found == null; j++ ) {
                WrlStatement statement = library.getStatement(j);
                if ( statement.getKind() == WrlStatementKind.WRL_PROTO_STATEMENT && !statement.getPrototype().isExternal() &&
                     (name.isEmpty() || statement.getPrototype().getName().equals(name)) ) {
                    found = statement.getPrototype();
                }
            }
        }
        if ( found == null ) {
            report(WrlDiagnosticSeverity.WRL_WARNING, line, String.valueOf("EXTERNPROTO ") + external.getName() +
                " is not found at any of its URLs; its instances are left out");
        } else {
            WrlNodeType outer = external.getNodeType();
            for ( int i = 0; i < outer.getDeclarationCount(); i++ ) {
                WrlFieldDeclaration declaration = outer.getDeclaration(i);
                WrlFieldDeclaration inner = found.getNodeType().findDeclaration(declaration.getName());
                if ( inner == null || inner.getType() != declaration.getType() ||
                     inner.getAccess() != declaration.getAccess() ) {
                    report(WrlDiagnosticSeverity.WRL_WARNING, line, String.valueOf("EXTERNPROTO ") + external.getName() + " declares " +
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
    private WrlNode copyNode(WrlNode node, WrlNode instance, IdentityHashMap<WrlNode, WrlNode> copies, int depth, String rename)
    {
        if ( copies.containsKey(node) ) {
            return copies.get(node);
        }
        WrlNode copy = node.getType().getPrototype() != null ?
            expandInstance(node, instance, copies, depth, rename) :
            copyBuiltIn(node, instance, copies, depth, rename);
        copies.put(node, copy);
        return copy;
    }

    private WrlNode copyBuiltIn(WrlNode node, WrlNode instance, IdentityHashMap<WrlNode, WrlNode> copies, int depth, String rename)
    {
        ArrayList<WrlNodeField> fields = new ArrayList<WrlNodeField>();
        for ( int i = 0; i < node.getFieldCount(); i++ ) {
            WrlNodeField field = node.getField(i);
            if ( !field.isMapped() ) {
                fields.add(new WrlNodeField(field.getName(), copyValue(field.getValue(), instance, copies, depth)));
                continue;
            }
            // An IS of a field takes the value of the instance; an IS of an event has nothing to copy
            WrlFieldDeclaration declaration = node.findDeclaration(field.getName());
            if ( declaration != null && declaration.holdsValue() && instance != null ) {
                WrlFieldValue value = instance.getValue(field.getIsTarget());
                if ( value.isKnown() ) {
                    fields.add(new WrlNodeField(field.getName(), value));
                }
            }
        }

        ArrayList<WrlFieldDeclaration> interfaceDeclarations = new ArrayList<WrlFieldDeclaration>();
        for ( int i = 0; i < node.getInterfaceDeclarationCount(); i++ ) {
            WrlFieldDeclaration declaration = node.getInterfaceDeclaration(i);
            WrlFieldValue value = new WrlFieldValue();
            boolean withValue = false;
            if ( declaration.isMapped() ) {
                if ( declaration.holdsValue() && instance != null ) {
                    value = instance.getValue(declaration.getIsTarget());
                    withValue = value.isKnown();
                }
            } else if ( declaration.hasValue() ) {
                value = copyValue(declaration.getValue(), instance, copies, depth);
                withValue = true;
            }
            interfaceDeclarations.add(new WrlFieldDeclaration(declaration.getAccess(), declaration.getType(),
                declaration.getName(), withValue, value, ""));
        }

        // Routes written among fields are kept outside PROTO bodies only
        ArrayList<WrlStatement> statements = new ArrayList<WrlStatement>();
        for ( int i = 0; i < node.getStatementCount() && instance == null; i++ ) {
            WrlStatement statement = node.getStatement(i);
            if ( statement.getKind() == WrlStatementKind.WRL_ROUTE_STATEMENT ) {
                WrlRoute route = copyRoute(statement.getRoute(), copies);
                if ( route != null ) {
                    statements.add(WrlStatement.ofRoute(route));
                }
            }
        }

        WrlNode copy = new WrlNode(node.getType(), rename.isEmpty() ? node.getDefName() : rename,
            fields, interfaceDeclarations, statements, node.getLine());
        nodes.add(copy);
        return copy;
    }

    /**
    A PROTO instance: its values, IS and defaults resolved first, then the first
    node of the body copied with them, in a new scope of names
    */
    private WrlNode expandInstance(WrlNode node, WrlNode instance, IdentityHashMap<WrlNode, WrlNode> copies, int depth, String rename)
    {
        if ( depth >= MAXIMUM_DEPTH ) {
            report(WrlDiagnosticSeverity.WRL_ERROR, node.getLine(), String.valueOf("prototypes nest more than ") +
                String.valueOf(MAXIMUM_DEPTH) + " deep at " + node.getTypeName() +
                "; the instance is left out");
            return null;
        }
        WrlPrototype prototype = node.getType().getPrototype();
        if ( prototype.isExternal() ) {
            prototype = resolve(prototype, node.getLine());
        }
        if ( prototype == null || prototype.getFirstNode() == null ) {
            return null;
        }

        WrlNodeType type = prototype.getNodeType();
        ArrayList<WrlNodeField> values = new ArrayList<WrlNodeField>();
        for ( int i = 0; i < type.getDeclarationCount(); i++ ) {
            WrlFieldDeclaration declaration = type.getDeclaration(i);
            if ( !declaration.holdsValue() ) {
                continue;
            }
            WrlNodeField field = node.findField(declaration.getName());
            WrlFieldValue value = new WrlFieldValue();
            if ( field == null ) {
                IdentityHashMap<WrlNode, WrlNode> defaults = new IdentityHashMap<WrlNode, WrlNode>();
                value = copyValue(declaration.getValue(), null, defaults, depth + 1);
            } else if ( field.isMapped() ) {
                value = instance == null ? new WrlFieldValue() : instance.getValue(field.getIsTarget());
            } else if ( field.getValue().getType() == declaration.getType() ) {
                value = copyValue(field.getValue(), instance, copies, depth);
            }
            if ( value.isKnown() ) {
                values.add(new WrlNodeField(declaration.getName(), value));
            }
        }
        WrlNode resolved = new WrlNode(type, "", values, new ArrayList<WrlFieldDeclaration>(),
            new ArrayList<WrlStatement>(), node.getLine());
        instances.add(resolved);

        IdentityHashMap<WrlNode, WrlNode> body = new IdentityHashMap<WrlNode, WrlNode>();
        return copyNode(prototype.getFirstNode(), resolved, body, depth + 1,
            node.hasDefName() ? node.getDefName() : rename);
    }

    private WrlFieldValue copyValue(WrlFieldValue value, WrlNode instance, IdentityHashMap<WrlNode, WrlNode> copies, int depth)
    {
        if ( value.getNodeCount() == 0 ) {
            return value;
        }
        ArrayList<WrlNode> copied = new ArrayList<WrlNode>();
        for ( int i = 0; i < value.getNodeCount(); i++ ) {
            WrlNode copy = copyNode(value.getNode(i), instance, copies, depth, "");
            if ( copy != null ) {
                copied.add(copy);
            }
        }
        return WrlFieldValue.ofNodes(value.getType(), copied);
    }

    /**
    The route between the copies of its nodes; nullptr when a node is left out or is a PROTO instance
    */
    private WrlRoute copyRoute(WrlRoute route, IdentityHashMap<WrlNode, WrlNode> copies)
    {
        WrlNode from = copies.get(route.getFromNode());
        WrlNode to = copies.get(route.getToNode());
        if ( from == null || to == null || from == null || to == null ||
             route.getFromNode().getType().getPrototype() != null ||
             route.getToNode().getType().getPrototype() != null ) {
            report(WrlDiagnosticSeverity.WRL_WARNING, route.getLine(), String.valueOf("ROUTE ") + route.getFromEvent() + " TO " +
                route.getToEvent() + " involves a PROTO instance or a left out node, and is left out");
            return null;
        }
        WrlRoute copy = new WrlRoute(from, route.getFromEvent(), to, route.getToEvent(), route.getLine());
        routes.add(copy);
        return copy;
    }


    /**
    @param baseUrl the URL of the document, to resolve the relative URLs of
    its EXTERNPROTOs
    @param provider may be nullptr: then no EXTERNPROTO is expanded
    @param diagnostics where problems are added; may be nullptr
    @return the expanded document, to be deleted by the caller; it shares
    nothing with the given one
    */
    public static WrlDocument expand(WrlDocument document, String baseUrl, WrlResourceProvider provider, ArrayList<WrlDiagnostic> diagnostics)
    {
        WrlPrototypeExpander expander = new WrlPrototypeExpander(provider, diagnostics);
        expander.registerPrototypes(document, baseUrl);
        IdentityHashMap<WrlNode, WrlNode> copies = new IdentityHashMap<WrlNode, WrlNode>();
        ArrayList<WrlStatement> statements = new ArrayList<WrlStatement>();
        for ( int i = 0; i < document.getStatementCount(); i++ ) {
            WrlStatement statement = document.getStatement(i);
            if ( statement.getKind() == WrlStatementKind.WRL_NODE_STATEMENT ) {
                WrlNode copy = expander.copyNode(statement.getNode(), null, copies, 0, "");
                if ( copy != null ) {
                    statements.add(WrlStatement.ofNode(copy));
                }
            } else if ( statement.getKind() == WrlStatementKind.WRL_ROUTE_STATEMENT ) {
                WrlRoute route = expander.copyRoute(statement.getRoute(), copies);
                if ( route != null ) {
                    statements.add(WrlStatement.ofRoute(route));
                }
            }
        }
        WrlDocument expanded = new WrlDocument(document.getHeader(), statements, expander.nodes,
            new ArrayList<WrlPrototype>(), expander.routes);
        expander.nodes.clear();
        expander.routes.clear();
        return expanded;
    }


}
