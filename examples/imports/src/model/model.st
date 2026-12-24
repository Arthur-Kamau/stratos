package model;

// The model package: its folder name is the package name.
class UserModel {
    pub val name: string;
    pub val age: int;
    pub val location: string;

    constructor(name: string, age: int, location: string) {
        this.name = name;
        this.age = age;
        this.location = location;
    }

    pub fn describe() string {
        return "${this.name} (${this.age}), ${this.location}";
    }
}
