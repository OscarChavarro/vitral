package interiors.mcp;

import interiors.access.Visitor;
import interiors.radiosity.RadiosityDevice;
import interiors.radiosity.RadiosityJob;
import interiors.radiosity.RadiosityQuality;
import interiors.rules.InvalidCommandException;
import interiors.rules.Range;
import interiors.rules.Rule;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.Optional;
import java.util.concurrent.TimeUnit;

/** The visual model, and the calculation of its light */
final class LightTools
{
    /** Seconds that a tool waits at most: many agents give up after a minute */
    static final Range WAIT = new Range(0.0, 50.0);
    private static final long PAUSE_MILLISECONDS = 100;

    private record Name(String environment)
    {
    }

    private record Calculation(String environment, RadiosityQuality quality, RadiosityDevice device)
    {
    }

    private record Question(String job, Integer waitSeconds)
    {
    }

    private record JobName(String job)
    {
    }

    private LightTools()
    {
    }

    static List<Tool> listTools()
    {
        return List.of(
            Tool.of("mgf_export", Name.class, false, (visitor, arguments) -> {
                Visitor.MadeModel made = visitor.makeMgf(arguments.environment());
                return ToolAnswer.of(Map.of("file", made.file(), "content", made.model().content()));
            }),
            Tool.of("radiosity_start", Calculation.class, false, (visitor, arguments) -> {
                visitor.checkEditor();
                return answerOf(visitor.jobs().submit(arguments.environment(),
                    Optional.ofNullable(arguments.quality()).orElse(RadiosityQuality.DRAFT),
                    Optional.ofNullable(arguments.device()).orElse(RadiosityDevice.GPU)));
            }),
            Tool.of("radiosity_status", Question.class, true, LightTools::tellStatus),
            Tool.of("radiosity_cancel", JobName.class, false, (visitor, arguments) -> {
                visitor.checkEditor();
                return answerOf(visitor.jobs().cancel(arguments.job()).orElseThrow(
                    () -> unknownJob(arguments.job())));
            }));
    }

    private static ToolAnswer tellStatus(Visitor visitor, Question question)
    {
        int wait = question.waitSeconds() == null ? 0 : question.waitSeconds();
        WAIT.check(wait, "waitSeconds");
        long end = System.nanoTime() + TimeUnit.SECONDS.toNanos(wait);
        while ( true ) {
            RadiosityJob job = visitor.jobs().find(question.job()).orElseThrow(() -> unknownJob(question.job()));
            if ( job.state().isFinished() || System.nanoTime() >= end ) {
                return answerOf(job);
            }
            try {
                Thread.sleep(PAUSE_MILLISECONDS);
            }
            catch ( InterruptedException e ) {
                // The backend ends
                Thread.currentThread().interrupt();
                return answerOf(job);
            }
        }
    }

    private static InvalidCommandException unknownJob(String job)
    {
        return new InvalidCommandException(Rule.UNKNOWN_ELEMENT, "There is no calculation " + job);
    }

    /** Without what the program says, which is in `radiosity.log` */
    private static ToolAnswer answerOf(RadiosityJob job)
    {
        Map<String, Object> answer = new LinkedHashMap<>();
        answer.put("job", job.id());
        answer.put("environment", job.name());
        answer.put("quality", job.quality());
        answer.put("device", job.device());
        answer.put("state", job.state());
        answer.put("iteration", job.iteration());
        answer.put("iterations", job.iterations());
        if ( job.message() != null ) {
            answer.put("message", job.message());
        }
        return ToolAnswer.of(answer);
    }
}
