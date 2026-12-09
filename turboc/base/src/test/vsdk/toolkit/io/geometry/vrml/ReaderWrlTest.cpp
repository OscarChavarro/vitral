#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "java/lang/String.h"
#include "java/lang/StringBuilder.h"
#include <stdio.h>
#include <stdlib.h>
#include "java/io/ByteArrayOutputStream.h"
#include "java/io/File.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/vrml/ReaderWrl.h"
#include "vsdk/toolkit/io/geometry/vrml/WriterWrl.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlPrototypeExpander.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlBuiltInNodeTypes.h"
#include "vsdk/toolkit/io/geometry/vrml/_WrlParser.h"

const char *const SCENES = VITRAL_REPOSITORY_ROOT "/etc/geometry/vrml";
const char *const SOURCES = VITRAL_REPOSITORY_ROOT "/turboc/base/src/main/vsdk/toolkit/io/geometry/vrml";

/// Files of the test machine
class FileProvider : public WrlResourceProvider {
  public:
    PersistenceElement *open(const String &url)
    {
        return FilePersistenceElement::open(url.c_str(), FilePersistenceElement::OPEN_READ);
    }
};

static String
diagnosticsText(const ArrayList<WrlDiagnostic> &diagnostics)
{
    String text;
    for ( long i = 0; i < diagnostics.size(); i++ ) {
        text += diagnostics.get(i).toString().c_str();
        text += "\n";
    }
    return text;
}

static WrlDocument *
readText(const String &text, ArrayList<WrlDiagnostic> *diagnostics)
{
    FilePersistenceElement *source = FilePersistenceElement::ofBytes(
        ((const unsigned char *)(text.c_str())), text.length());
    WrlDocument *document = ReaderWrl::readDocument(source, diagnostics);
    delete source;
    return document;
}

static WrlDocument *
readFile(const String &path, ArrayList<WrlDiagnostic> *diagnostics)
{
    FilePersistenceElement *source = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if ( source == NULL ) {
        return NULL;
    }
    WrlDocument *document = ReaderWrl::readDocument(source, diagnostics);
    delete source;
    return document;
}

static String
readBytes(const String &path)
{
    FilePersistenceElement *source = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    StringBuilder text;
    if ( source == NULL ) {
        return text.toString();
    }
    int value = 0;
    while ( source->readUInt8(&value) == PERSISTENCE_OK ) {
        text.append(((char)(value)));
    }
    delete source;
    return text.toString();
}

static String
write(const WrlDocument &document, int significantDigits = 0)
{
    ByteArrayOutputStream output;
    FilePersistenceElement *target = new FilePersistenceElement(&output);
    EXPECT_TRUE(WriterWrl::writeDocument(document, target, significantDigits));
    delete target;
    // The text of the bytes, which have no zero
    output.write(0);
    return String(((const char *)(output.toByteArray())));
}

static ArrayList<String>
filesIn(const String &directory, const char *extension)
{
    ArrayList<String> names = File(directory.c_str()).list();
    ArrayList<String> files;
    long i;
    for ( i = 0; i < names.size(); i++ ) {
        const String &name = names.get(i);
        String suffix = extension;
        if ( name.length() > suffix.length() && name.endsWith(suffix) ) {
            files.add(directory + "/" + name);
        }
    }
    files.sort(_NaturalOrderComparator<String>());
    return files;
}

/// Writes, reads back and writes again: the two texts are the same
static void
expectStableRoundTrip(const WrlDocument &document, const String &name)
{
    String first = write(document);
    ArrayList<WrlDiagnostic> diagnostics;
    WrlDocument *again = readText(first, &diagnostics);
    ASSERT_NE(again, NULL);
    EXPECT_FALSE(ReaderWrl::hasErrors(diagnostics));
    EXPECT_TRUE(String(write(*again)).equals(first));
    EXPECT_EQ(again->getNodeCount(), document.getNodeCount());
    delete again;
}


TEST(ReaderWrlTest, BuiltInTableHasEveryVrml97NodeType)
{
    EXPECT_EQ(WrlBuiltInNodeTypes::getCount(), 54);
    const WrlNodeType *extrusion = WrlBuiltInNodeTypes::find("Extrusion");
    ASSERT_NE(extrusion, NULL);
    const WrlFieldDeclaration *crossSection = extrusion->findDeclaration("crossSection");
    ASSERT_NE(crossSection, NULL);
    EXPECT_EQ(crossSection->getType(), WRL_MFVEC2F);
    EXPECT_EQ(crossSection->getValue().getValueCount(), 5);
    const WrlNodeType *navigation = WrlBuiltInNodeTypes::find("NavigationInfo");
    ASSERT_NE(navigation, NULL);
    EXPECT_EQ(navigation->findDeclaration("type")->getValue().getStringCount(), 2);
    EXPECT_TRUE(navigation->findDeclaration("type")->getValue().getString(0).equals("WALK"));
    const WrlNodeType *shape = WrlBuiltInNodeTypes::find("Shape");
    ASSERT_NE(shape, NULL);
    EXPECT_EQ(shape->getDeclarationCount(), 2);
    EXPECT_TRUE(WrlBuiltInNodeTypes::find("Script")->isScript());
    EXPECT_EQ(WrlBuiltInNodeTypes::find("Teapot"), NULL);
    const WrlNodeType *transform = WrlBuiltInNodeTypes::find("Transform");
    ASSERT_NE(transform, NULL);
    EXPECT_NE(transform->findEventIn("set_translation"), NULL);
    EXPECT_NE(transform->findEventIn("addChildren"), NULL);
    EXPECT_NE(transform->findEventOut("translation_changed"), NULL);
    EXPECT_EQ(transform->findEventOut("bboxSize"), NULL);
}

TEST(ReaderWrlTest, ReadsValuesDefaultsAndDefUse)
{
    ArrayList<WrlDiagnostic> diagnostics;
    WrlDocument *document = readText(
        "#VRML V2.0 utf8\n"
        "DEF ball Transform { translation 1,2 3 children [ Shape { geometry Sphere { radius 2.5 } } ] }\n"
        "Transform { children USE ball }\n",
        &diagnostics);
    ASSERT_NE(document, NULL);
    EXPECT_EQ(diagnostics.size(), 0);
    ArrayList<const WrlNode *> roots = document->getRootNodes();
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
    EXPECT_TRUE(_WrlParser::convertNumber("0x1F", TRUE, &value));
    EXPECT_EQ(value, 31.0);
    EXPECT_TRUE(_WrlParser::convertNumber("-12", TRUE, &value));
    EXPECT_EQ(value, -12.0);
    EXPECT_FALSE(_WrlParser::convertNumber("1.5", TRUE, &value));
    EXPECT_TRUE(_WrlParser::convertNumber(".5e+1", FALSE, &value));
    EXPECT_EQ(value, 5.0);
    EXPECT_TRUE(_WrlParser::convertNumber("7.", FALSE, &value));
    EXPECT_EQ(value, 7.0);
    EXPECT_FALSE(_WrlParser::convertNumber("1e", FALSE, &value));
    EXPECT_FALSE(_WrlParser::convertNumber("-", FALSE, &value));
    EXPECT_FALSE(_WrlParser::convertNumber("1.2.3", FALSE, &value));
    EXPECT_TRUE(WriterWrl::formatNumber(10.0, 0).equals("10"));
    EXPECT_TRUE(WriterWrl::formatNumber(0.1, 0).equals("0.1"));
    EXPECT_TRUE(WriterWrl::formatNumber(1.0e7, 0).equals("1E7"));
    EXPECT_TRUE(WriterWrl::formatNumber(1.0 / 3.0, 4).equals("0.3333"));
}

TEST(ReaderWrlTest, ReadsAndRewritesEveryTestScene)
{
    ArrayList<String> files = filesIn(SCENES, ".wrl");
    ASSERT_GE(files.size(), 15);
    long k;
    for ( k = 0; k < files.size(); k++ ) {
        const String &file = files.get(k);
        ArrayList<WrlDiagnostic> diagnostics;
        WrlDocument *document = readFile(file, &diagnostics);
        ASSERT_NE(document, NULL);
        EXPECT_FALSE(ReaderWrl::hasErrors(diagnostics));
        expectStableRoundTrip(*document, file);
        delete document;
    }
}

/// Each file says, in a comment `# expect-error: line N: text`, the line and the start of its first error
TEST(ReaderWrlTest, ReportsTheExpectedErrorOfEachErrorScene)
{
    ArrayList<String> files = filesIn(String(SCENES) + "/errors", ".wrl");
    ASSERT_GE(files.size(), 15);
    long k;
    for ( k = 0; k < files.size(); k++ ) {
        const String &file = files.get(k);
        String text = readBytes(file);
        const String marker = "# expect-error: line ";
        int at = text.indexOf(marker);
        ASSERT_NE(at, -1);
        int lineEnd = text.indexOf('\n', at);
        String expectation = text.substring(at + marker.length(), lineEnd);
        int line = atoi(expectation.c_str());
        String message = expectation.substring(expectation.indexOf(": ") + 2);
        int comment = message.indexOf(" (");
        if ( comment != -1 ) {
            message = message.substring(0, comment);
        }

        ArrayList<WrlDiagnostic> diagnostics;
        WrlDocument *document = readText(text, &diagnostics);
        delete document;
        const WrlDiagnostic *first = NULL;
        long i;
        for ( i = 0; i < diagnostics.size() && first == NULL; i++ ) {
            if ( diagnostics.get(i).isError() ) {
                first = &diagnostics.get(i);
            }
        }
        ASSERT_NE(first, NULL);
        EXPECT_EQ(first->getLine(), line);
        EXPECT_TRUE(first->getMessage().startsWith(message.c_str()));
    }
}

TEST(ReaderWrlTest, KeepsPrototypesRoutesAndScripts)
{
    ArrayList<WrlDiagnostic> diagnostics;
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
    ASSERT_NE(document, NULL);
    EXPECT_EQ(diagnostics.size(), 0);
    EXPECT_EQ(document->getPrototypeCount(), 1);
    EXPECT_EQ(document->getRouteCount(), 2);
    const WrlPrototype *ball = document->getPrototype(0);
    ASSERT_NE(ball->getFirstNode(), NULL);
    EXPECT_TRUE(ball->getFirstNode()->getTypeName().equals("Transform"));
    ArrayList<const WrlNode *> roots = document->getRootNodes();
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
    ArrayList<WrlDiagnostic> diagnostics;
    WrlDocument *document = readText(
        "#VRML V2.0 utf8\n"
        "Group { children [ DEF a Shape { geometry Box { size 1 2 3 } } USE a ] }\n"
        "PixelTexture { image 2 1 3 0xFF0000 0x00FF00 }\n",
        &diagnostics);
    ASSERT_NE(document, NULL);
    String text = write(*document);
    EXPECT_NE(text.indexOf("DEF a Shape"), -1);
    EXPECT_NE(text.indexOf("USE a"), -1);
    EXPECT_NE(text.indexOf("size 1 2 3"), -1);
    EXPECT_NE(text.indexOf("0xFF0000 0x00FF00"), -1);
    delete document;
}

/**
Optional: the examples of Annex D and the NIST conformance files, in the
directory named by VITRAL_VRML_CORPUS (not searched recursively). Each
valid file must round trip, before and after expanding its prototypes
*/
TEST(ReaderWrlTest, ReadsAnExternalCorpusWhenGiven)
{
    const char *corpus = getenv("VITRAL_VRML_CORPUS");
    if ( corpus == NULL ) {
        // VITRAL_VRML_CORPUS is not set
        GTEST_SKIP();
    }
    ArrayList<String> files = filesIn(corpus, ".wrl");
    int failures = 0;
    long k;
    for ( k = 0; k < files.size(); k++ ) {
        const String &file = files.get(k);
        ArrayList<WrlDiagnostic> diagnostics;
        WrlDocument *document = readFile(file, &diagnostics);
        if ( document == NULL || ReaderWrl::hasErrors(diagnostics) ) {
            failures++;
            fprintf(stderr, "%s\n%s", file.c_str(), diagnosticsText(diagnostics).c_str());
        }
        if ( document != NULL ) {
            expectStableRoundTrip(*document, file);
        }
        if ( document != NULL && !ReaderWrl::hasErrors(diagnostics) ) {
            FileProvider provider;
            ArrayList<WrlDiagnostic> expansion;
            WrlDocument *expanded = WrlPrototypeExpander::expand(*document, file.c_str(), &provider, &expansion);
            EXPECT_FALSE(ReaderWrl::hasErrors(expansion));
            expectStableRoundTrip(*expanded, file + " (expanded)");
            delete expanded;
        }
        delete document;
    }
    EXPECT_EQ(failures, 0);
}

/// The parser reaches data only through PersistenceElement; the file resource adapter performs file I/O.
TEST(ReaderWrlTest, PackageUsesNoFileOrStreamCalls)
{
    const char *const forbidden[] = {
        "fopen", "fclose", "fread", "fwrite", "fprintf", "fscanf", "fgets", "fputs", "FILE *",
        "std::ifstream", "std::ofstream", "std::fstream", "<fstream>", "<iostream>", "java/io/",
        "::open(", " open(", " read(", " write(", " close(", "FilePersistenceElement::open", NULL
    };
    ArrayList<String> files = filesIn(SOURCES, ".cpp");
    ArrayList<String> headers = filesIn(SOURCES, ".h");
    long k;
    for ( k = 0; k < headers.size(); k++ ) {
        files.add(headers.get(k));
    }
    ASSERT_GE(files.size(), 30);
    for ( k = 0; k < files.size(); k++ ) {
        const String &file = files.get(k);
        String name = file.substring(file.lastIndexOf('/') + 1);
        if ( name.equals("WrlFileResourceProvider.cpp") || name.equals("WrlFileResourceProvider.h") ) {
            continue;
        }
        String text = readBytes(file);
        int i;
        for ( i = 0; forbidden[i] != NULL; i++ ) {
            EXPECT_EQ(text.indexOf(forbidden[i]), -1);
        }
    }
}

VITRAL_TEST_MAIN()
