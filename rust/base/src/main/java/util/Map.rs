use crate::java::lang::String;
use crate::java::util::Optional;

/// Emulation of `java.util.Map`: values with a key.
///
/// Rust port notes: `get` gives `None` when the key is absent. `keySet`, `values`
/// and `entrySet` are not here, because each map gives objects of its own types.
pub trait Map<K, V> {
    fn size(&self) -> i64;

    fn isEmpty(&self) -> bool;

    fn containsKey(&self, key: &K) -> bool;

    fn get(&self, key: &K) -> Option<&V>;

    fn get_mut(&mut self, key: &K) -> Option<&mut V>;

    /// The previous value of the key, empty when it had none (Java: null).
    fn put(&mut self, key: K, value: V) -> Optional<V>;

    /// The previous value of the key, empty when it had none (Java: null).
    fn remove(&mut self, key: &K) -> Optional<V>;

    fn clear(&mut self);
}

/// Emulation of `java.util.Map.Entry`: a key with its value.
pub trait Map_Entry<K, V> {
    fn getKey(&self) -> &K;

    fn getValue(&self) -> &V;

    fn getValue_mut(&mut self) -> &mut V;

    /// Gives the previous value.
    fn setValue(&mut self, value: V) -> V;
}

/// What the maps and the sets with keys `K` look for: a key, or a literal text when
/// the keys are a `String`, as in `map.get("name")`.
pub trait _Key<K> {
    fn _withKey<R>(&self, action: impl FnOnce(&K) -> R) -> R;
}

impl<K> _Key<K> for K {
    fn _withKey<R>(&self, action: impl FnOnce(&K) -> R) -> R {
        action(self)
    }
}

impl _Key<String> for str {
    fn _withKey<R>(&self, action: impl FnOnce(&String) -> R) -> R {
        action(&String::from(self))
    }
}
