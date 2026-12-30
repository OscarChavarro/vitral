use vitral_base::java::util::concurrent::Future;

#[test]
fn given_aFutureWithoutTask_when_asked_then_itIsNotDone() {
    let future: Future<i32> = Future::new();
    assert!(!future.isDone());
    assert!(!future.clone().isDone());
}
