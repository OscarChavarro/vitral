import java.io.File;
import java.io.FileOutputStream;

import models.TangibleInterfaceGizmosModel;
import options.TangibleInterfaceGizmoCreatorOptions;
import render.Jogl4HeadlessRenderer;
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.commandLineOptions.CommandLineParseResult;
import vsdk.toolkit.common.commandLineOptions.CommandLineParser;
import vsdk.toolkit.gui.WindowSystemOptions;
import vsdk.toolkit.io.geometry.stl.StlWriter;

public class TangibleInterfaceGizmoCreator
{
    private static final double STL_EXPORT_SCALE_FACTOR = 100.0;

    public static void main(String[] args)
    {
        TangibleInterfaceGizmoCreatorOptions options = new TangibleInterfaceGizmoCreatorOptions();
        WindowSystemOptions windowOptions = InteractiveModelPreviewer.createWindowSystemOptions();
        CommandLineParser parser = new CommandLineParser("TangibleInterfaceGizmoCreator", "[options]");
        options.configure(parser);
        parser.addGroup(windowOptions);
        CommandLineParseResult result = parser.parse(args);
        int[] exitCode = {0};
        if ( CommandLineParser.reportOutcome(parser, result, exitCode) ) {
            System.exit(exitCode[0]);
        }

        TangibleInterfaceGizmosModel model = new TangibleInterfaceGizmosModel();

        VSDK.setWithSystemExit(false);
        VSDK.setWithFatalExceptions(true);

        applyOptionOverrides(model, options);
        buildSolidWithRecovery(model);

        if ( options.isOffline() ) {
            exportOfflineStl(model);
            Jogl4HeadlessRenderer renderer = new Jogl4HeadlessRenderer(
                model, new File(options.getOutputFile()));
            renderer.render();
            if ( model.isErrorState() ) {
                System.err.println("[TangibleInterfaceGizmoCreator] BUILD-ERROR: "
                    + model.getErrorMessage());
                System.exit(2);
            }
            return;
        }

        InteractiveModelPreviewer.launch(model, windowOptions);
    }

    private static void exportOfflineStl(TangibleInterfaceGizmosModel model)
    {
        if ( model.getSolid() == null || model.isErrorState() ) {
            return;
        }

        int modelIndex = model.getSolidModelName().getDisplayIndex();
        File outputFile = new File("output" + modelIndex + ".stl");
        ensureParentFolder(outputFile);
        try (FileOutputStream outputStream = new FileOutputStream(outputFile)) {
            StlWriter.exportSolid(model.getSolid(), outputStream,
                STL_EXPORT_SCALE_FACTOR);
            System.out.println("[TangibleInterfaceGizmoCreator] Exported " +
                outputFile.getPath());
        }
        catch ( Exception e ) {
            System.err.println("[TangibleInterfaceGizmoCreator] STL export failed: "
                + e.getMessage());
        }
    }

    private static void ensureParentFolder(File outputFile)
    {
        File parent = outputFile.getParentFile();
        if ( parent == null ) {
            return;
        }
        if ( parent.exists() ) {
            if ( !parent.isDirectory() ) {
                throw new IllegalStateException("Output parent path is not a directory: "
                    + parent.getPath());
            }
            return;
        }

        boolean created = parent.mkdirs();
        if ( !created && !parent.isDirectory() ) {
            throw new IllegalStateException("Unable to create output directory: "
                + parent.getPath());
        }
    }

    private static void applyOptionOverrides(
        TangibleInterfaceGizmosModel model,
        TangibleInterfaceGizmoCreatorOptions options)
    {
        if ( options.isSolidModelGiven() ) {
            model.setSolidModelName(options.getSolidModel());
        }
        if ( options.isPointsGiven() ) {
            model.getQuality().setPoints(options.getPoints());
        }
        if ( options.isWiresGiven() ) {
            model.getQuality().setWires(options.getWires());
        }
        if ( options.isSurfacesGiven() ) {
            model.getQuality().setSurfaces(options.getSurfaces());
        }
        if ( options.isShadingTypeGiven() ) {
            model.getQuality().setShadingType(options.getShadingType());
        }
    }

    public static void buildSolidWithRecovery(TangibleInterfaceGizmosModel model)
    {
        try {
            model.clearErrorState();
            model.setSolid(models.GeneralModelsBuilder.buildSolid(model));
            if ( model.getSolid() == null ) {
                throw new IllegalStateException("Solid builder returned null");
            }
        }
        catch ( Exception e ) {
            model.setErrorState(formatBuildErrorMessage(model, e));
        }
    }

    private static String formatBuildErrorMessage(
        TangibleInterfaceGizmosModel model,
        Throwable e)
    {
        StringBuilder msg = new StringBuilder();
        msg.append("Build error");
        if ( model.getSolidModelName() != null ) {
            msg.append(" [").append(model.getSolidModelName().name()).append("]");
        }
        msg.append(": ").append(e.getClass().getSimpleName());
        if ( e.getMessage() != null && !e.getMessage().isEmpty() ) {
            msg.append(" - ").append(e.getMessage());
        }
        return msg.toString();
    }
}
