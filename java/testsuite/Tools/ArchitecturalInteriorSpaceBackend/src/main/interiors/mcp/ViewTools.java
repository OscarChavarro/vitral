package interiors.mcp;

import interiors.access.Visitor;
import interiors.model.Environment;
import interiors.model.Position;
import interiors.model.Space;
import interiors.planar.Point;
import interiors.radiosity.ImageView;
import interiors.radiosity.RadiosityDevice;
import interiors.radiosity.RadiosityQuality;
import interiors.rules.InvalidCommandException;
import interiors.rules.Range;
import interiors.rules.Rule;
import interiors.store.EnvironmentState;
import interiors.view.PlanDrawing;
import java.util.List;
import java.util.Map;
import java.util.Optional;

/** Images of an environment, for who has no page to look at */
final class ViewTools
{
    private static final Range PIXELS = new Range(200.0, 2000.0);
    private static final int USUAL_WIDTH = 1000;
    private static final int USUAL_HEIGHT = 750;
    private static final double USUAL_ANGLE = 60.0;
    private static final int USUAL_WAIT_SECONDS = 45;
    private static final Range ANGLE = new Range(5.0, 150.0);

    private record Plan(String environment, String space, Integer size)
    {
    }

    private record Photo(String environment, Position position, Position target, Double fieldOfView,
        Integer width, Integer height, RadiosityQuality quality, RadiosityDevice device, Integer waitSeconds)
    {
    }

    private ViewTools()
    {
    }

    static List<Tool> listTools()
    {
        return List.of(
            Tool.of("view_plan", Plan.class, true, ViewTools::drawPlan),
            Tool.of("view_image", Photo.class, true, ViewTools::makeImage));
    }

    private static ToolAnswer drawPlan(Visitor visitor, Plan plan)
    {
        EnvironmentState state = visitor.workspace().getState(plan.environment());
        int size = sizeOr(plan.size(), USUAL_WIDTH);
        Space space = plan.space() == null ? null : state.environment().find(plan.space(), Space.class).orElseThrow(
            () -> new InvalidCommandException(Rule.UNKNOWN_ELEMENT, "There is no room nor corridor " + plan.space()));
        checkNotEmpty(state.environment());
        return ToolAnswer.ofImage(
            Map.of("revision", state.revision()), new PlanDrawing(state.environment(), space, size).toPng());
    }

    private static ToolAnswer makeImage(Visitor visitor, Photo photo)
    {
        visitor.checkEditor();
        EnvironmentState state = visitor.workspace().getState(photo.environment());
        checkNotEmpty(state.environment());
        if ( (photo.position() == null) != (photo.target() == null) ) {
            throw new InvalidCommandException(Rule.MALFORMED, "A view has position and target, or none of them");
        }
        double angle = photo.fieldOfView() == null ? USUAL_ANGLE : photo.fieldOfView();
        ANGLE.check(angle, "fieldOfView");
        int width = sizeOr(photo.width(), USUAL_WIDTH);
        int height = sizeOr(photo.height(), USUAL_HEIGHT);
        ImageView view = photo.position() == null ? aboveOf(state.environment(), angle, width, height) :
            new ImageView(photo.position(), photo.target(), angle, width, height);
        if ( view.position().equals(view.target()) ) {
            throw new InvalidCommandException(Rule.OUT_OF_RANGE, "The position and the target are the same point");
        }
        int wait = photo.waitSeconds() == null ? USUAL_WAIT_SECONDS : photo.waitSeconds();
        LightTools.WAIT.check(wait, "waitSeconds");
        Optional<byte[]> image = visitor.jobs().makeImage(photo.environment(), view,
            photo.quality() == null ? RadiosityQuality.DRAFT : photo.quality(),
            photo.device() == null ? RadiosityDevice.GPU : photo.device(), wait);
        return image.map(file -> ToolAnswer.ofImage(Map.of("revision", state.revision(),
            "position", view.position(), "target", view.target()), file)).orElseGet(
                () -> ToolAnswer.of(Map.of("state", "running", "message",
                    "The image is not ready. Ask again with the same arguments, and it continues")));
    }

    /** The ceilings are not seen from outside, so the whole building is seen from above */
    private static ImageView aboveOf(Environment environment, double angle, int width, int height)
    {
        List<Point> corners = environment.list(Space.class).stream()
            .flatMap(space -> space.outline().stream()).toList();
        double left = corners.stream().mapToDouble(Point::x).min().orElseThrow();
        double right = corners.stream().mapToDouble(Point::x).max().orElseThrow();
        double bottom = corners.stream().mapToDouble(Point::y).min().orElseThrow();
        double top = corners.stream().mapToDouble(Point::y).max().orElseThrow();
        double ceiling = environment.list(Space.class).stream().mapToDouble(Space::height).max().orElseThrow();
        double shorter = Math.min(width, height);
        // Half of what has to be seen, measured in the shorter side of the image
        double half = Math.max((right - left) * shorter / width, (top - bottom) * shorter / height) / 2.0;
        double distance = 1.1 * half / Math.tan(Math.toRadians(angle / 2.0));
        double x = (left + right) / 2.0;
        double y = (bottom + top) / 2.0;
        return new ImageView(
            new Position(x, y, ceiling + distance), new Position(x, y, 0.0), angle, width, height);
    }

    private static void checkNotEmpty(Environment environment)
    {
        if ( environment.list(Space.class).isEmpty() ) {
            throw new InvalidCommandException(Rule.OUTSIDE_SPACES, "There is no room to see");
        }
    }

    private static int sizeOr(Integer pixels, int usual)
    {
        if ( pixels == null ) {
            return usual;
        }
        PIXELS.check(pixels, "The size of the image");
        return pixels;
    }
}
