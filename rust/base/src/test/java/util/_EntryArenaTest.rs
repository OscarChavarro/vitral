use std::panic::{AssertUnwindSafe, catch_unwind};

use vitral_base::java::util::_EntryArena;

#[test]
fn given_removedEntries_when_adding_then_theirPlacesAreUsedAgain() {
    // Arrange
    let mut arena = _EntryArena::new();
    let first = arena.add("a");
    let second = arena.add("b");
    let third = arena.add("c");

    // Act
    assert_eq!("a", arena.remove(first));
    assert_eq!("c", arena.remove(third));
    arena[second] = "B";
    let fourth = arena.add("d");
    let fifth = arena.add("e");

    // Assert: the last place that was released is the first one used
    assert_eq!((third, first), (fourth, fifth));
    assert_eq!(("B", "d", "e"), (arena[second], arena[fourth], arena[fifth]));
    let ordered: Vec<&str> = arena.getAll_mut(&[fifth, second]).map(|entry| *entry).collect();
    assert_eq!(["e", "B"], *ordered);
}

#[test]
fn given_theIndexOfARemovedEntry_when_using_then_panics() {
    // Arrange
    let mut arena = _EntryArena::new();
    let kept = arena.add(1);
    let removed = arena.add(2);
    arena.remove(removed);

    // Act
    let problems = [
        catch_unwind(AssertUnwindSafe(|| arena[removed])),
        catch_unwind(AssertUnwindSafe(|| {
            arena[removed] = 3;
            0
        })),
        catch_unwind(AssertUnwindSafe(|| *arena.getAll_mut(&[kept, removed]).next().unwrap())),
        catch_unwind(AssertUnwindSafe(|| arena.remove(removed))),
    ];

    // Assert
    for problem in problems {
        let message = problem.unwrap_err();
        assert_eq!(
            Some(&"Link to an entry that was removed"),
            message.downcast_ref::<&str>()
        );
    }
    assert_eq!(1, arena[kept]);
}
