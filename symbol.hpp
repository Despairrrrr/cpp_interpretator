#pragma once

#include <unordered_map>
#include <vector>
#include <memory>
#include <stack>

#include "type.hpp"
#include "value.hpp"

struct CompoundStatement;//nen , vector<statement>

struct Symbol {
    virtual ~Symbol() noexcept = default;
};

struct Variable : public Symbol {
    std::shared_ptr<Type> type;
    std::shared_ptr<Value> value;
};

struct Function : public Symbol {
    std::shared_ptr<Type> returnType;
    std::vector<std::pair<std::string, std::shared_ptr<Variable>>> arguments;//параметры
    std::shared_ptr<CompoundStatement> body;
};

using SymbolTable = std::unordered_map<std::string, std::shared_ptr<Symbol>>;//

struct Scope {//{}
    SymbolTable table;//переменные и функции
    std::shared_ptr<Scope> parent;//указ на пред scope

    Scope(const std::shared_ptr<Scope> parent = nullptr) : parent(parent) {}

    void add(const std::string& name, const std::shared_ptr<Symbol>& symbol) {//есть ли такое название, если нет 
        if(table.contains(name)) {
            throw std::runtime_error("Redeclaration of symbol " + name + ".");
        }
        table[name] = symbol;
    }

    bool lookup(const std::string& name) {//есть ли такая перем в области видимости
        if (!table.contains(name)) {
            if (parent == nullptr) {
                return false;
            }
            return parent->lookup(name);
        }
        return true;
    }
};

struct ScopeManager {//stack, e
    std::stack<std::shared_ptr<Scope>> scopes;

    ScopeManager() {
        scopes.push(std::make_shared<Scope>());
    }

    void enterScope() {//push
        scopes.push(std::make_shared<Scope>(scopes.top()));
    }

    void exitScope(){
        scopes.pop();
    }
};