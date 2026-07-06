# Ember

A custom programming language built from scratch in C++ — implemented **twice**: once as a tree-walking interpreter (with a working REPL), and once as a bytecode compiler with a stack-based virtual machine.

## 📖 What this is

Most "toy language" projects stop at a tree-walking interpreter. Ember goes further: it includes a from-scratch bytecode compiler and VM (following the architecture of real language runtimes like Lua and CPython), complete with proper closures backed by upvalues — the same mechanism used in production language implementations. The tree-walking side also has a full interactive REPL with persistent state across the session.

## ✨ Features

- 🔤 **Lexer** — hand-written scanner producing tokens for numbers, strings, identifiers, keywords, and operators, with correct multi-character operator handling (`==`, `!=`, etc.) and line-tracked error reporting
- 🌳 **Recursive-descent parser** — builds an AST with correct operator precedence enforced purely through grammar structure (no explicit precedence tables)
- 🚶 **Tree-walking interpreter** — variables, arithmetic, string concatenation, control flow (`if`/`else`, `while`), functions, recursion, and lexically-scoped closures
- 💬 **Interactive REPL** — persistent variable/function state across lines, auto-printing of bare expression results, and per-line error recovery (a bad line doesn't kill the session)
- ⚡ **Bytecode compiler + VM** — compiles the same AST into a flat instruction set executed on a stack machine, including:
  - Local variable slots (no hash-map lookups for locals, unlike the tree-walker)
  - Jump/loop instructions with backpatching for control flow
  - **Closures via upvalues** — functions can capture and correctly mutate variables from enclosing scopes, even after those scopes have returned

## 🎨 Language design decisions

- **Truthiness:** only `nil` and `false` are falsy; everything else (including `0` and `""`) is truthy — matching Lua/Ruby rather than JS/Python. A deliberate choice, not an oversight.
- **`and`/`or` return operand values, not booleans** — `a or b` returns `b` if `a` is falsy, otherwise returns `a` itself, enabling patterns like `x = a or defaultValue`.
- **Dynamic typing** via `std::variant<std::monostate, double, std::string, bool, ...>` — `std::monostate` represents `nil`.

## 🏗️ Architecture

```
source code (.ember)
        │
        ▼
    ┌────────┐
    │ Lexer  │  → flat token stream
    └────────┘
        │
        ▼
    ┌────────┐
    │ Parser │  → AST (recursive descent, precedence-climbing)
    └────────┘
        │
        ├───────────────────────┬────────────────────────┐
        ▼                       ▼
┌────────────────────┐   ┌────────────────┐
│ 🚶 Tree-Walking      │   │  ⚡ Bytecode    │
│ Interpreter          │   │  Compiler      │
│ (walks AST           │   │  (AST → Chunk) │
│  directly, drives     │   └───────┬────────┘
│  the REPL 💬)          │           ▼
└────────────────────┘     ┌───────────┐
                            │  🖥️  VM     │
                            │ (stack     │
                            │  machine)  │
                            └───────────┘
```

### 📁 Project structure

```
ember-lang/
├── include/
│   ├── token.h          # Token type + struct
│   ├── ast.h             # Expr/Stmt node hierarchy
│   ├── value.h            # Dynamic Value type, ObjFunction/ObjClosure/ObjUpvalue
│   ├── environment.h      # Scope chain for the tree-walking interpreter
│   ├── chunk.h              # Bytecode instruction set + constant pool
│   ├── lexer.h / parser.h / interpreter.h / compiler.h / vm.h
├── src/
│   └── (corresponding .cpp files, plus repl.cpp)
├── main.cpp               # tree-walking interpreter entrypoint
└── main_bytecode.cpp      # bytecode VM entrypoint
```

## 🚀 Running it

```bash
# 🚶 Tree-walking interpreter
g++ -std=c++17 -Iinclude src/lexer.cpp src/parser.cpp src/value.cpp src/interpreter.cpp src/main.cpp -o ember
./ember

# 💬 Interactive REPL
g++ -std=c++17 -Iinclude src/lexer.cpp src/parser.cpp src/value.cpp src/interpreter.cpp src/repl.cpp -o ember_repl
./ember_repl

# ⚡ Bytecode compiler + VM
g++ -std=c++17 -Iinclude src/lexer.cpp src/parser.cpp src/value.cpp src/compiler.cpp src/vm.cpp src/main_bytecode.cpp -o ember_bytecode
./ember_bytecode
```

## 📝 Example program

```
func makeCounter() {
  var count = 0;
  func increment() {
    count = count + 1;
    return count;
  }
  return increment;
}

var counter = makeCounter();
print counter();  // 1
print counter();  // 2
print counter();  // 3
```

This is the definitive test of correct closures: `increment` must keep a live reference to `count` from its enclosing scope, across multiple independent calls, after `makeCounter` has already returned. ✅ Both the tree-walker and the bytecode VM pass this test.

## 💬 REPL example

```
ember> var counter = 0;
ember> counter = counter + 1;
1
ember> func add(a, b) { return a + b; }
ember> add(4, 3)
7
ember> if (counter > 0) { print "positive"; }
positive
```

State (variables, function definitions) persists across every line in the session, and a bad line prints an error without crashing the REPL.

## 🐛 Two dangling-pointer bugs, one root cause

Building both the VM and the REPL each independently surfaced the same fundamental class of bug — raw pointers into containers that can reallocate or deallocate their contents — which turned out to be a genuinely instructive pattern to hit twice in two different subsystems.

**🔴 Bug 1 — VM upvalues:** the bytecode VM's first closure implementation stored each upvalue as a raw `Value*` pointing directly into the VM's operand stack (a `std::vector<Value>`). This worked in simple cases but silently produced garbage in the counter-closure test. **Root cause:** `std::vector` reallocates its internal buffer when it grows past capacity, invalidating every raw pointer held into it — including any open upvalue's `location`. **✅ Fix:** upvalues now store a `stackIndex` (a plain integer, immune to reallocation) while "open," converting to an owned, independent `Value` copy only once the stack frame that owns that slot actually returns.

**🔴 Bug 2 — REPL statement lifetime:** the REPL initially parsed each line into a local `std::vector<std::unique_ptr<Stmt>>` that got destroyed at the end of every loop iteration. A `FunctionStmt` for a function defined on one line would therefore be freed before a later line tried to call it — but the `FunctionValue` stored in the (persistent) `Environment` kept a raw pointer to that now-freed `FunctionStmt`. Calling the function on a subsequent line read freed memory, producing a nonsensical argument-count value (`18446744049090049956` — a classic sign of reading garbage). **✅ Fix:** a long-lived `history` vector now owns every parsed statement for the entire REPL session, so the underlying heap-allocated AST nodes are never destroyed while the session is running — even though the *vector itself* may reallocate and move the `unique_ptr`s around, the actual objects they point to never move, so any raw pointer taken from inside one of them stays valid.

Both bugs boil down to the same lesson: 💡 a raw pointer's validity depends entirely on the lifetime of the actual object it points to, not on the lifetime of whatever *container* currently holds a reference to that object — and it's easy to accidentally couple the two without noticing until something reads garbage.

## 🔮 What I'd add with more time

- 💬⚡ **Bytecode VM + REPL** — currently the REPL only drives the tree-walking interpreter; extending it to the VM would require restructuring the compiler to support incremental compilation across REPL lines rather than a single up-front `Chunk`
- 📚 **Standard library functions** — string manipulation, math functions, basic I/O beyond `print`
- 📦 **Arrays / lists** as a first-class value type
- ⚠️ **Better error messages** — some type-mismatch errors (e.g., `"hello" - 5`) currently surface as generic `std::bad_variant_access` exceptions rather than clear Ember-level messages; explicit type-checking before each `std::get` would fix this
- 🗑️ **Garbage collection** — currently relies entirely on `std::shared_ptr` reference counting, which works but can't collect reference cycles; a real GC (mark-and-sweep, as in *Crafting Interpreters* Part III) would be the natural next step
- 🔍 **Static type checking pass** — currently all type errors are caught at runtime

## 🎓 What building this taught me

Implementing the tree-walking interpreter first, then a second time as a bytecode VM, made the tradeoffs between the two approaches concrete rather than theoretical: the tree-walker is simpler to reason about but re-traverses the AST on every execution, while the VM requires a genuinely harder compilation step (jump patching, local slot allocation, upvalue capture) in exchange for real performance. Hitting the same category of dangling-pointer bug independently in both the VM and the REPL — in each case only discovered through an unusual output (garbage upvalue values, a nonsensical argument count) rather than an obvious crash — was a direct, hands-on lesson in why raw pointers into containers with their own independent lifetime management are dangerous, in a way that's easy to read about abstractly but only really sinks in after debugging it firsthand, twice.
