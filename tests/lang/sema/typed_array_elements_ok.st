package main;

fn pick() any {
    return "anything";
}

// What a typed literal may hold: its element type, numbers for numbers, and values
// whose type is only known when the program runs
fn main() {
    val names: Array<string> = ["a", "b"];
    val ratios: array<double> = [1, 2.5];
    val mixed: Array<any> = ["a", 1, true];
    val late: Array<string> = ["a", pick()];
    val ages: Map<string, int> = {"bob": 3};
    val grid: Array<Array<int>> = [[1, 2], [3]];
    println(names.length() + ratios.length() + mixed.length() + late.length() + grid.length());
    println(ages["bob"]);
}
