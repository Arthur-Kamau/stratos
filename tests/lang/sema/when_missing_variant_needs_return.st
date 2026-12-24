package main;

enum Light {
    Red,
    Green,
    Amber
}

fn go(l: Light) string {
    when (l) {
        Light.Red -> return "stop";
        Light.Green -> return "go";
    }
}

fn main() {
    println(go(Light.Red));
}
