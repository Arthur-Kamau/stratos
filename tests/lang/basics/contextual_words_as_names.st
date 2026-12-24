package main;

// loop, try, catch, finally, throw, go, in, is, step, private and override are words with a
// meaning only where the grammar expects them: they stay usable as names
class Robot {
    pub var step: int;

    constructor() {
        this.step = 2;
    }

    pub fn loop() int {
        return 1;
    }

    pub fn go() int {
        return 2;
    }

    pub fn try() int {
        return 3;
    }

    pub fn private() int {
        return 4;
    }

    pub fn override() int {
        return 5;
    }

    pub fn throw() int {
        return 6;
    }
}

fn main() {
    val loop = 1;
    val try = 2;
    val catch = 3;
    val finally = 4;
    val throw = 5;
    val go = 6;
    val override = 7;
    val private = 8;
    val step = 9;
    println(loop + try + catch + finally + throw + go + override + private + step);

    val robot = Robot();
    println(robot.loop() + robot.go() + robot.try() + robot.private() + robot.override() + robot.throw());
    println(robot.step);

    // ...and keep their meaning
    var n = 0;
    loop {
        n += 1;
        if n == 3 {
            break;
        }
    }
    try {
        throw "thrown ${n}";
    } catch (e) {
        println(e);
    } finally {
        println("finally");
    }
    for i in 0..6 step 2 {
        print(i);
    }
    println("");
}
