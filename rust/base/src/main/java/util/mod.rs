//! Package `java.util`. The module of a class has the suffix `_module`, because a class
//! and its module can not share a name; the classes are used without it.

pub mod concurrent;
pub mod function;
pub mod regex;
pub mod stream;
pub mod zip;

#[path = "ArrayDeque.rs"]
mod ArrayDeque_module;
#[path = "ArrayList.rs"]
mod ArrayList_module;
#[path = "Arrays.rs"]
mod Arrays_module;
#[path = "Base64.rs"]
mod Base64_module;
#[path = "Collection.rs"]
mod Collection_module;
#[path = "Collections.rs"]
mod Collections_module;
#[path = "Comparator.rs"]
mod Comparator_module;
#[path = "ConcurrentModificationException.rs"]
mod ConcurrentModificationException_module;
#[path = "Date.rs"]
mod Date_module;
#[path = "EmptyStackException.rs"]
mod EmptyStackException_module;
#[path = "FormatterClosedException.rs"]
mod FormatterClosedException_module;
#[path = "Formatter.rs"]
mod Formatter_module;
#[path = "HashMap.rs"]
mod HashMap_module;
#[path = "HashSet.rs"]
mod HashSet_module;
#[path = "Iterator.rs"]
mod Iterator_module;
#[path = "LinkedHashMap.rs"]
mod LinkedHashMap_module;
#[path = "LinkedHashSet.rs"]
mod LinkedHashSet_module;
#[path = "List.rs"]
mod List_module;
#[path = "Map.rs"]
mod Map_module;
#[path = "NoSuchElementException.rs"]
mod NoSuchElementException_module;
#[path = "Objects.rs"]
mod Objects_module;
#[path = "Optional.rs"]
mod Optional_module;
#[path = "PriorityQueue.rs"]
mod PriorityQueue_module;
#[path = "Random.rs"]
mod Random_module;
#[path = "Set.rs"]
mod Set_module;
#[path = "Stack.rs"]
mod Stack_module;
#[path = "StringTokenizer.rs"]
mod StringTokenizer_module;
#[path = "TimSort.rs"]
mod TimSort_module;
#[path = "TreeMap.rs"]
mod TreeMap_module;
#[path = "TreeSet.rs"]
mod TreeSet_module;
#[path = "_CFormatter.rs"]
mod _CFormatter_module;
#[path = "_EntryArena.rs"]
mod _EntryArena_module;
#[path = "_HashMapEntry.rs"]
mod _HashMapEntry_module;
#[path = "_HashMapTreeLinks.rs"]
mod _HashMapTreeLinks_module;
#[path = "_HashSetIterator.rs"]
mod _HashSetIterator_module;
#[path = "_LinkedHashIterator.rs"]
mod _LinkedHashIterator_module;
#[path = "_LinkedHashMapEntry.rs"]
mod _LinkedHashMapEntry_module;
#[path = "_LinkedHashTable.rs"]
mod _LinkedHashTable_module;
#[path = "_LinkedHashView.rs"]
mod _LinkedHashView_module;
#[path = "_RedBlackTree.rs"]
mod _RedBlackTree_module;
#[path = "_TreeMapEntry.rs"]
mod _TreeMapEntry_module;
#[path = "_TreeMapNode.rs"]
mod _TreeMapNode_module;
#[path = "_TreeSetIterator.rs"]
mod _TreeSetIterator_module;

pub use _CFormatter_module::*;
pub use _EntryArena_module::*;
pub use _HashMapEntry_module::*;
pub use _HashMapTreeLinks_module::*;
pub use _HashSetIterator_module::*;
pub use _LinkedHashIterator_module::*;
pub use _LinkedHashMapEntry_module::*;
pub use _LinkedHashTable_module::*;
pub use _LinkedHashView_module::*;
pub use _RedBlackTree_module::*;
pub use _TreeMapEntry_module::*;
pub use _TreeMapNode_module::*;
pub use _TreeSetIterator_module::*;
pub use ArrayDeque_module::*;
pub use ArrayList_module::*;
pub use Arrays_module::*;
pub use Base64_module::*;
pub use Collection_module::*;
pub use Collections_module::*;
pub use Comparator_module::*;
pub use ConcurrentModificationException_module::*;
pub use Date_module::*;
pub use EmptyStackException_module::*;
pub use Formatter_module::*;
pub use FormatterClosedException_module::*;
pub use HashMap_module::*;
pub use HashSet_module::*;
pub use Iterator_module::*;
pub use LinkedHashMap_module::*;
pub use LinkedHashSet_module::*;
pub use List_module::*;
pub use Map_module::*;
pub use NoSuchElementException_module::*;
pub use Objects_module::*;
pub use Optional_module::*;
pub use PriorityQueue_module::*;
pub use Random_module::*;
pub use Set_module::*;
pub use Stack_module::*;
pub use StringTokenizer_module::*;
pub use TimSort_module::*;
pub use TreeMap_module::*;
pub use TreeSet_module::*;
