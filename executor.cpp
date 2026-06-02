#include <iostream>
#include "visitor.hpp"
#include <stdexcept>

using operand = std::variant<int, double, char, bool>;

void Executor::execute(const node& root) {
	root->accept(*this);
}

void Executor::visit(Program& root) {
	for (auto it = root.decl_list.begin(); it != root.decl_list.end(); it++) {
		(*it)->accept(*this);
		if (manager.scopes.top()->lookup("main")) break;
	}
}

void Executor::visit(Variables_decl& root) {
	auto type = get_type(root.type);
	for (auto it = root.vars.begin(); it != root.vars.end(); it++) {
		if (it->second)	it->second->accept(*this);
		else current_result = default_value(type);
		manager.scopes.top()->add(it->first, std::make_shared<Variable>(type, std::make_shared<operand>(current_result)));
	}
}

void Executor::visit(Functions_decl& root) {
	auto returnType = get_type(root.func.first);
	auto args = get_arguments(root.param);
	auto block_statement = std::dynamic_pointer_cast<Block_statement>(root.block_statement);
	manager.scopes.top()->add(root.func.second, std::make_shared<Function>(returnType, args, block_statement));
	if (root.func.second == "main") {
		manager.enterScope();
		root.block_statement->accept(*this);
		manager.exitScope();
	}
}

operand Executor::default_value(const Type& type) {
	if (type == Type::CHAR) return (char) 0;
	else if (type == Type::INT) return (int) 0;
	else if (type == Type::DOUBLE) return (double) 0;
	else return false;
}

void Executor::visit(Parameters_decl&) {}

Type Executor::get_type(const std::string& type) {
	if (type == "void") return Type::VOID;
	else if (type == "char") return Type::CHAR;
	else if (type == "int") return Type::INT;
	else if (type == "double") return Type::DOUBLE;
	else return Type::BOOL;
}

std::vector<std::pair<std::string, std::shared_ptr<Variable>>> Executor::get_arguments(dcl& param) {
	auto root = std::dynamic_pointer_cast<Parameters_decl>(param);
	std::vector<std::pair<std::string, std::shared_ptr<Variable>>> args;
	for (auto it = root->parameters.begin(); it != root->parameters.end(); it++) {
		auto name = it->second;
		args.push_back(std::make_pair<std::string, std::shared_ptr<Variable>>(std::move(name), std::make_shared<Variable>(get_type(it->first))));
	}
	return args;
}

void Executor::visit(Expression_statement& root) {
	root.Expr->accept(*this);
}

void Executor::visit(Block_statement& root) {
	for (auto it = root.body.begin(); it != root.body.end(); it++) {
		(*it)->accept(*this);
		if (return_flag || continue_flag || break_flag) break;
	}
}

void Executor::visit(Decl_statement& root) {
	auto type = get_type(root.type);
	for (auto it = root.vars.begin(); it != root.vars.end(); it++) {
		if (it->second)	it->second->accept(*this);
		else current_result = default_value(type);
		manager.scopes.top()->add(it->first, std::make_shared<Variable>(type, std::make_shared<operand>(current_result)));
	}
}

void Executor::visit(While_statement& root) {
	root.cond->accept(*this);
	while (std::get<bool>(current_result)) {
		manager.enterScope();
		root.body->accept(*this);
		manager.exitScope();
		if (return_flag) break;
		else if (continue_flag) {
			continue_flag = false;
			continue;
		} else if (break_flag) {
			break_flag = false;
			break;
		}
		root.cond->accept(*this);
	}
}

void Executor::visit(For_statement& root) {
	manager.enterScope();
	root.var->accept(*this);
	root.cond->accept(*this);
	while (std::get<bool>(current_result)) {
		manager.enterScope();
		root.body->accept(*this);
		if (return_flag) break;
		else if (continue_flag) {
			continue_flag = false;
			continue;
		} else if (break_flag) {
			break_flag = false;
			break;
		}
		manager.exitScope();
		root.Expr->accept(*this);
		root.cond->accept(*this);
	}
	manager.exitScope();
}

void Executor::visit(If_statement& root) {
	root.cond->accept(*this);
	if (std::get<bool>(current_result)) {
		manager.enterScope();
		root.body->accept(*this);
		manager.exitScope();
	} else if (root.other_cond) {
		root.other_cond->accept(*this);
	}
}

void Executor::visit(Else_statement& root) {
	manager.enterScope();
	root.body->accept(*this);
	manager.exitScope();
}

void Executor::visit(Continue_st&) {
	continue_flag = true;
}
void Executor::visit(Break_st&) {
	break_flag = true;
}

void Executor::visit(Return_st& root) {
	if (root.Expr) root.Expr->accept(*this);
	return_flag = true;
}

void Executor::visit(BinaryNode& root) {
	root.left_branch->accept(*this);
	auto lhs = current_result;
	auto tmp = var;
	root.right_branch->accept(*this);
	auto rhs = current_result;
	if (assignment_operators.contains(root.op)) {
		*tmp = assignment_operations.at(root.op)(lhs, rhs);
	} else {
		current_result = binary_operations.at(root.op)(lhs, rhs);
	}
}
void Executor::visit(PrefixNode& root) {
	root.branch->accept(*this);
	auto result = current_result;
	auto tmp = var;
	if (root.op == "++" || root.op == "--") {
		*tmp = unary_operations.at(root.op)(result);
		current_result = *tmp;
	} else {
		current_result = unary_operations.at(root.op)(result);
	}
}

void Executor::visit(PostfixNode& root) {
	root.branch->accept(*this);
	auto result = current_result;
	auto tmp = var;
	if (root.op == "++" || root.op == "--") {
		current_result = result;
		*tmp = unary_operations.at(root.op)(result);
	} else
		current_result = unary_operations.at(root.op)(result);
}

void Executor::visit(FunctionNode& root) {
	if (funcs.contains(root.name)) {
		if (root.name == "print") {
			for (auto it = root.branches.begin(); it != root.branches.end(); it++) {
				(*it)->accept(*this);
				builtin_funcs.at(root.name)(current_result);
			}
		} else {
			for (auto it = root.branches.begin(); it != root.branches.end(); it++) {
				(*it)->accept(*this);
				builtin_funcs.at(root.name)(*var);
			}
		}
		return;
	}
	manager.enterScope();
	auto func = std::dynamic_pointer_cast<Function>(manager.scopes.top()->get_symbol(root.name));
	for (std::size_t i = 0; i != root.branches.size(); i++) {
		root.branches[i]->accept(*this);
		manager.scopes.top()->add(func->arguments[i].first, std::make_shared<Variable>(func->arguments[i].second->type, std::make_shared<operand>(current_result)));
	}
	func->body->accept(*this);
	return_flag = false;
	manager.exitScope();
}

void Executor::visit(Literal& root) {
	current_result = root.value;
}

void Executor::visit(IdentifierNode& root) {
	var = manager.scopes.top()->get_value(root.name);
	if (var == nullptr) current_result = 0;
	else current_result = *var;
}
void Executor::visit(ParenthesizedNode& root) {
	root.Expr->accept(*this);
}

//op1 = unary_operations.at("++")(op1); пример использования
const std::unordered_map<std::string, std::function<operand(operand)>> Executor::unary_operations = {
	{"++", [](operand op) -> operand {
		return std::visit([](operand arg)->operand {
			if (std::holds_alternative<int>(arg)) return operand(std::get<int>(arg) + 1);
			if (std::holds_alternative<double>(arg)) return  operand(std::get<double>(arg) + 1);
			if (std::holds_alternative<char>(arg)) return  operand(std::get<char>(arg) + 1);
			return arg;
	}, op);
	}}, 
	{"--", [](operand op) -> operand {
		return std::visit([](operand arg)->operand {
			if (std::holds_alternative<int>(arg)) return operand(std::get<int>(arg) - 1);
			if (std::holds_alternative<double>(arg)) return  operand(std::get<double>(arg) - 1);
			if (std::holds_alternative<char>(arg)) return  operand(std::get<char>(arg) - 1);
			return arg;
	}, op);
	}},
	{"-", [](operand op) -> operand {
		return std::visit([](auto&& arg)->operand {
			return -arg;
	}, op);
	}},
	{"+", [](operand op) -> operand {
		return std::visit([](auto&& arg)->operand {
			return arg;
	}, op);
	}}, 
	{"!", [](operand op) -> operand {
		return std::visit([](auto&& arg)->operand {
			return !arg;
	}, op);
	}}
};

const std::unordered_map<std::string, std::function<void(operand&)>> Executor::builtin_funcs = {
	{"print", [](operand& arg) {
		std::visit([](auto&& arg) { std::cout << arg; }, arg);
		std::cout << std::endl;
	}},
	{"scan", [](operand& arg) {
		std::visit([](auto&& arg) { std::cin >> arg; }, arg);
	}}
};

//op2 = assignment_operations.at("=")(op1, op2);
const std::unordered_map<std::string, std::function<operand(operand, operand)>> Executor::assignment_operations = {
	{"=", [](operand op1, operand op2) -> operand {
		return std::visit([](auto&&, auto&& arg2)->operand {
			return arg2;
		}, op1, op2);
	}},
	{"+=", [](operand op1, operand op2) -> operand {
		return std::visit([](auto&& arg1, auto&& arg2)->operand {
			return arg1 + arg2;
		}, op1, op2);
	}},
	{"-=", [](operand op1, operand op2) -> operand {
		return std::visit([](auto&& arg1, auto&& arg2)->operand {
			return arg1 - arg2;
		}, op1, op2);
	}},
	{"*=", [](operand op1, operand op2) -> operand {
		return std::visit([](auto&& arg1, auto&& arg2)->operand {
			return arg1 * arg2;
		}, op1, op2);
	}},
	{"/=", [](operand op1, operand op2) -> operand {
		return std::visit([](auto&& arg1, auto&& arg2)->operand {
			return arg1 / arg2;
		}, op1, op2);
	}},
};
//op2 = binary_operations.at(">")(op1, op2);
const std::unordered_map<std::string, std::function<operand(operand, operand)>> Executor::binary_operations = {
	{"+", [](operand op1, operand op2) -> operand {
		return std::visit([](auto&& arg1, auto&& arg2)->operand {
			return arg1 + arg2;
		}, op1, op2);
	}},
	{"-", [](operand op1, operand op2) -> operand {
		return std::visit([](auto&& arg1, auto&& arg2)->operand {
			return arg1 - arg2;
		}, op1, op2);
	}},
	{"*", [](operand op1, operand op2) -> operand {
		return std::visit([](auto&& arg1, auto&& arg2)->operand {
			return arg1 * arg2;
		}, op1, op2);
	}},
	{"/", [](operand op1, operand op2) -> operand {
		return std::visit([](auto&& arg1, auto&& arg2)->operand {
			return arg1 / arg2;
		}, op1, op2);
	}},
	{"==", [](operand op1, operand op2) -> operand {
		return std::visit([](auto&& arg1, auto&& arg2)->operand {
			return arg1 == arg2;
		}, op1, op2);
	}},
	{"!=", [](operand op1, operand op2) -> operand {
		return std::visit([](auto&& arg1, auto&& arg2)->operand {
			return arg1 != arg2;
		}, op1, op2);
	}},
	{"||", [](operand op1, operand op2) -> operand {
		return std::visit([](auto&& arg1, auto&& arg2)->operand {
			return arg1 || arg2;
		}, op1, op2);
	}},
	{"&&", [](operand op1, operand op2) -> operand {
		return std::visit([](auto&& arg1, auto&& arg2)->operand {
			return arg1 && arg2;
		}, op1, op2);
	}},
	{">", [](operand op1, operand op2) -> operand {
		return std::visit([](auto&& arg1, auto&& arg2)->operand {
			return arg1 > arg2;
		}, op1, op2);
	}},
	{">=", [](operand op1, operand op2) -> operand {
		return std::visit([](auto&& arg1, auto&& arg2)->operand {
			return arg1 >= arg2;
		}, op1, op2);
	}},
	{"<", [](operand op1, operand op2) -> operand {
		return std::visit([](auto&& arg1, auto&& arg2)->operand {
			return arg1 < arg2;
		}, op1, op2);
	}},
	{"<=", [](operand op1, operand op2) -> operand {
		return std::visit([](auto&& arg1, auto&& arg2)->operand {
			return arg1 <= arg2;
		}, op1, op2);
	}}
};

const std::unordered_set<std::string> Executor::funcs = {"print", "scan"};

const std::unordered_set<std::string> Executor::assignment_operators = {"=", "+=", "-=", "*=", "/="};

