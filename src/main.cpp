#include "ir.h"
#include "backend/codegen.h"
#include <iostream>
#include <fstream>
#include <cstdlib>

// Temporary mock IR matching tests/sample.jky so Backend can be tested independently
IRProgram buildSampleIR() {
    return {
        // processes = SCAN_PROCESSES();
        {OpCode::CALL, "SCAN_PROCESSES", "0", "t0"},
        {OpCode::ASSIGN, "t0", "", "processes"},

        // IF processes > 50
        {OpCode::GT, "processes", "50", "t1"},
        {OpCode::JMP_IF_FALSE, "t1", "L_ENDIF_1", ""},

        // GENERATE_ALERT("High process count");
        {OpCode::PARAM, "\"High process count\"", "", ""},
        {OpCode::CALL, "GENERATE_ALERT", "1", ""},

        // ENDIF
        {OpCode::LABEL, "L_ENDIF_1", "", ""},

        // CHECK_FILE_HASHES("build/jocky.exe");
        {OpCode::PARAM, "\"build/jocky.exe\"", "", ""},
        {OpCode::CALL, "CHECK_FILE_HASHES", "1", "t2"},

        // INSPECT_SYSTEM_LOGS();
        {OpCode::CALL, "INSPECT_SYSTEM_LOGS", "0", ""},

        // GENERATE_REPORT();
        {OpCode::CALL, "GENERATE_REPORT", "0", ""}
    };
}

int main(int argc, char* argv[]) {
    std::cout << "[1/3] Generating C++ target code from IR...\n";
    IRProgram ir = buildSampleIR();

    CodeGenerator codegen;
    std::string cppCode = codegen.generateCpp(ir);

    const std::string outCpp = "build/generated_forensic.cpp";
    const std::string outExe = "build/forensic_out.exe";

    std::ofstream outFile(outCpp);
    if (!outFile.is_open()) {
        std::cerr << "[ERROR] Could not write " << outCpp << "\n";
        return 1;
    }
    outFile << cppCode;
    outFile.close();

    std::cout << "\n--- Generated C++ Code (" << outCpp << ") ---\n"
              << cppCode
              << "-----------------------------------------------------\n\n";

    std::cout << "[2/3] Compiling generated C++ with Windows Forensic Runtime...\n";
    std::string compileCmd = "g++ -std=c++17 -Iinclude " + outCpp +
                             " build/libjocky_runtime.a -lbcrypt -ladvapi32 -o " + outExe;
    if (std::system(compileCmd.c_str()) != 0) {
        std::cerr << "[ERROR] Target compilation failed.\n";
        return 1;
    }

    std::cout << "[3/3] Executing compiled forensic binary (" << outExe << ")...\n\n";
    std::system("build\\forensic_out.exe");

    return 0;
}