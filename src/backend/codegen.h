#pragma once
#include "ir.h"
#include <string>

class CodeGenerator {
public:
    // Translates a Three-Address Code (IRProgram) into standalone C++ source code
    std::string generateCpp(const IRProgram& program);
};