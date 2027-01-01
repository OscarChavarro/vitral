package vsdk.toolkit.io.geometry.mit;

import java.io.ByteArrayInputStream;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.VSDKFatalException;
import vsdk.toolkit.environment.geometry.curve.nurbs.NurbsCurve;
import vsdk.toolkit.environment.geometry.surface.nurbs.NurbsSurface;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectThrow;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/io/geometry/mit/ReaderMitNurbsBlockTest.cpp`;
each test method has the name of its cpp test.
*/
class ReaderMitNurbsBlockTest
{
    private static final String CAMERA = "eye 0 5 5\nlookat 0 0 0\nup 0 1 0\n";
    private static final String PLANE_CONTROLS =
        "control 0 0 0\ncontrol 0 2 0\ncontrol 2 0 0\ncontrol 2 2 0\n";

    private static SimpleScene readScene(String text) throws Exception
    {
        SimpleScene scene = new SimpleScene();
        try (InputStream is = new ByteArrayInputStream((CAMERA + text).getBytes(StandardCharsets.UTF_8))) {
            new ReaderMitScene().importEnvironment(is, scene);
        }
        return scene;
    }

    @Test
    void given_rationalCurve_when_reading_then_itIsAnArcOfCircle() throws Exception
    {
        SimpleScene scene = readScene("nurbs curve 2\nknots 0 0 0\nknots 1 1 1 # the same list\n" +
            "control 1 0 0\ncontrol 1 1 0 0.70710678118654752\ncontrol 0 1 0\nend\n");
        expectEq(1, scene.getSimpleBodies().size());
        expectTrue(scene.getSimpleBodies().get(0).getGeometry() instanceof NurbsCurve);
        NurbsCurve curve = (NurbsCurve)scene.getSimpleBodies().get(0).getGeometry();
        for ( double u = 0.0; u <= 1.0; u += 0.125 ) {
            expectNear(1.0, curve.evaluatePoint(u).length(), 1e-14);
        }
    }

    @Test
    void given_surface_when_reading_then_controlPointsGoInTheOrderOfV() throws Exception
    {
        SimpleScene scene = readScene("nurbs surface 1 1\nuknots 0 0 1 1\nvknots 0 0 1 1\n" + PLANE_CONTROLS + "end\n");
        expectEq(1, scene.getSimpleBodies().size());
        expectTrue(scene.getSimpleBodies().get(0).getGeometry() instanceof NurbsSurface);
        NurbsSurface surface = (NurbsSurface)scene.getSimpleBodies().get(0).getGeometry();
        expectNear(0.0, surface.evaluatePoint(0.25, 0.75).distance(new Vector3Dd(0.5, 1.5, 0.0)), 1e-14);
    }

    @Test
    void given_malformedBlocks_when_reading_then_rejectsThem()
    {
        String uKnots = "uknots 0 0 1 1\n";
        String vKnots = "vknots 0 0 1 1\n";
        String surface = "nurbs surface 1 1\n";
        String curveControls = "control 0 0 0\ncontrol 1 0 0\n";
        String[] blocks = {
            "nurbs\nend\n",
            "nurbs solid 1\nend\n",
            "nurbs curve 0\nend\n",
            "nurbs curve 99\nend\n",
            "nurbs surface 1\nend\n",
            "nurbs curve 1\nknots 0 0 1 1\nend\n",
            "nurbs curve 1\nknots 0 1 0 1\n" + curveControls + "end\n",
            "nurbs curve 1\nknots 0 0 1 x\n" + curveControls + "end\n",
            "nurbs curve 1\nknots 0 0 0 0\n" + curveControls + "end\n",
            "nurbs curve 1\nknots 0 0 0 1\n" + curveControls + "end\n",
            "nurbs curve 1\nuknots 0 0 1 1\n" + curveControls + "end\n",
            "nurbs curve 1\nknots 0 0 1 1\ncontrol 0 0 0\ncontrol 1 0 0 0\nend\n",
            "nurbs curve 1\nknots 0 0 1 1\ncontrol 0 0 0\ncontrol 1 0 0 1 1\nend\n",
            "nurbs curve 1\nknots 0 0 1 1\nsphere 0 0 0 1\n" + curveControls + "end\n",
            "nurbs curve 1\nknots 0 0 1 1\n" + curveControls,
            surface + uKnots + PLANE_CONTROLS + "end\n",
            surface + uKnots + vKnots + PLANE_CONTROLS + "control 0 0 0\nend\n",
            "csg union\n" + surface + uKnots + vKnots + PLANE_CONTROLS + "end\nend\n"};
        for ( int index = 0; index < blocks.length; index++ ) {
            String block = blocks[index];
            expectThrow(VSDKFatalException.class, () -> readScene(block), "" + index);
        }
    }
}
