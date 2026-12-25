package vsdk.toolkit.io.geometry.vrml;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Paths;
import java.util.ArrayList;
import java.util.Collections;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.Test;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.PersistenceElement;

import static org.assertj.core.api.Assertions.assertThat;
import static vsdk.toolkit.GTestAssertions.vitralRepositoryRoot;

class ReaderWrlTest
{
    private static final String SCENES = vitralRepositoryRoot() + "/etc/geometry/vrml";

    private static final String SOURCES = vitralRepositoryRoot() +
        "/java/base/src/main/vsdk/toolkit/io/geometry/vrml";

    /**
    Files of the test machine
    */
    private static class FileProvider extends WrlResourceProvider
    {
        @Override
        public PersistenceElement open(String url)
        {
            try {
                return new FilePersistenceElement(new File(url), FilePersistenceElement.Mode.READ);
            }
            catch ( IOException e ) {
                return null;
            }
        }
    }

    private static String diagnosticsText(ArrayList<WrlDiagnostic> diagnostics)
    {
        String text = "";
        for ( int i = 0; i < diagnostics.size(); i++ ) {
            text += diagnostics.get(i).toString();
            text += "\n";
        }
        return text;
    }

    private static WrlDocument readText(String text, ArrayList<WrlDiagnostic> diagnostics)
    {
        FilePersistenceElement source = FilePersistenceElement.ofBytes(
            text.getBytes(StandardCharsets.UTF_8));
        return ReaderWrl.readDocument(source, diagnostics);
    }

    private static WrlDocument readFile(String path, ArrayList<WrlDiagnostic> diagnostics)
    {
        try ( FilePersistenceElement source = new FilePersistenceElement(
            new File(path), FilePersistenceElement.Mode.READ) ) {
            return ReaderWrl.readDocument(source, diagnostics);
        }
        catch ( IOException e ) {
            return null;
        }
    }

    private static byte[] readBytes(String path)
    {
        try {
            return Files.readAllBytes(Paths.get(path));
        }
        catch ( IOException e ) {
            return new byte[0];
        }
    }

    private static String write(WrlDocument document)
    {
        return write(document, 0);
    }

    private static String write(WrlDocument document, int significantDigits)
    {
        ByteArrayOutputStream output = new ByteArrayOutputStream();
        FilePersistenceElement target;
        try {
            target = new FilePersistenceElement(output);
        }
        catch ( IOException e ) {
            throw new IllegalStateException(e);
        }
        assertThat(WriterWrl.writeDocument(document, target, significantDigits)).isTrue();
        return new String(output.toByteArray(), StandardCharsets.UTF_8);
    }

    /**
    The files of the folder with that extension, sorted by name
    */
    private static ArrayList<String> filesIn(String directory, String extension)
    {
        String[] names = new File(directory).list();
        ArrayList<String> files = new ArrayList<String>();
        for ( int i = 0; names != null && i < names.length; i++ ) {
            String name = names[i];
            if ( name.length() > extension.length() && name.endsWith(extension) ) {
                files.add(directory + "/" + name);
            }
        }
        Collections.sort(files);
        return files;
    }

    /**
    Writes, reads back and writes again: the two texts are the same
    */
    private static void expectStableRoundTrip(WrlDocument document, String name)
    {
        String first = write(document);
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        WrlDocument again = readText(first, diagnostics);
        assertThat(again).as(String.valueOf(name + "\n" + diagnosticsText(diagnostics) + first)).isNotNull();
        assertThat(ReaderWrl.hasErrors(diagnostics)).as(String.valueOf(name + "\n" + diagnosticsText(diagnostics) + first)).isFalse();
        assertThat(write(again)).as(String.valueOf(name)).isEqualTo(first);
        assertThat(again.getNodeCount()).as(String.valueOf(name)).isEqualTo(document.getNodeCount());
    }

    @Test
    void BuiltInTableHasEveryVrml97NodeType()
    {
        assertThat(WrlBuiltInNodeTypes.getCount()).isEqualTo(54);
        WrlNodeType extrusion = WrlBuiltInNodeTypes.find("Extrusion");
        assertThat(extrusion).isNotNull();
        WrlFieldDeclaration crossSection = extrusion.findDeclaration("crossSection");
        assertThat(crossSection).isNotNull();
        assertThat(crossSection.getType()).isEqualTo(WrlFieldTypeId.WRL_MFVEC2F);
        assertThat(crossSection.getValue().getValueCount()).isEqualTo(5);
        WrlNodeType navigation = WrlBuiltInNodeTypes.find("NavigationInfo");
        assertThat(navigation).isNotNull();
        assertThat(navigation.findDeclaration("type").getValue().getStringCount()).isEqualTo(2);
        assertThat(navigation.findDeclaration("type").getValue().getString(0).equals("WALK")).isTrue();
        WrlNodeType shape = WrlBuiltInNodeTypes.find("Shape");
        assertThat(shape).isNotNull();
        assertThat(shape.getDeclarationCount()).isEqualTo(2);
        assertThat(WrlBuiltInNodeTypes.find("Script").isScript()).isTrue();
        assertThat(WrlBuiltInNodeTypes.find("Teapot")).isNull();
        WrlNodeType transform = WrlBuiltInNodeTypes.find("Transform");
        assertThat(transform).isNotNull();
        assertThat(transform.findEventIn("set_translation")).isNotNull();
        assertThat(transform.findEventIn("addChildren")).isNotNull();
        assertThat(transform.findEventOut("translation_changed")).isNotNull();
        assertThat(transform.findEventOut("bboxSize")).isNull();
    }

    @Test
    void ReadsValuesDefaultsAndDefUse()
    {
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        WrlDocument document = readText(
            "#VRML V2.0 utf8\n"
            + "DEF ball Transform { translation 1,2 3 children [ Shape { geometry Sphere { radius 2.5 } } ] }\n"
            + "Transform { children USE ball }\n",
            diagnostics);
        assertThat(document).as(String.valueOf(diagnosticsText(diagnostics))).isNotNull();
        assertThat(diagnostics.size()).isEqualTo(0);
        ArrayList<WrlNode> roots = document.getRootNodes();
        assertThat(roots.size()).isEqualTo(2);
        WrlNode ball = roots.get(0);
        assertThat(ball.getDefName().equals("ball")).isTrue();
        WrlFieldValue translation = ball.getValue("translation");
        assertThat(translation.getNumberCount()).isEqualTo(3);
        assertThat(translation.getNumber(2)).isEqualTo(3.0);
        WrlFieldValue scale = ball.getValue("scale");
        assertThat(scale.getNumberCount()).isEqualTo(3);
        assertThat(scale.getNumber(0)).isEqualTo(1.0);
        WrlNode shape = ball.getValue("children").getNode(0);
        WrlNode sphere = shape.getValue("geometry").getNode(0);
        assertThat(sphere.getValue("radius").getNumber(0)).isEqualTo(2.5);
        assertThat(roots.get(1).getValue("children").getNode(0)).isEqualTo(ball);
    }

    @Test
    void ConvertsNumbersAsAnnexA()
    {
        double[] value = {0.0};
        assertThat(_WrlParser.convertNumber("0x1F", true, value)).isTrue();
        assertThat(value[0]).isEqualTo(31.0);
        assertThat(_WrlParser.convertNumber("-12", true, value)).isTrue();
        assertThat(value[0]).isEqualTo(-12.0);
        assertThat(_WrlParser.convertNumber("1.5", true, value)).isFalse();
        assertThat(_WrlParser.convertNumber(".5e+1", false, value)).isTrue();
        assertThat(value[0]).isEqualTo(5.0);
        assertThat(_WrlParser.convertNumber("7.", false, value)).isTrue();
        assertThat(value[0]).isEqualTo(7.0);
        assertThat(_WrlParser.convertNumber("1e", false, value)).isFalse();
        assertThat(_WrlParser.convertNumber("-", false, value)).isFalse();
        assertThat(_WrlParser.convertNumber("1.2.3", false, value)).isFalse();
        assertThat(WriterWrl.formatNumber(10.0, 0).equals("10")).isTrue();
        assertThat(WriterWrl.formatNumber(0.1, 0).equals("0.1")).isTrue();
        assertThat(WriterWrl.formatNumber(1.0e7, 0).equals("1E7")).isTrue();
        assertThat(WriterWrl.formatNumber(1.0 / 3.0, 4).equals("0.3333")).isTrue();
    }

    @Test
    void ReadsAndRewritesEveryTestScene()
    {
        ArrayList<String> files = filesIn(SCENES, ".wrl");
        assertThat(files.size()).isGreaterThanOrEqualTo(15);
        for ( String file : files ) {
            ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
            WrlDocument document = readFile(file, diagnostics);
            assertThat(document).as(String.valueOf(file + "\n" + diagnosticsText(diagnostics))).isNotNull();
            assertThat(ReaderWrl.hasErrors(diagnostics)).as(String.valueOf(file + "\n" + diagnosticsText(diagnostics))).isFalse();
            expectStableRoundTrip(document, file);
        }
    }

    /**
    Each file says, in a comment `# expect-error: line N: text`, the line and the start of its first error
    */
    @Test
    void ReportsTheExpectedErrorOfEachErrorScene()
    {
        ArrayList<String> files = filesIn(String.valueOf(SCENES) + "/errors", ".wrl");
        assertThat(files.size()).isGreaterThanOrEqualTo(15);
        for ( String file : files ) {
            // The bytes as they are: an error file may hold bytes that are not
            // UTF-8
            byte[] bytes = readBytes(file);
            String text = new String(bytes, StandardCharsets.ISO_8859_1);
            String marker = "# expect-error: line ";
            int at = text.indexOf(marker);
            assertThat(at).as(String.valueOf(file)).isNotEqualTo(-1);
            int lineEnd = text.indexOf('\n', at);
            String expectation = text.substring(at + marker.length(), lineEnd);
            int line = Integer.parseInt(expectation.substring(0, expectation.indexOf(':')).trim());
            String message = expectation.substring(expectation.indexOf(": ") + 2);
            int comment = message.indexOf(" (");
            if ( comment != -1 ) {
                message = message.substring(0, comment);
            }

            ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
            ReaderWrl.readDocument(FilePersistenceElement.ofBytes(bytes), diagnostics);
            WrlDiagnostic first = null;
            for ( int i = 0; i < diagnostics.size() && first == null; i++ ) {
                if ( diagnostics.get(i).isError() ) {
                    first = diagnostics.get(i);
                }
            }
            assertThat(first).as(String.valueOf(file)).isNotNull();
            assertThat(first.getLine()).as(String.valueOf(file + "\n" + diagnosticsText(diagnostics))).isEqualTo(line);
            assertThat(first.getMessage()).as(file).startsWith(message);
        }
    }

    @Test
    void KeepsPrototypesRoutesAndScripts()
    {
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        WrlDocument document = readText(
            "#VRML V2.0 utf8\n"
            + "PROTO Ball [ field SFFloat size 1 eventIn SFVec3f moveTo ] {\n"
            + "  DEF place Transform { set_translation IS moveTo children Shape { geometry Sphere { radius IS size } } }\n"
            + "}\n"
            + "DEF clock TimeSensor { loop TRUE }\n"
            + "DEF mover PositionInterpolator { key [ 0 1 ] keyValue [ 0 0 0, 1 0 0 ] }\n"
            + "DEF ball Ball { size 2 }\n"
            + "DEF logic Script { eventIn SFFloat tick field SFNode target USE ball url \"javascript: function tick(v) {}\" }\n"
            + "ROUTE clock.fraction_changed TO mover.set_fraction\n"
            + "ROUTE mover.value_changed TO ball.moveTo\n",
            diagnostics);
        assertThat(document).as(String.valueOf(diagnosticsText(diagnostics))).isNotNull();
        assertThat(diagnostics.size()).as(String.valueOf(diagnosticsText(diagnostics))).isEqualTo(0);
        assertThat(document.getPrototypeCount()).isEqualTo(1);
        assertThat(document.getRouteCount()).isEqualTo(2);
        WrlPrototype ball = document.getPrototype(0);
        assertThat(ball.getFirstNode()).isNotNull();
        assertThat(ball.getFirstNode().getTypeName().equals("Transform")).isTrue();
        ArrayList<WrlNode> roots = document.getRootNodes();
        assertThat(roots.size()).isEqualTo(4);
        assertThat(roots.get(2).getType()).isEqualTo(ball.getNodeType());
        assertThat(roots.get(2).getValue("size").getNumber(0)).isEqualTo(2.0);
        WrlNode script = roots.get(3);
        assertThat(script.getInterfaceDeclarationCount()).isEqualTo(2);
        assertThat(script.getValue("target").getNode(0)).isEqualTo(roots.get(2));
        expectStableRoundTrip(document, "prototypes");
    }

    @Test
    void WritesSharedNodesWithGeneratedNames()
    {
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        WrlDocument document = readText(
            "#VRML V2.0 utf8\n"
            + "Group { children [ DEF a Shape { geometry Box { size 1 2 3 } } USE a ] }\n"
            + "PixelTexture { image 2 1 3 0xFF0000 0x00FF00 }\n",
            diagnostics);
        assertThat(document).as(String.valueOf(diagnosticsText(diagnostics))).isNotNull();
        String text = write(document);
        assertThat(text).as(String.valueOf(text)).contains("DEF a Shape");
        assertThat(text).as(String.valueOf(text)).contains("USE a");
        assertThat(text).as(String.valueOf(text)).contains("size 1 2 3");
        assertThat(text).as(String.valueOf(text)).contains("0xFF0000 0x00FF00");
    }

    /**
    Optional: the examples of Annex D and the NIST conformance files, in the
    directory named by VITRAL_VRML_CORPUS (not searched recursively). Each
    valid file must round trip, before and after expanding its prototypes
    */
    @Test
    void ReadsAnExternalCorpusWhenGiven()
    {
        String corpus = System.getenv("VITRAL_VRML_CORPUS");
        Assumptions.assumeTrue(corpus != null, "VITRAL_VRML_CORPUS is not set");
        ArrayList<String> files = filesIn(corpus, ".wrl");
        int failures = 0;
        for ( String file : files ) {
            ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
            WrlDocument document = readFile(file, diagnostics);
            if ( document == null || ReaderWrl.hasErrors(diagnostics) ) {
                failures++;
            }
            if ( document != null ) {
                expectStableRoundTrip(document, file);
            }
            if ( document != null && !ReaderWrl.hasErrors(diagnostics) ) {
                FileProvider provider = new FileProvider();
                ArrayList<WrlDiagnostic> expansion = new ArrayList<WrlDiagnostic>();
                WrlDocument expanded = WrlPrototypeExpander.expand(document, file, provider, expansion);
                assertThat(ReaderWrl.hasErrors(expansion)).as(String.valueOf(file + "\n" + diagnosticsText(expansion))).isFalse();
                expectStableRoundTrip(expanded, file + " (expanded)");
            }
        }
        assertThat(failures).as(String.valueOf("of " + files.size() + " files")).isEqualTo(0);
    }

    /**
    The parser reaches data only through PersistenceElement; the file resource adapter performs file I/O.
    Java port note: the calls are the ones of the JDK; java.io.IOException,
    which PersistenceElement throws, is allowed
    */
    @Test
    void PackageUsesNoFileOrStreamCalls()
    {
        String[] forbidden = {
            "java.io.File", "FileInputStream", "FileOutputStream", "RandomAccessFile",
            "FileReader", "FileWriter", "java.nio.file", "System.in", "System.out",
            "new FilePersistenceElement(", null
        };
        ArrayList<String> files = filesIn(SOURCES, ".java");
        assertThat(files.size()).isGreaterThanOrEqualTo(30);
        for ( String file : files ) {
            String name = file.substring(file.lastIndexOf('/') + 1);
            if ( name.equals("WrlFileResourceProvider.java") ) {
                continue;
            }
            String text = new String(readBytes(file), StandardCharsets.UTF_8);
            for ( int i = 0; forbidden[i] != null; i++ ) {
                assertThat(text).as(String.valueOf(file + " uses " + forbidden[i])).doesNotContain(forbidden[i]);
            }
        }
    }

    @Test
    void SyntaxErrorsStopTheReadingWithAnError()
    {
        String[][] cases = {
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
        for ( String[] each : cases ) {
            ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
            WrlDocument document = readText("#VRML V2.0 utf8\n" + each[0], diagnostics);
            assertThat(document).as(each[0]).isNull();
            assertThat(diagnosticsText(diagnostics)).as(each[0]).isEqualTo(each[1]);
        }
    }

    @Test
    void ProblemsOfOneNodeLetTheRestBeRead()
    {
        String[][] cases = {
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
        for ( String[] each : cases ) {
            ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
            WrlDocument document = readText("#VRML V2.0 utf8\n" + each[0] + "\nDEF last Shape { }\n", diagnostics);
            assertThat(document).as(each[0]).isNotNull();
            assertThat(diagnosticsText(diagnostics)).as(each[0]).isEqualTo(each[1]);
            // The reading goes on after the problem
            ArrayList<WrlNode> roots = document.getRootNodes();
            assertThat(roots).as(each[0]).isNotEmpty();
            assertThat(roots.get(roots.size() - 1).getDefName()).as(each[0]).isEqualTo("last");
        }
    }

    @Test
    void StatementsInsideANodeBodyAreRead()
    {
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        WrlDocument document = readText(
            "#VRML V2.0 utf8\n" +
            "DEF clock TimeSensor { }\n" +
            "DEF mover PositionInterpolator { }\n" +
            "Group {\n" +
            "  PROTO Ball [ ] { Sphere { } }\n" +
            "  EXTERNPROTO Far [ ] \"far.wrl\"\n" +
            "  ROUTE clock.fraction_changed TO mover.set_fraction\n" +
            "  children Shape { geometry Ball { } }\n" +
            "}\n", diagnostics);
        assertThat(document).as(diagnosticsText(diagnostics)).isNotNull();
        assertThat(diagnosticsText(diagnostics)).isEmpty();
        WrlNode group = document.getRootNodes().get(2);
        assertThat(group.getStatementCount()).isEqualTo(3);
        assertThat(group.getStatement(0).getPrototype().isExternal()).isFalse();
        assertThat(group.getStatement(1).getPrototype().isExternal()).isTrue();
        assertThat(group.getStatement(2).getRoute()).isNotNull();
        WrlNode shape = group.getValue("children").getNode(0);
        assertThat(shape.getValue("geometry").getNode(0).getTypeName()).isEqualTo("Ball");
    }

    @Test
    void ScriptFieldsMappedToAnInterfaceSurviveARoundTrip()
    {
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        WrlDocument document = readText(
            "#VRML V2.0 utf8\n"
            + "PROTO Door [ field SFFloat speed 2 eventIn SFTime open ] {\n"
            + "  Script { url \"door.js\" field SFFloat rate IS speed eventIn SFTime start IS open }\n"
            + "}\n", diagnostics);
        assertThat(document).as(diagnosticsText(diagnostics)).isNotNull();
        assertThat(diagnosticsText(diagnostics)).isEmpty();
        String text = write(document);
        assertThat(text).contains("rate IS speed").contains("start IS open");
        document = readText(text, diagnostics);
        assertThat(document).as(diagnosticsText(diagnostics)).isNotNull();
        assertThat(write(document)).isEqualTo(text);
    }

    @Test
    void DataWithoutKnownLengthIsReadByteByByte() throws IOException
    {
        // More than one block of the tokenizer
        StringBuilder text = new StringBuilder("#VRML V2.0 utf8\nWorldInfo { info [\n");
        for ( int i = 0; i < 3000; i++ ) {
            text.append("\"line\"\n");
        }
        text.append("] }\n");
        FilePersistenceElement source = new FilePersistenceElement(
            new ByteArrayInputStream(text.toString().getBytes(StandardCharsets.UTF_8)));
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        WrlDocument document = ReaderWrl.readDocument(source, diagnostics);
        assertThat(document).as(diagnosticsText(diagnostics)).isNotNull();
        assertThat(document.getRootNodes().get(0).getValue("info").getStringCount()).isEqualTo(3000);
    }
}
