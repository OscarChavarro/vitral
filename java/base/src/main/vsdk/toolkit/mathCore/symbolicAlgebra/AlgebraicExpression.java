package vsdk.toolkit.mathCore.symbolicAlgebra;
import java.io.Serial;

// Java basic classes
import java.io.IOException;
import java.util.HashMap;
import java.util.ArrayList;
import java.io.StreamTokenizer;
import java.io.StringReader;

// VSDK classes
import vsdk.toolkit.common.FundamentalEntity;

/**
A `AlgebraicExpression` is an algebraic expression composed of algebraic
variables, unary and binary operators (including basic logarithmic, exponential,
and trigonometric functions) with a set of values for algebraic variables
that can be evaluated, giving as a result a `double` value.

This class establishes a Facade (Facade design pattern for all regular
expression operations) and plays a user role in a composite design pattern
with _AlgebraicExpression*Node classes.
*/
public class AlgebraicExpression extends FundamentalEntity
{
    @Serial private static final long serialVersionUID = 20071014L;

    /// OWN: part of this object; released with it, or in `setExpression` when it is replaced.
    private _AlgebraicExpressionNode root;
    private HashMap<String, Double> values;

    public AlgebraicExpression()
    {
        values = new HashMap<String, Double>();
        defineValue("PI", Math.PI);
        defineValue("E", Math.E);
        root = null;
    }

    public final void
    defineValue(String name, double val)
    {
        values.put(name, Double.valueOf(val));
    }

    @Override
    public String toString()
    {
        String msg;

        if ( root == null ) {
            msg = "<Invalid Expression>";
        }
        else {
            msg = root.toString();
        }

        return msg;
    }

    public double getVariableValue(String name) throws AlgebraicExpressionException
    {
        Double val;
        val = values.get(name);
        if ( val == null ) {
            throw new AlgebraicExpressionException("AlgebraicExpression.getVariableValue: Variable \"" + name + "\" not defined");
        }
        return val.doubleValue();
    }

    private boolean isOperator(String cad)
    {
        boolean answer;
        if ( cad.length() > 1 ) return false;
        switch ( cad.charAt(0) ) {
          case '+':
          case '-':
          case '*':
          case '/':
          case '^':
            answer = true;
            break;
          default:
            answer = false;
            break;
        }
        return answer;
    }

    private boolean isNumber(String token)
    {
        char c = token.charAt(0);
        return (c >= '0' && c <= '9') || c == '.';
    }

    private double parseNumber(String token) throws AlgebraicExpressionException
    {
        // Double.parseDouble also accepts forms such as "2d" or "0x1p3"
        if ( !token.matches("([0-9]+\\.?[0-9]*|\\.[0-9]+)([eE][0-9]+)?") ) {
            throw new AlgebraicExpressionException("Parse error, invalid number \"" + token + "\"");
        }
        return Double.parseDouble(token);
    }

    private void checkParenthesis(ArrayList<String> tokens) throws AlgebraicExpressionException
    {
        int level = 0;

        for ( int i = 0; i < tokens.size() && level >= 0; i++ ) {
            if ( tokens.get(i).equals("(") ) {
                level++;
            }
            else if ( tokens.get(i).equals(")") ) {
                level--;
            }
        }
        if ( level != 0 ) {
            throw new AlgebraicExpressionException("Parse error, unbalanced parenthesis");
        }
    }

    /// OWN (return): new object; the caller holds it.
    private _AlgebraicExpressionNode buildExpressionTree(ArrayList<String> tokens)
        throws AlgebraicExpressionException
    {
        //-----------------------------------------------------------------
        int i;
        int level;
        char c;

        if ( tokens.isEmpty() ) {
            throw new AlgebraicExpressionException("Parse error, missing operand");
        }

        //- Trim out embracing parenthesis from expression ----------------
        while ( tokens.get(0).equals("(") &&
                tokens.get(tokens.size()-1).equals(")") ) {
            level = 0;
            boolean trim = true;

            for ( i = 0; i < tokens.size(); i++ ) {
                c = tokens.get(i).charAt(0);
                if ( c == '(' ) {
                    level++;
                }
                else if ( c == ')' ) {
                    level--;
                }
                if ( level == 0 && i < (tokens.size()-1) ) {
                    trim = false;
                }
            }

            if ( !trim ) {
                break;
            }
            tokens.remove(tokens.size()-1);
            tokens.remove(0);
            if ( tokens.isEmpty() ) {
                throw new AlgebraicExpressionException("Parse error, empty parenthesis");
            }
        }

        //- Trivial case: if I am a single token, I create myself here ----
        if ( tokens.size() == 1 ) {
            if ( isOperator(tokens.get(0)) ) {
                throw new AlgebraicExpressionException("Parse error, invalid placement for operator \'" + tokens.get(0).charAt(0) + "\'");
            }
            else if ( isNumber(tokens.get(0)) ) {
                return new _AlgebraicExpressionConstantNode(parseNumber(tokens.get(0)));
            }
            else {
                return new _AlgebraicExpressionVariableNode(this, tokens.get(0));
            }
        }

        //- Recursive cases -----------------------------------------------
        // Search for the top level binary operator that is evaluated last
        int lastAdditive = -1;
        int lastMultiplicative = -1;
        int firstPower = -1;
        boolean operandExpected = true;

        level = 0;
        for ( i = 0; i < tokens.size(); i++ ) {
            c = tokens.get(i).charAt(0);
            if ( c == '(' ) {
                level++;
                continue;
            }
            else if ( c == ')' ) {
                level--;
                operandExpected = false;
                continue;
            }
            if ( level != 0 ) {
                continue;
            }
            if ( !isOperator(tokens.get(i)) ) {
                operandExpected = false;
            }
            else if ( operandExpected ) {
                // Only the sign of an operand can be here
                if ( c != '-' ) {
                    throw new AlgebraicExpressionException("Parse error, invalid placement for operator \'" + c + "\'");
                }
            }
            else {
                operandExpected = true;
                if ( c == '+' || c == '-' ) {
                    // Left associative: the last one is the main one
                    lastAdditive = i;
                }
                else if ( c == '*' || c == '/' ) {
                    lastMultiplicative = i;
                }
                else if ( firstPower < 0 ) {
                    // Right associative: the first one is the main one
                    firstPower = i;
                }
            }
        }

        // The sign of an operand goes before `^`, and after the others
        int mainConnector = lastAdditive;
        if ( mainConnector < 0 ) {
            mainConnector = lastMultiplicative;
        }
        if ( mainConnector < 0 && tokens.get(0).charAt(0) == '-' ) {
            tokens.remove(0);
            if ( tokens.size() == 1 && isNumber(tokens.get(0)) ) {
                return new _AlgebraicExpressionConstantNode(-parseNumber(tokens.get(0)));
            }
            /// OWN: used only in this method, returned to the caller.
            _AlgebraicExpressionUnaryOperatorNode uo;
            uo = new _AlgebraicExpressionUnaryOperatorNode(this, "-");
            uo.setOperand(buildExpressionTree(tokens));
            return uo;
        }
        if ( mainConnector < 0 ) {
            mainConnector = firstPower;
        }

        if ( mainConnector < 0 ) {
            // Try a funcional form expression
            String functionName = tokens.get(0);
            if ( functionName.equals("(") || isNumber(functionName) ) {
                throw new AlgebraicExpressionException("Parse error, missing operator after \"" + functionName + "\"");
            }
            /// OWN: used only in this method, returned to the caller.
            _AlgebraicExpressionUnaryOperatorNode uo;
            uo = new _AlgebraicExpressionUnaryOperatorNode(this, functionName);
            tokens.remove(0);
            uo.setOperand(buildExpressionTree(tokens));
            return uo;
        }
        else {
            char op = tokens.get(mainConnector).charAt(0);

            ArrayList<String> leftTokens;
            leftTokens = new ArrayList<String>();
            for ( i = 0; i < mainConnector && i < tokens.size(); i++ ) {
                leftTokens.add(tokens.get(i));
            }

            ArrayList<String> rightTokens;
            rightTokens = new ArrayList<String>();
            for ( i = mainConnector + 1; i < tokens.size(); i++ ) {
                rightTokens.add(tokens.get(i));
            }

            /// OWN: used only in this method, returned to the caller.
            _AlgebraicExpressionBinaryOperatorNode bo;
            bo = new _AlgebraicExpressionBinaryOperatorNode(this, op);
            bo.setLeftOperand(buildExpressionTree(leftTokens));
            bo.setRightOperand(buildExpressionTree(rightTokens));
            return bo;
        }

        //-----------------------------------------------------------------
    }

    /**
    Changes the expression. The binary operators are, from higher to lower
    precedence, `^` (right associative), `*` and `/`, `+` and `-` (left
    associative). The sign `-` of an operand goes after `^`, so `-2^2` is -4.
    @param regexp
    @throws vsdk.toolkit.mathCore.symbolicAlgebra.AlgebraicExpressionException
    */
    public void setExpression(String regexp) throws AlgebraicExpressionException
    {
        //-----------------------------------------------------------------
        ArrayList<String> tokens;
        StringReader stream = new StringReader(regexp);
        StreamTokenizer parser = new StreamTokenizer(stream);

        tokens = new ArrayList<String>();
        parser.resetSyntax();
        parser.eolIsSignificant(false);
        parser.slashSlashComments(false);
        parser.slashStarComments(false);
        parser.whitespaceChars(0, ' ');
        parser.wordChars('A', 'Z');
        parser.wordChars('a', 'z');
        parser.wordChars('0', '9');
        parser.wordChars('_', '_');
        // Numbers are read as words: StreamTokenizer.parseNumbers would take
        // the operator `-` as part of them
        parser.wordChars('.', '.');
        parser.ordinaryChar('+');
        parser.ordinaryChar('-');
        parser.ordinaryChar('*');
        parser.ordinaryChar('/');
        parser.ordinaryChar('(');
        parser.ordinaryChar(')');
        parser.ordinaryChar('^');

        int tokenType;

        do {
            try {
                tokenType = parser.nextToken();
            }
            catch ( IOException e ) {
                break;
            }
            switch (tokenType) {
              case StreamTokenizer.TT_EOF:
                break;
              case StreamTokenizer.TT_WORD:
                tokens.add(parser.sval);
                break;
              default:
                String content;
                content = parser.toString();
                if ( parser.ttype != '\"' ) {
                    tokens.add("" + content.charAt(7));
                }
                break;
            }
        } while ( tokenType != StreamTokenizer.TT_EOF );

        //-----------------------------------------------------------------
        checkParenthesis(tokens);
        root = buildExpressionTree(tokens);
    }

    public double eval() throws AlgebraicExpressionException
    {
        if ( root == null ) {
            throw new AlgebraicExpressionException("Null expression, can not evaluate.");
        }
        return root.eval();
    }
}
