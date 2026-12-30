//! Package `java.text`. The module of a class has the suffix `_module`, because a class
//! and its module can not share a name; the classes are used without it.

#[path = "DecimalFormat.rs"]
mod DecimalFormat_module;
#[path = "FieldPosition.rs"]
mod FieldPosition_module;
#[path = "ParseException.rs"]
mod ParseException_module;
#[path = "SimpleDateFormat.rs"]
mod SimpleDateFormat_module;
#[path = "_TimeZone.rs"]
mod _TimeZone_module;

pub use _TimeZone_module::*;
pub use DecimalFormat_module::*;
pub use FieldPosition_module::*;
pub use ParseException_module::*;
pub use SimpleDateFormat_module::*;
