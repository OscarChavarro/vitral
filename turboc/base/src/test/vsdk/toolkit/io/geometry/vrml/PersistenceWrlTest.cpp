#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "java/lang/String.h"
#include "java/io/ByteArrayOutputStream.h"
#include <string.h>
#include "java/util/ArrayList.txx"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/environment/background/CubemapBackground.h"
#include "vsdk/toolkit/environment/background/SimpleBackground.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/vrml/PersistenceWrl.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"

const double TOLERANCE = 1e-9;
const char *const MAIN_URL = "scenes/main.wrl";

/**
Texts and one-color images in memory, by URL: the tests touch no file. It
remembers every URL it was asked for
*/
class MemoryProvider : public WrlResourceProvider {
  private:
    HashMap<String, String> texts;
    HashMap<String, ArrayList<long> > pictures;

  public:
    ArrayList<String> opened;
    ArrayList<String> imagesRead;

    void put(const String &url, const String &text)
    {
        texts.put(url, text);
    }

    /// An image of `rows` rows of one pixel, row 0 at the top, each of the color 0xRRGGBB given
    void putImage(const String &url, const ArrayList<long> &rows)
    {
        pictures.put(url, rows);
    }

    PersistenceElement *open(const String &url)
    {
        opened.add(url.c_str());
        const String *found = texts.get(url);
        if ( found == NULL ) {
            return NULL;
        }
        return FilePersistenceElement::ofBytes(
            ((const unsigned char *)(found->c_str())), found->length());
    }

    Image *readImage(const String &url)
    {
        imagesRead.add(url.c_str());
        const ArrayList<long> *found = pictures.get(url);
        if ( found == NULL ) {
            return NULL;
        }
        RGBImageUncompressed *image = new RGBImageUncompressed();
        int height = ((int)(found->size()));
        image->init(1, height);
        int y;
        for ( y = 0; y < height; y++ ) {
            long color = found->get(y);
            image->putPixel(0, y, ((char)(color >> 16)), ((char)(color >> 8)),
                ((char)(color)));
        }
        return image;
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

/// Imports the text as the file MAIN_URL
static BOOLEAN
importText(const String &text, MemoryProvider *provider, SimpleScene *scene,
    ArrayList<WrlDiagnostic> *diagnostics)
{
    FilePersistenceElement *source = FilePersistenceElement::ofBytes(
        ((const unsigned char *)(text.c_str())), text.length());
    BOOLEAN imported = PersistenceWrl::importEnvironment(source, MAIN_URL, provider, scene, diagnostics);
    delete source;
    return imported;
}

/// A VRML point (Y up) in VITRAL coordinates (Z up)
static Vector3Dd
zUp(double x, double y, double z)
{
    return Vector3Dd(x, -z, y);
}

static void
expectNear(const Vector3Dd &a, const Vector3Dd &b)
{
    EXPECT_NEAR(a.x(), b.x(), TOLERANCE);
    EXPECT_NEAR(a.y(), b.y(), TOLERANCE);
    EXPECT_NEAR(a.z(), b.z(), TOLERANCE);
}

/// The color 0xRRGGBB of a pixel (a long: 24 bits do not fit in the int of Turbo C++)
static long
colorAt(const Image *image, int x, int y)
{
    RGBPixel pixel;
    image->getPixelRgb(x, y, &pixel);
    return ((long)((unsigned char)(pixel.getR()))) << 16 | ((long)((unsigned char)(pixel.getG()))) << 8 |
        ((long)((unsigned char)(pixel.getB())));
}

/// A list of the colors given
static ArrayList<long>
colors(long first)
{
    ArrayList<long> list;
    list.add(first);
    return list;
}

static ArrayList<long>
colors(long first, long second)
{
    ArrayList<long> list = colors(first);
    list.add(second);
    return list;
}

static BOOLEAN
contains(const ArrayList<String> &urls, const String &url)
{
    long i;
    for ( i = 0; i < urls.size(); i++ ) {
        if ( urls.get(i).equals(url) ) {
            return TRUE;
        }
    }
    return FALSE;
}


TEST(PersistenceWrlTest, ImportsInlinesInPlaceWithTheirOwnBaseUrls)
{
    MemoryProvider provider;
    provider.put("scenes/parts/child.wrl",
        "#VRML V2.0 utf8\n"
        "Transform { translation 0 2 0 children [\n"
        "  Shape { geometry Box { } }\n"
        "  Inline { url \"grandChild.wrl\" }\n"
        "] }\n");
    provider.put("scenes/parts/grandChild.wrl", "#VRML V2.0 utf8\nShape { geometry Sphere { } }\n");
    SimpleScene scene;
    ArrayList<WrlDiagnostic> diagnostics;
    ASSERT_TRUE(importText(
        "#VRML V2.0 utf8\n"
        "Transform { translation 1 0 0 children Inline { url \"parts/child.wrl\" } }\n",
        &provider, &scene, &diagnostics));
    EXPECT_EQ(diagnostics.size(), 0);
    ASSERT_EQ(scene.getSimpleBodies().size(), 2);
    EXPECT_NE(((scene.getSimpleBodies().get(0)->getGeometry()) != NULL && (scene.getSimpleBodies().get(0)->getGeometry())->instanceOf(Box::CLASS) ? (Box *)(scene.getSimpleBodies().get(0)->getGeometry()) : (Box *)NULL), NULL);
    EXPECT_NE(((scene.getSimpleBodies().get(1)->getGeometry()) != NULL && (scene.getSimpleBodies().get(1)->getGeometry())->instanceOf(Sphere::CLASS) ? (Sphere *)(scene.getSimpleBodies().get(1)->getGeometry()) : (Sphere *)NULL), NULL);
    for ( long i = 0; i < 2; i++ ) {
        expectNear(scene.getSimpleBodies().get(i)->getAffinePlacement().multiply(Vector3Dd(0, 0, 0)),
            zUp(1, 2, 0));
    }
    EXPECT_TRUE(contains(provider.opened, "scenes/parts/grandChild.wrl"));
}

TEST(PersistenceWrlTest, InlineTriesItsUrlsInOrderAndReportsWhenNoneOpens)
{
    MemoryProvider provider;
    provider.put("scenes/second.wrl", "#VRML V2.0 utf8\nShape { geometry Box { } }\n");
    SimpleScene scene;
    ArrayList<WrlDiagnostic> diagnostics;
    ASSERT_TRUE(importText(
        "#VRML V2.0 utf8\n"
        "Inline { url [ \"first.wrl\" \"second.wrl\" ] }\n"
        "Inline { url \"missing.wrl\" }\n",
        &provider, &scene, &diagnostics));
    EXPECT_EQ(scene.getSimpleBodies().size(), 1);
    ASSERT_EQ(diagnostics.size(), 1);
    EXPECT_EQ(diagnostics.get(0).getLine(), 3);
    EXPECT_FALSE(diagnostics.get(0).isError());
}

TEST(PersistenceWrlTest, InlineThatIncludesItselfIsReportedOnce)
{
    MemoryProvider provider;
    provider.put("scenes/loop.wrl",
        "#VRML V2.0 utf8\n"
        "Shape { geometry Box { } }\n"
        "Inline { url \"main.wrl\" }\n");
    SimpleScene scene;
    ArrayList<WrlDiagnostic> diagnostics;
    ASSERT_TRUE(importText("#VRML V2.0 utf8\n\nInline { url \"loop.wrl\" }\n", &provider, &scene, &diagnostics));
    EXPECT_EQ(scene.getSimpleBodies().size(), 1);
    ASSERT_EQ(diagnostics.size(), 1);
    // On the line of the outer Inline, with the file and line of the inner one
    EXPECT_EQ(diagnostics.get(0).getLine(), 3);
    String message = diagnostics.get(0).getMessage().c_str();
    EXPECT_NE(message.indexOf("scenes/loop.wrl\", line 3"), -1);
    EXPECT_NE(message.indexOf("includes itself"), -1);
}

TEST(PersistenceWrlTest, InlineWithAnErrorGivesWayToItsNextUrl)
{
    MemoryProvider provider;
    provider.put("scenes/broken.wrl", "#VRML V2.0 utf8\nShape {\n  geometry Box { size 1 1 }\n}\n");
    provider.put("scenes/notVrml.x3d", "<?xml version=\"1.0\"?>\n<X3D/>\n");
    provider.put("scenes/good.wrl", "#VRML V2.0 utf8\nShape { geometry Box { } }\n");
    SimpleScene scene;
    ArrayList<WrlDiagnostic> diagnostics;
    ASSERT_TRUE(importText(
        "#VRML V2.0 utf8\n"
        "Shape { geometry Sphere { } }\n"
        "Inline { url [ \"broken.wrl\" \"notVrml.x3d\" ] }\n"
        "Inline { url [ \"notVrml.x3d\" \"good.wrl\" ] }\n",
        &provider, &scene, &diagnostics));
    EXPECT_EQ(scene.getSimpleBodies().size(), 2);
    String text = diagnosticsText(diagnostics);
    ASSERT_EQ(diagnostics.size(), 4);
    int lines[] = { 3, 3, 3, 4 };
    for ( long i = 0; i < diagnostics.size(); i++ ) {
        EXPECT_EQ(diagnostics.get(i).getLine(), lines[i]);
        EXPECT_FALSE(diagnostics.get(i).isError());
    }
    EXPECT_NE(text.indexOf("\"scenes/broken.wrl\" is not read as VRML 97 (line 3: error"), -1);
    EXPECT_NE(text.indexOf("none of its URLs can be read"), -1);
}

TEST(PersistenceWrlTest, ExternProtoComesFromTheProvider)
{
    MemoryProvider provider;
    provider.put("scenes/library.wrl",
        "#VRML V2.0 utf8\n"
        "PROTO Ball [ field SFFloat size 1 ] { Shape { geometry Sphere { radius IS size } } }\n");
    SimpleScene scene;
    ArrayList<WrlDiagnostic> diagnostics;
    ASSERT_TRUE(importText(
        "#VRML V2.0 utf8\n"
        "EXTERNPROTO Ball [ field SFFloat size ] \"library.wrl#Ball\"\n"
        "Ball { size 3 }\n",
        &provider, &scene, &diagnostics));
    EXPECT_EQ(diagnostics.size(), 0);
    ASSERT_EQ(scene.getSimpleBodies().size(), 1);
    Sphere *sphere = ((scene.getSimpleBodies().get(0)->getGeometry()) != NULL && (scene.getSimpleBodies().get(0)->getGeometry())->instanceOf(Sphere::CLASS) ? (Sphere *)(scene.getSimpleBodies().get(0)->getGeometry()) : (Sphere *)NULL);
    ASSERT_NE(sphere, NULL);
    EXPECT_NEAR(sphere->getRadius(), 3.0, TOLERANCE);
}

TEST(PersistenceWrlTest, ImageTextureComesFromTheProviderWithItsTopRowUp)
{
    MemoryProvider provider;
    // Row 0, the top of the picture, is red; row 1 is blue
    provider.putImage("scenes/textures/two.png", colors(0xFF0000L, 0x0000FFL));
    SimpleScene scene;
    ArrayList<WrlDiagnostic> diagnostics;
    ASSERT_TRUE(importText(
        "#VRML V2.0 utf8\n"
        "Shape {\n"
        "  appearance Appearance {\n"
        "    material Material { }\n"
        "    texture ImageTexture { url [ \"none.png\" \"textures/two.png\" ] }\n"
        "  }\n"
        "  geometry Sphere { }\n"
        "}\n"
        "Shape {\n"
        "  appearance Appearance { material Material { } texture ImageTexture { url \"missing.png\" } }\n"
        "  geometry Sphere { }\n"
        "}\n",
        &provider, &scene, &diagnostics));
    ASSERT_EQ(scene.getSimpleBodies().size(), 2);
    Image *texture = scene.getSimpleBodies().get(0)->getTexture();
    ASSERT_NE(texture, NULL);
    EXPECT_EQ(scene.getImages().size(), 1);
    // As decoded: VITRAL images keep the top row of the picture first (the
    // shaders sample row 0 at v = 1, the top of a VRML texture)
    EXPECT_EQ(colorAt(texture, 0, 0), 0xFF0000L);
    EXPECT_EQ(colorAt(texture, 0, 1), 0x0000FFL);
    EXPECT_EQ(scene.getSimpleBodies().get(1)->getTexture(), NULL);
    ASSERT_EQ(diagnostics.size(), 1);
    EXPECT_EQ(diagnostics.get(0).getLine(), 10);
    EXPECT_TRUE(contains(provider.imagesRead, "scenes/none.png"));
    EXPECT_TRUE(contains(provider.imagesRead, "scenes/textures/two.png"));
}

TEST(PersistenceWrlTest, PanoramaBecomesACubemapWithTheFacesOfTheSameName)
{
    MemoryProvider provider;
    const char *const names[] = { "front", "right", "back", "left", "bottom", "top" };
    int i;
    for ( i = 0; i < 6; i++ ) {
        provider.putImage(String("scenes/") + names[i] + ".png", colors(0x101010L * (i + 1)));
    }
    SimpleScene scene;
    ArrayList<WrlDiagnostic> diagnostics;
    ASSERT_TRUE(importText(
        "#VRML V2.0 utf8\n"
        "Background {\n"
        "  frontUrl \"front.png\" backUrl \"back.png\" leftUrl \"left.png\"\n"
        "  rightUrl \"right.png\" topUrl \"top.png\" bottomUrl \"bottom.png\"\n"
        "}\n",
        &provider, &scene, &diagnostics));
    EXPECT_EQ(diagnostics.size(), 0);
    CubemapBackground *cubemap = (scene.getActiveBackground() != NULL && scene.getActiveBackground()->instanceOf(CubemapBackground::CLASS) ? (CubemapBackground *)scene.getActiveBackground() : (CubemapBackground *)NULL);
    ASSERT_NE(cubemap, NULL);
    EXPECT_EQ(scene.getImages().size(), 6);
    for ( i = 0; i < 6; i++ ) {
        EXPECT_EQ(colorAt(cubemap->getImages()[i], 0, 0), 0x101010L * (i + 1));
    }
    // VRML directions see the faces of their names
    const double directions[6][3] = { { 0, 0, -1 }, { 1, 0, 0 }, { 0, 0, 1 }, { -1, 0, 0 }, { 0, -1, 0 }, { 0, 1, 0 } };
    for ( i = 0; i < 6; i++ ) {
        ColorRgb color = cubemap->colorInDireccion(zUp(directions[i][0], directions[i][1], directions[i][2]));
        EXPECT_NEAR(color.r(), 0x10 * (i + 1) / 255.0, 1e-6);
    }
}

TEST(PersistenceWrlTest, IncompletePanoramaGivesTheSkyColor)
{
    MemoryProvider provider;
    provider.putImage("scenes/front.png", colors(0xFFFFFFL));
    SimpleScene scene;
    ArrayList<WrlDiagnostic> diagnostics;
    ASSERT_TRUE(importText(
        "#VRML V2.0 utf8\n"
        "Background {\n"
        "  skyColor 0.2 0.4 0.6\n"
        "  frontUrl \"front.png\" backUrl \"front.png\" leftUrl \"front.png\"\n"
        "  rightUrl \"front.png\" topUrl \"front.png\" bottomUrl \"missing.png\"\n"
        "}\n",
        &provider, &scene, &diagnostics));
    SimpleBackground *background = (scene.getActiveBackground() != NULL && scene.getActiveBackground()->instanceOf(SimpleBackground::CLASS) ? (SimpleBackground *)scene.getActiveBackground() : (SimpleBackground *)NULL);
    ASSERT_NE(background, NULL);
    EXPECT_NEAR(background->colorInDireccion(Vector3Dd(0, 0, 1)).g(), 0.4, TOLERANCE);
    EXPECT_EQ(scene.getImages().size(), 0);
    ASSERT_EQ(diagnostics.size(), 1);
    EXPECT_EQ(diagnostics.get(0).getLine(), 2);
}

TEST(PersistenceWrlTest, DocumentWithAnErrorLeavesTheSceneAsItWas)
{
    MemoryProvider provider;
    const char *const texts[] = {
        "#VRML V2.0 utf8\nShape { geometry Box { size 1 1 } }\n",
        "#VRML V2.0 utf8\nShape { geometry Box { } }\nUnknownNode { }\n"
    };
    for ( int i = 0; i < 2; i++ ) {
        SimpleScene scene;
        ArrayList<WrlDiagnostic> diagnostics;
        EXPECT_FALSE(importText(texts[i], &provider, &scene, &diagnostics));
        EXPECT_EQ(scene.getSimpleBodies().size(), 0);
        EXPECT_TRUE(diagnostics.size() > 0 && diagnostics.get(0).isError());
    }
}

TEST(PersistenceWrlTest, ExportedSceneImportsBack)
{
    MemoryProvider provider;
    SimpleScene original;
    ArrayList<WrlDiagnostic> diagnostics;
    ASSERT_TRUE(importText(
        "#VRML V2.0 utf8\n"
        "Transform { translation 1 2 3 children Shape { geometry Sphere { radius 2 } } }\n",
        &provider, &original, &diagnostics));

    ByteArrayOutputStream output;
    FilePersistenceElement *destination = new FilePersistenceElement(&output);
    ASSERT_TRUE(PersistenceWrl::exportEnvironment(destination, original, WrlExportConfiguration(), &diagnostics));
    delete destination;
    // The text of the bytes, which have no zero
    output.write(0);
    String text(((const char *)(output.toByteArray())));

    SimpleScene copy;
    ASSERT_TRUE(importText(text, &provider, &copy, &diagnostics));
    EXPECT_EQ(diagnostics.size(), 0);
    ASSERT_EQ(copy.getSimpleBodies().size(), 1);
    Sphere *sphere = ((copy.getSimpleBodies().get(0)->getGeometry()) != NULL && (copy.getSimpleBodies().get(0)->getGeometry())->instanceOf(Sphere::CLASS) ? (Sphere *)(copy.getSimpleBodies().get(0)->getGeometry()) : (Sphere *)NULL);
    ASSERT_NE(sphere, NULL);
    EXPECT_NEAR(sphere->getRadius(), 2.0, TOLERANCE);
    expectNear(copy.getSimpleBodies().get(0)->getAffinePlacement().multiply(Vector3Dd(0, 0, 0)), zUp(1, 2, 3));
    EXPECT_TRUE(provider.opened.isEmpty());
}

TEST(PersistenceWrlTest, ShapeUnderAZeroScaleIsLeftOutAndReported)
{
    MemoryProvider provider;
    SimpleScene scene;
    ArrayList<WrlDiagnostic> diagnostics;
    ASSERT_TRUE(importText(
        "#VRML V2.0 utf8\n"
        "Transform { scale 0 1 1 children\n"
        "  Shape { geometry Box { } }\n"
        "}\n"
        "Shape { geometry Sphere { } }\n",
        &provider, &scene, &diagnostics));
    EXPECT_EQ(scene.getSimpleBodies().size(), 1);
    ASSERT_EQ(diagnostics.size(), 1);
    EXPECT_EQ(diagnostics.get(0).getLine(), 3);
}

VITRAL_TEST_MAIN()
