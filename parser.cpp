#include <string>
#include <vector>
#include <stdexcept>

#include "parser.hpp"

#define MIN_PRECEDENCE 0//+ - минимальное значение приоритета

Parser::Parser(const std::vector<Token>& tokens) : tokens(tokens), offset(0) {}

node Parser::parse() {
	return parse_binary_expression(MIN_PRECEDENCE); //разбирает бинарные выражения с учетом приоритета операций.Она используется для создания синтаксического дерева(AST), представляющего выражение.
	//чем ниже приоритет - тем выше он к корню root дерева
}

node Parser::parse_binary_expression(int min_precedence) {
	auto lhs = parse_base_expression();// разбирает базовые (элементарные) выражения, такие как числа, идентификаторы, функции, унарные операторы и выражения в скобках

	for (auto op = tokens[offset].value; operators.contains(op) && operators.at(op) >= min_precedence; op = tokens[offset].value) {
		++offset;
		auto rhs = parse_binary_expression(operators.at(op));
		lhs = std::make_shared<BinaryNode>(op, lhs, rhs);
	}
	return lhs;
}

// stod - (стандартная функция) преобразует строку в число с плавающей точкой (double)
node Parser::parse_base_expression() {
	if (match(TokenType::NUMBER)) {//Проверяет, является ли текущий токен числом
		return std::make_shared<NumberNode>(std::stod(extract(TokenType::NUMBER)));//извлекает значение токена(это double, хотя может же быть int) и возвращает узел NumberNode
	} else if (match(TokenType::IDENTIFIER)) {//Проверяет, является ли текущий токен IDENTIFIER
		if (auto identifier = extract(TokenType::IDENTIFIER); match(TokenType::LPAREN)) {//auto - string, эта переменная identifier используется только внутри if. Первая часть if - объявление, вторая - условие 
			return std::make_shared<FunctionNode>(identifier, parse_function_interior());//верхний if к примеру для sin(...). Есть название и (
		} else {
			return std::make_shared<IdentifierNode>(identifier);
		}
	} else if (tokens[offset] == "+" || tokens[offset] == "-") {
		++offset;
		return std::make_shared<UnaryNode>(tokens[offset].value, parse_base_expression());//почему здесь так?
	} else if (match(TokenType::LPAREN)) {//Проверяет, является ли текущий токен LRAPEN
		return parse_parenthesized_expression();
	} else {
		throw std::runtime_error("Syntax error - unexpected token");
	}
}

node Parser::parse_parenthesized_expression() {
	extract(TokenType::LPAREN);
	auto node = parse();
	extract(TokenType::RPAREN);   
	return std::make_shared<ParenthesizedNode>(node);
}

std::vector<node> Parser::parse_function_interior() {
	extract(TokenType::LPAREN);//просто увеличили offset, ( никуда не записываем
	std::vector<node> args;
	if (!match(TokenType::RPAREN)) {
		while (true) {             
			args.push_back(parse());//а здесь разве смещение offset происходит?
			//сначала просмотрю весь парсер рекурсивного спуска,скорее всего при разборе другого там где-то смещение и происходит
			if (match(TokenType::COMMA)) {
				extract(TokenType::COMMA);
			} else {
				extract(TokenType::RPAREN);
				break;
			}
		}
	}
	return args;
}

bool Parser::match(TokenType expected_type) const {//проверяет совпадает ли тип текущего токена с передаваемым ожидаемым типом токена
	return tokens[offset] == expected_type;//здесь используется переопределенный оператор равно из файла token.hpp 
}

//эта функция вовзращает значение текущего токена и увеличивает offset
std::string Parser::extract(TokenType expected_type) {//извлекает строку с ожидаемым типом токена
	if (!match(expected_type)) {//если тип текущего токена не совпадает с expected_type, то выбрасывается исключение, ибо мы уже проверяли и тип должен совпасть
		throw std::runtime_error("Unexpected token " + tokens[offset].value);
	}
	return tokens[offset++].value;//возвращаем значение токена(строку) и смещаемся на следующий токен
}

const std::unordered_map<std::string, int> Parser::operators = {
	{"+", 0}, {"-", 0},
	{"*", 1}, {"/", 1},
	{"^", 2}
} 