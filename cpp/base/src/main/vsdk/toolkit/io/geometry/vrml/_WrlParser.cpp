#include <cstdlib>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/WrlBuiltInNodeTypes.h"
#include "vsdk/toolkit/io/geometry/vrml/_WrlParser.h"

//= _WrlScope ================================================================

_WrlScope::_WrlScope(const java::ArrayList<WrlFieldDeclaration> *inInterfaceDeclarationsRef):
    names(),
    types(),
    interfaceDeclarationsRef(inInterfaceDeclarationsRef)
{
}

void
_WrlScope::define(const java::String &name, const WrlNode *nodeRef)
{
    names.put(name, nodeRef);
}

const WrlNode *
_WrlScope::findName(const java::String &name) const
{
    /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
    const WrlNode *const *nodeRef = names.get(name);
    return nodeRef == nullptr ? nullptr : *nodeRef;
}

void
_WrlScope::declareType(const WrlNodeType *typeRef)
{
    types.put(typeRef->getName(), typeRef);
}

const WrlNodeType *
_WrlScope::findType(const java::String &name) const
{
    /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
    const WrlNodeType *const *typeRef = types.get(name);
    return typeRef == nullptr ? nullptr : *typeRef;
}

const java::ArrayList<WrlFieldDeclaration> *
_WrlScope::getInterfaceDeclarations() const
{
    return interfaceDeclarationsRef;
}

//= Helpers ===================================================================

namespace {

java::String
quoted(const java::String &text)
{
    return java::String("\"") + text + "\"";
}

/// What a token is, for messages
java::String
describe(const _WrlToken &token)
{
    switch ( token.getKind() ) {
      case WRL_TOKEN_END:
        return java::String("the end of the file");
      case WRL_TOKEN_STRING:
        return java::String("the string ") + quoted(token.getText());
      default:
        return quoted(token.getText());
    }
}

/// VRML 97, 4.8.3: which inner access an interface access may be IS-mapped to
bool
isMappable(WrlFieldAccess inner, WrlFieldAccess outer)
{
    if ( outer == WRL_EXPOSED_FIELD ) {
        return inner == WRL_EXPOSED_FIELD;
    }
    if ( inner == WRL_EXPOSED_FIELD ) {
        return true;
    }
    return inner == outer;
}

/// BORROW: `accessRef`: valid during the call; never deleted here.
bool
accessFromName(const java::String &name, WrlFieldAccess *accessRef)
{
    for ( int i = WRL_FIELD; i <= WRL_EVENT_OUT; i++ ) {
        WrlFieldAccess candidate = static_cast<WrlFieldAccess>(i);
        if ( name.equals(WrlFieldDeclaration::getAccessName(candidate)) ) {
            *accessRef = candidate;
            return true;
        }
    }
    return false;
}

bool
isDigit(char c)
{
    return c >= '0' && c <= '9';
}

int
hexDigit(char c)
{
    if ( c >= '0' && c <= '9' ) {
        return c - '0';
    }
    if ( c >= 'a' && c <= 'f' ) {
        return c - 'a' + 10;
    }
    if ( c >= 'A' && c <= 'F' ) {
        return c - 'A' + 10;
    }
    return -1;
}

}

//= _WrlParser ================================================================

_WrlParser::_WrlParser(PersistenceElement *sourceRef, java::ArrayList<WrlDiagnostic> *inDiagnosticsRef):
    tokenizer(sourceRef),
    diagnosticsRef(inDiagnosticsRef),
    failed(false),
    nodes(),
    prototypes(),
    routes(),
    scopes()
{
}

_WrlParser::~_WrlParser()
{
    deleteOwned();
    for ( long i = 0; i < scopes.size(); i++ ) {
        delete scopes.get(i);
    }
}

void
_WrlParser::deleteOwned()
{
    for ( long i = 0; i < routes.size(); i++ ) {
        delete routes.get(i);
    }
    for ( long i = 0; i < nodes.size(); i++ ) {
        delete nodes.get(i);
    }
    for ( long i = 0; i < prototypes.size(); i++ ) {
        delete prototypes.get(i);
    }
    routes.clear();
    nodes.clear();
    prototypes.clear();
}

void
_WrlParser::report(WrlDiagnosticSeverity severity, int line, const java::String &message)
{
    if ( diagnosticsRef != nullptr ) {
        diagnosticsRef->add(WrlDiagnostic(severity, line, message));
    }
}

void
_WrlParser::fail(int line, const java::String &message)
{
    if ( !failed ) {
        report(WRL_ERROR, line, message);
    }
    failed = true;
}

void
_WrlParser::failAt(const _WrlToken &token, const java::String &expected)
{
    if ( token.getKind() == WRL_TOKEN_ERROR ) {
        fail(token.getLine(), token.getText());
    } else {
        fail(token.getLine(), expected + ", found " + describe(token));
    }
}

bool
_WrlParser::expect(const char *symbolRef, const char *contextRef)
{
    _WrlToken token = tokenizer.next();
    if ( token.is(symbolRef) ) {
        return true;
    }
    failAt(token, java::String("\"") + symbolRef + "\" expected " + contextRef);
    return false;
}

bool
_WrlParser::expectWord(java::String *wordRef, const char *whatRef)
{
    _WrlToken token = tokenizer.next();
    if ( token.getKind() == WRL_TOKEN_WORD ) {
        *wordRef = token.getText();
        return true;
    }
    failAt(token, java::String(whatRef) + " expected");
    return false;
}

_WrlScope *
_WrlParser::currentScope() const
{
    return scopes.get(scopes.size() - 1);
}

const WrlNodeType *
_WrlParser::findType(const java::String &name) const
{
    for ( long i = scopes.size() - 1; i >= 0; i-- ) {
        /// BORROW: result of `_WrlScope::findType`; valid in this function; never deleted here.
        const WrlNodeType *typeRef = scopes.get(i)->findType(name);
        if ( typeRef != nullptr ) {
            return typeRef;
        }
    }
    return WrlBuiltInNodeTypes::find(name);
}

//= Statements ================================================================

WrlDocument *
_WrlParser::parseDocument()
{
    java::String header = tokenizer.readFirstLine();
    if ( !header.startsWith(WrlDocument::getDefaultHeader()) ) {
        if ( header.startsWith("#VRML") ) {
            fail(1, java::String("unsupported header ") + quoted(header) +
                ": only VRML 97 (#VRML V2.0 utf8) is read");
        } else {
            fail(1, java::String("missing #VRML V2.0 utf8 header"));
        }
        return nullptr;
    }
    scopes.add(new _WrlScope(nullptr));
    java::ArrayList<WrlStatement> statements;
    parseStatements(&statements, false);
    if ( tokenizer.hasReadFailed() ) {
        fail(0, java::String("the data could not be read"));
    }
    if ( failed ) {
        deleteOwned();
        return nullptr;
    }
    /// OWN: returned to the caller.
    WrlDocument *document = new WrlDocument(header, statements, nodes, prototypes, routes);
    nodes.clear();
    prototypes.clear();
    routes.clear();
    return document;
}

bool
_WrlParser::parseInterfaceTable(java::ArrayList<WrlNodeType *> *typesRef)
{
    scopes.add(new _WrlScope(nullptr));
    while ( !failed && tokenizer.peek().getKind() != WRL_TOKEN_END ) {
        java::String name;
        if ( !expectWord(&name, "a node type name") || !expect("[", "after the node type name") ) {
            break;
        }
        java::ArrayList<WrlFieldDeclaration> declarations;
        while ( !failed && !tokenizer.peek().is("]") ) {
            _WrlToken access = tokenizer.next();
            parseDeclaration(access, &declarations, true, false, true);
        }
        if ( !failed && expect("]", "at the end of the interface") ) {
            typesRef->add(new WrlNodeType(name, declarations, nullptr, name.equals("Script")));
        }
    }
    deleteOwned();
    return !failed;
}

void
_WrlParser::parseStatements(java::ArrayList<WrlStatement> *statementsRef, bool inProtoBody)
{
    while ( !failed ) {
        _WrlToken token = tokenizer.peek();
        if ( token.getKind() == WRL_TOKEN_END ) {
            if ( inProtoBody ) {
                fail(token.getLine(), java::String("end of file inside a PROTO body"));
            }
            return;
        }
        if ( token.is("}") ) {
            if ( !inProtoBody ) {
                fail(token.getLine(), java::String("unexpected \"}\""));
            }
            return;
        }
        parseStatement(statementsRef);
    }
}

void
_WrlParser::parseStatement(java::ArrayList<WrlStatement> *statementsRef)
{
    _WrlToken token = tokenizer.peek();
    if ( token.is("PROTO") ) {
        tokenizer.next();
        parseProto(token.getLine(), statementsRef);
    } else if ( token.is("EXTERNPROTO") ) {
        tokenizer.next();
        parseExternProto(token.getLine(), statementsRef);
    } else if ( token.is("ROUTE") ) {
        tokenizer.next();
        parseRoute(token.getLine(), statementsRef);
    } else {
        /// ARENA: node of the `nodes` list of this parser; deleted with the document; null if
        /// skipped.
        const WrlNode *nodeRef = nullptr;
        if ( parseNodeStatement(&nodeRef) && nodeRef != nullptr ) {
            statementsRef->add(WrlStatement::ofNode(nodeRef));
        }
    }
}

/**
`nodeRef`, `DEF name node` or `USE name`. *node is nullptr (and true is
returned) for a node that was reported and skipped
*/
bool
_WrlParser::parseNodeStatement(const WrlNode **nodeRef)
{
    *nodeRef = nullptr;
    _WrlToken token = tokenizer.next();
    if ( token.is("DEF") ) {
        java::String name;
        if ( !expectWord(&name, "a name after DEF") ) {
            return false;
        }
        _WrlToken typeToken = tokenizer.next();
        if ( !parseNode(name, typeToken, nodeRef) ) {
            return false;
        }
        if ( *nodeRef != nullptr ) {
            currentScope()->define(name, *nodeRef);
        }
        return true;
    }
    if ( token.is("USE") ) {
        java::String name;
        if ( !expectWord(&name, "a name after USE") ) {
            return false;
        }
        *nodeRef = currentScope()->findName(name);
        if ( *nodeRef == nullptr ) {
            report(WRL_ERROR, token.getLine(), java::String("USE of the undefined name ") + name);
        }
        return true;
    }
    return parseNode(java::String(), token, nodeRef);
}

bool
_WrlParser::parseNode(const java::String &defName, const _WrlToken &typeToken, const WrlNode **nodeRef)
{
    *nodeRef = nullptr;
    if ( typeToken.getKind() != WRL_TOKEN_WORD || typeToken.is("NULL") || typeToken.is("IS") ) {
        failAt(typeToken, java::String("a node expected"));
        return false;
    }
    /// BORROW: result of `_WrlParser::findType`; valid in this function; never deleted here.
    const WrlNodeType *typeRef = findType(typeToken.getText());
    if ( !expect("{", "after the node type") ) {
        return false;
    }
    if ( typeRef == nullptr ) {
        report(WRL_ERROR, typeToken.getLine(), java::String("unknown node type ") + typeToken.getText());
        skipBlock("{", "}");
        return !failed;
    }

    java::ArrayList<WrlNodeField> fields;
    java::ArrayList<WrlFieldDeclaration> interfaceDeclarations;
    java::ArrayList<WrlStatement> statements;
    while ( !failed ) {
        _WrlToken token = tokenizer.peek();
        if ( token.is("}") ) {
            tokenizer.next();
            break;
        }
        if ( token.getKind() == WRL_TOKEN_END ) {
            fail(token.getLine(), java::String("end of file inside the node ") + typeRef->getName());
            break;
        }
        parseNodeBodyElement(typeRef, &fields, &interfaceDeclarations, &statements);
    }
    if ( failed ) {
        return false;
    }
    /// OWN: ownership passes to the `nodes` list, and then to the document.
    WrlNode *created = new WrlNode(typeRef, defName, fields, interfaceDeclarations, statements,
        typeToken.getLine());
    nodes.add(created);
    *nodeRef = created;
    return true;
}

void
_WrlParser::parseNodeBodyElement(
    const WrlNodeType *typeRef,
    java::ArrayList<WrlNodeField> *fieldsRef,
    java::ArrayList<WrlFieldDeclaration> *interfaceDeclarationsRef,
    java::ArrayList<WrlStatement> *statementsRef)
{
    _WrlToken token = tokenizer.next();
    if ( token.getKind() != WRL_TOKEN_WORD ) {
        failAt(token, java::String("a field of ") + typeRef->getName() + " expected");
        return;
    }
    if ( token.is("PROTO") ) {
        parseProto(token.getLine(), statementsRef);
        return;
    }
    if ( token.is("EXTERNPROTO") ) {
        parseExternProto(token.getLine(), statementsRef);
        return;
    }
    if ( token.is("ROUTE") ) {
        parseRoute(token.getLine(), statementsRef);
        return;
    }
    WrlFieldAccess access;
    if ( typeRef->isScript() && accessFromName(token.getText(), &access) ) {
        parseDeclaration(token, interfaceDeclarationsRef, true, true, false);
        return;
    }

    const java::String &name = token.getText();
    /// BORROW: result of `WrlNodeType::findDeclaration`, result of `WrlNodeType::findEventIn`,
    /// result of `WrlNodeType::findEventOut`; valid in this function; never deleted here.
    const WrlFieldDeclaration *declarationRef = typeRef->findDeclaration(name);
    if ( declarationRef == nullptr ) {
        declarationRef = WrlNodeType::findIn(*interfaceDeclarationsRef, name);
    }
    if ( tokenizer.peek().is("IS") ) {
        tokenizer.next();
        java::String target;
        if ( !expectWord(&target, "an interface name after IS") ) {
            return;
        }
        if ( declarationRef == nullptr ) {
            declarationRef = typeRef->findEventIn(name);
        }
        if ( declarationRef == nullptr ) {
            declarationRef = typeRef->findEventOut(name);
        }
        if ( declarationRef == nullptr ) {
            report(WRL_ERROR, token.getLine(), typeRef->getName() + " has no field or event " + name);
        } else if ( checkIsTarget(*declarationRef, name, token.getLine(), target) ) {
            fieldsRef->add(WrlNodeField(name, target));
        }
        return;
    }
    if ( declarationRef == nullptr ) {
        report(WRL_ERROR, token.getLine(), typeRef->getName() + " has no field " + name);
        skipValue();
        return;
    }
    if ( !declarationRef->holdsValue() ) {
        fail(token.getLine(), java::String(WrlFieldDeclaration::getAccessName(declarationRef->getAccess())) +
            " " + name + " of " + typeRef->getName() + " can not have a value");
        return;
    }
    WrlFieldValue value;
    if ( !parseValue(declarationRef->getType(), &value) ) {
        return;
    }
    for ( long i = 0; i < fieldsRef->size(); i++ ) {
        if ( fieldsRef->get(i).getName().equals(name) ) {
            report(WRL_WARNING, token.getLine(), java::String("field ") + name +
                " is written twice; the last value is used");
            break;
        }
    }
    fieldsRef->add(WrlNodeField(name, value));
}

/**
One interface declaration, its access keyword already read: `field type
name value`, `eventIn type name`, and in a Script inside a PROTO body
`... IS name`
*/
bool
_WrlParser::parseDeclaration(
    const _WrlToken &accessToken,
    java::ArrayList<WrlFieldDeclaration> *declarationsRef,
    bool withValues,
    bool mayMap,
    bool exposedAllowed)
{
    WrlFieldAccess access;
    if ( accessToken.getKind() != WRL_TOKEN_WORD || !accessFromName(accessToken.getText(), &access) ) {
        failAt(accessToken, java::String("field, exposedField, eventIn or eventOut expected"));
        return false;
    }
    if ( access == WRL_EXPOSED_FIELD && !exposedAllowed ) {
        report(WRL_ERROR, accessToken.getLine(), java::String("a Script can not declare an exposedField"));
    }
    java::String typeName;
    java::String name;
    if ( !expectWord(&typeName, "a field type") ) {
        return false;
    }
    WrlFieldTypeId type = WrlFieldType::fromName(typeName);
    if ( type == WRL_UNKNOWN_FIELD_TYPE ) {
        fail(accessToken.getLine(), java::String("unknown field type ") + typeName);
        return false;
    }
    if ( !expectWord(&name, "a field name") ) {
        return false;
    }
    if ( WrlNodeType::findIn(*declarationsRef, name) != nullptr ) {
        report(WRL_ERROR, accessToken.getLine(), java::String("the interface declares ") + name + " twice");
    }
    if ( mayMap && tokenizer.peek().is("IS") ) {
        tokenizer.next();
        java::String target;
        if ( !expectWord(&target, "an interface name after IS") ) {
            return false;
        }
        WrlFieldDeclaration inner(access, type, name, false, WrlFieldValue(), java::String());
        if ( checkIsTarget(inner, name, accessToken.getLine(), target) ) {
            declarationsRef->add(WrlFieldDeclaration(access, type, name, false, WrlFieldValue(), target));
        }
        return !failed;
    }
    WrlFieldValue value;
    bool hasValue = false;
    if ( withValues && (access == WRL_FIELD || access == WRL_EXPOSED_FIELD) ) {
        if ( !parseValue(type, &value) ) {
            return false;
        }
        hasValue = true;
    }
    declarationsRef->add(WrlFieldDeclaration(access, type, name, hasValue, value, java::String()));
    return true;
}

/// VRML 97, 4.8.3: the interface declares the target, with the same type and a compatible access
bool
_WrlParser::checkIsTarget(
    const WrlFieldDeclaration &inner,
    const java::String &innerName,
    int line,
    const java::String &target)
{
    /// BORROW: result of `_WrlScope::getInterfaceDeclarations`; valid in this function; never
    /// deleted here.
    const java::ArrayList<WrlFieldDeclaration> *interfaceDeclarationsRef =
        currentScope()->getInterfaceDeclarations();
    if ( interfaceDeclarationsRef == nullptr ) {
        report(WRL_ERROR, line, java::String("IS outside a PROTO body"));
        return false;
    }
    /// BORROW: result of `WrlNodeType::findIn`; valid in this function; never deleted here.
    const WrlFieldDeclaration *outerRef = WrlNodeType::findIn(*interfaceDeclarationsRef, target);
    if ( outerRef == nullptr ) {
        report(WRL_ERROR, line, java::String("IS refers to ") + target +
            ", which the PROTO interface does not declare");
        return false;
    }
    if ( outerRef->getType() != inner.getType() ) {
        report(WRL_ERROR, line, java::String("IS maps ") + WrlFieldType::getName(inner.getType()) + " " +
            innerName + " to the " + WrlFieldType::getName(outerRef->getType()) + " " +
            WrlFieldDeclaration::getAccessName(outerRef->getAccess()) + " " + target);
        return false;
    }
    if ( !isMappable(inner.getAccess(), outerRef->getAccess()) ) {
        report(WRL_ERROR, line, java::String("IS can not map the ") +
            WrlFieldDeclaration::getAccessName(inner.getAccess()) + " " + innerName + " to the " +
            WrlFieldDeclaration::getAccessName(outerRef->getAccess()) + " " + target);
        return false;
    }
    return true;
}

void
_WrlParser::parseProto(int line, java::ArrayList<WrlStatement> *statementsRef)
{
    java::String name;
    if ( !expectWord(&name, "a PROTO name") || !expect("[", "after the PROTO name") ) {
        return;
    }
    java::ArrayList<WrlFieldDeclaration> declarations;
    while ( !failed && !tokenizer.peek().is("]") ) {
        _WrlToken access = tokenizer.next();
        parseDeclaration(access, &declarations, true, false, true);
    }
    if ( failed || !expect("]", "at the end of the PROTO interface") ||
         !expect("{", "at the start of the PROTO body") ) {
        return;
    }
    /// OWN: handed to list `scopes`, deleted in this function.
    _WrlScope *scope = new _WrlScope(&declarations);
    scopes.add(scope);
    java::ArrayList<WrlStatement> body;
    parseStatements(&body, true);
    scopes.remove(scopes.size() - 1);
    delete scope;
    if ( failed || !expect("}", "at the end of the PROTO body") ) {
        return;
    }
    bool hasNode = false;
    for ( long i = 0; i < body.size(); i++ ) {
        if ( body.get(i).getKind() == WRL_NODE_STATEMENT ) {
            hasNode = true;
        }
    }
    if ( !hasNode ) {
        report(WRL_ERROR, line, java::String("the PROTO ") + name + " has no node in its body");
    }
    /// OWN: handed to list `prototypes`, handed to `prototypeRef`.
    WrlPrototype *prototype = new WrlPrototype(name, declarations, body, line);
    prototypes.add(prototype);
    currentScope()->declareType(prototype->getNodeType());
    statementsRef->add(WrlStatement::ofPrototype(prototype));
}

void
_WrlParser::parseExternProto(int line, java::ArrayList<WrlStatement> *statementsRef)
{
    java::String name;
    if ( !expectWord(&name, "an EXTERNPROTO name") || !expect("[", "after the EXTERNPROTO name") ) {
        return;
    }
    java::ArrayList<WrlFieldDeclaration> declarations;
    while ( !failed && !tokenizer.peek().is("]") ) {
        _WrlToken access = tokenizer.next();
        parseDeclaration(access, &declarations, false, false, true);
    }
    if ( failed || !expect("]", "at the end of the EXTERNPROTO interface") ) {
        return;
    }
    WrlFieldValue urls;
    if ( !parseValue(WRL_MFSTRING, &urls) ) {
        return;
    }
    java::ArrayList<java::String> urlList;
    for ( int i = 0; i < urls.getStringCount(); i++ ) {
        urlList.add(urls.getString(i));
    }
    /// OWN: handed to list `prototypes`, handed to `prototypeRef`.
    WrlPrototype *prototype = new WrlPrototype(name, declarations, urlList, line);
    prototypes.add(prototype);
    currentScope()->declareType(prototype->getNodeType());
    statementsRef->add(WrlStatement::ofPrototype(prototype));
}

void
_WrlParser::parseRoute(int line, java::ArrayList<WrlStatement> *statementsRef)
{
    java::String fromName;
    java::String fromEvent;
    java::String toName;
    java::String toEvent;
    if ( !expectWord(&fromName, "a node name after ROUTE") || !expect(".", "after the node name") ||
         !expectWord(&fromEvent, "an eventOut name") || !expect("TO", "in the ROUTE") ||
         !expectWord(&toName, "a node name after TO") || !expect(".", "after the node name") ||
         !expectWord(&toEvent, "an eventIn name") ) {
        return;
    }
    /// BORROW: result of `_WrlScope::findName`; valid in this function; never deleted here.
    const WrlNode *fromRef = currentScope()->findName(fromName);
    /// BORROW: result of `_WrlScope::findName`; valid in this function; never deleted here.
    const WrlNode *toRef = currentScope()->findName(toName);
    if ( fromRef == nullptr ) {
        report(WRL_ERROR, line, java::String("ROUTE from the undefined node ") + fromName);
    }
    if ( toRef == nullptr ) {
        report(WRL_ERROR, line, java::String("ROUTE to the undefined node ") + toName);
    }
    if ( fromRef == nullptr || toRef == nullptr ) {
        return;
    }
    /// BORROW: result of `WrlNode::findEventOut`; valid in this function; never deleted here.
    const WrlFieldDeclaration *outRef = fromRef->findEventOut(fromEvent);
    /// BORROW: result of `WrlNode::findEventIn`; valid in this function; never deleted here.
    const WrlFieldDeclaration *inRef = toRef->findEventIn(toEvent);
    if ( outRef == nullptr ) {
        report(WRL_ERROR, line, java::String("ROUTE from ") + fromName + "." + fromEvent +
            ", which is not an eventOut of " + fromRef->getTypeName());
    }
    if ( inRef == nullptr ) {
        report(WRL_ERROR, line, java::String("ROUTE to ") + toName + "." + toEvent +
            ", which is not an eventIn of " + toRef->getTypeName());
    }
    if ( outRef == nullptr || inRef == nullptr ) {
        return;
    }
    if ( outRef->getType() != inRef->getType() ) {
        report(WRL_ERROR, line, java::String("ROUTE from ") + WrlFieldType::getName(outRef->getType()) +
            " to " + WrlFieldType::getName(inRef->getType()));
        return;
    }
    /// OWN: handed to list `routes`, handed to `routeRef`.
    WrlRoute *route = new WrlRoute(fromRef, fromEvent, toRef, toEvent, line);
    routes.add(route);
    statementsRef->add(WrlStatement::ofRoute(route));
}

//= Values ====================================================================

bool
_WrlParser::parseValue(WrlFieldTypeId type, WrlFieldValue *valueRef)
{
    java::ArrayList<double> numbers;
    java::ArrayList<java::String> strings;
    java::ArrayList<const WrlNode *> nodeList;
    if ( WrlFieldType::isMultiple(type) ) {
        WrlFieldTypeId single = WrlFieldType::getSingleType(type);
        if ( tokenizer.peek().is("[") ) {
            tokenizer.next();
            while ( !failed && !tokenizer.peek().is("]") ) {
                if ( tokenizer.peek().getKind() == WRL_TOKEN_END ) {
                    fail(tokenizer.peek().getLine(), java::String("end of file inside a list of values"));
                    return false;
                }
                if ( !parseSingle(single, &numbers, &strings, &nodeList, true) ) {
                    return false;
                }
            }
            if ( failed ) {
                return false;
            }
            tokenizer.next();
        } else if ( !parseSingle(single, &numbers, &strings, &nodeList, false) ) {
            return false;
        }
    } else if ( !parseSingle(type, &numbers, &strings, &nodeList, false) ) {
        return false;
    }
    *valueRef = WrlFieldValue(type, numbers, strings, nodeList);
    return !failed;
}

bool
_WrlParser::parseSingle(
    WrlFieldTypeId single,
    java::ArrayList<double> *numbersRef,
    java::ArrayList<java::String> *stringsRef,
    java::ArrayList<const WrlNode *> *nodeListRef,
    bool inList)
{
    /// BORROW: result of `WrlFieldType::getName`; valid in this function; never deleted here.
    const char *typeNameRef = WrlFieldType::getName(single);
    double number = 0.0;
    switch ( single ) {
      case WRL_SFBOOL: {
        _WrlToken token = tokenizer.next();
        if ( token.is("TRUE") || token.is("FALSE") ) {
            numbersRef->add(token.is("TRUE") ? 1.0 : 0.0);
            return true;
        }
        failAt(token, java::String("SFBool value expected (TRUE or FALSE)"));
        return false;
      }
      case WRL_SFSTRING: {
        _WrlToken token = tokenizer.next();
        if ( token.getKind() == WRL_TOKEN_STRING ) {
            stringsRef->add(token.getText());
            return true;
        }
        failAt(token, java::String("SFString value expected"));
        return false;
      }
      case WRL_SFNODE: {
        if ( tokenizer.peek().is("NULL") ) {
            _WrlToken token = tokenizer.next();
            if ( inList ) {
                report(WRL_WARNING, token.getLine(), java::String("NULL in a list of nodes is ignored"));
            }
            return true;
        }
        /// ARENA: node of the `nodes` list of this parser; deleted with the document; null if
        /// skipped.
        const WrlNode *nodeRef = nullptr;
        if ( !parseNodeStatement(&nodeRef) ) {
            return false;
        }
        if ( nodeRef != nullptr ) {
            nodeListRef->add(nodeRef);
        }
        return true;
      }
      case WRL_SFIMAGE: {
        double size[3];
        int line = tokenizer.peek().getLine();
        for ( int i = 0; i < 3; i++ ) {
            if ( !parseNumber(true, typeNameRef, &size[i]) ) {
                return false;
            }
            numbersRef->add(size[i]);
        }
        if ( size[0] < 0 || size[1] < 0 || size[2] < 0 || size[2] > 4 ) {
            fail(line, java::String("SFImage needs a width, a height and 0 to 4 components"));
            return false;
        }
        long pixels = static_cast<long>(size[0]) * static_cast<long>(size[1]);
        for ( long i = 0; i < pixels; i++ ) {
            if ( tokenizer.peek().getKind() != WRL_TOKEN_NUMBER ) {
                fail(line, java::String("SFImage of ") +
                    java::String::valueOf(static_cast<long>(size[0])) + " x " +
                    java::String::valueOf(static_cast<long>(size[1])) + " pixels has " +
                    java::String::valueOf(i) + " pixel values");
                return false;
            }
            if ( !parseNumber(true, typeNameRef, &number) ) {
                return false;
            }
            numbersRef->add(number);
        }
        return true;
      }
      case WRL_SFINT32:
        if ( !parseNumber(true, typeNameRef, &number) ) {
            return false;
        }
        numbersRef->add(number);
        return true;
      default:
        for ( int i = 0; i < WrlFieldType::getComponents(single); i++ ) {
            if ( !parseNumber(false, typeNameRef, &number) ) {
                return false;
            }
            numbersRef->add(number);
        }
        return true;
    }
}

bool
_WrlParser::parseNumber(bool integer, const char *typeNameRef, double *valueRef)
{
    _WrlToken token = tokenizer.next();
    if ( token.getKind() == WRL_TOKEN_NUMBER && convertNumber(token.getText(), integer, valueRef) ) {
        return true;
    }
    failAt(token, java::String(typeNameRef) + " value expected");
    return false;
}

bool
_WrlParser::convertNumber(const java::String &text, bool integer, double *valueRef)
{
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char *sRef = text.c_str();
    int n = text.length();
    int i = 0;
    bool negative = false;
    if ( i < n && (sRef[i] == '+' || sRef[i] == '-') ) {
        negative = sRef[i] == '-';
        i++;
    }
    if ( integer ) {
        double accumulated = 0.0;
        int digits = 0;
        if ( i + 1 < n && sRef[i] == '0' && (sRef[i + 1] == 'x' || sRef[i + 1] == 'X') ) {
            for ( i += 2; i < n && hexDigit(sRef[i]) >= 0; i++, digits++ ) {
                accumulated = accumulated * 16.0 + hexDigit(sRef[i]);
            }
        } else {
            for ( ; i < n && isDigit(sRef[i]); i++, digits++ ) {
                accumulated = accumulated * 10.0 + (sRef[i] - '0');
            }
        }
        if ( digits == 0 || i != n ) {
            return false;
        }
        *valueRef = negative ? -accumulated : accumulated;
        return true;
    }
    int digits = 0;
    for ( ; i < n && isDigit(sRef[i]); i++ ) {
        digits++;
    }
    if ( i < n && sRef[i] == '.' ) {
        for ( i++; i < n && isDigit(sRef[i]); i++ ) {
            digits++;
        }
    }
    if ( digits == 0 ) {
        return false;
    }
    if ( i < n && (sRef[i] == 'e' || sRef[i] == 'E') ) {
        i++;
        if ( i < n && (sRef[i] == '+' || sRef[i] == '-') ) {
            i++;
        }
        int exponentDigits = 0;
        for ( ; i < n && isDigit(sRef[i]); i++ ) {
            exponentDigits++;
        }
        if ( exponentDigits == 0 ) {
            return false;
        }
    }
    if ( i != n ) {
        return false;
    }
    /// BORROW: position inside the parsed text; valid during this call.
    char *endRef = nullptr;
    *valueRef = std::strtod(sRef, &endRef);
    return endRef == sRef + n;
}

/// Skips the value of an unknown field: a list, a node, or a run of atoms
void
_WrlParser::skipValue()
{
    _WrlToken token = tokenizer.peek();
    if ( token.is("[") ) {
        tokenizer.next();
        skipBlock("[", "]");
        return;
    }
    if ( token.getKind() == WRL_TOKEN_WORD ) {
        tokenizer.next();
        if ( token.is("TRUE") || token.is("FALSE") || token.is("NULL") ) {
            return;
        }
        if ( token.is("USE") ) {
            tokenizer.next();
            return;
        }
        if ( token.is("DEF") ) {
            tokenizer.next();
            tokenizer.next();
        }
        if ( tokenizer.peek().is("{") ) {
            tokenizer.next();
            skipBlock("{", "}");
        }
        return;
    }
    while ( tokenizer.peek().getKind() == WRL_TOKEN_NUMBER || tokenizer.peek().getKind() == WRL_TOKEN_STRING ) {
        tokenizer.next();
    }
}

/// Skips up to the close that matches an open already read
void
_WrlParser::skipBlock(const char *openRef, const char *closeRef)
{
    int depth = 1;
    while ( depth > 0 && !failed ) {
        _WrlToken token = tokenizer.next();
        if ( token.getKind() == WRL_TOKEN_END ) {
            fail(token.getLine(), java::String("end of file inside a skipped \"") + openRef + "\" block");
        } else if ( token.getKind() == WRL_TOKEN_ERROR ) {
            fail(token.getLine(), token.getText());
        } else if ( token.is(openRef) ) {
            depth++;
        } else if ( token.is(closeRef) ) {
            depth--;
        }
    }
}
