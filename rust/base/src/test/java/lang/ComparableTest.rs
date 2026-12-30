use vitral_base::java::lang::{Cloneable, Comparable};
use vitral_base::java::util::TreeSet;

struct Version {
    number: i32,
}

impl Comparable for Version {
    fn compareTo(&self, other: &Self) -> i32 {
        self.number - other.number
    }
}

impl Cloneable for Version {}

#[test]
fn given_comparableObjects_when_addedToATreeSet_then_theyAreSorted() {
    let mut versions = TreeSet::new();
    versions.add(Version { number: 3 });
    versions.add(Version { number: 1 });
    versions.add(Version { number: 3 });
    assert_eq!(2, versions.size());
    assert_eq!(1, versions.first().unwrap().number);
}
