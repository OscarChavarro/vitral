package vsdk.toolkit.io.geometry.vrml;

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
}
