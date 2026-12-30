package vsdk.toolkit.io.geometry.vrml;

import java.io.ByteArrayOutputStream;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.HashMap;
import org.junit.jupiter.api.Test;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.background.CubeMapBackground;
import vsdk.toolkit.environment.background.SimpleBackground;
import vsdk.toolkit.environment.geometry.volume.Box;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.media.image.Image;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.image.RGBPixel;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

class PersistenceWrlTest
{
    private static final double TOLERANCE = 1e-9;

    private static final String MAIN_URL = "scenes/main.wrl";

    /**
    Texts and one-color images in memory, by URL: the tests touch no file. It
    remembers every URL it was asked for
    */
    private static class MemoryProvider extends WrlResourceProvider
    {
        private final HashMap<String, String> texts = new HashMap<String, String>();
        private final HashMap<String, int[]> pictures = new HashMap<String, int[]>();
        final ArrayList<String> opened = new ArrayList<String>();
        final ArrayList<String> imagesRead = new ArrayList<String>();

        void put(String url, String text)
        {
            texts.put(url, text);
        }

        /**
        An image of `rows` rows of one pixel, row 0 at the top, each of the color 0xRRGGBB given
        */
        void putImage(String url, int... rows)
        {
            pictures.put(url, rows);
        }

        @Override
        public PersistenceElement open(String url)
        {
            opened.add(url);
            String found = texts.get(url);
            if ( found == null ) {
                return null;
            }
            return FilePersistenceElement.ofBytes(found.getBytes(StandardCharsets.UTF_8));
        }

        @Override
        public Image readImage(String url)
        {
            imagesRead.add(url);
            int[] found = pictures.get(url);
            if ( found == null ) {
                return null;
            }
            RGBImageUncompressed image = new RGBImageUncompressed();
            int height = found.length;
            image.init(1, height);
            for ( int y = 0; y < height; y++ ) {
                int color = found[y];
                image.putPixel(0, y, (byte)(color >> 16), (byte)(color >> 8), (byte)(color));
            }
            return image;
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

    /**
    Imports the text as the file MAIN_URL
    */
    private static boolean importText(String text, MemoryProvider provider, SimpleScene scene, ArrayList<WrlDiagnostic> diagnostics)
    {
        FilePersistenceElement source = FilePersistenceElement.ofBytes(
            text.getBytes(StandardCharsets.UTF_8));
        boolean imported = PersistenceWrl.importEnvironment(source, MAIN_URL, provider, scene, diagnostics);
        return imported;
    }

    /**
    A VRML point (Y up) in VITRAL coordinates (Z up)
    */
    private static Vector3Dd zUp(double x, double y, double z)
    {
        return new Vector3Dd(x, -z, y);
    }

    private static void expectNear(Vector3Dd a, Vector3Dd b)
    {
        assertThat(a.x()).isCloseTo(b.x(), within(TOLERANCE));
        assertThat(a.y()).isCloseTo(b.y(), within(TOLERANCE));
        assertThat(a.z()).isCloseTo(b.z(), within(TOLERANCE));
    }

    private static int colorAt(Image image, int x, int y)
    {
        RGBPixel pixel = new RGBPixel();
        image.getPixelRgb(x, y, pixel);
        return (pixel.getR() & 0xFF) << 16 | (pixel.getG() & 0xFF) << 8 |
            (pixel.getB() & 0xFF);
    }

    private static boolean contains(ArrayList<String> urls, String url)
    {
        for ( int i = 0; i < urls.size(); i++ ) {
            if ( urls.get(i).equals(url) ) {
                return true;
            }
        }
        return false;
    }

    @Test
    void ImportsInlinesInPlaceWithTheirOwnBaseUrls()
    {
        MemoryProvider provider = new MemoryProvider();
        provider.put("scenes/parts/child.wrl",
            "#VRML V2.0 utf8\n"
            + "Transform { translation 0 2 0 children [\n"
            + "  Shape { geometry Box { } }\n"
            + "  Inline { url \"grandChild.wrl\" }\n"
            + "] }\n");
        provider.put("scenes/parts/grandChild.wrl", "#VRML V2.0 utf8\nShape { geometry Sphere { } }\n");
        SimpleScene scene = new SimpleScene();
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        assertThat(importText(
            "#VRML V2.0 utf8\n"
            + "Transform { translation 1 0 0 children Inline { url \"parts/child.wrl\" } }\n",
            provider, scene, diagnostics)).isTrue();
        assertThat(diagnostics.size()).as(String.valueOf(diagnosticsText(diagnostics))).isEqualTo(0);
        assertThat(scene.getSimpleBodies().size()).isEqualTo(2);
        assertThat((scene.getSimpleBodies().get(0).getGeometry() instanceof Box ? (Box)(scene.getSimpleBodies().get(0).getGeometry()) : null)).isNotNull();
        assertThat((scene.getSimpleBodies().get(1).getGeometry() instanceof Sphere ? (Sphere)(scene.getSimpleBodies().get(1).getGeometry()) : null)).isNotNull();
        for ( int i = 0; i < 2; i++ ) {
            expectNear(scene.getSimpleBodies().get(i).getAffinePlacement().multiply(new Vector3Dd(0, 0, 0)),
                zUp(1, 2, 0));
        }
        assertThat(contains(provider.opened, "scenes/parts/grandChild.wrl")).isTrue();
    }

    @Test
    void InlineTriesItsUrlsInOrderAndReportsWhenNoneOpens()
    {
        MemoryProvider provider = new MemoryProvider();
        provider.put("scenes/second.wrl", "#VRML V2.0 utf8\nShape { geometry Box { } }\n");
        SimpleScene scene = new SimpleScene();
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        assertThat(importText(
            "#VRML V2.0 utf8\n"
            + "Inline { url [ \"first.wrl\" \"second.wrl\" ] }\n"
            + "Inline { url \"missing.wrl\" }\n",
            provider, scene, diagnostics)).isTrue();
        assertThat(scene.getSimpleBodies().size()).isEqualTo(1);
        assertThat(diagnostics.size()).as(String.valueOf(diagnosticsText(diagnostics))).isEqualTo(1);
        assertThat(diagnostics.get(0).getLine()).isEqualTo(3);
        assertThat(diagnostics.get(0).isError()).isFalse();
    }

    @Test
    void InlineThatIncludesItselfIsReportedOnce()
    {
        MemoryProvider provider = new MemoryProvider();
        provider.put("scenes/loop.wrl",
            "#VRML V2.0 utf8\n"
            + "Shape { geometry Box { } }\n"
            + "Inline { url \"main.wrl\" }\n");
        SimpleScene scene = new SimpleScene();
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        assertThat(importText("#VRML V2.0 utf8\n\nInline { url \"loop.wrl\" }\n", provider, scene, diagnostics)).isTrue();
        assertThat(scene.getSimpleBodies().size()).isEqualTo(1);
        assertThat(diagnostics.size()).as(String.valueOf(diagnosticsText(diagnostics))).isEqualTo(1);
        // On the line of the outer Inline, with the file and line of the inner one
        assertThat(diagnostics.get(0).getLine()).isEqualTo(3);
        String message = diagnostics.get(0).getMessage();
        assertThat(message).as(String.valueOf(message)).contains("scenes/loop.wrl\", line 3");
        assertThat(message).as(String.valueOf(message)).contains("includes itself");
    }

    @Test
    void InlineWithAnErrorGivesWayToItsNextUrl()
    {
        MemoryProvider provider = new MemoryProvider();
        provider.put("scenes/broken.wrl", "#VRML V2.0 utf8\nShape {\n  geometry Box { size 1 1 }\n}\n");
        provider.put("scenes/notVrml.x3d", "<?xml version=\"1.0\"?>\n<X3D/>\n");
        provider.put("scenes/good.wrl", "#VRML V2.0 utf8\nShape { geometry Box { } }\n");
        SimpleScene scene = new SimpleScene();
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        assertThat(importText(
            "#VRML V2.0 utf8\n"
            + "Shape { geometry Sphere { } }\n"
            + "Inline { url [ \"broken.wrl\" \"notVrml.x3d\" ] }\n"
            + "Inline { url [ \"notVrml.x3d\" \"good.wrl\" ] }\n",
            provider, scene, diagnostics)).isTrue();
        assertThat(scene.getSimpleBodies().size()).isEqualTo(2);
        String text = diagnosticsText(diagnostics);
        assertThat(diagnostics.size()).as(String.valueOf(text)).isEqualTo(4);
        int[] lines = { 3, 3, 3, 4 };
        for ( int i = 0; i < diagnostics.size(); i++ ) {
            assertThat(diagnostics.get(i).getLine()).as(String.valueOf(text)).isEqualTo(lines[i]);
            assertThat(diagnostics.get(i).isError()).isFalse();
        }
        assertThat(text.indexOf("\"scenes/broken.wrl\" is not read as VRML 97 (line 3: error")).isNotEqualTo(-1);
        assertThat(text).as(String.valueOf(text)).contains("none of its URLs can be read");
    }

    @Test
    void ExternProtoComesFromTheProvider()
    {
        MemoryProvider provider = new MemoryProvider();
        provider.put("scenes/library.wrl",
            "#VRML V2.0 utf8\n"
            + "PROTO Ball [ field SFFloat size 1 ] { Shape { geometry Sphere { radius IS size } } }\n");
        SimpleScene scene = new SimpleScene();
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        assertThat(importText(
            "#VRML V2.0 utf8\n"
            + "EXTERNPROTO Ball [ field SFFloat size ] \"library.wrl#Ball\"\n"
            + "Ball { size 3 }\n",
            provider, scene, diagnostics)).isTrue();
        assertThat(diagnostics.size()).as(String.valueOf(diagnosticsText(diagnostics))).isEqualTo(0);
        assertThat(scene.getSimpleBodies().size()).isEqualTo(1);
        Sphere sphere = (scene.getSimpleBodies().get(0).getGeometry() instanceof Sphere ? (Sphere)(scene.getSimpleBodies().get(0).getGeometry()) : null);
        assertThat(sphere).isNotNull();
        assertThat(sphere.getRadius()).isCloseTo(3.0, within(TOLERANCE));
    }

    @Test
    void ImageTextureComesFromTheProviderWithItsTopRowUp()
    {
        MemoryProvider provider = new MemoryProvider();
        // Row 0, the top of the picture, is red; row 1 is blue
        provider.putImage("scenes/textures/two.png", new int[] { 0xFF0000, 0x0000FF });
        SimpleScene scene = new SimpleScene();
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        assertThat(importText(
            "#VRML V2.0 utf8\n"
            + "Shape {\n"
            + "  appearance Appearance {\n"
            + "    material Material { }\n"
            + "    texture ImageTexture { url [ \"none.png\" \"textures/two.png\" ] }\n"
            + "  }\n"
            + "  geometry Sphere { }\n"
            + "}\n"
            + "Shape {\n"
            + "  appearance Appearance { material Material { } texture ImageTexture { url \"missing.png\" } }\n"
            + "  geometry Sphere { }\n"
            + "}\n",
            provider, scene, diagnostics)).isTrue();
        assertThat(scene.getSimpleBodies().size()).isEqualTo(2);
        Image texture = scene.getSimpleBodies().get(0).getTexture();
        assertThat(texture).isNotNull();
        assertThat(scene.getImages().size()).isEqualTo(1);
        // As decoded: VITRAL images keep the top row of the picture first (the
        // shaders sample row 0 at v = 1, the top of a VRML texture)
        assertThat(colorAt(texture, 0, 0)).isEqualTo(0xFF0000);
        assertThat(colorAt(texture, 0, 1)).isEqualTo(0x0000FF);
        assertThat(scene.getSimpleBodies().get(1).getTexture()).isNull();
        assertThat(diagnostics.size()).as(String.valueOf(diagnosticsText(diagnostics))).isEqualTo(1);
        assertThat(diagnostics.get(0).getLine()).isEqualTo(10);
        assertThat(contains(provider.imagesRead, "scenes/none.png")).isTrue();
        assertThat(contains(provider.imagesRead, "scenes/textures/two.png")).isTrue();
    }

    @Test
    void PanoramaBecomesACubemapWithTheFacesOfTheSameName()
    {
        MemoryProvider provider = new MemoryProvider();
        String[] names = { "front", "right", "back", "left", "bottom", "top" };
        for ( int i = 0; i < 6; i++ ) {
            provider.putImage("scenes/" + names[i] + ".png", new int[] { 0x101010 * (i + 1) });
        }
        SimpleScene scene = new SimpleScene();
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        assertThat(importText(
            "#VRML V2.0 utf8\n"
            + "Background {\n"
            + "  frontUrl \"front.png\" backUrl \"back.png\" leftUrl \"left.png\"\n"
            + "  rightUrl \"right.png\" topUrl \"top.png\" bottomUrl \"bottom.png\"\n"
            + "}\n",
            provider, scene, diagnostics)).isTrue();
        assertThat(diagnostics.size()).as(String.valueOf(diagnosticsText(diagnostics))).isEqualTo(0);
        CubeMapBackground cubemap = (scene.getActiveBackground() instanceof CubeMapBackground ? (CubeMapBackground)(scene.getActiveBackground()) : null);
        assertThat(cubemap).isNotNull();
        assertThat(scene.getImages().size()).isEqualTo(6);
        for ( int i = 0; i < 6; i++ ) {
            assertThat(colorAt(cubemap.getImages()[i], 0, 0)).isEqualTo(0x101010 * (i + 1));
        }
        // VRML directions see the faces of their names
        double[][] directions = { { 0, 0, -1 }, { 1, 0, 0 }, { 0, 0, 1 }, { -1, 0, 0 }, { 0, -1, 0 }, { 0, 1, 0 } };
        for ( int i = 0; i < 6; i++ ) {
            ColorRgb color = cubemap.colorInDireccion(zUp(directions[i][0], directions[i][1], directions[i][2]));
            assertThat(color.r()).as(String.valueOf(names[i])).isCloseTo(0x10 * (i + 1) / 255.0, within(1e-6));
        }
    }

    @Test
    void IncompletePanoramaGivesTheSkyColor()
    {
        MemoryProvider provider = new MemoryProvider();
        provider.putImage("scenes/front.png", new int[] { 0xFFFFFF });
        SimpleScene scene = new SimpleScene();
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        assertThat(importText(
            "#VRML V2.0 utf8\n"
            + "Background {\n"
            + "  skyColor 0.2 0.4 0.6\n"
            + "  frontUrl \"front.png\" backUrl \"front.png\" leftUrl \"front.png\"\n"
            + "  rightUrl \"front.png\" topUrl \"front.png\" bottomUrl \"missing.png\"\n"
            + "}\n",
            provider, scene, diagnostics)).isTrue();
        SimpleBackground background = (scene.getActiveBackground() instanceof SimpleBackground ? (SimpleBackground)(scene.getActiveBackground()) : null);
        assertThat(background).isNotNull();
        assertThat(background.colorInDireccion(new Vector3Dd(0, 0, 1)).g()).isCloseTo(0.4, within(TOLERANCE));
        assertThat(scene.getImages().size()).isEqualTo(0);
        assertThat(diagnostics.size()).as(String.valueOf(diagnosticsText(diagnostics))).isEqualTo(1);
        assertThat(diagnostics.get(0).getLine()).isEqualTo(2);
    }

    @Test
    void DocumentWithAnErrorLeavesTheSceneAsItWas()
    {
        MemoryProvider provider = new MemoryProvider();
        String[] texts = {
            "#VRML V2.0 utf8\nShape { geometry Box { size 1 1 } }\n",
            "#VRML V2.0 utf8\nShape { geometry Box { } }\nUnknownNode { }\n"
        };
        for ( int i = 0; i < 2; i++ ) {
            SimpleScene scene = new SimpleScene();
            ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
            assertThat(importText(texts[i], provider, scene, diagnostics)).as(String.valueOf(i)).isFalse();
            assertThat(scene.getSimpleBodies().size()).as(String.valueOf(i)).isEqualTo(0);
            assertThat(diagnostics.size() > 0 && diagnostics.get(0).isError()).as(String.valueOf(diagnosticsText(diagnostics))).isTrue();
        }
    }

    @Test
    void ExportedSceneImportsBack() throws Exception
    {
        MemoryProvider provider = new MemoryProvider();
        SimpleScene original = new SimpleScene();
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        assertThat(importText(
            "#VRML V2.0 utf8\n"
            + "Transform { translation 1 2 3 children Shape { geometry Sphere { radius 2 } } }\n",
            provider, original, diagnostics)).isTrue();

        ByteArrayOutputStream output = new ByteArrayOutputStream();
        FilePersistenceElement destination = new FilePersistenceElement(output);
        assertThat(PersistenceWrl.exportEnvironment(destination, original, new WrlExportConfiguration(), diagnostics)).isTrue();
        String text = new String(output.toByteArray(), StandardCharsets.UTF_8);

        SimpleScene copy = new SimpleScene();
        assertThat(importText(text, provider, copy, diagnostics)).as(String.valueOf(text)).isTrue();
        assertThat(diagnostics.size()).as(String.valueOf(diagnosticsText(diagnostics))).isEqualTo(0);
        assertThat(copy.getSimpleBodies().size()).isEqualTo(1);
        Sphere sphere = (copy.getSimpleBodies().get(0).getGeometry() instanceof Sphere ? (Sphere)(copy.getSimpleBodies().get(0).getGeometry()) : null);
        assertThat(sphere).isNotNull();
        assertThat(sphere.getRadius()).isCloseTo(2.0, within(TOLERANCE));
        expectNear(copy.getSimpleBodies().get(0).getAffinePlacement().multiply(new Vector3Dd(0, 0, 0)), zUp(1, 2, 3));
        assertThat(provider.opened).isEmpty();
    }

    @Test
    void ShapeUnderAZeroScaleIsLeftOutAndReported()
    {
        MemoryProvider provider = new MemoryProvider();
        SimpleScene scene = new SimpleScene();
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        assertThat(importText(
            "#VRML V2.0 utf8\n"
            + "Transform { scale 0 1 1 children\n"
            + "  Shape { geometry Box { } }\n"
            + "}\n"
            + "Shape { geometry Sphere { } }\n",
            provider, scene, diagnostics)).isTrue();
        assertThat(scene.getSimpleBodies().size()).isEqualTo(1);
        assertThat(diagnostics.size()).as(String.valueOf(diagnosticsText(diagnostics))).isEqualTo(1);
        assertThat(diagnostics.get(0).getLine()).isEqualTo(3);
    }
}
