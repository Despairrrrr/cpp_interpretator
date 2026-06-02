#pragma once

#include <string>

enum class TokenType {
	IDENTIFIER, NUMBER, OPERATOR, LPAREN, RPAREN, COMMA, END
};

struct Token {
	TokenType type;
	std::string value;

	bool operator==(TokenType other_type) const {//используем в функции match в parser.cpp
		return type == other_type;
	}

	bool operator==(const std::string& other_value) const {
		return value == other_value;
	}
};