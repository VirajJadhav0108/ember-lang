#include <iostream>
#include <string>
#include <vector>
#include "lexer.h"
#include "parser.h"
#include "interpreter.h"

int main() {
    std::cout << "Ember REPL - type 'exit' to quit\n";
    Interpreter interpreter;
    std::vector<std::unique_ptr<Stmt>> history; // owns EVERY statement ever parsed, for the whole session

    std::string line;
    while (true) {
        std::cout << "ember> ";
        if (!std::getline(std::cin, line)) break;
        if (line == "exit" || line == "quit") break;
        if (line.empty()) continue;

        try {
            Lexer lexer(line);
            auto tokens = lexer.scanTokens();

            Parser parser(tokens);
            auto newStatements = parser.parseProgram();

            if (newStatements.size() == 1) {
                if (auto exprStmt = dynamic_cast<ExpressionStmt*>(newStatements[0].get())) {
                    Value result = interpreter.evaluatePublic(exprStmt->expression.get());
                    if (!std::holds_alternative<std::monostate>(result)) {
                        std::cout << stringifyValue(result) << "\n";
                    }
                    history.push_back(std::move(newStatements[0])); // keep it alive anyway
                    continue;
                }
            }

            // move (not copy) each new statement into the long-lived history vector,
            // then execute them from THEIR permanent location
            size_t startIdx = history.size();
            for (auto& s : newStatements) {
                history.push_back(std::move(s));
            }
            std::vector<std::unique_ptr<Stmt>> toRun;
            for (size_t i = startIdx; i < history.size(); i++) {
                interpreter.executePublic(history[i].get());
            }

        } catch (const std::exception& e) {
            std::cout << e.what() << "\n";
        }
    }

    std::cout << "Goodbye!\n";
    return 0;
}
