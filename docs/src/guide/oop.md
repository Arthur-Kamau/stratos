---
title: Object-Oriented Programming/ Class
description: Classes, interfaces, and inheritance in Stratos
---

# Object-Oriented Programming

Stratos supports object-oriented programming with classes, interfaces, and inheritance. Learn how to structure your code using OOP principles.

## Classes

### Basic Class Definition

```stratos
package main;

class Person {
    pub var name: string;
    pub var age: int;

    constructor(name: string, age: int) {
        this.name = name;
        this.age = age;
    }

    pub fn greet() {
        println("Hello, I'm " + this.name);
    }
}

fn main() {
    val person = Person("Alice", 30);
    person.greet();  // Hello, I'm Alice
    println(person.age);  // 30
}
```

::: tip Class Basics
- Classes combine data (fields) and behavior (methods) into a single unit
- Members are private to the class unless marked `pub` (see [Encapsulation](#encapsulation))
- Use `this` to reference the current instance within methods
- The `constructor` is called when creating new instances
:::

### Class with Methods

```stratos
package main;

class Rectangle {
    pub var width: double;
    pub var height: double;

    constructor(width: double, height: double) {
        this.width = width;
        this.height = height;
    }

    pub fn area() double {
        return this.width * this.height;
    }

    pub fn perimeter() double {
        return 2.0 * (this.width + this.height);
    }

    pub fn isSquare() bool {
        return this.width == this.height;
    }
}

fn main() {
    val rect = Rectangle(10.0, 5.0);

    println("Area: " + rect.area());           // Area: 50
    println("Perimeter: " + rect.perimeter()); // Perimeter: 30
    println("Is square: " + rect.isSquare());  // Is square: false

    val square = Rectangle(7.0, 7.0);
    println("Is square: " + square.isSquare());  // Is square: true
}
```

## Interfaces

Interfaces define contracts that classes must implement. They specify what methods a class must have without defining how they work:

```stratos
package main;

interface Shape {
    fn area() double;
    fn perimeter() double;
}

class Circle : Shape {
    pub var radius: double;

    constructor(radius: double) {
        this.radius = radius;
    }

    pub fn area() double {
        return 3.14159 * this.radius * this.radius;
    }

    pub fn perimeter() double {
        return 2.0 * 3.14159 * this.radius;
    }
}

class Rectangle : Shape {
    pub var width: double;
    pub var height: double;

    constructor(width: double, height: double) {
        this.width = width;
        this.height = height;
    }

    pub fn area() double {
        return this.width * this.height;
    }

    pub fn perimeter() double {
        return 2.0 * (this.width + this.height);
    }
}

fn printShapeInfo(shape: Shape) {
    println("Area: " + shape.area());
    println("Perimeter: " + shape.perimeter());
}

fn main() {
    val circle = Circle(5.0);
    val rectangle = Rectangle(10.0, 5.0);

    println("Circle:");
    printShapeInfo(circle);

    println("\nRectangle:");
    printShapeInfo(rectangle);
}
```

::: info Interface Benefits
Interfaces allow you to write code that works with any type implementing the interface, enabling polymorphism and flexible design.
:::

A class that names an interface must implement every method of it. Leaving one out is a compile error:

```
[Error] main.st:8:7: Class 'Circle' does not implement method 'perimeter' of interface 'Shape'.
```

### Implementing Several Interfaces

A class lists what it extends and implements after the `:`. It can extend at most one class and implement any number of interfaces, and every interface is checked:

```stratos
package main;

interface Drawable {
    fn draw() string;
}

interface Named {
    fn name() string;
}

class Shape {
    pub var sides: int;

    constructor(sides: int) {
        this.sides = sides;
    }

    pub fn describe() string {
        return "${this.sides} sides";
    }
}

class Square : Shape, Drawable, Named {
    constructor() {
        super(4);
    }

    pub fn draw() string {
        return "[]";
    }

    pub fn name() string {
        return "square";
    }
}

fn show(item: Drawable) {
    println(item.draw());
}

fn main() {
    val sq = Square();
    show(sq);                 // []
    println(sq.name());       // square
    println(sq.describe());   // 4 sides
}
```

Leaving out a method of any listed interface, implementing one with different parameters or a different return type, or naming two classes, is a compile error:

```
[Error] main.st:20:7: Class 'Square' does not implement method 'name' of interface 'Named'.
[Error] main.st:24:12: Method 'draw' of class 'Square' does not match interface 'Drawable': it is declared as fn draw() string, but the class has fn draw(scale: int) string.
[Error] main.st:20:20: Class 'C' names more than one superclass ('A' and 'B'): a class extends at most one class; the rest must be interfaces.
```

## Inheritance

Classes can inherit from other classes to reuse code and create hierarchies. A subclass gets the fields and methods of its parent, calls the parent constructor with `super(...)`, and can override methods:

```stratos
package main;

class Animal {
    pub var name: string;
    pub var age: int;

    constructor(name: string, age: int) {
        this.name = name;
        this.age = age;
    }

    pub fn speak() {
        println(this.name + " makes a sound");
    }

    pub fn getInfo() string {
        return this.name + " (" + this.age + " years old)";
    }
}

class Dog : Animal {
    pub var breed: string;

    constructor(name: string, age: int, breed: string) {
        super(name, age);  // Call parent constructor
        this.breed = breed;
    }

    // Override parent method
    pub fn speak() {
        println(this.name + " barks!");
    }

    // Extend a parent method with super.method()
    pub fn getInfo() string {
        return super.getInfo() + ", " + this.breed;
    }

    pub fn wagTail() {
        println(this.name + " wags tail happily");
    }
}

class Cat : Animal {
    pub var indoor: bool;

    constructor(name: string, age: int, indoor: bool) {
        super(name, age);
        this.indoor = indoor;
    }

    // Override parent method
    pub fn speak() {
        println(this.name + " meows!");
    }

    pub fn purr() {
        println(this.name + " purrs contentedly");
    }
}

fn describe(animal: Animal) {
    animal.speak();  // calls the override of the actual class
}

fn main() {
    val dog = Dog("Max", 3, "Golden Retriever");
    val cat = Cat("Luna", 2, true);

    println(dog.getInfo());  // Max (3 years old), Golden Retriever
    dog.speak();           // Max barks!
    dog.wagTail();         // Max wags tail happily

    println("");

    println(cat.getInfo());  // Luna (2 years old)   <- inherited from Animal
    cat.speak();           // Luna meows!
    cat.purr();            // Luna purrs contentedly

    describe(dog);         // Max barks!
    describe(cat);         // Luna meows!
}
```

::: tip Method Overriding
Child classes can override parent methods to provide specialized behavior. Use `super(...)` to call the parent constructor and `super.method()` to call the parent's version of a method.
:::

### Overriding Methods and Parent Constructors

```stratos
package main;

class Animal {
    pub var sound: string = "";

    constructor() {
        this.sound = "...";
    }

    pub fn speak() string {
        return this.sound;
    }

    pub fn legs() int {
        return 4;
    }
}

class Dog : Animal {
    // No super() call: the parent constructor without arguments runs first by itself
    constructor() {
        println("parent set sound to " + this.sound);
    }

    // `override` states that this replaces a parent method; the compiler checks that one exists
    pub override fn speak() string {
        return "woof (was " + super.speak() + ")";
    }
}

fn main() {
    val dog = Dog();                // parent set sound to ...
    println(dog.speak());           // woof (was ...)
    println(dog.legs());            // 4
}
```

- `override` is optional and may be written before or after `pub` (`pub override fn` or `override pub fn`). When it is written the compiler checks it: `'f' is marked 'override', but no parent class or interface of 'K' has a method with that name.`
- If a subclass constructor does not call `super(...)`, the parent's constructor that takes no arguments runs first. When the parent constructor needs arguments, call `super(...)` yourself.

## Field Defaults and Printing

A field can be given an initial value where it is declared. A class whose fields all have defaults needs no constructor:

```stratos
package main;

class Settings {
    pub var theme: string = "dark";
    pub var fontSize: int = 14;
}

class Point {
    pub var x: int;
    pub var y: int;

    constructor(x: int, y: int) {
        this.x = x;
        this.y = y;
    }

    pub fn toString() string {
        return "(${this.x}, ${this.y})";
    }
}

fn main() {
    val settings = Settings();
    println(settings.theme);  // dark

    // Printing an object shows its class and fields
    println(settings);        // Settings { theme: "dark", fontSize: 14 }

    // A toString() method replaces that format
    val p = Point(1, 2);
    println(p);               // (1, 2)
    println("at ${p}");       // at (1, 2)
}
```

Class instances are references: assigning one to another variable does not copy it, and `==` is true only when both sides are the same object. (Arrays and maps are values: they are copied on assignment and compared by content. Structs are compared by content too.)

## Encapsulation

Encapsulation protects internal state by restricting access to class members:

### Public and Private Members

```stratos
package main;

class BankAccount {
    pub var owner: string;       // Public: readable and writable from outside
    private var balance: double; // Private: only code inside BankAccount can touch it

    constructor(owner: string, initialBalance: double) {
        this.owner = owner;
        this.balance = initialBalance;
    }

    // Methods that other code calls are marked 'pub'
    pub fn getBalance() double {
        return this.balance;
    }

    pub fn deposit(amount: double) {
        if (amount > 0.0) {
            this.balance += amount;
            println("Deposited: $" + amount);
        }
    }

    pub fn withdraw(amount: double) bool {
        if (amount > 0.0 && amount <= this.balance) {
            this.balance -= amount;
            println("Withdrawn: $" + amount);
            return true;
        }
        println("Insufficient funds");
        return false;
    }
}

fn main() {
    val account = BankAccount("Alice", 1000.0);

    println("Owner: " + account.owner);
    println("Balance: $" + account.getBalance());

    account.deposit(500.0);
    account.withdraw(200.0);
    account.withdraw(2000.0);  // Insufficient funds

    println("Final balance: $" + account.getBalance());
}
```

::: tip Encapsulation Benefits
- Protects data from invalid modifications
- Allows you to change internal implementation without affecting users
- Makes code more maintainable and less prone to bugs
:::

### Visibility Rules

Privacy is per class. A member without a modifier is **private**: only code inside the same class can use it. Write `pub` to make it part of the class's public interface; `private` may be written out for emphasis.

```stratos
class Example {
    var count: int = 0;             // private (no modifier)
    private var cache: string = ""; // private (explicit)
    pub var label: string = "x";    // public

    fn helper() { }                 // meant for use inside Example only
    pub fn run() { }                // part of the public interface
}
```

Using a private field or calling a private method from outside the class is a compile error:

```
[Error] main.st:12:21: Member 'count' is private and cannot be accessed from outside class 'Example'.
[Error] main.st:13:7: Member 'helper' is private and cannot be accessed from outside class 'Example'.
```

Two things are always reachable:

- **Constructors.** `Example()` can be called from anywhere; a constructor needs no `pub`.
- **Interface methods through the interface.** A method that implements an interface can be called on a value whose type is the interface, even if the class did not mark it `pub`. Mark it `pub` anyway so it can also be called on the class type.

## Polymorphism

Objects of different classes can be used interchangeably through interfaces:

```stratos
package main;

interface Drawable {
    fn draw();
}

class Circle : Drawable {
    pub var radius: double;

    constructor(radius: double) {
        this.radius = radius;
    }

    pub fn draw() {
        println("Drawing circle with radius " + this.radius);
    }
}

class Square : Drawable {
    pub var side: double;

    constructor(side: double) {
        this.side = side;
    }

    pub fn draw() {
        println("Drawing square with side " + this.side);
    }
}

class Triangle : Drawable {
    pub var base: double;
    pub var height: double;

    constructor(base: double, height: double) {
        this.base = base;
        this.height = height;
    }

    pub fn draw() {
        println("Drawing triangle: base=" + this.base + ", height=" + this.height);
    }
}

fn renderShapes(shapes: Array<Drawable>) {
    for val shape in shapes {
        shape.draw();
    }
}

fn main() {
    val shapes: Array<Drawable> = [
        Circle(5.0),
        Square(10.0),
        Triangle(8.0, 6.0),
        Circle(3.0)
    ];

    renderShapes(shapes);
}
```

**Output:**
```
Drawing circle with radius 5
Drawing square with side 10
Drawing triangle: base=8, height=6
Drawing circle with radius 3
```

::: info Polymorphism
Polymorphism allows you to write generic code that works with any type implementing an interface, making your code more flexible and reusable.
:::

## Package-Level Members
> [!NOTE]
> **Static Members:** Stratos does not support `static` members within classes; writing `static` in a class body is a compile error (`Expect a field (var/val), a method (fn) or a constructor in the body of 'K'. Found: static`). Instead, place functions and variables at the root of the package.

To create shared functionality or constants typically associated with static members in other languages, simply define them at the top level of your package file (e.g., `init.st`).

```stratos
// geometry/init.st
package geometry;

// Package-level constant (simulating static constant)
val PI: double = 3.14159;

// Package-level function (simulating static method)
fn square(x: double) double {
    return x * x;
}

fn circleArea(radius: double) double {
    return PI * radius * radius;
}
```

The standard `math` package is built the same way. Usage:
```stratos
use math;

fn main() {
    println("PI = " + math.PI);              // PI = 3.14159
    println("Square root of 25 = " + math.sqrt(25.0));
}
```

## Properties (Getters and Setters)

Use getter and setter methods to control access to private fields:

```stratos
package main;

class Temperature {
    private var celsius: double;

    constructor(celsius: double) {
        this.celsius = celsius;
    }

    // Getter
    pub fn getCelsius() double {
        return this.celsius;
    }

    // Setter with validation
    pub fn setCelsius(value: double) {
        if (value >= -273.15) {  // Absolute zero
            this.celsius = value;
        } else {
            println("Invalid temperature: below absolute zero");
        }
    }

    // Computed property
    pub fn getFahrenheit() double {
        return this.celsius * 9.0 / 5.0 + 32.0;
    }

    pub fn setFahrenheit(value: double) {
        this.celsius = (value - 32.0) * 5.0 / 9.0;
    }
}

fn main() {
    val temp = Temperature(25.0);

    println("Celsius: " + temp.getCelsius());
    println("Fahrenheit: " + temp.getFahrenheit());

    temp.setFahrenheit(100.0);
    println("After setting to 100°F:");
    println("Celsius: " + temp.getCelsius());

    temp.setCelsius(-300.0);  // Invalid
}
```

## Complete Example: Library System

```stratos
package main;

interface Borrowable {
    fn borrow(borrower: string) bool;
    fn returnItem() bool;
    fn isAvailable() bool;
}

class LibraryItem : Borrowable {
    pub var title: string;
    pub var id: string;
    private var borrowedBy: Optional<string>;

    constructor(title: string, id: string) {
        this.title = title;
        this.id = id;
        this.borrowedBy = None;
    }

    pub fn borrow(borrower: string) bool {
        if (this.isAvailable()) {
            this.borrowedBy = Some(borrower);
            println(this.title + " borrowed by " + borrower);
            return true;
        }
        println(this.title + " is not available");
        return false;
    }

    pub fn returnItem() bool {
        if (!this.isAvailable()) {
            println(this.title + " returned");
            this.borrowedBy = None;
            return true;
        }
        println(this.title + " was not borrowed");
        return false;
    }

    pub fn isAvailable() bool {
        return this.borrowedBy.isNone();
    }

    pub fn getStatus() string {
        return when (this.borrowedBy) {
            Some(borrower) -> "Borrowed by " + borrower;
            None -> "Available";
        };
    }
}

class Book : LibraryItem {
    pub var author: string;
    pub var pages: int;

    constructor(title: string, id: string, author: string, pages: int) {
        super(title, id);
        this.author = author;
        this.pages = pages;
    }

    pub fn getInfo() string {
        return "Book: " + this.title + " by " + this.author + " (" + this.pages + " pages)";
    }
}

class DVD : LibraryItem {
    pub var director: string;
    pub var duration: int;  // minutes

    constructor(title: string, id: string, director: string, duration: int) {
        super(title, id);
        this.director = director;
        this.duration = duration;
    }

    pub fn getInfo() string {
        return "DVD: " + this.title + " directed by " + this.director + " (" + this.duration + " minutes)";
    }
}

class Library {
    pub var name: string;
    private var items: Array<LibraryItem> = [];

    constructor(name: string) {
        this.name = name;
    }

    pub fn addItem(item: LibraryItem) {
        this.items.push(item);
        println("Added: " + item.title);
    }

    pub fn listAvailable() {
        println("\nAvailable items in ${this.name}:");
        for val item in this.items {
            if (item.isAvailable()) {
                println("  - ${item.title} [${item.id}]");
            }
        }
    }

    pub fn listBorrowed() {
        println("\nBorrowed items:");
        for val item in this.items {
            if (!item.isAvailable()) {
                println("  - ${item.title} (${item.getStatus()})");
            }
        }
    }
}

fn main() {
    val library = Library("City Library");

    // Add items
    val book1 = Book("The Pragmatic Programmer", "B001", "Hunt & Thomas", 352);
    val book2 = Book("Clean Code", "B002", "Robert Martin", 464);
    val dvd1 = DVD("The Matrix", "D001", "Wachowskis", 136);

    library.addItem(book1);
    library.addItem(book2);
    library.addItem(dvd1);
    println(book1.getInfo());

    // List available
    library.listAvailable();

    // Borrow items (inherited from LibraryItem)
    println("\nBorrowing items:");
    book1.borrow("Alice");
    dvd1.borrow("Bob");
    book1.borrow("Charlie");

    // Check status
    library.listAvailable();
    library.listBorrowed();

    // Return items
    println("\nReturning items:");
    book1.returnItem();

    // Final status
    library.listAvailable();
    library.listBorrowed();
}
```

## Best Practices

::: tip Single Responsibility
Each class should have one clear purpose. If a class is doing too much, split it into smaller classes.
:::

::: tip Favor Composition Over Inheritance
Use interfaces and composition when possible. Deep inheritance hierarchies can be hard to maintain. Prefer "has-a" relationships over "is-a" when it makes sense.
:::

::: tip Encapsulation
Keep fields private and provide public methods to access them. This protects internal state and allows validation.
:::

::: info Interface Naming
Interfaces often describe capabilities. Use adjectives ending in "-able" (Drawable, Comparable, Serializable, Borrowable).
:::

::: warning Avoid God Objects
Don't create massive classes that do everything. Keep classes focused and cohesive. If a class has too many responsibilities, it's time to refactor.
:::

::: tip Design for Extension
Use interfaces to define contracts. This makes your code more testable and allows for easier extension without modification.
:::

## OOP Quick Reference

| Concept | Syntax | Purpose |
|---------|--------|---------|
| Class | `class Name { ... }` | Define a type with data and behavior |
| Constructor | `constructor(params) { ... }` | Initialize new instances |
| Method | `fn methodName() { ... }` | Define behavior |
| Interface | `interface Name { ... }` | Define a contract |
| Inheritance | `class Child : Parent` | Extend a class |
| Implementation | `class Type : Interface` | Implement an interface |
| Super call | `super(args)`, `super.method()` | Call the parent constructor or method |
| Private | `var field` or `private var field` | Members are private unless marked `pub` |
| Field default | `pub var n: int = 0;` | Initial value without a constructor |
| Printing | `pub fn toString() string` | Controls how the object prints |
| Public Method | `pub fn method()` | Export method |
| This | `this.field` | Reference current instance |

## Next Steps

- [Pattern Matching](/guide/control-flow#pattern-matching-when) - Work with complex data types
- [Error Handling](/guide/error-handling) - Handle errors with Result types
- [Generics](/guide/advanced-features) - Write reusable code with type parameters
- [Standard Library](/reference/stdlib) - Explore built-in types and utilities