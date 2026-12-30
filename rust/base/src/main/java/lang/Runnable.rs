/// Emulation of `java.lang.Runnable`: a task, i.e. the body of a `Thread`. As in
/// Java, it is an interface that a class may implement, and any closure without
/// arguments nor result is one.
pub trait Runnable {
    fn run(&mut self);
}

impl<F: FnMut()> Runnable for F {
    fn run(&mut self) {
        self();
    }
}

impl Runnable for Box<dyn Runnable + Send> {
    fn run(&mut self) {
        (**self).run();
    }
}
