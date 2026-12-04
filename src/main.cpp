#include "ir.h"
#include "backend/codegen.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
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

std::string opcodeToString(OpCode op) {
    switch (op) {
        case OpCode::ASSIGN:       return "ASSIGN";
        case OpCode::ADD:          return "ADD";
        case OpCode::SUB:          return "SUB";
        case OpCode::MUL:          return "MUL";
        case OpCode::DIV:          return "DIV";
        case OpCode::GT:           return "GT";
        case OpCode::LT:           return "LT";
        case OpCode::EQ:           return "EQ";
        case OpCode::NEQ:          return "NEQ";
        case OpCode::GTE:          return "GTE";
        case OpCode::LTE:          return "LTE";
        case OpCode::LABEL:        return "LABEL";
        case OpCode::JMP:          return "JMP";
        case OpCode::JMP_IF_FALSE: return "JMP_IF_FALSE";
        case OpCode::PARAM:        return "PARAM";
        case OpCode::CALL:         return "CALL";
    }
    return "UNKNOWN";
}

void printIR(const std::string& title, const IRProgram& ir) {
    std::cout << "\n=== " << title << " ===\n";
    for (size_t i = 0; i < ir.size(); ++i) {
        const auto& ins = ir[i];
        std::cout << i << ": " << opcodeToString(ins.op)
                  << " | arg1=" << (ins.arg1.empty() ? "-" : ins.arg1)
                  << " | arg2=" << (ins.arg2.empty() ? "-" : ins.arg2)
                  << " | res=" << (ins.result.empty() ? "-" : ins.result) << "\n";
    }
    std::cout << "==================================\n";
}

// Temporary fallback IR until Frontend (Abhinav) & Middle-End (Sathwik) merge to dev
IRProgram buildFallbackIR() {
    return {
        {OpCode::CALL, "SCAN_PROCESSES", "0", "t0"},
        {OpCode::ASSIGN, "t0", "", "processes"},
        {OpCode::GT, "processes", "50", "t1"},
        {OpCode::JMP_IF_FALSE, "t1", "L_ENDIF_1", ""},
        {OpCode::PARAM, "\"High process count\"", "", ""},
        {OpCode::CALL, "GENERATE_ALERT", "1", ""},
        {OpCode::LABEL, "L_ENDIF_1", "", ""},
        {OpCode::PARAM, "\"build/jocky.exe\"", "", ""},
        {OpCode::CALL, "CHECK_FILE_HASHES", "1", "t2"},
        {OpCode::CALL, "INSPECT_SYSTEM_LOGS", "0", ""},
        {OpCode::CALL, "GENERATE_REPORT", "0", ""}
    };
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
    // auto ast = parser.parseProgram();
    // if (opts.showAst) parser.printAST(*ast);
    // -------------------------------------------------------------------------
    if (opts.showTokens) std::cout << "[INFO] --tokens awaiting Frontend merge.\n";
    if (opts.showAst)    std::cout << "[INFO] --ast awaiting Frontend merge.\n";

    // -------------------------------------------------------------------------
    // TODO(INTEGRATION - Sathwik):
    // SemanticAnalyzer sema;
    // sema.analyze(*ast);
    //
    // IRGenerator irGen;
    // IRProgram rawIr = irGen.generate(*ast);
    // if (opts.showIr) printIR("Unoptimized TAC IR", rawIr);
    //
    // Optimizer opt;
    // IRProgram optIr = opt.optimize(rawIr);
    // -------------------------------------------------------------------------
    if (opts.showIr) std::cout << "[INFO] --ir awaiting Middle-End merge.\n";
    IRProgram optIr = buildFallbackIR();
    if (opts.showOptIr) {
        printIR("Optimized TAC IR", optIr);
    }

    // 2. Target C++ Code Generation (Davis)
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

    // 3. Locate Runtime Library & Compile Native Windows Executable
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

    // 4. Execute Compiled Forensic Binary
    if (opts.runOutput) {
        std::cout << "[JOCKY] Executing " << opts.outputExe << "...\n\n";
        std::string runCmd = "\"" + fs::weakly_canonical(opts.outputExe).string() + "\"";
        std::system(runCmd.c_str());
    }

    return 0;
}