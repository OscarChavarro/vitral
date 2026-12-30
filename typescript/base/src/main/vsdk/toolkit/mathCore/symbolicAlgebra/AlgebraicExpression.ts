import { IOException } from "../../../../java/io/IOException.js";
import { StreamTokenizer } from "../../../../java/io/StreamTokenizer.js";
import { StringReader } from "../../../../java/io/StringReader.js";
import { Double } from "../../../../java/lang/Double.js";
import { ArrayList } from "../../../../java/util/ArrayList.js";
import { FundamentalEntity } from "../../common/FundamentalEntity.js";
import { AlgebraicExpressionException } from "./AlgebraicExpressionException.js";
import { _AlgebraicExpressionNode } from "./_AlgebraicExpressionNode.js";
import { _AlgebraicExpressionConstantNode } from "./_AlgebraicExpressionConstantNode.js";
import { _AlgebraicExpressionVariableNode } from "./_AlgebraicExpressionVariableNode.js";
import { _AlgebraicExpressionBinaryOperatorNode } from "./_AlgebraicExpressionBinaryOperatorNode.js";
import { _AlgebraicExpressionUnaryOperatorNode } from "./_AlgebraicExpressionUnaryOperatorNode.js";

/** Parses algebraic expressions into a tree that evaluates with the current variable bindings. */
export class AlgebraicExpression extends FundamentalEntity {
    /// OWN: held until replaced or released with this object
    private root: _AlgebraicExpressionNode | null = null;
    private readonly values = new Map<string, number>();

    public constructor() {
        super();
        this.defineValue("PI", Math.PI);
        this.defineValue("E", Math.E);
    }

    public defineValue(name: string, value: number): void {
        this.values.set(name, value);
    }

    public override toString(): string {
        return this.root === null ? "<Invalid Expression>" : this.root.toString();
    }

    public getVariableValue(name: string): number {
        const value = this.values.get(name);
        if (value === undefined) {
            throw new AlgebraicExpressionException(
                'AlgebraicExpression.getVariableValue: Variable "' + name + '" not defined',
            );
        }
        return value;
    }

    private isOperator(token: string): boolean {
        switch (token) {
            case "+":
            case "-":
            case "*":
            case "/":
            case "^":
                return true;
            default:
                return false;
        }
    }

    private isNumber(token: string): boolean {
        return /^[0-9.]/.test(token);
    }

    private parseNumber(token: string): number {
        // Double.parseDouble also accepts forms such as "2d" or "0x1p3"
        if (!/^([0-9]+\.?[0-9]*|\.[0-9]+)([eE][0-9]+)?$/.test(token)) {
            throw new AlgebraicExpressionException('Parse error, invalid number "' + token + '"');
        }
        return Double.parseDouble(token);
    }

    private checkParenthesis(tokens: ArrayList<string>): void {
        let level = 0;
        for (let i = 0; i < tokens.size() && level >= 0; i++) {
            if (tokens.get(i) === "(") {
                level++;
            } else if (tokens.get(i) === ")") {
                level--;
            }
        }
        if (level !== 0) {
            throw new AlgebraicExpressionException("Parse error, unbalanced parenthesis");
        }
    }

    /// OWN (return): new object; the caller owns it
    private buildExpressionTree(tokens: ArrayList<string>): _AlgebraicExpressionNode {
        if (tokens.isEmpty()) {
            throw new AlgebraicExpressionException("Parse error, missing operand");
        }

        // Trim enclosing parentheses only when they enclose the entire expression.
        while (tokens.get(0) === "(" && tokens.get(tokens.size() - 1) === ")") {
            let level = 0;
            let trim = true;
            for (let i = 0; i < tokens.size(); i++) {
                const c = tokens.get(i).charAt(0);
                if (c === "(") {
                    level++;
                } else if (c === ")") {
                    level--;
                }
                if (level === 0 && i < tokens.size() - 1) {
                    trim = false;
                }
            }
            if (!trim) {
                break;
            }
            tokens.remove(tokens.size() - 1);
            tokens.remove(0);
            if (tokens.isEmpty()) {
                throw new AlgebraicExpressionException("Parse error, empty parenthesis");
            }
        }

        if (tokens.size() === 1) {
            const token = tokens.get(0);
            const c = token.charAt(0);
            if (this.isOperator(token)) {
                throw new AlgebraicExpressionException("Parse error, invalid placement for operator '" + c + "'");
            }
            if (this.isNumber(token)) {
                return new _AlgebraicExpressionConstantNode(this.parseNumber(token));
            }
            return new _AlgebraicExpressionVariableNode(this, token);
        }

        // Search for the top level binary operator that is evaluated last
        let lastAdditive = -1;
        let lastMultiplicative = -1;
        let firstPower = -1;
        let operandExpected = true;
        let level = 0;
        for (let i = 0; i < tokens.size(); i++) {
            const token = tokens.get(i);
            const c = token.charAt(0);
            if (c === "(") {
                level++;
                continue;
            } else if (c === ")") {
                level--;
                operandExpected = false;
                continue;
            }
            if (level !== 0) {
                continue;
            }
            if (!this.isOperator(token)) {
                operandExpected = false;
            } else if (operandExpected) {
                // Only the sign of an operand can be here
                if (c !== "-") {
                    throw new AlgebraicExpressionException("Parse error, invalid placement for operator '" + c + "'");
                }
            } else {
                operandExpected = true;
                if (c === "+" || c === "-") {
                    // Left associative: the last one is the main one
                    lastAdditive = i;
                } else if (c === "*" || c === "/") {
                    lastMultiplicative = i;
                } else if (firstPower < 0) {
                    // Right associative: the first one is the main one
                    firstPower = i;
                }
            }
        }

        // The sign of an operand goes before `^`, and after the others
        let mainConnector = lastAdditive;
        if (mainConnector < 0) {
            mainConnector = lastMultiplicative;
        }
        if (mainConnector < 0 && tokens.get(0) === "-") {
            tokens.remove(0);
            if (tokens.size() === 1 && this.isNumber(tokens.get(0))) {
                return new _AlgebraicExpressionConstantNode(-this.parseNumber(tokens.get(0)));
            }
            const unary = new _AlgebraicExpressionUnaryOperatorNode(this, "-");
            unary.setOperand(this.buildExpressionTree(tokens));
            return unary;
        }
        if (mainConnector < 0) {
            mainConnector = firstPower;
        }

        if (mainConnector < 0) {
            // Try a functional form expression
            const functionName = tokens.get(0);
            if (functionName === "(" || this.isNumber(functionName)) {
                throw new AlgebraicExpressionException('Parse error, missing operator after "' + functionName + '"');
            }
            const unary = new _AlgebraicExpressionUnaryOperatorNode(this, functionName);
            tokens.remove(0);
            unary.setOperand(this.buildExpressionTree(tokens));
            return unary;
        }

        const operator = tokens.get(mainConnector).charAt(0);
        const leftTokens = new ArrayList<string>();
        for (let i = 0; i < mainConnector; i++) {
            leftTokens.add(tokens.get(i));
        }
        const rightTokens = new ArrayList<string>();
        for (let i = mainConnector + 1; i < tokens.size(); i++) {
            rightTokens.add(tokens.get(i));
        }

        const binary = new _AlgebraicExpressionBinaryOperatorNode(this, operator);
        binary.setLeftOperand(this.buildExpressionTree(leftTokens));
        binary.setRightOperand(this.buildExpressionTree(rightTokens));
        return binary;
    }

    /**
    Changes the expression. The binary operators are, from higher to lower
    precedence, `^` (right associative), `*` and `/`, `+` and `-` (left
    associative). The sign `-` of an operand goes after `^`, so `-2^2` is -4.
    */
    public setExpression(expression: string): void {
        /// OWN: released at the end of this function
        const stream = new StringReader(expression);
        const parser = new StreamTokenizer(stream);
        const tokens = new ArrayList<string>();
        parser.resetSyntax();
        parser.eolIsSignificant(false);
        parser.slashSlashComments(false);
        parser.slashStarComments(false);
        parser.whitespaceChars(0, 32);
        parser.wordChars(65, 90);
        parser.wordChars(97, 122);
        parser.wordChars(48, 57);
        parser.wordChars(95, 95);
        // Numbers are read as words: StreamTokenizer.parseNumbers would take
        // the operator `-` as part of them
        parser.wordChars(46, 46);
        for (const operator of "+-*/()^") {
            parser.ordinaryChar(operator.charCodeAt(0));
        }

        let tokenType: number;
        do {
            try {
                tokenType = parser.nextToken();
            } catch (error) {
                if (error instanceof IOException) {
                    break;
                }
                throw error;
            }
            switch (tokenType) {
                case StreamTokenizer.TT_EOF:
                    break;
                case StreamTokenizer.TT_WORD:
                    // The tokenizer sets sval before returning TT_WORD.
                    tokens.add(parser.sval!);
                    break;
                default:
                    if (parser.ttype !== 34) {
                        tokens.add(parser.toString().charAt(7));
                    }
                    break;
            }
        } while (tokenType !== StreamTokenizer.TT_EOF);

        this.checkParenthesis(tokens);
        this.root = this.buildExpressionTree(tokens);
    }

    public eval(): number {
        if (this.root === null) {
            throw new AlgebraicExpressionException("Null expression, can not evaluate.");
        }
        return this.root.eval();
    }
}
