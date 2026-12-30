//= This example serves as a testbed for AlgebraicExpression class.           =

#include <stdio.h>

#include "java/lang/Double.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/mathCore/symbolicAlgebra/AlgebraicExpression.h"
#include "vsdk/toolkit/mathCore/symbolicAlgebra/AlgebraicExpressionException.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"

int main(int argc, char** argv)
{
    // The words of the expression are the operands; a word that starts with
    // '-' and is not a number (as "-x") must come after "--"
    CommandLineParser parser("AlgebraicExpressionExample", "[options] [--] [EXPRESSION...]");
    parser.setDescription("Parses the expression made of the operands, joined with spaces (666.0 when there are "
        "none), and prints it and its value.");
    parser.setOperandCount(0, CommandLineParser::UNLIMITED_OPERANDS);
    const CommandLineParseResult result = parser.parse(argc, argv);
    int exitCode = 0;
    if ( CommandLineParser::reportOutcome(parser, result, &exitCode) ) {
        return exitCode;
    }

    AlgebraicExpression regexp;

    try {
        const int wordCount = result.getOperandCount();
        if ( wordCount == 0 ) {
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
            printf("Parsing from %d parameters with regexp \"%s\"\n",
                        wordCount, joined.c_str());
            regexp.setExpression(joined);
        }
        printf("REGEXP:\n%s\n", regexp.toString().c_str());
        printf("REGEXP VALUE:\n%s\n",
                    Double::toString(regexp.eval()).c_str());
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const AlgebraicExpressionException& e ) {
        // Same text as the Java version prints for the exception
        printf("Error processing regular expression."
                    "vsdk.toolkit.mathCore.symbolicAlgebra.AlgebraicExpressionException: %s\n",
                    e.getMessage().c_str());
    }
#endif
    return 0;
}
