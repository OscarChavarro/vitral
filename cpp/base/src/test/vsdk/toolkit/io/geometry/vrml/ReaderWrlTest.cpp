#include <algorithm>
#include <cstdlib>
#include <string>
#include <vector>
#include <gtest/gtest.h>
#include "java/io/ByteArrayOutputStream.h"
#include "java/io/File.h"
#include "java/io/InputStream.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/vrml/ReaderWrl.h"
#include "vsdk/toolkit/io/geometry/vrml/WriterWrl.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlPrototypeExpander.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlBuiltInNodeTypes.h"
#include "vsdk/toolkit/io/geometry/vrml/_WrlParser.h"

namespace {

const char *const SCENES = VITRAL_REPOSITORY_ROOT "/etc/geometry/vrml";
const char *const SOURCES = VITRAL_REPOSITORY_ROOT "/cpp/base/src/main/vsdk/toolkit/io/geometry/vrml";

/// Files of the test machine
class FileProvider : public WrlResourceProvider {
  public:
    PersistenceElement *open(const java::String &url) override
    {
        return FilePersistenceElement::open(url.c_str(), FilePersistenceElement::OPEN_READ);
    }
};

std::string
diagnosticsText(const java::ArrayList<WrlDiagnostic> &diagnostics)
{
    std::string text;
    for ( long i = 0; i < diagnostics.size(); i++ ) {
        text += diagnostics.get(i).toString().c_str();
        text += "\n";
    }
    return text;
}

WrlDocument *
readText(const std::string &text, java::ArrayList<WrlDiagnostic> *diagnostics)
{
    FilePersistenceElement *source = FilePersistenceElement::ofBytes(
        reinterpret_cast<const unsigned char *>(text.data()), static_cast<int>(text.size()));
    WrlDocument *document = ReaderWrl::readDocument(source, diagnostics);
    delete source;
    return document;
}

WrlDocument *
readFile(const std::string &path, java::ArrayList<WrlDiagnostic> *diagnostics)
{
    FilePersistenceElement *source = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if ( source == nullptr ) {
        return nullptr;
    }
    WrlDocument *document = ReaderWrl::readDocument(source, diagnostics);
    delete source;
    return document;
}

std::string
readBytes(const std::string &path)
{
    FilePersistenceElement *source = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    std::string text;
    if ( source == nullptr ) {
        return text;
    }
    int value = 0;
    while ( source->readUInt8(&value) == PERSISTENCE_OK ) {
        text += static_cast<char>(value);
    }
    delete source;
    return text;
}

std::string
write(const WrlDocument &document, int significantDigits = 0)
{
    java::ByteArrayOutputStream output;
    FilePersistenceElement *target = new FilePersistenceElement(&output);
    EXPECT_TRUE(WriterWrl::writeDocument(document, target, significantDigits));
    delete target;
    return std::string(reinterpret_cast<const char *>(output.toByteArray()), output.size());
}

std::vector<std::string>
filesIn(const std::string &directory, const char *extension)
{
    java::ArrayList<java::String> names = java::File(directory.c_str()).list();
    std::vector<std::string> files;
    for ( long i = 0; i < names.size(); i++ ) {
        std::string name = names.get(i).c_str();
        std::string suffix = extension;
        if ( name.size() > suffix.size() && name.compare(name.size() - suffix.size(), suffix.size(), suffix) == 0 ) {
            files.push_back(directory + "/" + name);
        }
    }
    std::sort(files.begin(), files.end());
    return files;
}

/// Writes, reads back and writes again: the two texts are the same
void
expectStableRoundTrip(const WrlDocument &document, const std::string &name)
{
    std::string first = write(document);
    java::ArrayList<WrlDiagnostic> diagnostics;
    WrlDocument *again = readText(first, &diagnostics);
    ASSERT_NE(again, nullptr) << name << "\n" << diagnosticsText(diagnostics) << first;
    EXPECT_FALSE(ReaderWrl::hasErrors(diagnostics)) << name << "\n" << diagnosticsText(diagnostics) << first;
    EXPECT_EQ(write(*again), first) << name;
    EXPECT_EQ(again->getNodeCount(), document.getNodeCount()) << name;
    delete again;
}

}

TEST(ReaderWrlTest, BuiltInTableHasEveryVrml97NodeType)
{
    EXPECT_EQ(WrlBuiltInNodeTypes::getCount(), 54);
    const WrlNodeType *extrusion = WrlBuiltInNodeTypes::find("Extrusion");
    ASSERT_NE(extrusion, nullptr);
    const WrlFieldDeclaration *crossSection = extrusion->findDeclaration("crossSection");
    ASSERT_NE(crossSection, nullptr);
    EXPECT_EQ(crossSection->getType(), WRL_MFVEC2F);
    EXPECT_EQ(crossSection->getValue().getValueCount(), 5);
    const WrlNodeType *navigation = WrlBuiltInNodeTypes::find("NavigationInfo");
    ASSERT_NE(navigation, nullptr);
    EXPECT_EQ(navigation->findDeclaration("type")->getValue().getStringCount(), 2);
    EXPECT_TRUE(navigation->findDeclaration("type")->getValue().getString(0).equals("WALK"));
    const WrlNodeType *shape = WrlBuiltInNodeTypes::find("Shape");
    ASSERT_NE(shape, nullptr);
    EXPECT_EQ(shape->getDeclarationCount(), 2);
    EXPECT_TRUE(WrlBuiltInNodeTypes::find("Script")->isScript());
    EXPECT_EQ(WrlBuiltInNodeTypes::find("Teapot"), nullptr);
    const WrlNodeType *transform = WrlBuiltInNodeTypes::find("Transform");
    ASSERT_NE(transform, nullptr);
    EXPECT_NE(transform->findEventIn("set_translation"), nullptr);
    EXPECT_NE(transform->findEventIn("addChildren"), nullptr);
    EXPECT_NE(transform->findEventOut("translation_changed"), nullptr);
    EXPECT_EQ(transform->findEventOut("bboxSize"), nullptr);
}

TEST(ReaderWrlTest, ReadsValuesDefaultsAndDefUse)
{
    java::ArrayList<WrlDiagnostic> diagnostics;
    WrlDocument *document = readText(
        "#VRML V2.0 utf8\n"
        "DEF ball Transform { translation 1,2 3 children [ Shape { geometry Sphere { radius 2.5 } } ] }\n"
        "Transform { children USE ball }\n",
        &diagnostics);
    ASSERT_NE(document, nullptr) << diagnosticsText(diagnostics);
    EXPECT_EQ(diagnostics.size(), 0);
    java::ArrayList<const WrlNode *> roots = document->getRootNodes();
    ASSERT_EQ(roots.size(), 2);
    const WrlNode *ball = roots.get(0);
    EXPECT_TRUE(ball->getDefName().equals("ball"));
    WrlFieldValue translation = ball->getValue("translation");
    ASSERT_EQ(translation.getNumberCount(), 3);
    EXPECT_EQ(translation.getNumber(2), 3.0);
    WrlFieldValue scale = ball->getValue("scale");
    ASSERT_EQ(scale.getNumberCount(), 3);
    EXPECT_EQ(scale.getNumber(0), 1.0);
    const WrlNode *shape = ball->getValue("children").getNode(0);
    const WrlNode *sphere = shape->getValue("geometry").getNode(0);
    EXPECT_EQ(sphere->getValue("radius").getNumber(0), 2.5);
    EXPECT_EQ(roots.get(1)->getValue("children").getNode(0), ball);
    delete document;
}

TEST(ReaderWrlTest, ConvertsNumbersAsAnnexA)
{
    double value = 0.0;
    EXPECT_TRUE(_WrlParser::convertNumber("0x1F", true, &value));
    EXPECT_EQ(value, 31.0);
    EXPECT_TRUE(_WrlParser::convertNumber("-12", true, &value));
    EXPECT_EQ(value, -12.0);
    EXPECT_FALSE(_WrlParser::convertNumber("1.5", true, &value));
    EXPECT_TRUE(_WrlParser::convertNumber(".5e+1", false, &value));
    EXPECT_EQ(value, 5.0);
    EXPECT_TRUE(_WrlParser::convertNumber("7.", false, &value));
    EXPECT_EQ(value, 7.0);
    EXPECT_FALSE(_WrlParser::convertNumber("1e", false, &value));
    EXPECT_FALSE(_WrlParser::convertNumber("-", false, &value));
    EXPECT_FALSE(_WrlParser::convertNumber("1.2.3", false, &value));
    EXPECT_TRUE(WriterWrl::formatNumber(10.0, 0).equals("10"));
    EXPECT_TRUE(WriterWrl::formatNumber(0.1, 0).equals("0.1"));
    EXPECT_TRUE(WriterWrl::formatNumber(1.0e7, 0).equals("1E7"));
    EXPECT_TRUE(WriterWrl::formatNumber(1.0 / 3.0, 4).equals("0.3333"));
}

TEST(ReaderWrlTest, ReadsAndRewritesEveryTestScene)
{
    std::vector<std::string> files = filesIn(SCENES, ".wrl");
    ASSERT_GE(files.size(), 15u);
    for ( const std::string &file : files ) {
        java::ArrayList<WrlDiagnostic> diagnostics;
        WrlDocument *document = readFile(file, &diagnostics);
        ASSERT_NE(document, nullptr) << file << "\n" << diagnosticsText(diagnostics);
        EXPECT_FALSE(ReaderWrl::hasErrors(diagnostics)) << file << "\n" << diagnosticsText(diagnostics);
        expectStableRoundTrip(*document, file);
        delete document;
    }
}

/// Each file says, in a comment `# expect-error: line N: text`, the line and the start of its first error
TEST(ReaderWrlTest, ReportsTheExpectedErrorOfEachErrorScene)
{
    std::vector<std::string> files = filesIn(std::string(SCENES) + "/errors", ".wrl");
    ASSERT_GE(files.size(), 15u);
    for ( const std::string &file : files ) {
        std::string text = readBytes(file);
        const std::string marker = "# expect-error: line ";
        size_t at = text.find(marker);
        ASSERT_NE(at, std::string::npos) << file;
        size_t lineEnd = text.find('\n', at);
        std::string expectation = text.substr(at + marker.size(), lineEnd - at - marker.size());
        int line = std::atoi(expectation.c_str());
        std::string message = expectation.substr(expectation.find(": ") + 2);
        size_t comment = message.find(" (");
        if ( comment != std::string::npos ) {
            message = message.substr(0, comment);
        }

        java::ArrayList<WrlDiagnostic> diagnostics;
        WrlDocument *document = readText(text, &diagnostics);
        delete document;
        const WrlDiagnostic *first = nullptr;
        for ( long i = 0; i < diagnostics.size() && first == nullptr; i++ ) {
            if ( diagnostics.get(i).isError() ) {
                first = &diagnostics.get(i);
            }
        }
        ASSERT_NE(first, nullptr) << file;
        EXPECT_EQ(first->getLine(), line) << file << "\n" << diagnosticsText(diagnostics);
        EXPECT_EQ(std::string(first->getMessage().c_str()).compare(0, message.size(), message), 0)
            << file << "\nexpected: " << message << "\n" << diagnosticsText(diagnostics);
    }
}

TEST(ReaderWrlTest, KeepsPrototypesRoutesAndScripts)
{
    java::ArrayList<WrlDiagnostic> diagnostics;
    WrlDocument *document = readText(
        "#VRML V2.0 utf8\n"
        "PROTO Ball [ field SFFloat size 1 eventIn SFVec3f moveTo ] {\n"
        "  DEF place Transform { set_translation IS moveTo children Shape { geometry Sphere { radius IS size } } }\n"
        "}\n"
        "DEF clock TimeSensor { loop TRUE }\n"
        "DEF mover PositionInterpolator { key [ 0 1 ] keyValue [ 0 0 0, 1 0 0 ] }\n"
        "DEF ball Ball { size 2 }\n"
        "DEF logic Script { eventIn SFFloat tick field SFNode target USE ball url \"javascript: function tick(v) {}\" }\n"
        "ROUTE clock.fraction_changed TO mover.set_fraction\n"
        "ROUTE mover.value_changed TO ball.moveTo\n",
        &diagnostics);
    ASSERT_NE(document, nullptr) << diagnosticsText(diagnostics);
    EXPECT_EQ(diagnostics.size(), 0) << diagnosticsText(diagnostics);
    EXPECT_EQ(document->getPrototypeCount(), 1);
    EXPECT_EQ(document->getRouteCount(), 2);
    const WrlPrototype *ball = document->getPrototype(0);
    ASSERT_NE(ball->getFirstNode(), nullptr);
    EXPECT_TRUE(ball->getFirstNode()->getTypeName().equals("Transform"));
    java::ArrayList<const WrlNode *> roots = document->getRootNodes();
    ASSERT_EQ(roots.size(), 4);
    EXPECT_EQ(roots.get(2)->getType(), ball->getNodeType());
    EXPECT_EQ(roots.get(2)->getValue("size").getNumber(0), 2.0);
    const WrlNode *script = roots.get(3);
    EXPECT_EQ(script->getInterfaceDeclarationCount(), 2);
    EXPECT_EQ(script->getValue("target").getNode(0), roots.get(2));
    expectStableRoundTrip(*document, "prototypes");
    delete document;
}

TEST(ReaderWrlTest, WritesSharedNodesWithGeneratedNames)
{
    java::ArrayList<WrlDiagnostic> diagnostics;
    WrlDocument *document = readText(
        "#VRML V2.0 utf8\n"
        "Group { children [ DEF a Shape { geometry Box { size 1 2 3 } } USE a ] }\n"
        "PixelTexture { image 2 1 3 0xFF0000 0x00FF00 }\n",
        &diagnostics);
    ASSERT_NE(document, nullptr) << diagnosticsText(diagnostics);
    std::string text = write(*document);
    EXPECT_NE(text.find("DEF a Shape"), std::string::npos) << text;
    EXPECT_NE(text.find("USE a"), std::string::npos) << text;
    EXPECT_NE(text.find("size 1 2 3"), std::string::npos) << text;
    EXPECT_NE(text.find("0xFF0000 0x00FF00"), std::string::npos) << text;
    delete document;
}

/**
Optional: the examples of Annex D and the NIST conformance files, in the
directory named by VITRAL_VRML_CORPUS (not searched recursively). Each
valid file must round trip, before and after expanding its prototypes
*/
TEST(ReaderWrlTest, ReadsAnExternalCorpusWhenGiven)
{
    const char *corpus = std::getenv("VITRAL_VRML_CORPUS");
    if ( corpus == nullptr ) {
        GTEST_SKIP() << "VITRAL_VRML_CORPUS is not set";
    }
    std::vector<std::string> files = filesIn(corpus, ".wrl");
    int failures = 0;
    for ( const std::string &file : files ) {
        java::ArrayList<WrlDiagnostic> diagnostics;
        WrlDocument *document = readFile(file, &diagnostics);
        if ( document == nullptr || ReaderWrl::hasErrors(diagnostics) ) {
            failures++;
            ADD_FAILURE() << file << "\n" << diagnosticsText(diagnostics);
        }
        if ( document != nullptr ) {
            expectStableRoundTrip(*document, file);
        }
        if ( document != nullptr && !ReaderWrl::hasErrors(diagnostics) ) {
            FileProvider provider;
            java::ArrayList<WrlDiagnostic> expansion;
            WrlDocument *expanded = WrlPrototypeExpander::expand(*document, file.c_str(), &provider, &expansion);
            EXPECT_FALSE(ReaderWrl::hasErrors(expansion)) << file << "\n" << diagnosticsText(expansion);
            expectStableRoundTrip(*expanded, file + " (expanded)");
            delete expanded;
        }
        delete document;
    }
    EXPECT_EQ(failures, 0) << "of " << files.size() << " files";
}

/// The parser reaches data only through PersistenceElement; the file resource adapter performs file I/O.
TEST(ReaderWrlTest, PackageUsesNoFileOrStreamCalls)
{
    const char *const forbidden[] = {
        "fopen", "fclose", "fread", "fwrite", "fprintf", "fscanf", "fgets", "fputs", "FILE *",
        "std::ifstream", "std::ofstream", "std::fstream", "<fstream>", "<iostream>", "java/io/",
        "::open(", " open(", " read(", " write(", " close(", "FilePersistenceElement::open", nullptr
    };
    std::vector<std::string> files = filesIn(SOURCES, ".cpp");
    std::vector<std::string> headers = filesIn(SOURCES, ".h");
    files.insert(files.end(), headers.begin(), headers.end());
    ASSERT_GE(files.size(), 30u);
    for ( const std::string &file : files ) {
        const std::string name = file.substr(file.find_last_of('/') + 1);
        if ( name == "WrlFileResourceProvider.cpp" || name == "WrlFileResourceProvider.h" ) {
            continue;
        }
        std::string text = readBytes(file);
        for ( int i = 0; forbidden[i] != nullptr; i++ ) {
            EXPECT_EQ(text.find(forbidden[i]), std::string::npos) << file << " uses " << forbidden[i];
        }
    }
}

TEST(ReaderWrlTest, SyntaxErrorsStopTheReadingWithAnError)
{
    const char *const cases[][2] = {
        { "DEF { }",
            "line 2: error: a name after DEF expected, found \"{\"\n" },
        { "DEF a",
            "line 2: error: a node expected, found the end of the file\n" },
        { "DEF a \"Box\"",
            "line 2: error: a node expected, found the string \"Box\"\n" },
        { "USE 5",
            "line 2: error: a name after USE expected, found \"5\"\n" },
        { "NULL { }",
            "line 2: error: a node expected, found \"NULL\"\n" },
        { "Group [ ]",
            "line 2: error: \"{\" expected after the node type, found \"[\"\n" },
        { "Group { 5 }",
            "line 2: error: a field of Group expected, found \"5\"\n" },
        { "Group {\nchildren [\n",
            "line 4: error: end of file inside a list of values\n" },
        { "Group { children [ 5 ] }",
            "line 2: error: a node expected, found \"5\"\n" },
        { "Group { children 5 }",
            "line 2: error: a node expected, found \"5\"\n" },
        { "Group { addChildren NULL }",
            "line 2: error: eventIn addChildren of Group can not have a value\n" },
        { "Group { children IS 5 }",
            "line 2: error: an interface name after IS expected, found \"5\"\n" },
        { "Group { nothing [ 1 [ 2 ] ",
            "line 2: error: Group has no field nothing\nline 2: error: end of file inside a skipped \"[\" block\n" },
        { "Group { nothing [ ' ] }",
            "line 2: error: Group has no field nothing\nline 2: error: unexpected character '''\n" },
        { "Group { } }",
            "line 2: error: unexpected \"}\"\n" },
        { "'",
            "line 2: error: unexpected character '''\n" },
        { "Script { mustEvaluate 1 }",
            "line 2: error: SFBool value expected (TRUE or FALSE), found \"1\"\n" },
        { "WorldInfo { title 1 }",
            "line 2: error: SFString value expected, found \"1\"\n" },
        { "WorldInfo { info [ \"a\" 1 ] }",
            "line 2: error: SFString value expected, found \"1\"\n" },
        { "Sphere { radius TRUE }",
            "line 2: error: SFFloat value expected, found \"TRUE\"\n" },
        { "PixelTexture { image 1 1 TRUE }",
            "line 2: error: SFImage value expected, found \"TRUE\"\n" },
        { "PixelTexture { image 1 1 5 0 }",
            "line 2: error: SFImage needs a width, a height and 0 to 4 components\n" },
        { "PixelTexture { image 1 1 1 0.5 }",
            "line 2: error: SFImage value expected, found \"0.5\"\n" },
        { "Switch { whichChoice 0.5 }",
            "line 2: error: SFInt32 value expected, found \"0.5\"\n" },
        { "PROTO { }",
            "line 2: error: a PROTO name expected, found \"{\"\n" },
        { "PROTO P { }",
            "line 2: error: \"[\" expected after the PROTO name, found \"{\"\n" },
        { "PROTO P [ color SFFloat r 1 ] { Group { } }",
            "line 2: error: field, exposedField, eventIn or eventOut expected, found \"color\"\n" },
        { "PROTO P [ field 5 r 1 ] { Group { } }",
            "line 2: error: a field type expected, found \"5\"\n" },
        { "PROTO P [ field SFDouble r 1 ] { Group { } }",
            "line 2: error: unknown field type SFDouble\n" },
        { "PROTO P [ field SFFloat 5 1 ] { Group { } }",
            "line 2: error: a field name expected, found \"5\"\n" },
        { "PROTO P [ field SFFloat r \"1\" ] { Group { } }",
            "line 2: error: SFFloat value expected, found the string \"1\"\n" },
        { "PROTO P [ ] [ ]",
            "line 2: error: \"{\" expected at the start of the PROTO body, found \"[\"\n" },
        { "PROTO P [ ] {\nGroup { }\n",
            "line 4: error: end of file inside a PROTO body\n" },
        { "PROTO P [ field SFFloat r 1 ] { Script { field SFFloat s IS 5 } }",
            "line 2: error: an interface name after IS expected, found \"5\"\n" },
        { "EXTERNPROTO [ ] \"a.wrl\"",
            "line 2: error: an EXTERNPROTO name expected, found \"[\"\n" },
        { "EXTERNPROTO P \"a.wrl\"",
            "line 2: error: \"[\" expected after the EXTERNPROTO name, found the string \"a.wrl\"\n" },
        { "EXTERNPROTO P [ field SFDouble r ] \"a.wrl\"",
            "line 2: error: unknown field type SFDouble\n" },
        { "EXTERNPROTO P [ ] 5",
            "line 2: error: SFString value expected, found \"5\"\n" },
        { "ROUTE a b",
            "line 2: error: \".\" expected after the node name, found \"b\"\n" }
    };
    for ( const char *const *each : cases ) {
        SCOPED_TRACE(each[0]);
        java::ArrayList<WrlDiagnostic> diagnostics;
        WrlDocument *document = readText(std::string("#VRML V2.0 utf8\n") + each[0], &diagnostics);
        EXPECT_EQ(document, nullptr);
        EXPECT_EQ(diagnosticsText(diagnostics), each[1]);
        delete document;
    }
}

TEST(ReaderWrlTest, ProblemsOfOneNodeLetTheRestBeRead)
{
    const char *const cases[][2] = {
        { "Group { children [ NULL Shape { } ] }",
            "line 2: warning: NULL in a list of nodes is ignored\n" },
        { "Sphere {\nradius 1\nradius 2 }",
            "line 4: warning: field radius is written twice; the last value is used\n" },
        { "Group { nothing [ 1 [ 2 ] 3 ] children [ ] }",
            "line 2: error: Group has no field nothing\n" },
        { "Group { nothing TRUE children [ ] }",
            "line 2: error: Group has no field nothing\n" },
        { "Group { nothing USE a children [ ] }",
            "line 2: error: Group has no field nothing\n" },
        { "Group { nothing DEF a Group { children { } } children [ ] }",
            "line 2: error: Group has no field nothing\n" },
        { "Group { nothing Shape { } children [ ] }",
            "line 2: error: Group has no field nothing\n" },
        { "Group { nothing 1 2 \"three\" children [ ] }",
            "line 2: error: Group has no field nothing\n" },
        { "PROTO P [ ] { }",
            "line 2: error: the PROTO P has no node in its body\n" },
        { "PROTO P [ field SFFloat r 1 field SFFloat r 2 ] { Group { } }",
            "line 2: error: the interface declares r twice\n" },
        { "Script { exposedField SFFloat r 1 }",
            "line 2: error: a Script can not declare an exposedField\n" },
        { "PROTO P [ field SFFloat r 1 eventIn SFFloat set_r ] { Sphere { radius IS s } }",
            "line 2: error: IS refers to s, which the PROTO interface does not declare\n" },
        { "PROTO P [ field SFFloat r 1 eventIn SFFloat set_r ] { Sphere { radius IS set_r } }",
            "line 2: error: IS can not map the field radius to the eventIn set_r\n" },
        { "PROTO P [ field SFFloat r 1 eventIn SFFloat set_r ] { Sphere { size IS r } }",
            "line 2: error: Sphere has no field or event size\n" },
        { "ROUTE a.x TO b.y",
            "line 2: error: ROUTE from the undefined node a\nline 2: error: ROUTE to the undefined node b\n" },
        { "DEF a Group { } DEF b Group { }\nROUTE a.x TO b.y",
            "line 3: error: ROUTE from a.x, which is not an eventOut of Group\nline 3: error: ROUTE to b.y, which is not an eventIn of Group\n" }
    };
    for ( const char *const *each : cases ) {
        SCOPED_TRACE(each[0]);
        java::ArrayList<WrlDiagnostic> diagnostics;
        WrlDocument *document = readText(std::string("#VRML V2.0 utf8\n") + each[0] + "\nDEF last Shape { }\n",
            &diagnostics);
        ASSERT_NE(document, nullptr) << diagnosticsText(diagnostics);
        EXPECT_EQ(diagnosticsText(diagnostics), each[1]);
        // The reading goes on after the problem
        java::ArrayList<const WrlNode *> roots = document->getRootNodes();
        ASSERT_GE(roots.size(), 1);
        EXPECT_TRUE(roots.get(roots.size() - 1)->getDefName().equals("last"));
        delete document;
    }
}

TEST(ReaderWrlTest, StatementsInsideANodeBodyAreRead)
{
    java::ArrayList<WrlDiagnostic> diagnostics;
    WrlDocument *document = readText(
        "#VRML V2.0 utf8\n"
        "DEF clock TimeSensor { }\n"
        "DEF mover PositionInterpolator { }\n"
        "Group {\n"
        "  PROTO Ball [ ] { Sphere { } }\n"
        "  EXTERNPROTO Far [ ] \"far.wrl\"\n"
        "  ROUTE clock.fraction_changed TO mover.set_fraction\n"
        "  children Shape { geometry Ball { } }\n"
        "}\n", &diagnostics);
    ASSERT_NE(document, nullptr) << diagnosticsText(diagnostics);
    EXPECT_EQ(diagnosticsText(diagnostics), "");
    const WrlNode *group = document->getRootNodes().get(2);
    ASSERT_EQ(group->getStatementCount(), 3);
    EXPECT_EQ(group->getStatement(0).getKind(), WRL_PROTO_STATEMENT);
    EXPECT_FALSE(group->getStatement(0).getPrototype()->isExternal());
    EXPECT_EQ(group->getStatement(1).getKind(), WRL_PROTO_STATEMENT);
    EXPECT_TRUE(group->getStatement(1).getPrototype()->isExternal());
    EXPECT_EQ(group->getStatement(2).getKind(), WRL_ROUTE_STATEMENT);
    const WrlNode *shape = group->getValue("children").getNode(0);
    EXPECT_TRUE(shape->getValue("geometry").getNode(0)->getTypeName().equals("Ball"));
    delete document;
}

TEST(ReaderWrlTest, ScriptFieldsMappedToAnInterfaceSurviveARoundTrip)
{
    java::ArrayList<WrlDiagnostic> diagnostics;
    WrlDocument *document = readText(
        "#VRML V2.0 utf8\n"
        "PROTO Door [ field SFFloat speed 2 eventIn SFTime open ] {\n"
        "  Script { url \"door.js\" field SFFloat rate IS speed eventIn SFTime start IS open }\n"
        "}\n", &diagnostics);
    ASSERT_NE(document, nullptr) << diagnosticsText(diagnostics);
    EXPECT_EQ(diagnosticsText(diagnostics), "");
    std::string text = write(*document);
    delete document;
    EXPECT_NE(text.find("rate IS speed"), std::string::npos) << text;
    EXPECT_NE(text.find("start IS open"), std::string::npos) << text;
    document = readText(text, &diagnostics);
    ASSERT_NE(document, nullptr) << diagnosticsText(diagnostics);
    EXPECT_EQ(write(*document), text);
    delete document;
}

namespace {

/// A stream as those of a network: without position nor length
class SequentialTextStream : public java::InputStream {
  private:
    const std::string &text;
    size_t next;

  public:
    explicit SequentialTextStream(const std::string &inText) : text(inText), next(0) {}

    int read() override { return next < text.size() ? static_cast<unsigned char>(text[next++]) : -1; }

    int read(unsigned char *buffer, int offset, int length) override {
        const int value = length > 0 ? read() : -1;
        if ( value < 0 ) {
            return -1;
        }
        buffer[offset] = static_cast<unsigned char>(value);
        return 1;
    }

    void close() override {}
};

}

TEST(ReaderWrlTest, DataWithoutKnownLengthIsReadByteByByte)
{
    // More than one block of the tokenizer
    std::string text = "#VRML V2.0 utf8\nWorldInfo { info [\n";
    for ( int i = 0; i < 3000; i++ ) {
        text += "\"line\"\n";
    }
    text += "] }\n";
    SequentialTextStream input(text);
    FilePersistenceElement source(&input);
    ASSERT_FALSE(source.isSeekable());
    java::ArrayList<WrlDiagnostic> diagnostics;
    WrlDocument *document = ReaderWrl::readDocument(&source, &diagnostics);
    ASSERT_NE(document, nullptr) << diagnosticsText(diagnostics);
    EXPECT_EQ(document->getRootNodes().get(0)->getValue("info").getStringCount(), 3000);
    delete document;
}
