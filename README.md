# JOCKY: Windows-Based Domain-Specific Language & Compiler for Digital Forensic Analysis

JOCKY is a custom domain-specific language (DSL) and compiler built in C++17 that translates readable digital forensic scripts into executable Windows C++ programs.

---

## Compiler Architecture

```text
JOCKY Source (.jky)
   │
   ├── 1. Lexical Analysis       (Abhinav — src/frontend/)
   ├── 2. Syntax Analysis / AST  (Abhinav — src/frontend/)
   ├── 3. Semantic Analysis      (Sathwik — src/middleend/)
   ├── 4. IR Generation (TAC)    (Sathwik — src/middleend/)
   ├── 5. Code Optimization      (Sathwik — src/middleend/)
   ├── 6. C++ Code Generation    (Davis   — src/backend/)
   └── 7. Win32 Forensic Runtime (Davis   — runtime/)
```

---

## Directory Structure & Ownership

To work in parallel without merge conflicts, each member owns a dedicated directory and builds against the locked interfaces in `include/`.

```text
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
```

---

## Getting Started (For Teammates)

### 1. Clone the Repository & Switch to `dev`
Accept the GitHub collaborator invite first, then run these commands in PowerShell:

```powershell
cd ~\Documents
git clone [https://github.com/davisjjohney/jocky-compiler.git](https://github.com/davisjjohney/jocky-compiler.git)
cd jocky-compiler
git checkout dev
```

### 2. Create Your Feature Branch
Never commit directly to `main` or `dev`. Create your own branch off `dev`:

* **Abhinav (Frontend):**
  ```powershell
  git checkout -b feat/frontend
  ```
* **Sathwik (Middle-End):**
  ```powershell
  git checkout -b feat/middleend
  ```

### 3. Build & Verify Locally
Make sure **CMake** and **MinGW-w64 (`g++`)** are installed, then run in PowerShell:

```powershell
cmake -B build -G "MinGW Makefiles"
cmake --build build
.\build\jocky.exe
```

> **Note:** `CMakeLists.txt` uses `file(GLOB_RECURSE ...)`, so any new `.cpp` files added inside `src/frontend/` or `src/middleend/` are automatically picked up when you re-run `cmake -B build -G "MinGW Makefiles"`.

---

## Track Deliverables & Testing in Isolation

### Abhinav — Track 1: Frontend (`src/frontend/`)
* **Files to create:** `lexer.h`, `lexer.cpp`, `parser.h`, `parser.cpp`
* **Contracts used:** `include/token.h`, `include/ast.h`
* **Deliverables:**
  * Scan JOCKY keywords (`BEGIN`, `END`, `IF`, `ENDIF`, `ELSE`, `WHILE`, `ENDWHILE`), identifiers, integers, strings, and operators with line/column tracking.
  * Parse tokens into a `ProgramNode` AST (`include/ast.h`).
  * Add helper functions to print the token stream (`--tokens`) and AST (`--ast`).
* **How to test alone:** Create a temporary test runner (or test in `main.cpp` locally without committing changes to `main.cpp`) that reads `tests/sample.jky` and prints your generated tokens and AST.


### Sathwik — Track 2: Middle-End (`src/middleend/`)
* **Files to create:** `symbol_table.cpp`, `semantic.h`, `semantic.cpp`, `ir_gen.h`, `ir_gen.cpp`, `optimizer.h`, `optimizer.cpp`
* **Contracts used:** `include/ast.h`, `include/symbol_table.h`, `include/ir.h`
* **Deliverables:**
  * Validate variable declarations, type compatibility (`INT`, `STRING`, `BOOL`), and built-in forensic function signatures (`SCAN_PROCESSES`, `CHECK_FILE_HASHES`, `INSPECT_SYSTEM_LOGS`, `CHECK_STARTUP`, `GENERATE_ALERT`, `GENERATE_REPORT`).
  * Lower the validated AST into an `IRProgram` (`std::vector<IRInstruction>`).
  * Implement **Constant Folding** and **Dead Code Elimination** passes (`--ir` vs `--opt-ir`).
* **How to test alone:** Manually instantiate a sample `ProgramNode` AST in C++ (matching `tests/sample.jky`) and verify semantic error catching and IR output.
  

### Davis — Track 3: Backend & Runtime (`src/backend/`, `runtime/`, `src/main.cpp`)
* **Files to create:** `codegen.h`, `codegen.cpp`, `runtime/jocky_runtime.cpp`
* **Contracts used:** `include/ir.h`, `include/jocky_runtime.h`
* **Deliverables:**
  * Implement Windows forensic operations in `runtime/jocky_runtime.cpp` using Win32 APIs (`CreateToolhelp32Snapshot`, Windows CNG SHA-256, `ReadEventLog`).
  * Translate `IRProgram` instructions into standalone C++ source code.
  * Wire Frontend → Middle-End → Backend inside `src/main.cpp`.

---

## Git Rules & Saving Your Work

1. **Keep `include/` Frozen:** Do not modify header files in `include/` without messaging the group first, as all three tracks depend on those exact structs and function signatures.
2. **Stay in Your Folder:** Only add or edit files inside your assigned `src/<track>/` folder.
3. **Sync Updates (When a Teammate Merges to `dev`):**
   ```powershell
   git pull origin dev
   ```
4. **Save & Push a Milestone:**
   ```powershell
   git add .
   git commit -m "feat(track): short description of changes"
   git push -u origin feat/<your-branch>
   ```
   *(After your first push, `git push` alone is enough. Open a Pull Request on GitHub targeting **`dev`** when your feature is ready to merge.)*

---

## Example JOCKY Program (`tests/sample.jky`)

```text
BEGIN

    processes = SCAN_PROCESSES();

    IF processes > 50
        GENERATE_ALERT("High process count");
    ENDIF

    CHECK_FILE_HASHES("sample.exe");

    INSPECT_SYSTEM_LOGS();

    GENERATE_REPORT();

END
```
