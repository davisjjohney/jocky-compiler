# JOCKY: Windows-Based Domain-Specific Language & Compiler for Digital Forensic Analysis

JOCKY is a custom domain-specific language (DSL) and compiler built in C++17 that translates readable digital forensic scripts into executable Windows C++ programs.

## Compiler Architecture

JOCKY Source (.jky)
   │
   ├── 1. Lexical Analysis       (Abhinav — src/frontend/)
   ├── 2. Syntax Analysis / AST  (Abhinav — src/frontend/)
   ├── 3. Semantic Analysis      (Sathwik — src/middleend/)
   ├── 4. IR Generation (TAC)    (Sathwik — src/middleend/)
   ├── 5. Code Optimization      (Sathwik — src/middleend/)
   ├── 6. C++ Code Generation    (Davis   — src/backend/)
   └── 7. Win32 Forensic Runtime (Davis   — runtime/)

DIRECTORY STRUCTURE

jocky-compiler/
├── CMakeLists.txt                # Build configuration (Davis)
├── include/                      # LOCKED INTERFACES — Do not edit without group agreement
│   ├── token.h                   # TokenType & Token struct (Frontend)
│   ├── ast.h                     # Expr & Stmt AST node hierarchy (Frontend -> Middle-End)
│   ├── symbol_table.h            # Variable & built-in function symbols (Middle-End)
│   ├── ir.h                      # Three-Address Code (TAC) instructions (Middle-End -> Backend)
│   └── jocky_runtime.h           # Windows forensic runtime signatures (Backend -> Runtime)
├── src/
│   ├── main.cpp                  # CLI driver & full pipeline wiring (Davis)
│   ├── frontend/                 # [ABHINAV] Lexer & Recursive Descent Parser
│   ├── middleend/                # [SATHWIK] Semantic Analyzer, IR Gen & Optimizer
│   └── backend/                  # [DAVIS]   TAC-to-C++ Code Generator
├── runtime/                      # [DAVIS]   Windows API forensic implementations
└── tests/                        # Sample .jky test scripts


1. Clone the Repository & Switch to dev
Accept the GitHub collaborator invite first, then run these commands in PowerShell:

cd ~\Documents
git clone [https://github.com/davisjjohney/jocky-compiler.git](https://github.com/davisjjohney/jocky-compiler.git)
cd jocky-compiler
git checkout dev


Create Your Feature Branch
Never commit directly to main or dev. Create your own branch off dev:

Abhinav (Frontend):

git checkout -b feat/frontend

Sathwik (Middle-End):

git checkout -b feat/middleend


Build & Verify Locally
Make sure you have CMake and MinGW-w64 (g++) installed, then run on powershell:

cmake -B build -G "MinGW Makefiles"
cmake --build build
.\build\jocky.exe


Track Deliverables & Testing in IsolationAbhinav — Track 1: Frontend (src/frontend/)Files to create: lexer.h, lexer.cpp, parser.h, parser.cppContracts used: include/token.h, include/ast.hDeliverables:Scan JOCKY keywords (BEGIN, END, IF, ENDIF, ELSE, WHILE, ENDWHILE), identifiers, integers, strings, and operators with line/column tracking.Parse tokens into a ProgramNode AST (include/ast.h).Add helper functions to print the token stream (--tokens) and AST (--ast).How to test alone: Create a temporary test runner (or test in main.cpp locally without committing changes to main.cpp) that reads tests/sample.jky and prints your generated tokens and AST.Sathwik — Track 2: Middle-End (src/middleend/)Files to create: symbol_table.cpp, semantic.h/.cpp, ir_gen.h/.cpp, optimizer.h/.cppContracts used: include/ast.h, include/symbol_table.h, include/ir.hDeliverables:Validate variable declarations, type compatibility (INT, STRING, BOOL), and built-in forensic function signatures (SCAN_PROCESSES, CHECK_FILE_HASHES, INSPECT_SYSTEM_LOGS, CHECK_STARTUP, GENERATE_ALERT, GENERATE_REPORT).Lower the validated AST into a std::vector<IRInstruction> (IRProgram).Implement Constant Folding and Dead Code Elimination passes (--ir vs --opt-ir).How to test alone: Manually instantiate a sample ProgramNode AST in C++ (matching tests/sample.jky) and verify semantic error catching and IR output.Davis — Track 3: Backend & Runtime (src/backend/, runtime/, src/main.cpp)Files to create: codegen.h, codegen.cpp, runtime/jocky_runtime.cppContracts used: include/ir.h, include/jocky_runtime.hDeliverables:Implement Windows forensic operations in runtime/jocky_runtime.cpp using Win32 APIs (CreateToolhelp32Snapshot, Windows CNG SHA-256, ReadEventLog).Translate IRProgram instructions into standalone C++ source code.Wire Frontend $\rightarrow$ Middle-End $\rightarrow$ Backend inside src/main.cpp.

