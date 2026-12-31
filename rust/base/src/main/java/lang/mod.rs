//! Package `java.lang`. The module of a class has the suffix `_module`, because a class
//! and its module can not share a name; the classes are used without it.

pub mod reflect;

#[path = "Appendable.rs"]
mod Appendable_module;
#[path = "ArithmeticException.rs"]
mod ArithmeticException_module;
#[path = "ArrayIndexOutOfBoundsException.rs"]
mod ArrayIndexOutOfBoundsException_module;
#[path = "AutoCloseable.rs"]
mod AutoCloseable_module;
#[path = "Boolean.rs"]
mod Boolean_module;
#[path = "Byte.rs"]
mod Byte_module;
#[path = "CharSequence.rs"]
mod CharSequence_module;
#[path = "Character.rs"]
mod Character_module;
#[path = "ClassLoader.rs"]
mod ClassLoader_module;
#[path = "ClassNotFoundException.rs"]
mod ClassNotFoundException_module;
#[path = "Class.rs"]
mod Class_module;
#[path = "CloneNotSupportedException.rs"]
mod CloneNotSupportedException_module;
#[path = "Cloneable.rs"]
mod Cloneable_module;
#[path = "Comparable.rs"]
mod Comparable_module;
#[path = "Deprecated.rs"]
mod Deprecated_module;
#[path = "Double.rs"]
mod Double_module;
#[path = "Error.rs"]
mod Error_module;
#[path = "Exception.rs"]
mod Exception_module;
#[path = "Float.rs"]
mod Float_module;
#[path = "FunctionalInterface.rs"]
mod FunctionalInterface_module;
#[path = "IllegalArgumentException.rs"]
mod IllegalArgumentException_module;
#[path = "IllegalMonitorStateException.rs"]
mod IllegalMonitorStateException_module;
#[path = "IllegalStateException.rs"]
mod IllegalStateException_module;
#[path = "IllegalThreadStateException.rs"]
mod IllegalThreadStateException_module;
#[path = "IndexOutOfBoundsException.rs"]
mod IndexOutOfBoundsException_module;
#[path = "Integer.rs"]
mod Integer_module;
#[path = "Long.rs"]
mod Long_module;
#[path = "Math.rs"]
mod Math_module;
#[path = "NegativeArraySizeException.rs"]
mod NegativeArraySizeException_module;
#[path = "NullPointerException.rs"]
mod NullPointerException_module;
#[path = "NumberFormatException.rs"]
mod NumberFormatException_module;
#[path = "Object.rs"]
mod Object_module;
#[path = "OutOfMemoryError.rs"]
mod OutOfMemoryError_module;
#[path = "Override.rs"]
mod Override_module;
#[path = "ProcessBuilder.rs"]
mod ProcessBuilder_module;
#[path = "Process.rs"]
mod Process_module;
#[path = "ReflectiveOperationException.rs"]
mod ReflectiveOperationException_module;
#[path = "Runnable.rs"]
mod Runnable_module;
#[path = "RuntimeException.rs"]
mod RuntimeException_module;
#[path = "Runtime.rs"]
mod Runtime_module;
#[path = "Short.rs"]
mod Short_module;
#[path = "StackTraceElement.rs"]
mod StackTraceElement_module;
#[path = "StringBuffer.rs"]
mod StringBuffer_module;
#[path = "StringBuilder.rs"]
mod StringBuilder_module;
#[path = "StringIndexOutOfBoundsException.rs"]
mod StringIndexOutOfBoundsException_module;
#[path = "String.rs"]
mod String_module;
#[path = "SuppressWarnings.rs"]
mod SuppressWarnings_module;
#[path = "System.rs"]
mod System_module;
#[path = "ThreadLocal.rs"]
mod ThreadLocal_module;
#[path = "Thread.rs"]
mod Thread_module;
#[path = "Throwable.rs"]
mod Throwable_module;
#[path = "UnsupportedOperationException.rs"]
mod UnsupportedOperationException_module;
#[path = "VirtualMachineError.rs"]
mod VirtualMachineError_module;
#[path = "Void.rs"]
mod Void_module;
#[path = "_CharacterData.rs"]
mod _CharacterData_module;
#[path = "_FloatingDecimal.rs"]
mod _FloatingDecimal_module;

pub use _FloatingDecimal_module::*;
pub use Appendable_module::*;
pub use ArithmeticException_module::*;
pub use ArrayIndexOutOfBoundsException_module::*;
pub use AutoCloseable_module::*;
pub use Boolean_module::*;
pub use Byte_module::*;
pub use CharSequence_module::*;
pub use Character_module::*;
pub use Class_module::*;
pub use ClassLoader_module::*;
pub use ClassNotFoundException_module::*;
pub use CloneNotSupportedException_module::*;
pub use Cloneable_module::*;
pub use Comparable_module::*;
pub use Deprecated_module::*;
pub use Double_module::*;
pub use Error_module::*;
pub use Exception_module::*;
pub use Float_module::*;
pub use FunctionalInterface_module::*;
pub use IllegalArgumentException_module::*;
pub use IllegalMonitorStateException_module::*;
pub use IllegalStateException_module::*;
pub use IllegalThreadStateException_module::*;
pub use IndexOutOfBoundsException_module::*;
pub use Integer_module::*;
pub use Long_module::*;
pub use Math_module::*;
pub use NegativeArraySizeException_module::*;
pub use NullPointerException_module::*;
pub use NumberFormatException_module::*;
pub use Object_module::*;
pub use OutOfMemoryError_module::*;
pub use Override_module::*;
pub use Process_module::*;
pub use ProcessBuilder_module::*;
pub use ReflectiveOperationException_module::*;
pub use Runnable_module::*;
pub use Runtime_module::*;
pub use RuntimeException_module::*;
pub use Short_module::*;
pub use StackTraceElement_module::*;
pub use String_module::*;
pub use StringBuffer_module::*;
pub use StringBuilder_module::*;
pub use StringIndexOutOfBoundsException_module::*;
pub use SuppressWarnings_module::*;
pub use System_module::*;
pub use Thread_module::*;
pub use ThreadLocal_module::*;
pub use Throwable_module::*;
pub use UnsupportedOperationException_module::*;
pub use VirtualMachineError_module::*;
pub use Void_module::*;
