package vsdk.toolkit.io.geometry.stepCad.writer;

import java.io.ByteArrayOutputStream;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators.PrismFixtures;
import vsdk.toolkit.io.geometry.stepCad.StepLengthUnit;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static vsdk.toolkit.io.geometry.stepCad.StepSolidFixtures.box;
import static vsdk.toolkit.io.geometry.stepCad.StepSolidFixtures.count;
import static vsdk.toolkit.io.geometry.stepCad.StepSolidFixtures.frame;
import static vsdk.toolkit.io.geometry.stepCad.StepSolidFixtures.write;

class StepWriterTest
{
    @Test
    void given_box_when_exporting_then_writesAnAp242Part21File()
        throws Exception
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = box();

        // Action
        String text = write(solid, "it's a\\box", StepLengthUnit.METERS);

        // Assert
        assertThat(text).startsWith("ISO-10303-21;\nHEADER;\n")
            .endsWith("ENDSEC;\nEND-ISO-10303-21;\n")
            .contains("FILE_NAME('it''s a\\\\box',")
            .contains("AP242_MANAGED_MODEL_BASED_3D_ENGINEERING_MIM_LF")
            .contains("SI_UNIT($,.METRE.)")
            .contains("ADVANCED_BREP_SHAPE_REPRESENTATION('it''s a\\\\box'")
            .contains("PRODUCT('it''s a\\\\box'");
        assertThat(count(text, "MANIFOLD_SOLID_BREP(")).isEqualTo(1);
        assertThat(count(text, "ADVANCED_FACE(")).isEqualTo(6);
        assertThat(count(text, "FACE_OUTER_BOUND(")).isEqualTo(6);
        assertThat(count(text, "FACE_BOUND(")).isZero();
        assertThat(count(text, "EDGE_CURVE(")).isEqualTo(12);
        assertThat(count(text, "ORIENTED_EDGE(")).isEqualTo(24);
        assertThat(count(text, "VERTEX_POINT(")).isEqualTo(8);
    }

    @Test
    void given_frameWithAHole_when_exporting_then_writesItsInnerBounds()
        throws Exception
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = frame();

        // Action
        String text = write(solid, "frame", StepLengthUnit.METERS);

        // Assert
        assertThat(count(text, "ADVANCED_FACE(")).isEqualTo(10);
        assertThat(count(text, "FACE_BOUND(")).isEqualTo(2);
        assertThat(count(text, "VERTEX_POINT(")).isEqualTo(16);
    }

    @Test
    void given_eachUnit_when_exporting_then_declaresItAndScalesTheCoordinates()
        throws Exception
    {
        for ( StepLengthUnit unit : StepLengthUnit.values() ) {
            // 1. Arrange
            PolyhedralBoundedSolid solid = box();

            // Action
            String text = write(solid, "box", unit);

            // Assert
            assertThat(text).as(unit.name())
                .contains("SI_UNIT(" + unit.getSiPrefix() + ",.METRE.)")
                .contains(_StepEntityBuffer.fmt(3.0 * unit.getMetreScale()) + "))");
        }
    }

    @Test
    void given_noUnitOrName_when_exporting_then_usesMetresAndADefaultName()
        throws Exception
    {
        // 1. Arrange
        ByteArrayOutputStream out = new ByteArrayOutputStream();

        // Action
        StepWriter.exportSolid(box(), out, " ");

        // Assert
        assertThat(out.toString()).contains("SI_UNIT($,.METRE.)")
            .contains("PRODUCT('VitralSolid'");
        assertThat(write(box(), null, StepLengthUnit.METERS))
            .contains("PRODUCT('VitralSolid'");
    }

    @Test
    void given_missingArguments_when_exporting_then_throws()
    {
        // 1. Arrange
        ByteArrayOutputStream out = new ByteArrayOutputStream();

        // Action / Assert
        assertThatThrownBy(() -> StepWriter.exportSolid(null, out, "x"))
            .isInstanceOf(IllegalArgumentException.class)
            .hasMessageContaining("solid");
        assertThatThrownBy(() -> StepWriter.exportSolid(box(), null, "x"))
            .isInstanceOf(IllegalArgumentException.class)
            .hasMessageContaining("outputStream");
        assertThatThrownBy(() -> StepWriter.exportSolid(box(), out, "x", null))
            .isInstanceOf(IllegalArgumentException.class)
            .hasMessageContaining("lengthUnit");
    }

    @Test
    void given_solidsWithoutVolume_when_exporting_then_throws()
    {
        // 1. Arrange
        ByteArrayOutputStream out = new ByteArrayOutputStream();
        PolyhedralBoundedSolid empty = new PolyhedralBoundedSolid();
        PolyhedralBoundedSolid flat = PrismFixtures.prism(
            new double[][] {{0, 0}, {2, 0}, {2, 1}, {0, 1}}, 1e-13);

        // Action / Assert
        assertThatThrownBy(() -> StepWriter.exportSolid(empty, out, "x"))
            .isInstanceOf(IllegalStateException.class)
            .hasMessageContaining("too few");
        assertThatThrownBy(() -> StepWriter.exportSolid(flat, out, "x"))
            .isInstanceOf(IllegalStateException.class);
        assertThat(out.size()).isZero();
    }
}
