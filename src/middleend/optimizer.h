#pragma once
#include "ir.h"
#include <string>

class IROptimizer {
public:
    IROptimizer() = default;

    IRProgram optimize(const IRProgram& input);

private:
    bool constantFoldingPass(IRProgram& ir);
    bool deadCodeEliminationPass(IRProgram& ir);

    static bool isIntLiteral(const std::string& s, int& outVal);
    static bool isTempVar(const std::string& s);
};
