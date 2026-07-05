#include <iostream>
#include "lexer.h"
#include "parser.h"
#include "compiler.h"
#include "vm.h"

void run(const std::string& label, const std::string& source) {
    std::cout << "\n--- " << label << " ---\n";

    Lexer lexer(source);
    auto tokens = lexer.scanTokens();

    Parser parser(tokens);
    auto statements = parser.parseProgram();

    Compiler compiler;
    auto script = compiler.compileProgram(statements);

    VM vm;
    vm.run(script);
}

int main() {
    run("Arithmetic + variables + assignment",
        "var x = 5;\n"
        "var y = 10;\n"
        "print x + y;\n"
        "x = x + 1;\n"
        "print x;\n");

    run("String concatenation",
        "var a = \"foo\";\n"
        "var b = \"bar\";\n"
        "print a + b;\n");

    run("Comparisons and equality",
        "print 5 < 10;\n"
        "print 5 == 5;\n"
        "print 5 == \"5\";\n"
        "print 5 != 3;\n"
        "print 5 >= 5;\n"
        "print 3 <= 2;\n");

    run("Unary",
        "var x = 5;\n"
        "print -x;\n"
        "print !false;\n");

    run("If/else",
        "var x = 5; var y = 10;\n"
        "if (x < y) { print \"x is smaller\"; } else { print \"y is smaller\"; }\n"
        "if (x > y) { print \"unreachable\"; } else { print \"correct branch\"; }\n");

    run("While loop",
        "var i = 0;\n"
        "while (i < 3) { print i; i = i + 1; }\n");

    run("Nested if inside while",
        "var i = 0;\n"
        "while (i < 5) {\n"
        "  if (i == 2) { print \"two!\"; } else { print i; }\n"
        "  i = i + 1;\n"
        "}\n");

    run("Function with return",
        "func add(a, b) { return a + b; }\n"
        "print add(2, 3);\n");

    run("Recursion",
        "func fact(n) { if (n <= 1) { return 1; } return n * fact(n - 1); }\n"
        "print fact(5);\n");
    run("Closures (the real test)",
        "func makeCounter() {\n"
        "  var count = 0;\n"
        "  func increment() {\n"
        "    count = count + 1;\n"
        "    return count;\n"
        "  }\n"
        "  return increment;\n"
        "}\n"
        "var counter = makeCounter();\n"
        "print counter();\n"
        "print counter();\n"
        "print counter();\n");
    return 0;
}