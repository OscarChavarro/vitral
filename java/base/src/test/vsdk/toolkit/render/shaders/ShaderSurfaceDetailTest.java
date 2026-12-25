package vsdk.toolkit.render.shaders;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.light.PointLight;
import vsdk.toolkit.environment.material.MicroFacetedMaterial;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.environment.scene.PreparedSimpleScene;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.SurfaceAppearance;
import vsdk.toolkit.media.image.IndexedColorImageUncompressed;
import vsdk.toolkit.media.image.NormalMap;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.image.RGBPixel;
import vsdk.toolkit.render.TraceWorkspace;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
The shader chosen for each configuration, and the effect of the textures and
bump maps on the color of a point lit and seen from its normal, where the color
is known.
*/
class ShaderSurfaceDetailTest
{
    private static final double EPS = 1e-9;

    /** A point at the origin with normal +z, lit and seen from +z. */
    private static final class Fixture
    {
        final ArrayList<Light> lights = new ArrayList<>();
        final RayHit hit = new RayHit(RayHit.DETAIL_ALL, false);
        final TraceWorkspace workspace = new TraceWorkspace();

        Fixture()
        {
            lights.add(new PointLight(new Vector3Dd(0, 0, 10), new ColorRgb(1, 0.5, 0.25)));
            hit.setPoint(new Vector3Dd(0, 0, 0));
            hit.setNormal(new Vector3Dd(0, 0, 1));
            hit.setTangent(new Vector3Dd(1, 0, 0));
            hit.setU(0.5);
            hit.setV(0.5);
        }

        Shader.LocalShadingResult shade(Shader shader, SurfaceAppearance surface)
        {
            return shader.shadeLocal(hit, 0, 0, 1, lights, new PreparedSimpleScene(new ArrayList<SimpleBody>()),
                surface, workspace);
        }
    }

    private static SimpleMaterial matte()
    {
        return new SimpleMaterial().withAmbient(new ColorRgb(0, 0, 0)).withDiffuse(new ColorRgb(0.5, 0.5, 0.5))
            .withSpecular(new ColorRgb(0, 0, 0));
    }

    private static void putColor(RGBImageUncompressed image, int x, int y, int r, int g, int b)
    {
        RGBPixel p = new RGBPixel();
        p.r = (byte)r;
        p.g = (byte)g;
        p.b = (byte)b;
        image.putPixelRgb(x, y, p);
    }

    private static void expectColor(double r, double g, double b, ColorRgb color)
    {
        assertThat(color.r()).isCloseTo(r, offset(EPS));
        assertThat(color.g()).isCloseTo(g, offset(EPS));
        assertThat(color.b()).isCloseTo(b, offset(EPS));
    }

    private static void expectDirection(double x, double y, double z, Vector3Dd v)
    {
        double length = Math.sqrt(x * x + y * y + z * z);
        assertThat(v.x()).isCloseTo(x / length, offset(EPS));
        assertThat(v.y()).isCloseTo(y / length, offset(EPS));
        assertThat(v.z()).isCloseTo(z / length, offset(EPS));
    }

    /** Image 2 x 1 of a red texel and a blue one. */
    private static RGBImageUncompressed redAndBlue()
    {
        RGBImageUncompressed image = new RGBImageUncompressed();
        image.init(2, 1);
        putColor(image, 0, 0, 255, 0, 0);
        putColor(image, 1, 0, 0, 0, 255);
        return image;
    }

    /** Heights that grow by 0.2 of the full range at each texel of an axis. */
    private static NormalMap ramp(boolean alongX)
    {
        IndexedColorImageUncompressed heights = new IndexedColorImageUncompressed();
        heights.init(5, 5);
        for ( int y = 0; y < 5; y++ ) {
            for ( int x = 0; x < 5; x++ ) {
                heights.putPixel(x, y, (byte)(51 * (alongX ? x : y)));
            }
        }
        NormalMap map = new NormalMap();
        map.importBumpMap(heights, new Vector3Dd(1, 1, 1));
        return map;
    }

    private static boolean selects(Class<?> shaderClass, int shadingType, boolean withTexture, boolean withBumpMap)
    {
        RendererConfiguration quality = new RendererConfiguration();
        quality.setShadingType(shadingType);
        quality.setTexture(withTexture);
        quality.setBumpMap(withBumpMap);
        return ShaderSelector.select(quality).getClass() == shaderClass;
    }

    @Test
    void given_eachConfiguration_when_selected_then_hasTheShaderOfItsModelAndDetails()
    {
        // Action / Assert
        int noLight = RendererConfiguration.SHADING_TYPE_NOLIGHT;
        int flat = RendererConfiguration.SHADING_TYPE_FLAT;
        int gouraud = RendererConfiguration.SHADING_TYPE_GOURAUD;
        int phong = RendererConfiguration.SHADING_TYPE_PHONG;
        int cookTorrance = RendererConfiguration.SHADING_TYPE_COOK_TERRANCE;
        assertThat(selects(ConstantShader.class, noLight, false, false)).isTrue();
        assertThat(selects(ConstantTextureShader.class, noLight, true, false)).isTrue();
        assertThat(selects(FlatShader.class, flat, false, false)).isTrue();
        assertThat(selects(FlatTexturedShader.class, flat, true, false)).isTrue();
        assertThat(selects(GouraudTextureShader.class, gouraud, false, false)).isTrue();
        assertThat(selects(PhongShader.class, phong, false, false)).isTrue();
        assertThat(selects(PhongTextureShader.class, phong, true, false)).isTrue();
        assertThat(selects(PhongBumpShader.class, phong, false, true)).isTrue();
        assertThat(selects(PhongTextureBumpShader.class, phong, true, true)).isTrue();
        assertThat(selects(CookTorranceShader.class, cookTorrance, true, true)).isTrue();
    }

    @Test
    void given_textureOfTwoTexels_when_sampled_then_theirCentersHaveTheirColor()
    {
        // 1. Arrange
        RGBImageUncompressed image = redAndBlue();

        // Action / Assert: the centers are at 1/4 and 3/4, and the edge between them is their mean
        expectColor(1, 0, 0, CpuTextureSamplingConfig.sample(image, 0.25, 0.5));
        expectColor(0, 0, 1, CpuTextureSamplingConfig.sample(image, 0.75, 0.5));
        expectColor(0.5, 0, 0.5, CpuTextureSamplingConfig.sample(image, 0.5, 0.5));

        // Action: without offset each texel starts at its left border
        CpuTextureSamplingConfig.setTextureOffsetTexels(0, 0);
        ColorRgb atBorder = CpuTextureSamplingConfig.sample(image, 0.5, 0);
        ColorRgb atCenter = CpuTextureSamplingConfig.sample(image, 0.25, 0);
        CpuTextureSamplingConfig.setTextureOffsetTexels(-0.5, -0.5);

        // Assert
        expectColor(0, 0, 1, atBorder);
        expectColor(0.5, 0, 0.5, atCenter);
        // The C++ port gives black, as it returns a value
        assertThat(CpuTextureSamplingConfig.sample(null, 0.5, 0.5)).isNull();
    }

    @Test
    void given_texture_when_shadedWithoutLight_then_theColorIsTheProductWithTheDiffuse()
    {
        // 1. Arrange
        Fixture fixture = new Fixture();
        RGBImageUncompressed image = redAndBlue();
        SimpleMaterial material = matte();
        fixture.hit.setU(0.75);
        ConstantTextureShader shader = new ConstantTextureShader();
        ConstantShader withoutTexture = new ConstantShader();

        // Action
        Shader.LocalShadingResult textured = fixture.shade(shader, new SurfaceAppearance(material, image));
        Shader.LocalShadingResult plain = fixture.shade(shader, new SurfaceAppearance(material));
        Shader.LocalShadingResult constant = fixture.shade(withoutTexture, new SurfaceAppearance(material, image));

        // Assert
        expectColor(0, 0, 0.5, textured.color());
        expectColor(0.5, 0.5, 0.5, plain.color());
        expectColor(0.5, 0.5, 0.5, constant.color());
        expectDirection(0, 0, 1, textured.normal());
    }

    @Test
    void given_texture_when_shadedWithPhong_then_onlyTheDiffuseTermHasItsColor()
    {
        // 1. Arrange
        Fixture fixture = new Fixture();
        RGBImageUncompressed image = redAndBlue();
        SimpleMaterial material = matte().withSpecular(new ColorRgb(0.3, 0.3, 0.3));
        fixture.hit.setU(0.25);
        PhongTextureShader phong = new PhongTextureShader();
        PhongShader withoutTexture = new PhongShader();

        // Action
        ColorRgb textured = fixture.shade(phong, new SurfaceAppearance(material, image)).color();
        ColorRgb plain = fixture.shade(withoutTexture, new SurfaceAppearance(material, image)).color();

        // Assert: seen from the direction of the reflection, all the specular
        expectColor(0.8, 0.5 * 0.3, 0.25 * 0.3, textured);
        expectColor(0.8, 0.5 * 0.8, 0.25 * 0.8, plain);
    }

    @Test
    void given_heightRamps_when_shaded_then_theNormalTiltsAgainstTheSlope()
    {
        // 1. Arrange: a slope of 0.4 in two texels, as the derivatives of the map are taken
        Fixture fixture = new Fixture();
        SimpleMaterial material = matte();
        NormalMap alongX = ramp(true);
        NormalMap alongY = ramp(false);
        PhongBumpShader phong = new PhongBumpShader();
        CookTorranceShader cookTorrance = new CookTorranceShader(false, true);
        Shader[] shaders = {phong, cookTorrance};

        for ( int i = 0; i < 2; i++ ) {
            // Action
            Shader.LocalShadingResult x = fixture.shade(shaders[i], new SurfaceAppearance(material, null, alongX));
            Shader.LocalShadingResult y = fixture.shade(shaders[i], new SurfaceAppearance(material, null, alongY));

            // Assert: the rows of the image grow against the v axis
            expectDirection(-0.4, 0, 1, x.normal());
            expectDirection(0, 0.4, 1, y.normal());
            if ( i == 0 ) {
                // The diffuse term follows the cosine of the tilt
                assertThat(x.color().r()).isCloseTo(0.5 / Math.sqrt(1.16), offset(EPS));
            }
        }
    }

    @Test
    void given_unusableBumpData_when_shaded_then_theNormalIsKept()
    {
        // 1. Arrange: no map, a map without normals, and a tangent along the normal
        Fixture fixture = new Fixture();
        Fixture withoutTangent = new Fixture();
        withoutTangent.hit.setTangent(new Vector3Dd(0, 0, 1));
        SimpleMaterial material = matte();
        NormalMap zeros = new NormalMap();
        zeros.init(2, 2);
        NormalMap ramp = ramp(true);
        PhongBumpShader phong = new PhongBumpShader();
        CookTorranceShader cookTorrance = new CookTorranceShader(false, true);
        Shader[] shaders = {phong, cookTorrance};

        for ( int i = 0; i < 2; i++ ) {
            // Action / Assert
            expectDirection(0, 0, 1, fixture.shade(shaders[i], new SurfaceAppearance(material)).normal());
            expectDirection(0, 0, 1, fixture.shade(shaders[i], new SurfaceAppearance(material, null, zeros)).normal());
            expectDirection(0, 0, 1,
                withoutTangent.shade(shaders[i], new SurfaceAppearance(material, null, ramp)).normal());
        }
    }

    @Test
    void given_microfacets_when_seenFromTheLight_then_hasTheReflectanceOfTheBeckmannPeak()
    {
        // 1. Arrange
        Fixture fixture = new Fixture();
        MicroFacetedMaterial metal = new MicroFacetedMaterial();
        SimpleMaterial plastic = matte().withSpecular(new ColorRgb(0.3, 0.2, 0.1));
        RGBImageUncompressed image = redAndBlue();
        fixture.hit.setU(0.75);
        CookTorranceShader shader = new CookTorranceShader(true, false);

        // Action
        ColorRgb ofMetal = fixture.shade(shader, new SurfaceAppearance(metal)).color();
        ColorRgb ofPlastic = fixture.shade(shader, new SurfaceAppearance(plastic, image)).color();

        // Assert: D = 1 / (pi m^2), G = 1 and F = F0; without microfacets data, m is 0.35
        double pi = 3.14159265358979323846;
        double m = metal.getRoughness();
        double peak = metal.getKs() / (4 * pi * m * m);
        expectColor(metal.getKd() * metal.getDiffuse().r() + peak * metal.getFresnelF0().r(),
            0.5 * (metal.getKd() * metal.getDiffuse().g() + peak * metal.getFresnelF0().g()),
            0.25 * (metal.getKd() * metal.getDiffuse().b() + peak * metal.getFresnelF0().b()), ofMetal);
        double plasticPeak = 1 / (4 * pi * 0.35 * 0.35);
        expectColor(0.3 * plasticPeak, 0.5 * 0.2 * plasticPeak, 0.25 * (0.5 + 0.1 * plasticPeak), ofPlastic);
    }
}
