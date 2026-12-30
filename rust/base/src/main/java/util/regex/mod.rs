//! Package `java.util.regex`. The module of a class has the suffix `_module`, because a class
//! and its module can not share a name; the classes are used without it.

#[path = "Matcher.rs"]
mod Matcher_module;
#[path = "PatternSyntaxException.rs"]
mod PatternSyntaxException_module;
#[path = "Pattern.rs"]
mod Pattern_module;
#[path = "_CompiledExpression.rs"]
mod _CompiledExpression_module;
#[path = "_PosixExpression.rs"]
mod _PosixExpression_module;
#[path = "_PosixParser.rs"]
mod _PosixParser_module;
#[path = "_PosixTree.rs"]
mod _PosixTree_module;

pub use _CompiledExpression_module::*;
pub use _PosixExpression_module::*;
pub use _PosixParser_module::*;
pub use _PosixTree_module::*;
pub use Matcher_module::*;
pub use Pattern_module::*;
pub use PatternSyntaxException_module::*;
