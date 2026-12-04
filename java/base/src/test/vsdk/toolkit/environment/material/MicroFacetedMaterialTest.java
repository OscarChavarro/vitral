package vsdk.toolkit.environment.material;

import java.io.File;
import java.io.IOException;
import java.io.PrintStream;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.List;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.ValueSource;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatIllegalArgumentException;
import static org.assertj.core.api.Assertions.assertThatIllegalStateException;
import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/material/MicroFacetedMaterialTest.cpp`;
the test methods whose name is that of a cpp test are its port.
*/
class MicroFacetedMaterialTest
{
    @Test
    void ParsesNumericFieldsBeforeTemporaryStringsExpire() throws Exception
    {
        // 1. Arrange
        // cpp mkstemp("/tmp/vitral-microfacet-XXXXXX").
        File temporary = File.createTempFile("vitral-microfacet-", "", new File("/tmp"));
        final String filename = temporary.getPath();
        PrintStream out = new PrintStream(temporary, "ISO-8859-1");
        out.print("material_name,roughness,alpha,kd,ks,f0_r,f0_g,f0_b,eta_r,eta_g,eta_b,kappa_r,kappa_g,kappa_b,fresnel_model,ndf_model,geometry_model\n");
        out.print("Copper, 0.25 ,0.0625,0.125,0.875,0.926255,0.719206,0.503129,0.27,0.68,1.32,3.61,2.62,2.29,1,1,1\n");
        out.print("Aluminium,0.4,0.16,0.2,0.7,0.9,0.8,0.7,1.35,0.97,0.62,7.47,6.4,5.3,0,0,0\n");
        out.close();

        // Action
        MicroFacetedMaterial material = new MicroFacetedMaterial(filename, "Copper");
        MicroFacetedMaterial aluminium = new MicroFacetedMaterial(filename, "Aluminium");
        temporary.delete();

        // Assert
        expectDoubleEq(0.25, material.getRoughness());
        expectDoubleEq(0.0625, material.getAlpha());
        expectDoubleEq(0.125, material.getKd());
        expectDoubleEq(0.875, material.getKs());
        expectDoubleEq(0.926255, material.getFresnelF0().r());
        expectDoubleEq(0.719206, material.getFresnelF0().g());
        expectDoubleEq(0.503129, material.getFresnelF0().b());
        expectDoubleEq(0.27, material.getEta().r());
        expectDoubleEq(2.62, material.getKappa().g());
        expectEq(1, material.getFresnelModel());
        expectEq(1, material.getNdfModel());
        expectEq(1, material.getGeometryModel());
        expectDoubleEq(0.4, aluminium.getRoughness());
        expectDoubleEq(0.16, aluminium.getAlpha());
        expectDoubleEq(1.35, aluminium.getEta().r());
        expectDoubleEq(7.47, aluminium.getKappa().r());
        expectEq(0, aluminium.getFresnelModel());
    }

    @TempDir
    private Path folder;

    private String writeCsv(String text) throws IOException
    {
        return Files.writeString(folder.resolve("materials.csv"), text).toString();
    }

    private static List<Object> attributesOf(MicroFacetedMaterial material)
    {
        return List.of(
            material.getName(), material.getAmbient(), material.getDiffuse(), material.getSpecular(),
            material.isDoubleSided(), material.getReflectionCoefficient(), material.getRefractionCoefficient(),
            material.getOpacity(), material.getPhongExponent(), material.getRoughness(), material.getAlpha(),
            material.getFresnelF0(), material.getEta(), material.getKappa(), material.getKd(), material.getKs(),
            material.getFresnelModel(), material.getNdfModel(), material.getGeometryModel());
    }

    @Test
    void given_aMaterial_when_copyingIt_then_theMicrofacetParametersAreKept() throws Exception
    {
        // 1. Arrange
        MicroFacetedMaterial material = new MicroFacetedMaterial(writeCsv(
            "material_name,roughness,alpha,kd,ks,diffuse_r,f0_g,eta_b,kappa_r,fresnel_model,ndf_model,geometry_model\n"
            + "Gold,0.25,0.5,0.125,0.875,0.3,0.7,1.3,3.6,1,1,1\n"), "Gold");

        // Action
        Material copy = material.copy();
        MicroFacetedMaterial constructed = new MicroFacetedMaterial(material);

        // Assert
        assertThat(copy).isNotSameAs(material).isInstanceOf(MicroFacetedMaterial.class);
        assertThat(attributesOf((MicroFacetedMaterial)copy)).isEqualTo(attributesOf(material));
        assertThat(attributesOf(constructed)).isEqualTo(attributesOf(material));
    }

    @Test
    void given_aFileWithoutALastNewLine_when_readingItsLastMaterial_then_itIsFound() throws Exception
    {
        // 1. Arrange
        String fileName = writeCsv("material_name,roughness\nGold,0.5\nSilver,0.25");

        // Action
        MicroFacetedMaterial material = new MicroFacetedMaterial(fileName, "Silver");

        // Assert
        assertThat(material.getRoughness()).isEqualTo(0.25);
    }

    @Test
    void given_fieldsThatAreMissingOrEmpty_when_readingAMaterial_then_theDefaultsAreUsed() throws Exception
    {
        // 1. Arrange
        MicroFacetedMaterial defaults = new MicroFacetedMaterial();
        // Blank lines, carriage returns, rows without all the columns and names in another case
        String fileName = writeCsv("roughness, MATERIAL_NAME ,kd,ndf_model,eta_r\r\n\r\n0.9\r\n0.5, Gold ,,,\r\n");

        // Action
        MicroFacetedMaterial material = new MicroFacetedMaterial(fileName, " gOLD ");

        // Assert
        assertThat(material.getName()).isEqualTo("Gold");
        assertThat(material.getRoughness()).isEqualTo(0.5);
        assertThat(material.getAlpha()).isEqualTo(0.25);
        assertThat(material.getKd()).isEqualTo(defaults.getKd());
        assertThat(material.getKs()).isEqualTo(defaults.getKs());
        assertThat(material.getEta()).isEqualTo(defaults.getEta());
        assertThat(material.getDiffuse()).isEqualTo(defaults.getDiffuse());
        assertThat(material.getNdfModel()).isEqualTo(MicroFacetedMaterial.NDF_MODEL_BECKMANN);
    }

    @Test
    void given_valuesOutOfRange_when_readingAMaterial_then_theyAreClamped() throws Exception
    {
        // 1. Arrange
        String fileName = writeCsv("material_name,roughness,alpha,kd,ks\nGold,1.5,-2,-0.1,7\n");

        // Action
        MicroFacetedMaterial material = new MicroFacetedMaterial(fileName, "Gold");

        // Assert
        assertThat(material.getRoughness()).isEqualTo(1.0);
        assertThat(material.getAlpha()).isZero();
        assertThat(material.getKd()).isZero();
        assertThat(material.getKs()).isEqualTo(1.0);
    }

    @Test
    void given_noFileOrNoName_when_creatingAMaterial_then_itIsTheDefaultOne()
    {
        // 1. Arrange
        List<Object> expected = attributesOf(new MicroFacetedMaterial());

        // Action / Assert
        assertThat(attributesOf(new MicroFacetedMaterial(null, "Gold"))).isEqualTo(expected);
        assertThat(attributesOf(new MicroFacetedMaterial("materials.csv", null))).isEqualTo(expected);
    }

    @Test
    void given_aMaterialOrAFileThatDoesNotExist_when_reading_then_itIsReported() throws Exception
    {
        // 1. Arrange
        String fileName = writeCsv("material_name,roughness\nGold,0.5\n");
        String missingFileName = folder.resolve("missing.csv").toString();

        // Action / Assert
        assertThatIllegalArgumentException().isThrownBy(() -> new MicroFacetedMaterial(fileName, "Silver"))
            .withMessageContaining("Silver");
        assertThatIllegalArgumentException().isThrownBy(() -> new MicroFacetedMaterial(missingFileName, "Gold"))
            .withMessageContaining("missing.csv");
    }

    @ParameterizedTest
    @ValueSource(strings = {"", "\n", " \nGold,0.5\n", "material_name,roughness\nGold,rough\n"})
    void given_aMalformedFile_when_reading_then_theCauseIsReported(String text) throws Exception
    {
        // 1. Arrange
        String fileName = writeCsv(text);

        // Action / Assert
        assertThatIllegalStateException().isThrownBy(() -> new MicroFacetedMaterial(fileName, "Gold"))
            .withCauseInstanceOf(IllegalArgumentException.class);
    }
}
