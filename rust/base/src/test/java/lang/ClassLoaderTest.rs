use vitral_base::java::lang::{Class, ClassLoader, ThrowableType};

#[test]
fn given_aRegisteredClass_when_loadingItByName_then_itIsFound() {
    // Arrange
    static PARENT: Class = Class::_new("vsdk.Solid", None);
    static CHILD: Class = Class::_new("vsdk.Sphere", Some(&PARENT));
    let loader = ClassLoader::new();
    loader.registerClass(&CHILD);

    // Act, Assert
    assert!(std::ptr::eq(&CHILD, loader.loadClass("vsdk.Sphere").unwrap()));
    assert_eq!("Sphere", CHILD.getSimpleName());
    assert!(PARENT.isAssignableFrom(&CHILD));
    assert!(!CHILD.isAssignableFrom(&PARENT));
    let problem = loader.loadClass("no.Such").err().unwrap();
    assert_eq!("no.Such", *problem.getMessage());
    assert!(std::ptr::eq(
        ClassLoader::getSystemClassLoader(),
        ClassLoader::getSystemClassLoader()
    ));
}

#[test]
fn given_aNameMadeByTheProgram_when_aClassIsDescribed_then_itHasItAndItsSuperclass() {
    static PARENT: Class = Class::_new("vsdk.Solid", None);
    let name = format!("vsdk.{}", "Cone");
    let class = Class::new(name, Some(&PARENT));

    assert_eq!("vsdk.Cone", class.getName());
    assert!(std::ptr::eq(&PARENT, class.getSuperclass().unwrap()));
    assert!(PARENT.getSuperclass().is_none());
    assert!(ClassLoader::default().loadClass("vsdk.Cone").is_err());
}
