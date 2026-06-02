#pragma once

#include <vector>
#include <unordered_set>

#include "token.hpp"

class Lexer {//разбивает строку на токены
public:
    Lexer(const std::string&);
    std::vector<Token> tokenize();
private:
    Token extract_number();
    Token extract_identifier();
    Token extract_operator();

    static const std::string metachars;
    static const std::unordered_set<std::string> operators;
    
    std::string input;
    std::size_t offset;//отслеживание в изначальной строке
};

//
// 
// int b = 23;
// if, else 
// LRAPEN - 
// () {}
//break, returm, continue - jump
//bool, int, char, double, void, key_word, indetifier,operator, jump-,loop, condition, 