package vsdk.toolkit.io.geometry.vrml;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.HashMap;
import org.junit.jupiter.api.Test;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.PersistenceElement;

import static org.assertj.core.api.Assertions.assertThat;
import static vsdk.toolkit.GTestAssertions.vitralRepositoryRoot;

class WrlPrototypeExpanderTest
{
    private static final String SCENES = vitralRepositoryRoot() + "/etc/geometry/vrml";

    /**
    Files of the test machine, as the applications will give them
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

    /**
    Texts in memory, by URL
    */
    private static class MemoryProvider extends WrlResourceProvider
    {
        private final HashMap<String, String> files = new HashMap<String, String>();

        void put(String url, String text)
        {
            files.put(url, text);
        }

        @Override
        public PersistenceElement open(String url)
        {
            String found = files.get(url);
            if ( found == null ) {
                return null;
            }
            return FilePersistenceElement.ofBytes(found.getBytes(StandardCharsets.UTF_8));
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

    private static WrlDocument readText(String text)
    {
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        FilePersistenceElement source = FilePersistenceElement.ofBytes(
            text.getBytes(StandardCharsets.UTF_8));
        WrlDocument document = ReaderWrl.readDocument(source, diagnostics);
        assertThat(document).as(String.valueOf(diagnosticsText(diagnostics))).isNotNull();
        assertThat(ReaderWrl.hasErrors(diagnostics)).as(String.valueOf(diagnosticsText(diagnostics))).isFalse();
        return document;
    }

    private static String write(WrlDocument document)
    {
        ByteArrayOutputStream output = new ByteArrayOutputStream();
        FilePersistenceElement target;
        try {
            target = new FilePersistenceElement(output);
        }
        catch ( IOException e ) {
            throw new IllegalStateException(e);
        }
        assertThat(WriterWrl.writeDocument(document, target)).isTrue();
        return new String(output.toByteArray(), StandardCharsets.UTF_8);
    }

    private static WrlNode child(WrlNode node, String field)
    {
        return child(node, field, 0);
    }

    private static WrlNode child(WrlNode node, String field, int index)
    {
        WrlFieldValue value = node.getValue(field);
        return index < value.getNodeCount() ? value.getNode(index) : null;
    }

    /**
    diffuseColor of Shape.appearance.material
    */
    private static WrlFieldValue diffuseOf(WrlNode shape)
    {
        return child(child(shape, "appearance"), "material").getValue("diffuseColor");
    }

    private static void expectNumbers(WrlFieldValue value, double a, double b, double c)
    {
        assertThat(value.getNumberCount()).isEqualTo(3);
        assertThat(value.getNumber(0)).isEqualTo(a);
        assertThat(value.getNumber(1)).isEqualTo(b);
        assertThat(value.getNumber(2)).isEqualTo(c);
    }

    @Test
    void ResolvesUrlsAgainstTheNamingFile()
    {
        assertThat(WrlResourceProvider.resolve("lib.wrl#Pillar", "scenes/main.wrl").equals("scenes/lib.wrl")).isTrue();
        assertThat(WrlResourceProvider.resolve("lib.wrl", "main.wrl").equals("lib.wrl")).isTrue();
        assertThat(WrlResourceProvider.resolve("http://host/lib.wrl#X", "a/b.wrl").equals("http://host/lib.wrl")).isTrue();
        assertThat(WrlResourceProvider.resolve("/root/lib.wrl", "a/b.wrl").equals("/root/lib.wrl")).isTrue();
        assertThat(WrlResourceProvider.resolve("#Local", "a/b.wrl").equals("a/b.wrl")).isTrue();
        assertThat(WrlResourceProvider.getFragment("lib.wrl#Pillar").equals("Pillar")).isTrue();
        assertThat(WrlResourceProvider.getFragment("lib.wrl").isEmpty()).isTrue();
    }

    /**
    The expectations written in the comment of etc/geometry/vrml/prototypes.wrl
    */
    @Test
    void ExpandsThePrototypesScene()
    {
        String url = String.valueOf(SCENES) + "/prototypes.wrl";
        PersistenceElement source = new FileProvider().open(url);
        assertThat(source).isNotNull();
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        WrlDocument document = ReaderWrl.readDocument(source, diagnostics);
        assertThat(document).as(String.valueOf(diagnosticsText(diagnostics))).isNotNull();

        FileProvider provider = new FileProvider();
        WrlDocument expanded = WrlPrototypeExpander.expand(document, url, provider, diagnostics);
        assertThat(expanded).isNotNull();
        assertThat(diagnostics.size()).as(String.valueOf(diagnosticsText(diagnostics))).isEqualTo(0);
        assertThat(expanded.getPrototypeCount()).isEqualTo(0);
        for ( int i = 0; i < expanded.getNodeCount(); i++ ) {
            assertThat(expanded.getNode(i).getType().isBuiltIn()).as(String.valueOf(expanded.getNode(i).getTypeName())).isTrue();
        }

        ArrayList<WrlNode> roots = expanded.getRootNodes();
        assertThat(roots.size()).isEqualTo(6);

        WrlNode redBox = child(roots.get(1), "children");
        assertThat(redBox).isNotNull();
        assertThat(redBox.getTypeName().equals("Shape")).isTrue();
        expectNumbers(diffuseOf(redBox), 1, 0, 0);
        expectNumbers(child(redBox, "geometry").getValue("size"), 1, 1, 1);

        WrlNode blueBox = child(roots.get(2), "children");
        expectNumbers(diffuseOf(blueBox), 0, 0, 1);
        expectNumbers(child(blueBox, "geometry").getValue("size"), 2, 1, 1);

        WrlNode pair = child(roots.get(3), "children");
        assertThat(pair.getTypeName().equals("Group")).isTrue();
        WrlNode left = child(child(pair, "children", 0), "children");
        WrlNode right = child(child(pair, "children", 1), "children");
        assertThat(child(left, "appearance")).isEqualTo(child(right, "appearance"));
        expectNumbers(diffuseOf(left), 1, 0.5, 0);
        assertThat(child(left, "geometry").getTypeName().equals("Sphere")).isTrue();

        WrlNode chain = roots.get(4);
        assertThat(chain.getTypeName().equals("Transform")).isTrue();
        expectNumbers(chain.getValue("translation"), 5, 0, 0);
        WrlNode cone = child(chain, "children");
        assertThat(child(cone, "geometry").getTypeName().equals("Cone")).isTrue();
        expectNumbers(diffuseOf(cone), 0, 1, 0);

        WrlNode pillar = child(roots.get(5), "children");
        assertThat(pillar).isNotNull();
        WrlNode cylinder = child(pillar, "geometry");
        assertThat(cylinder.getTypeName().equals("Cylinder")).isTrue();
        assertThat(cylinder.getValue("height").getNumber(0)).isEqualTo(3.0);
        assertThat(cylinder.getValue("radius").getNumber(0)).isEqualTo(0.3);
        expectNumbers(diffuseOf(pillar), 1, 1, 0);

        // The copies of a PROTO body repeat its DEF names; the writer makes them unique
        String text = write(expanded);
        assertThat(text).as(String.valueOf(text)).contains("DEF boxMaterial Material");
        assertThat(text).as(String.valueOf(text)).contains("DEF boxMaterial_2 Material");
        assertThat(text).as(String.valueOf(text)).doesNotContain("PROTO");
        WrlDocument again = readText(text);
        assertThat(write(again)).isEqualTo(text);
    }

    @Test
    void KeepsNamesRoutesAndScriptValues()
    {
        WrlDocument document = readText(
            "#VRML V2.0 utf8\n"
            + "PROTO Mover [ field SFFloat speed 2 eventIn SFVec3f moveTo exposedField SFColor tint 1 1 1 ] {\n"
            + "  Transform {\n"
            + "    set_translation IS moveTo\n"
            + "    children [\n"
            + "      Shape { appearance Appearance { material Material { diffuseColor IS tint } } }\n"
            + "      DEF logic Script { field SFFloat speed IS speed eventIn SFVec3f moveTo IS moveTo }\n"
            + "    ]\n"
            + "  }\n"
            + "}\n"
            + "DEF clock TimeSensor { }\n"
            + "DEF path PositionInterpolator { }\n"
            + "DEF ball Mover { speed 3 }\n"
            + "ROUTE clock.fraction_changed TO path.set_fraction\n"
            + "ROUTE path.value_changed TO ball.moveTo\n");
        assertThat(document).isNotNull();
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        WrlDocument expanded = WrlPrototypeExpander.expand(document, "main.wrl", null, diagnostics);

        assertThat(expanded.getRouteCount()).isEqualTo(1);
        assertThat(diagnostics.size()).isEqualTo(1);
        assertThat(diagnostics.get(0).isError()).isFalse();
        assertThat(diagnostics.get(0).getLine()).isEqualTo(15);

        ArrayList<WrlNode> roots = expanded.getRootNodes();
        assertThat(roots.size()).isEqualTo(3);
        WrlNode ball = roots.get(2);
        assertThat(ball.getTypeName().equals("Transform")).isTrue();
        assertThat(ball.getDefName().equals("ball")).isTrue();
        assertThat(ball.findField("set_translation")).isNull();
        expectNumbers(diffuseOf(child(ball, "children", 0)), 1, 1, 1);
        WrlNode script = child(ball, "children", 1);
        assertThat(script.getInterfaceDeclarationCount()).isEqualTo(2);
        assertThat(script.getValue("speed").getNumber(0)).isEqualTo(3.0);
        assertThat(script.getInterfaceDeclaration(1).isMapped()).isFalse();
        assertThat(script.getInterfaceDeclaration(1).hasValue()).isFalse();
    }

    @Test
    void LeavesOutMissingExternalPrototypes()
    {
        WrlDocument document = readText(
            "#VRML V2.0 utf8\n"
            + "EXTERNPROTO Gone [ field SFFloat size ] [ \"missing.wrl#Gone\" \"urn:nowhere\" ]\n"
            + "Group { children [ Gone { size 2 } Shape { } Gone { } ] }\n");
        assertThat(document).isNotNull();
        MemoryProvider provider = new MemoryProvider();
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        WrlDocument expanded = WrlPrototypeExpander.expand(document, "main.wrl", provider, diagnostics);
        WrlNode group = expanded.getRootNodes().get(0);
        assertThat(group.getValue("children").getNodeCount()).isEqualTo(1);
        assertThat(child(group, "children").getTypeName().equals("Shape")).isTrue();
        assertThat(diagnostics.size()).as(String.valueOf(diagnosticsText(diagnostics))).isEqualTo(1);
        assertThat(diagnostics.get(0).getLine()).isEqualTo(3);
    }

    @Test
    void ResolvesNestedLibrariesAndStopsEndlessOnes()
    {
        MemoryProvider provider = new MemoryProvider();
        provider.put("lib/shapes.wrl",
            "#VRML V2.0 utf8\n"
            + "EXTERNPROTO Inner [ field SFFloat r ] \"more/inner.wrl\"\n"
            + "PROTO Outer [ field SFFloat r 4 ] { Transform { children Inner { r IS r } } }\n");
        provider.put("lib/more/inner.wrl",
            "#VRML V2.0 utf8\n"
            + "PROTO Inner [ field SFFloat r 1 ] { Shape { geometry Sphere { radius IS r } } }\n");
        provider.put("lib/loop.wrl",
            "#VRML V2.0 utf8\n"
            + "EXTERNPROTO Self [ ] \"loop.wrl#Loop\"\n"
            + "PROTO Loop [ ] { Group { children Self { } } }\n");
        WrlDocument document = readText(
            "#VRML V2.0 utf8\n"
            + "EXTERNPROTO Outer [ field SFFloat r ] \"lib/shapes.wrl#Outer\"\n"
            + "EXTERNPROTO Loop [ ] \"lib/loop.wrl#Loop\"\n"
            + "Outer { }\n"
            + "Loop { }\n");
        assertThat(document).isNotNull();
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        WrlDocument expanded = WrlPrototypeExpander.expand(document, "main.wrl", provider, diagnostics);
        ArrayList<WrlNode> roots = expanded.getRootNodes();
        assertThat(roots.size()).isEqualTo(2);
        WrlNode sphere = child(child(roots.get(0), "children"), "geometry");
        assertThat(sphere).isNotNull();
        assertThat(sphere.getValue("radius").getNumber(0)).isEqualTo(4.0);
        boolean depthError = false;
        for ( int i = 0; i < diagnostics.size(); i++ ) {
            depthError = depthError || diagnostics.get(i).isError();
        }
        assertThat(depthError).as(String.valueOf(diagnosticsText(diagnostics))).isTrue();
    }

    @Test
    void LibraryThatIsNotVrmlGivesWayToTheNextUrl()
    {
        MemoryProvider provider = new MemoryProvider();
        provider.put("old.wrl", "#VRML V1.0 ascii\nSphere { }\n");
        provider.put("good.wrl", "#VRML V2.0 utf8\nPROTO Ball [ field SFFloat r 1 ] {\n"
            + "Shape { geometry Sphere { radius 2 radius IS r } } }\n");
        WrlDocument document = readText(
            "#VRML V2.0 utf8\n"
            + "EXTERNPROTO Ball [ field SFFloat r field SFColor paint ] [ \"old.wrl\" \"good.wrl\" ]\n"
            + "Ball { r 3 }\n");
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        WrlDocument expanded = WrlPrototypeExpander.expand(document, "main.wrl", provider, diagnostics);
        assertThat(expanded.getRootNodes()).as(diagnosticsText(diagnostics)).hasSize(1);
        assertThat(diagnosticsText(diagnostics))
            .contains("line 3: warning: old.wrl is not read as VRML 97 (line 1: error: unsupported header ")
            .contains("line 3: warning: EXTERNPROTO Ball declares paint, which its PROTO does not declare "
                + "the same way\n");
    }

    @Test
    void ReportsTheProblemsOfALibraryOnTheLineOfItsInstance()
    {
        MemoryProvider provider = new MemoryProvider();
        provider.put("twice.wrl", "#VRML V2.0 utf8\nPROTO Ball [ ] {\nSphere { radius 1\nradius 2 } }\n");
        WrlDocument document = readText(
            "#VRML V2.0 utf8\n"
            + "EXTERNPROTO Ball [ ] \"twice.wrl\"\n"
            + "Shape { geometry Ball { } }\n");
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        WrlPrototypeExpander.expand(document, "main.wrl", provider, diagnostics);
        assertThat(diagnosticsText(diagnostics)).isEqualTo("line 3: warning: in \"twice.wrl\", line 4: "
            + "field radius is written twice; the last value is used\n");
    }

    @Test
    void RoutesInsideANodeAreKept()
    {
        WrlDocument document = readText(
            "#VRML V2.0 utf8\n"
            + "DEF clock TimeSensor { }\n"
            + "DEF mover PositionInterpolator { }\n"
            + "Group { ROUTE clock.fraction_changed TO mover.set_fraction }\n");
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        WrlDocument expanded = WrlPrototypeExpander.expand(document, "main.wrl", null, diagnostics);
        String before = write(document);
        assertThat(diagnosticsText(diagnostics)).isEmpty();
        ArrayList<WrlNode> roots = expanded.getRootNodes();
        assertThat(roots).hasSize(3);
        assertThat(roots.get(2).getStatementCount()).isEqualTo(1);
        WrlRoute route = roots.get(2).getStatement(0).getRoute();
        // Between the copies of the nodes
        assertThat(route.getFromNode()).isSameAs(roots.get(0));
        assertThat(route.getToNode()).isSameAs(roots.get(1));
        assertThat(write(expanded)).isEqualTo(before);
        assertThat(before).contains("ROUTE clock.fraction_changed TO mover.set_fraction");
    }
}
