package interiors.view;

import interiors.model.Corridor;
import interiors.model.Environment;
import interiors.model.Furniture;
import interiors.model.Light;
import interiors.model.Microphone;
import interiors.model.MicrophoneSet;
import interiors.model.Opening;
import interiors.model.OpeningKind;
import interiors.model.Partition;
import interiors.model.PlacedElement;
import interiors.model.SoundSource;
import interiors.model.Space;
import interiors.planar.Point;
import interiors.planar.Polygons;
import interiors.planar.WallSegment;
import interiors.rules.PlanOutline;
import java.awt.BasicStroke;
import java.awt.Color;
import java.awt.Font;
import java.awt.FontMetrics;
import java.awt.Graphics2D;
import java.awt.RenderingHints;
import java.awt.geom.Ellipse2D;
import java.awt.geom.Line2D;
import java.awt.geom.Path2D;
import java.awt.image.BufferedImage;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.util.Comparator;
import java.util.List;
import java.util.Locale;
import javax.imageio.ImageIO;

/**
A building from above, with the ids that the commands use, its sizes, and a grid in meters. The X axis goes to the
right, and the Y one up.
*/
public final class PlanDrawing
{
    private static final int BORDER = 40;
    private static final double MARGIN = 0.5;
    /** With less pixels for each meter, the walls and the furniture have no names */
    private static final double DETAIL_SCALE = 45.0;
    private static final double SMALLEST_TICK = 30.0;
    private static final double[] GRID_STEPS = {1.0, 2.0, 5.0, 10.0, 20.0, 50.0, 100.0};
    private static final int NAME_SIZE = 13;
    private static final int DETAIL_SIZE = 10;
    private static final double MARK_RADIUS = 5.0;
    private static final double MARK_FRONT = 12.0;

    private static final Color WALL = new Color(90, 90, 90);
    private static final Color NAME = new Color(130, 130, 130);
    private static final Color AIR = Color.WHITE;
    private static final Color GRID = new Color(0, 0, 0, 28);
    private static final Color DOOR = new Color(200, 120, 40);
    private static final Color WINDOW = new Color(90, 170, 230);
    private static final Color PIECE = new Color(225, 205, 170);
    private static final Color LAMP = new Color(200, 160, 0);
    private static final Color SOURCE = new Color(210, 70, 0);
    private static final Color MICROPHONE = new Color(0, 90, 190);

    private final Environment environment;
    private final double left;
    private final double top;
    private final double scale;
    private final BufferedImage image;
    private final Graphics2D graphics;

    /**
    @param space the only one that is seen whole, or null for all of them; there is at least one
    @param size of the larger side of the image, in pixels
    */
    public PlanDrawing(Environment environment, Space space, int size)
    {
        this.environment = environment;
        List<Point> corners = (space == null ? environment.list(Space.class) : List.of(space)).stream()
            .flatMap(each -> each.outline().stream()).toList();
        double margin = MARGIN + environment.wallThickness();
        left = corners.stream().mapToDouble(Point::x).min().orElseThrow() - margin;
        top = corners.stream().mapToDouble(Point::y).max().orElseThrow() + margin;
        double width = corners.stream().mapToDouble(Point::x).max().orElseThrow() + margin - left;
        double height = top - corners.stream().mapToDouble(Point::y).min().orElseThrow() + margin;
        scale = (size - BORDER) / Math.max(width, height);
        image = new BufferedImage((int)Math.ceil(width * scale) + BORDER, (int)Math.ceil(height * scale) + BORDER,
            BufferedImage.TYPE_INT_RGB);
        graphics = image.createGraphics();
        graphics.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON);
        graphics.setRenderingHint(RenderingHints.KEY_TEXT_ANTIALIASING, RenderingHints.VALUE_TEXT_ANTIALIAS_ON);
        draw();
        graphics.dispose();
    }

    /** @return a PNG file */
    public byte[] toPng()
    {
        ByteArrayOutputStream file = new ByteArrayOutputStream();
        try {
            ImageIO.write(image, "png", file);
        }
        catch ( IOException e ) {
            // It is written in memory
            throw new IllegalStateException(e);
        }
        return file.toByteArray();
    }

    private void draw()
    {
        graphics.setColor(new Color(240, 240, 240));
        graphics.fillRect(0, 0, image.getWidth(), image.getHeight());
        List<Space> spaces = environment.list(Space.class);
        graphics.setColor(WALL);
        graphics.setStroke(new BasicStroke((float)(2.0 * environment.wallThickness() * scale),
            BasicStroke.CAP_BUTT, BasicStroke.JOIN_MITER));
        spaces.forEach(space -> graphics.draw(pathOf(space.outline())));
        graphics.setColor(AIR);
        spaces.forEach(space -> graphics.fill(pathOf(space.outline())));
        graphics.setStroke(new BasicStroke(1.0f));
        environment.list(Partition.class).forEach(partition -> fill(partition.footprint(), WALL));
        environment.list(Opening.class).forEach(opening -> PlanOutline.of(environment, opening).ifPresent(
            outline -> fill(outline.outline(), colorOf(opening))));
        drawGrid();
        environment.list(Furniture.class).stream()
            .flatMap(piece -> PlanOutline.of(environment, piece).stream())
            .sorted(Comparator.comparingDouble(PlanOutline::top)).forEach(outline -> {
                fill(outline.outline(), PIECE);
                graphics.setColor(WALL);
                graphics.draw(pathOf(outline.outline()));
            });
        // Under the marks and the numbers, which are smaller
        spaces.forEach(space ->
            write(nameplaceOf(space), 0.0, NAME_SIZE, NAME, space.id(), space.name(), sizeOf(space)));
        graphics.setColor(LAMP);
        environment.list(Light.class).stream().filter(light -> light.position() != null)
            .flatMap(light -> PlanOutline.of(environment, light).stream())
            .forEach(outline -> graphics.draw(pathOf(outline.outline())));
        environment.list(SoundSource.class).forEach(source -> drawMark(source, source.orientation().yaw(), SOURCE));
        environment.list(Microphone.class).forEach(
            microphone -> drawMark(microphone, microphone.orientation().yaw(), MICROPHONE));
        drawNames(spaces);
    }

    private void drawNames(List<Space> spaces)
    {
        boolean isDetailed = scale >= DETAIL_SCALE;
        for ( Opening opening : environment.list(Opening.class) ) {
            PlanOutline.of(environment, opening).ifPresent(outline ->
                write(middleOf(outline.outline()), 0.0, DETAIL_SIZE, Color.BLACK, shortIdOf(opening.id())));
        }
        if ( isDetailed ) {
            environment.list(Furniture.class).forEach(piece -> PlanOutline.of(environment, piece).ifPresent(outline ->
                write(middleOf(outline.outline()), 0.0, DETAIL_SIZE, WALL, shortIdOf(piece.id()))));
            environment.list(Light.class).stream().filter(light -> light.position() != null).forEach(light ->
                write(light.position().overFloor(), 0.0, DETAIL_SIZE, LAMP, shortIdOf(light.id())));
            environment.list(Partition.class).forEach(partition ->
                write(middleOf(partition.footprint()), 0.0, DETAIL_SIZE, SOURCE, partition.id()));
            spaces.forEach(space -> space.listWalls().forEach(this::writeWall));
        }
        environment.list(SoundSource.class).forEach(source ->
            write(source.position().overFloor(), MARK_FRONT, DETAIL_SIZE, SOURCE, source.id()));
        environment.list(MicrophoneSet.class).stream().filter(set -> set.head() != null).forEach(set ->
            write(set.head().position().overFloor(), MARK_FRONT, DETAIL_SIZE, MICROPHONE, set.id()));
        environment.list(Microphone.class).stream().filter(microphone -> !isEar(microphone)).forEach(microphone ->
            write(microphone.position().overFloor(), MARK_FRONT, DETAIL_SIZE, MICROPHONE, microphone.id()));
    }

    private boolean isEar(Microphone microphone)
    {
        return environment.list(MicrophoneSet.class).stream()
            .anyMatch(set -> set.head() != null && set.members().contains(microphone.id()));
    }

    private void drawGrid()
    {
        double step = GRID_STEPS[GRID_STEPS.length - 1];
        for ( int i = GRID_STEPS.length - 1; i >= 0 && GRID_STEPS[i] * scale >= SMALLEST_TICK; i-- ) {
            step = GRID_STEPS[i];
        }
        int bottom = image.getHeight() - BORDER;
        graphics.setFont(new Font(Font.SANS_SERIF, Font.PLAIN, DETAIL_SIZE));
        for ( double x = Math.ceil(left / step) * step; pixelX(x) < image.getWidth() - BORDER; x += step ) {
            graphics.setColor(GRID);
            graphics.draw(new Line2D.Double(BORDER + pixelX(x), 0.0, BORDER + pixelX(x), bottom));
            graphics.setColor(Color.BLACK);
            graphics.drawString(String.valueOf(Math.round(x)), (float)(BORDER + pixelX(x) - 4.0), bottom + 14.0f);
        }
        for ( double y = Math.floor(top / step) * step; pixelY(y) < bottom; y -= step ) {
            graphics.setColor(GRID);
            graphics.draw(new Line2D.Double(BORDER, pixelY(y), image.getWidth(), pixelY(y)));
            graphics.setColor(Color.BLACK);
            graphics.drawString(String.valueOf(Math.round(y)), 8.0f, (float)(pixelY(y) + 4.0));
        }
    }

    private void drawMark(PlacedElement element, double yaw, Color color)
    {
        double x = BORDER + pixelX(element.position().x());
        double y = pixelY(element.position().y());
        double angle = Math.toRadians(yaw);
        graphics.setColor(color);
        graphics.fill(new Ellipse2D.Double(
            x - MARK_RADIUS, y - MARK_RADIUS, 2.0 * MARK_RADIUS, 2.0 * MARK_RADIUS));
        graphics.draw(new Line2D.Double(x, y, x + MARK_FRONT * Math.cos(angle), y - MARK_FRONT * Math.sin(angle)));
    }

    private void writeWall(WallSegment wall)
    {
        String text = wall.surface() + " " + number(wall.length());
        graphics.setFont(new Font(Font.SANS_SERIF, Font.PLAIN, DETAIL_SIZE));
        if ( wall.length() * scale < graphics.getFontMetrics().stringWidth(text) ) {
            return;
        }
        boolean isSteep = Math.abs(wall.direction().y()) > Math.abs(wall.direction().x());
        double inside = (isSteep ? graphics.getFontMetrics().stringWidth(text) / 2.0 + 4.0 : DETAIL_SIZE) / scale;
        write(wall.pointAt(wall.length() / 2.0).plus(wall.outward(), -inside), 0.0, DETAIL_SIZE, WALL, text);
    }

    /** @param below pixels under the point */
    private void write(Point place, double below, int size, Color color, String... lines)
    {
        graphics.setFont(new Font(Font.SANS_SERIF, size == NAME_SIZE ? Font.BOLD : Font.PLAIN, size));
        graphics.setColor(color);
        FontMetrics metrics = graphics.getFontMetrics();
        int height = lines.length * metrics.getHeight();
        double y = metrics.getAscent() + Math.max(0.0,
            Math.min(image.getHeight() - height, pixelY(place.y()) + below - height / 2.0));
        for ( String line : lines ) {
            int width = metrics.stringWidth(line);
            double x = BORDER + pixelX(place.x()) - width / 2.0;
            graphics.drawString(line, (float)Math.max(0.0, Math.min(image.getWidth() - width, x)), (float)y);
            y += metrics.getHeight();
        }
    }

    private void fill(List<Point> outline, Color color)
    {
        graphics.setColor(color);
        graphics.fill(pathOf(outline));
    }

    private Path2D pathOf(List<Point> outline)
    {
        Path2D path = new Path2D.Double();
        for ( int i = 0; i < outline.size(); i++ ) {
            double x = BORDER + pixelX(outline.get(i).x());
            double y = pixelY(outline.get(i).y());
            if ( i == 0 ) {
                path.moveTo(x, y);
            }
            else {
                path.lineTo(x, y);
            }
        }
        path.closePath();
        return path;
    }

    private double pixelX(double x)
    {
        return (x - left) * scale;
    }

    private double pixelY(double y)
    {
        return (top - y) * scale;
    }

    private static Color colorOf(Opening opening)
    {
        return opening.kind() == OpeningKind.DOOR ? DOOR : opening.kind() == OpeningKind.WINDOW ? WINDOW : AIR;
    }

    private static String shortIdOf(String id)
    {
        return id.substring(id.indexOf('-') + 1);
    }

    private static String sizeOf(Space space)
    {
        if ( space instanceof Corridor corridor ) {
            double length = 0.0;
            for ( int i = 1; i < corridor.corners().size(); i++ ) {
                length += corridor.corners().get(i - 1).point().distanceTo(corridor.corners().get(i).point());
            }
            return number(length) + " long, " + number(corridor.width()) + " wide";
        }
        List<Point> outline = space.outline();
        double width = outline.stream().mapToDouble(Point::x).max().orElseThrow() -
            outline.stream().mapToDouble(Point::x).min().orElseThrow();
        double depth = outline.stream().mapToDouble(Point::y).max().orElseThrow() -
            outline.stream().mapToDouble(Point::y).min().orElseThrow();
        return number(width) + " x " + number(depth);
    }

    private static String number(double value)
    {
        return String.format(Locale.ROOT, "%.2f", value).replaceFirst("\\.?0+$", "");
    }

    private static Point middleOf(List<Point> outline)
    {
        return new Point(outline.stream().mapToDouble(Point::x).average().orElseThrow(),
            outline.stream().mapToDouble(Point::y).average().orElseThrow());
    }

    /** @return the middle of a space, or of one of its walls when that is out of it, as in an L */
    private static Point nameplaceOf(Space space)
    {
        Point middle = middleOf(space.outline());
        if ( Polygons.contains(space.outline(), middle) ) {
            return middle;
        }
        WallSegment wall = space.listWalls().stream()
            .max(Comparator.comparingDouble(WallSegment::length)).orElseThrow();
        return wall.pointAt(wall.length() / 2.0);
    }
}
