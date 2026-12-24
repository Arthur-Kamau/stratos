package main;

enum Msg {
    Text(s: string),
    Quit
}

fn main() {
    val ms = [Msg.Text("hi"), Msg.Quit, Msg.Text("yo")];
    for m in ms {
        when (m) {
            Msg.Text("hi") -> println("greeting");
            Msg.Text(s) -> println("text ${s}");
            Msg.Quit -> println("quit");
        }
    }
}
