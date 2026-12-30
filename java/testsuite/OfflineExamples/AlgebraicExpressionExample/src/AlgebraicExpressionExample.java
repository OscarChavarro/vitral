//= This example serves as a testbed for AlgebraicExpression class.           =

// VSDK classes
import vsdk.toolkit.common.commandLineOptions.CommandLineParseResult;
import vsdk.toolkit.common.commandLineOptions.CommandLineParser;
import vsdk.toolkit.mathCore.symbolicAlgebra.AlgebraicExpression;

public class AlgebraicExpressionExample 
{
    public static void main (String[] args) {
        // The words of the expression are the operands; a word that starts with
        // '-' and is not a number (as "-x") must come after "--"
        CommandLineParser parser = new CommandLineParser("AlgebraicExpressionExample",
            "[options] [--] [EXPRESSION...]");
        parser.setDescription("Parses the expression made of the operands, joined with spaces (666.0 when there "
            + "are none), and prints it and its value.");
        parser.setOperandCount(0, CommandLineParser.getUnlimitedOperands());
        CommandLineParseResult result = parser.parse(args);
        int[] exitCode = {0};
        if ( CommandLineParser.reportOutcome(parser, result, exitCode) ) {
            System.exit(exitCode[0]);
        }

        AlgebraicExpression regexp = new AlgebraicExpression();

        try {
            final int wordCount = result.getOperandCount();
            if ( wordCount <= 0 ) {
                regexp.setExpression("666.0");
            }
            else {
                String joined = "";
                int i;
                for ( i = 0; i < wordCount; i++ ) {
                    joined += result.getOperand(i);
                    if ( i < wordCount - 1 ) {
                        joined += " ";
                    }
                }
                System.out.println("Parsing from " + wordCount + " parameters with regexp \"" + joined + "\"");
                regexp.setExpression(joined);
            }
            System.out.println("REGEXP:\n" + regexp);
            System.out.println("REGEXP VALUE:\n" + regexp.eval());
        }
        catch ( Exception e ) {
            System.out.println("Error processing regular expression." + e);
        }
    }

}
