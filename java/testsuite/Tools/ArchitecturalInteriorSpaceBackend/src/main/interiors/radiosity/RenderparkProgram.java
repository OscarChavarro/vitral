package interiors.radiosity;

import interiors.model.Position;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.OptionalInt;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

/** The program `rpk` of rpkCpp: how it is called, and what it says. Nothing else knows it */
public final class RenderparkProgram
{
    /** It changes when the same model and quality give another solution */
    public static final String VERSION = "1";

    private static final Path PROGRAM =
        Path.of("cpp", "testsuite", "ApplicationCases", "RenderparkApplication", "build", "rpk");
    private static final Pattern ITERATION = Pattern.compile("radiance iteration (\\d+)");
    /** The one of the screens, which the page shows as it is */
    private static final String GAMMA = "2.2";

    private final Path program;

    /** @param home the folder of rpkCpp, already built */
    public RenderparkProgram(Path home)
    {
        program = home.toAbsolutePath().normalize().resolve(PROGRAM);
    }

    public boolean isBuilt()
    {
        return Files.isExecutable(program);
    }

    public Path getProgram()
    {
        return program;
    }

    /** @return the program and its arguments, for a model and the solution that it writes */
    public List<String> commandFor(Path model, Path solution, RadiosityQuality quality, RadiosityDevice device)
    {
        List<String> command = listMethod(model, quality, device);
        command.addAll(List.of("--radiance-model-output", escaped(solution), "--timings"));
        return command;
    }

    /** @return the program and its arguments, for a model and an image of its light */
    public List<String> commandFor(Path model, Path image, ImageView view, RadiosityQuality quality,
        RadiosityDevice device)
    {
        List<String> command = listMethod(model, quality, device);
        command.addAll(List.of(
            "--width", String.valueOf(view.width()), "--height", String.valueOf(view.height()),
            // It takes half of the angle
            "--camera-fov", String.valueOf(view.fieldOfView() / 2.0)));
        addPoint(command, "--camera-position", view.position());
        addPoint(command, "--camera-focus", view.target());
        addPoint(command, "--camera-up", view.up());
        command.addAll(List.of("--radiance-image-output", escaped(image)));
        return command;
    }

    private List<String> listMethod(Path model, RadiosityQuality quality, RadiosityDevice device)
    {
        List<String> command = new ArrayList<>(List.of(program.toString(), model.toString(),
            "--radiance-method", "galerkin", "--galerkin-iteration-method", "parallel-jacobi",
            "--iterations", String.valueOf(quality.getIterations()),
            "--galerkin-link-error-threshold", quality.getLinkError(),
            "--galerkin-min-element-area", RadiosityQuality.SMALLEST_AREA));
        if ( device == RadiosityDevice.GPU ) {
            command.addAll(List.of("--gpu", "--gpu-stages", "radiance"));
        }
        // The primaries are the ones with which the model was written, so gray is gray and red is red
        command.addAll(List.of("--tone-map-gamma", GAMMA,
            "--color-space-red", "0.64", "0.33", "--color-space-green", "0.29", "0.60",
            "--color-space-blue", "0.15", "0.06",
            "--color-space-white", "0.333333333333", "0.333333333333",
            "--save-last-only"));
        return command;
    }

    private static void addPoint(List<String> command, String option, Position point)
    {
        command.addAll(List.of(
            option, String.valueOf(point.x()), String.valueOf(point.y()), String.valueOf(point.z())));
    }

    /** The name of a file that it writes is a format */
    private static String escaped(Path file)
    {
        return file.toString().replace("%", "%%");
    }

    /** @return the iteration that begins with this line, from 1 */
    static OptionalInt iterationOf(String line)
    {
        Matcher matcher = ITERATION.matcher(line);
        return matcher.find() ? OptionalInt.of(Integer.parseInt(matcher.group(1)) + 1) : OptionalInt.empty();
    }
}
