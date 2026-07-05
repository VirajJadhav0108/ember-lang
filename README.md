# Ember 🔥

A lightweight programming language implemented from scratch in **C++17**, featuring both a **tree-walk interpreter** and a **stack-based bytecode virtual machine**. The project explores the complete language implementation pipeline—from lexical analysis and parsing to closures, bytecode generation, and virtual machine execution.

---

## ✨ Features

- Lexical Analysis (Tokenizer)
- Recursive Descent Parser
- Abstract Syntax Tree (AST)
- Tree-Walk Interpreter
- Variable Declarations & Assignments
- Block Scoping
- Arithmetic & Logical Expressions
- Conditional Statements (`if` / `else`)
- Loops (`while`)
- User-defined Functions
- Closures & Lexical Scoping
- Runtime Error Handling
- Bytecode Compiler
- Stack-Based Virtual Machine
- Local Variables & Call Frames
- Upvalue-based Closure Implementation

---

## 🏗 Project Architecture

```
Source Code
     │
     ▼
 Lexer
     │
     ▼
 Parser
     │
     ▼
 Abstract Syntax Tree
     │
     ├──────────────► Tree-Walk Interpreter
     │
     ▼
 Bytecode Compiler
     │
     ▼
 Bytecode Chunk
     │
     ▼
 Virtual Machine
```

---

## 📂 Project Structure

```
ember-lang/
│
├── include/
│   ├── lexer.h
│   ├── parser.h
│   ├── ast.h
│   ├── interpreter.h
│   ├── compiler.h
│   ├── chunk.h
│   ├── value.h
│   ├── vm.h
│   ├── token.h
│   └── environment.h
│
├── src/
│   ├── lexer.cpp
│   ├── parser.cpp
│   ├── interpreter.cpp
│   ├── compiler.cpp
│   ├── vm.cpp
│   ├── value.cpp
│   ├── main.cpp
│   └── main_bytecode.cpp
│
└── README.md
```

---

## 🚀 Language Features

### Variables

```javascript
var x = 10;
var y = 20;

print x + y;
```

---

### Conditionals

```javascript
if (x < y) {
    print "x is smaller";
} else {
    print "y is smaller";
}
```

---

### Loops

```javascript
var i = 0;

while (i < 5) {
    print i;
    i = i + 1;
}
```

---

### Functions

```javascript
func add(a, b) {
    return a + b;
}

print add(4, 6);
```

---

### Closures

```javascript
func makeCounter() {
    var count = 0;

    func increment() {
        count = count + 1;
        return count;
    }

    return increment;
}

var counter = makeCounter();

print counter();
print counter();
print counter();
```

Output

```
1
2
3
```

---

## ⚙️ Build

Clone the repository

```bash
git clone https://github.com/<username>/ember-lang.git
```

Compile

```bash
g++ -std=c++17 -Iinclude src/*.cpp -o ember
```

Run

```bash
./ember
```

---

## 🧠 Concepts Implemented

- Recursive Descent Parsing
- AST Construction
- Visitor-based Evaluation
- Lexical Scoping
- Environment Chaining
- Closures
- Bytecode Generation
- Stack-based Virtual Machine
- Call Frames
- Upvalue Capture
- Runtime Stack Management

---

## 📈 Future Improvements

- Classes & Objects
- Inheritance
- Garbage Collection (Mark-Sweep)
- Native Functions
- REPL
- Optimized Bytecode Instructions
- Standard Library

---

## 📚 References

- Crafting Interpreters — Bob Nystrom
- Build Your Own Programming Language
- LLVM Language Implementation Resources

---

## 👨‍💻 Author

**Viraj Jadhav**

B.Tech, Civil Engineering (Minor in ML & AI)  
Indian Institute of Technology Bombay

GitHub: https://github.com/VirajJadhav0108