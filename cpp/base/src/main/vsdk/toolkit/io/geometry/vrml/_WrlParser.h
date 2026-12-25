#ifndef __WRL_PARSER__
#define __WRL_PARSER__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlDiagnostic.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlDocument.h"
#include "vsdk/toolkit/io/geometry/vrml/_WrlTokenizer.h"

/**
A name scope of VRML 97 (4.4.3): the file, or one PROTO body. It holds the
DEF names and the PROTO types declared in it, and inside a PROTO body the
interface that IS refers to.
*/
class _WrlScope {
  private:
    /// ARENA: node of the `nodes` list of the parser; deleted with the document.
    java::HashMap<java::String, const WrlNode *> names;
    /// BORROW: elements are attributes of the prototypes of the parser; valid while the parser
    /// works.
    java::HashMap<java::String, const WrlNodeType *> types;
    /// BORROW: interface of the PROTO being parsed, a list of `parseProto`; null outside a PROTO
    /// body.
    const java::ArrayList<WrlFieldDeclaration> *interfaceDeclarationsRef;

  public:
    /// BORROW: `inInterfaceDeclarationsRef`: interface of the PROTO being parsed, or null; must
    /// outlive this scope; never deleted here.
    explicit _WrlScope(const java::ArrayList<WrlFieldDeclaration> *inInterfaceDeclarationsRef);

    /// ARENA: `nodeRef`: node of the `nodes` list of the parser; deleted with the document.
    void define(const java::String &name, const WrlNode *nodeRef);
    /// ARENA (return): node of the `nodes` list of the parser, or null; deleted with the document.
    const WrlNode *findName(const java::String &name) const;
    /// BORROW: `typeRef`: type inside a prototype of the parser; must outlive this scope; never
    /// deleted here.
    void declareType(const WrlNodeType *typeRef);
    /// BORROW (return): type inside a prototype of the parser, or null; never deleted by the
    /// caller.
    const WrlNodeType *findType(const java::String &name) const;
    /// BORROW (return): interface of the PROTO being parsed, or null; valid during its parse; never
    /// deleted by the caller.
    const java::ArrayList<WrlFieldDeclaration> *getInterfaceDeclarations() const;
};

/**
Recursive descent parser of the VRML 97 grammar (Annex A), directed by the
declared types of the fields. Problems become diagnostics: unknown nodes and
fields, undefined names and wrong IS or ROUTE types are reported and
skipped; malformed values and structure stop the parse.
*/
class _WrlParser {
  private:
    _WrlTokenizer tokenizer;
    /// BORROW: list of the caller, where the problems are added; may be null; never deleted here.
    java::ArrayList<WrlDiagnostic> *diagnosticsRef;
    bool failed;
    /// OWN: elements handed by `parseDocument` to the new document; else deleted in `deleteOwned`.
    java::ArrayList<WrlNode *> nodes;
    /// OWN: elements handed by `parseDocument` to the new document; else deleted in `deleteOwned`.
    java::ArrayList<WrlPrototype *> prototypes;
    /// OWN: elements handed by `parseDocument` to the new document; else deleted in `deleteOwned`.
    java::ArrayList<WrlRoute *> routes;
    /// OWN: elements deleted in `_WrlParser::~_WrlParser`.
    java::ArrayList<_WrlScope *> scopes;

    void report(WrlDiagnosticSeverity severity, int line, const java::String &message);
    void fail(int line, const java::String &message);
    void failAt(const _WrlToken &token, const java::String &expected);
    /// BORROW: `symbolRef`, `contextRef`: valid during the call; never deleted here.
    bool expect(const char *symbolRef, const char *contextRef);
    /// BORROW: `wordRef`, `whatRef`: valid during the call; never deleted here.
    bool expectWord(java::String *wordRef, const char *whatRef);

    /// BORROW (return): built-in type, or the type inside a prototype of this parser; null when not
    /// found; never deleted by the caller.
    const WrlNodeType *findType(const java::String &name) const;
    /// BORROW (return): last scope of the `scopes` list; valid until it is removed; never deleted
    /// by the caller.
    _WrlScope *currentScope() const;

    /// BORROW: `statementsRef`: valid during the call; never deleted here.
    void parseStatements(java::ArrayList<WrlStatement> *statementsRef, bool inProtoBody);
    /// BORROW: `statementsRef`: valid during the call; never deleted here.
    void parseStatement(java::ArrayList<WrlStatement> *statementsRef);
    /// BORROW: `nodeRef`: valid during the call; never deleted here.
    bool parseNodeStatement(const WrlNode **nodeRef);
    /// BORROW: `nodeRef`: valid during the call; never deleted here.
    bool parseNode(const java::String &defName, const _WrlToken &typeToken, const WrlNode **nodeRef);
    /// BORROW: `typeRef`, `fieldsRef`, `interfaceDeclarationsRef`, `statementsRef`: valid during
    /// the call; never deleted here.
    void parseNodeBodyElement(
        const WrlNodeType *typeRef,
        java::ArrayList<WrlNodeField> *fieldsRef,
        java::ArrayList<WrlFieldDeclaration> *interfaceDeclarationsRef,
        java::ArrayList<WrlStatement> *statementsRef);
    /// BORROW: `declarationsRef`: valid during the call; never deleted here.
    bool parseDeclaration(
        const _WrlToken &accessToken,
        java::ArrayList<WrlFieldDeclaration> *declarationsRef,
        bool withValues,
        bool mayMap,
        bool exposedAllowed);
    bool checkIsTarget(
        const WrlFieldDeclaration &inner,
        const java::String &innerName,
        int line,
        const java::String &target);
    /// BORROW: `statementsRef`: valid during the call; never deleted here.
    void parseProto(int line, java::ArrayList<WrlStatement> *statementsRef);
    /// BORROW: `statementsRef`: valid during the call; never deleted here.
    void parseExternProto(int line, java::ArrayList<WrlStatement> *statementsRef);
    /// BORROW: `statementsRef`: valid during the call; never deleted here.
    void parseRoute(int line, java::ArrayList<WrlStatement> *statementsRef);

    /// BORROW: `valueRef`: valid during the call; never deleted here.
    bool parseValue(WrlFieldTypeId type, WrlFieldValue *valueRef);
    /// BORROW: `numbersRef`, `stringsRef`, `nodeListRef`: valid during the call; never deleted
    /// here.
    bool parseSingle(
        WrlFieldTypeId single,
        java::ArrayList<double> *numbersRef,
        java::ArrayList<java::String> *stringsRef,
        java::ArrayList<const WrlNode *> *nodeListRef,
        bool inList);
    /// BORROW: `typeNameRef`, `valueRef`: valid during the call; never deleted here.
    bool parseNumber(bool integer, const char *typeNameRef, double *valueRef);
    void skipValue();
    /// BORROW: `openRef`, `closeRef`: valid during the call; never deleted here.
    void skipBlock(const char *openRef, const char *closeRef);

    void deleteOwned();

  public:
    /// BORROW: `sourceRef`: data of the caller; must outlive this parser; never deleted here.
    /// BORROW: `inDiagnosticsRef`: list of the caller, where the problems are added; may be null;
    /// never deleted here.
    explicit _WrlParser(PersistenceElement *sourceRef, java::ArrayList<WrlDiagnostic> *inDiagnosticsRef);
    ~_WrlParser();
    _WrlParser(const _WrlParser &) = delete;
    _WrlParser &operator=(const _WrlParser &) = delete;

    /// A whole file; nullptr when an error stopped the parse
    /// OWN (return): new document, or null when an error stops the parse; the caller deletes it.
    WrlDocument *parseDocument();

    /**
    A list of node interfaces, `Name [ declarations ]`, as the built-in
    table writes them. The types are new and belong to the caller.
    */
    /// BORROW: `typesRef`: valid during the call; never deleted here.
    bool parseInterfaceTable(java::ArrayList<WrlNodeType *> *typesRef);

    /// Text of a number as VRML writes it (Annex A.4): float, or int32 when `integer`
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    static bool convertNumber(const java::String &text, bool integer, double *valueRef);
};

#endif
