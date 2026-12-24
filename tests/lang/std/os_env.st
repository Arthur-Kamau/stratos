package main;

use os;

fn main() {
    os.setenv("STRATOS_CONFORMANCE_VAR", "v1");
    println(os.getenv("STRATOS_CONFORMANCE_VAR"));
    println(os.hasEnv("STRATOS_CONFORMANCE_VAR"));
    println(os.getEnvOr("STRATOS_CONFORMANCE_UNSET", "fallback"));
}
