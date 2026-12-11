//= This example serves as a testbed for AlgebraicExpression class.           =

// VSDK classes
import { AlgebraicExpression, Double } from "@vitral/base";
import { CommandLineParser } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineParser";

export class AlgebraicExpressionExample {
    public static main(argv: string[]): number {
        // The words of the expression are the operands; a word that starts with
        // '-' and is not a number (as "-x") must come after "--"
        const parser = new CommandLineParser("AlgebraicExpressionExample", "[options] [--] [EXPRESSION...]");
        parser.setDescription(
            "Parses the expression made of the operands, joined with spaces (666.0 when there are " +
                "none), and prints it and its value.",
        );
        parser.setOperandCount(0, CommandLineParser.UNLIMITED_OPERANDS);
        const result = parser.parse(argv);
        const exitCode = CommandLineParser.reportOutcome(parser, result);
        if (exitCode !== null) {
            return exitCode;
        }
        const args: string[] = [];
        for (let i = 0; i < result.getOperandCount(); i++) {
            args.push(result.getOperand(i));
        }

        const regexp: AlgebraicExpression = new AlgebraicExpression();

        try {
            if (args.length <= 0) {
                regexp.setExpression("666.0");
            } else {
                let joined = "";
                let i: number;
                for (i = 0; i < args.length; i++) {
                    joined += args[i];
                    if (i < args.length - 1) {
                        joined += " ";
                    }
                }
                console.log("Parsing from " + args.length + ' parameters with regexp "' + joined + '"');
                regexp.setExpression(joined);
            }
            console.log("REGEXP:\n" + regexp);
            console.log("REGEXP VALUE:\n" + Double.toString(regexp.eval()));
        } catch (e) {
            console.log("Error processing regular expression." + e);
        }
        return 0;
    }
}

process.exitCode = AlgebraicExpressionExample.main(process.argv.slice(2));
