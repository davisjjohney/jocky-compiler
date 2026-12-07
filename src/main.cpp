#include "ast.h"
#include "ir.h"
#include "middleend/semantic.h"
#include "middleend/ir_gen.h"
#include "middleend/optimizer.h"
#include "backend/codegen.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <memory>
#include <filesystem>
#include <cstdlib>

namespace fs = std::filesystem;

struct CliOptions {
    std::string inputFile;
    std::string outputExe = "build/forensic_out.exe";
    bool showTokens = false;
    bool showAst = false;
    bool showIr = false;
    bool showOptIr = false;
    bool showCpp = false;
    bool runOutput = true;
};

void printUsage() {
    std::cout << "Usage: jocky <source.jky> [options]\n"
              << "Options:\n"
              << "  --tokens       Print lexical token stream\n"
              << "  --ast          Print Abstract Syntax Tree\n"
              << "  --ir           Print unoptimized Three-Address Code (TAC)\n"
              << "  --opt-ir       Print optimized Three-Address Code (TAC)\n"
              << "  --cpp          Print generated C++ target code\n"
              << "  --no-run       Compile to .exe without executing immediately\n"
              << "  -o <file.exe>  Specify output executable path (default: build/forensic_out.exe)\n"
              << "  -h, --help     Show this help message\n";
}

bool parseArgs(int argc, char* argv[], CliOptions& opts) {
    if (argc < 2) {
        printUsage();
        return false;
    }

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            printUsage();
            return false;
        } else if (arg == "--tokens") {
            opts.showTokens = true;
        } else if (arg == "--ast") {
            opts.showAst = true;
        } else if (arg == "--ir") {
            opts.showIr = true;
        } else if (arg == "--opt-ir") {
            opts.showOptIr = true;
        } else if (arg == "--cpp") {
            opts.showCpp = true;
        } else if (arg == "--no-run") {
            opts.runOutput = false;
        } else if (arg == "-o" && i + 1 < argc) {
            opts.outputExe = argv[++i];
        } else if (!arg.empty() && arg[0] != '-') {
            opts.inputFile = arg;
        } else {
            std::cerr << "[ERROR] Unknown option: " << arg << "\n";
            return false;
        }
    }

    if (opts.inputFile.empty()) {
        std::cerr << "[ERROR] No input .jky file specified.\n";
        return false;
    }
    return true;
}

// Temporary sample AST matching tests/sample.jky until Frontend (Abhinav) merges to dev
ProgramNode buildSampleAST() {
    ProgramNode prog;

    // 1. processes = SCAN_PROCESSES();
    {
        std::vector<std::unique_ptr<Expr>> args;
        auto call = std::make_unique<CallExpr>("SCAN_PROCESSES", std::move(args), 3);
        prog.statements.push_back(std::make_unique<AssignStmt>("processes", std::move(call), 3));
    }

    // 2. IF processes > (25 + 25)  [demonstrates Constant Folding -> 50]
    //        GENERATE_ALERT("High process count");
    //    ENDIF
    {
        auto threshold = std::make_unique<BinaryExpr>(
            "+", std::make_unique<NumberExpr>(25, 5), std::make_unique<NumberExpr>(25, 5), 5);
        auto cond = std::make_unique<BinaryExpr>(
            ">", std::make_unique<VarExpr>("processes", 5), std::move(threshold), 5);

        std::vector<std::unique_ptr<Stmt>> thenBody;
        std::vector<std::unique_ptr<Expr>> alertArgs;
        alertArgs.push_back(std::make_unique<StringExpr>("High process count", 6));
        thenBody.push_back(std::make_unique<ExprStmt>(
            std::make_unique<CallExpr>("GENERATE_ALERT", std::move(alertArgs), 6), 6));

        std::vector<std::unique_ptr<Stmt>> elseBody;
        prog.statements.push_back(std::make_unique<IfStmt>(std::move(cond), std::move(thenBody), std::move(elseBody), 5));
    }

    // 3. CHECK_FILE_HASHES("build/jocky.exe");
    {
        std::vector<std::unique_ptr<Expr>> hashArgs;
        hashArgs.push_back(std::make_unique<StringExpr>("build/jocky.exe", 9));
        prog.statements.push_back(std::make_unique<ExprStmt>(
            std::make_unique<CallExpr>("CHECK_FILE_HASHES", std::move(hashArgs), 9), 9));
    }

    // 4. INSPECT_SYSTEM_LOGS();
    {
        std::vector<std::unique_ptr<Expr>> logArgs;
        prog.statements.push_back(std::make_unique<ExprStmt>(
            std::make_unique<CallExpr>("INSPECT_SYSTEM_LOGS", std::move(logArgs), 11), 11));
    }

    // 5. GENERATE_REPORT();
    {
        std::vector<std::unique_ptr<Expr>> repArgs;
        prog.statements.push_back(std::make_unique<ExprStmt>(
            std::make_unique<CallExpr>("GENERATE_REPORT", std::move(repArgs), 13), 13));
    }

    return prog;
}

int main(int argc, char* argv[]) {
    CliOptions opts;
    if (!parseArgs(argc, argv, opts)) {
        return 1;
    }

    // 1. Read JOCKY Source File
    std::ifstream srcFile(opts.inputFile);
    if (!srcFile.is_open()) {
        std::cerr << "[ERROR] Cannot open source file: " << opts.inputFile << "\n";
        return 1;
    }
    std::stringstream buffer;
    buffer << srcFile.rdbuf();
    std::string sourceCode = buffer.str();
    std::cout << "[JOCKY] Compiling " << opts.inputFile << " (" << sourceCode.size() << " bytes)...\n";

    // -------------------------------------------------------------------------
    // TODO(INTEGRATION - Abhinav):
    // Lexer lexer(sourceCode);
    // auto tokens = lexer.tokenize();
    // if (opts.showTokens) lexer.printTokens(tokens);
    //
    // Parser parser(tokens);
    // ProgramNode ast = parser.parseProgram();
    // if (opts.showAst) parser.printAST(ast);
    // -------------------------------------------------------------------------
    if (opts.showTokens) std::cout << "[INFO] --tokens awaiting Frontend merge.\n";
    if (opts.showAst)    std::cout << "[INFO] --ast awaiting Frontend merge.\n";
    ProgramNode ast = buildSampleAST();

    // 2. Semantic Analysis (Sathwik)
    SemanticAnalyzer sema;
    if (!sema.analyze(ast)) {
        std::cerr << "[SEMANTIC ERROR] Compilation aborted:\n";
        for (const auto& err : sema.getErrors()) {
            std::cerr << "  " << err << "\n";
        }
        return 1;
    }

    // 3. IR Generation & Optimization (Sathwik)
    IRGenerator irGen;
    IRProgram rawIr = irGen.generate(ast);
    if (opts.showIr) {
        std::cout << "\n=== Unoptimized TAC IR ===\n"
                  << IRGenerator::formatIR(rawIr)
                  << "==========================\n";
    }

    IROptimizer optimizer;
    IRProgram optIr = optimizer.optimize(rawIr);
    if (opts.showOptIr) {
        std::cout << "\n=== Optimized TAC IR ===\n"
                  << IRGenerator::formatIR(optIr)
                  << "========================\n";
    }

    // 4. Target C++ Code Generation (Davis)
    CodeGenerator codegen;
    std::string cppCode = codegen.generateCpp(optIr);

    fs::path tempCppPath = fs::path("build") / "generated_forensic.cpp";
    fs::create_directories(tempCppPath.parent_path());

    std::ofstream outFile(tempCppPath);
    if (!outFile.is_open()) {
        std::cerr << "[ERROR] Failed to write temporary file: " << tempCppPath << "\n";
        return 1;
    }
    outFile << cppCode;
    outFile.close();

    if (opts.showCpp) {
        std::cout << "\n=== Generated C++ Code ===\n"
                  << cppCode
                  << "==========================\n";
    }

    // 5. Locate Runtime Library & Compile Native Windows Executable
    fs::path includeDir = fs::exists("include") ? "include" : "../include";
    fs::path runtimeLib = fs::exists("build/libjocky_runtime.a")
                              ? "build/libjocky_runtime.a"
                              : "libjocky_runtime.a";

    std::string compileCmd = "g++ -std=c++17 -I\"" + includeDir.string() + "\" \"" +
                             tempCppPath.string() + "\" \"" + runtimeLib.string() +
                             "\" -lbcrypt -ladvapi32 -o \"" + opts.outputExe + "\"";

    std::cout << "[JOCKY] Building target executable -> " << opts.outputExe << "\n";
    if (std::system(compileCmd.c_str()) != 0) {
        std::cerr << "[ERROR] Target C++ compilation failed.\n";
        return 1;
    }

    // 6. Execute Compiled Forensic Binary
    if (opts.runOutput) {
        std::cout << "[JOCKY] Executing " << opts.outputExe << "...\n\n";
        std::string runCmd = "\"" + fs::weakly_canonical(opts.outputExe).string() + "\"";
        std::system(runCmd.c_str());
    }

    return 0;
}