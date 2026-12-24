package main;

use csv;

fn main() {
    val reader = csv.newReader(";");
    println(reader.read("a;b\n\"x;y\";\"say \"\"hi\"\"\"\n\n1;2\n").unwrap());
    println(reader.readRecord("p;q;r").unwrap());
    println(reader.read("a;\"open").isErr());

    reader.comment = "#";
    reader.trimLeadingSpace = true;
    println(reader.read("# heading\na;  b\n").unwrap());

    val writer = csv.newWriter(",");
    println(writer.writeRecord(["plain", "with,comma", "with \"quote\"", ""]));
    print(writer.write([["a", "b"], ["1", "2"]]));
    writer.useCRLF = true;
    println(writer.write([["a"]]).length());

    println(csv.parseTSV("a\tb\n1\t2").unwrap());

    val fixed = csv.newReader(",");
    fixed.fieldsPerRecord = 0;
    println(fixed.read("a,b\n1,2").isOk());
    println(fixed.read("a,b\n1,2,3").isErr());
}
