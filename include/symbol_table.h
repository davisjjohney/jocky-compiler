#pragma once
#include "ast.h"
#include <string>
#include <unordered_map>
#include <vector>

struct Symbol {
    std::string name;
    DataType type;
    bool isFunction = false;
    std::vector<DataType> paramTypes;
};

class SymbolTable {
public:
    void defineVar(const std::string& name, DataType type);
    bool exists(const std::string& name) const;
    Symbol lookup(const std::string& name) const;
    void registerBuiltins();
private:
    std::unordered_map<std::string, Symbol> table_;
};