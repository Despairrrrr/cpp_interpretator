#include <string>
#include <vector>
#include <unordered_set>
#include <stdexcept>
#include <cctype>

#include "lexer.hpp"

Lexer::Lexer(const std::string& input) : input(input), offset(0) {}

std::vector<Token> Lexer::tokenize() {//+
	std::vector<Token> tokens;
	for (; input[offset];) {
		if (std::isblank(input[offset])) {//Пропуск пробелов
			++offset;
		} else if (std::isdigit(input[offset]) || input[offset] == '.') {//isdigit - встроенная функция. если встретили число
			tokens.push_back(extract_number());
		} else if (std::isalpha(input[offset]) || input[offset] == '_') {//если буква(имя переменной)
			tokens.push_back(extract_identifier());
		} else if (metachars.contains(input[offset])) {//проверка на + - * / ^
			tokens.push_back(extract_operator());
		} else if (input[offset] == '(') {//на месте создаем токен LPAREN
			++offset;
			tokens.push_back(Token{TokenType::LPAREN, "("});
		} else if (input[offset] == ')') {//на месте создаем токен LPAREN
			++offset;
			tokens.push_back(Token{TokenType::RPAREN, ")"});
		} else if (input[offset] == ',') {
			++offset;
			tokens.push_back(Token{TokenType::COMMA, ","});//?
		} else {
			throw std::runtime_error("Unknown symbol");
		}
	}
	tokens.push_back(Token{TokenType::END, ""});
	return tokens;
}

Token Lexer::extract_identifier() {//+
	std::size_t i = 0;
	for (; std::isalnum(input[offset + i]) || input[offset + i] == '_'; ++i);//цифры, буквы и _ могут быть частью идентификатора
	Token token{TokenType::IDENTIFIER, std::string(input, offset, i)};
	offset += i;
	return token;
}

Token Lexer::extract_number() {//+
	std::size_t i = 0;
	for(; std::isdigit(input[offset + i]); ++i);//определяем целочисленную часть, пока число.
	auto int_len = i;//размер целочисленной части
	if (input[offset + i] == '.') {//текущий символ либо точка, либо не точка, но точно не число
		++i;//пропускаем точку
		auto j = i;//закрепляем начало дробного числа
		for (; std::isdigit(input[offset + i]); ++i);//определяем дробную часть, пока число
		if (i - j == 0 && int_len == 0) {//исключение: попали в функцию, но целочисленная и дробная части пустые
			throw std::runtime_error("Missing int and float part of number");
		}
	}
	Token token{TokenType::NUMBER, std::string(input, offset, i)};
	offset += i;//пропускаем число, которое уже вытащили
	return token;
}

//+
Token Lexer::extract_operator() {//извлечения операторов (например, +, -, *, /, ^) из входной строки
	size_t i = 0;
	std::string op;//в этой строке будут метачары
	for (; metachars.contains(input[offset + i]); ++i) {//у нас может быть куча метачаров подряд(=*,\^) - ошибка
		op += input[offset + i];//добавляем метачар
		if (!operators.contains(op)) {//попадаем в тело if, если недопустимиый оператор
			if (i == 0) {
				throw std::runtime_error("Invalid operator");//пустой оператор - исключение
			}
			op.pop_back();//удаляется последний символ из строки op, так как оператор недопустим
			break;
		}
	}
	//строка op всегда будет содержать один символ
	Token token{TokenType::OPERATOR, op};
	offset += i;
	return token;
}

const std::string Lexer::metachars = "+-*/^";
const std::unordered_set<std::string> Lexer::operators = {"+", "-", "*", "/", "^"};