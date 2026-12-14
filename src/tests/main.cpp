// Test infrastructure: Each module test executable compiles this one translation unit to generate doctest's
// entry point. Production DLLs never include it; discovery and registered test-case identities live in the
// module's *.test.cpp files.

// src/Tests/main.cpp
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest.h>
