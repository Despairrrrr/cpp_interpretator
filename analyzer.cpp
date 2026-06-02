#include <iostream>
#include "visitor.hpp"
#include <stdexcept>

void Analyzer::analyze(const node& root) {
	root->accept(*this);
}

void Analyzer::visit(Program& root) {
	for (auto it = root.decl_list.begin(); it != root.decl_list.end(); it++) {
		(*it)->accept(*this);
	}
}

void Analyzer::visit(Variables_decl& root) {
	auto type = get_type(root.type);
	for (auto it = root.vars.begin(); it != root.vars.end(); it++) {
		if (it->second) it->second->accept(*this);
		else currType = type;
		if (currType != type) throw std::runtime_error("Incorrect types declaration");
		manager.scopes.top()->add(it->first, std::make_shared<Variable>(type));
	}
}

Type Analyzer::get_type(const std::string& type) {
	if (type == "void") return Type::VOID;
	else if (type == "char") return Type::CHAR;
	else if (type == "int") return Type::INT;
	else if (type == "double") return Type::DOUBLE;
	else if (type == "bool") return Type::BOOL;
	else throw std::runtime_error("Unexpected type " + type);
}

void Analyzer::visit(Functions_decl& root) {
	returnType = get_type(root.func.first);
	auto args = get_arguments(root.param);
	auto block_statement = std::dynamic_pointer_cast<Block_statement>(root.block_statement);
	manager.scopes.top()->add(root.func.second, std::make_shared<Function>(returnType, args, block_statement));	
	manager.enterScope();
	root.param->accept(*this);
	root.block_statement->accept(*this);
	manager.exitScope();
}

std::vector<std::pair<std::string, std::shared_ptr<Variable>>> Analyzer::get_arguments(dcl& param) {
	auto root = std::dynamic_pointer_cast<Parameters_decl>(param);
	std::vector<std::pair<std::string, std::shared_ptr<Variable>>> args;
	for (auto it = root->parameters.begin(); it != root->parameters.end(); it++) {
		auto name = it->second;
		args.push_back(std::make_pair<std::string, std::shared_ptr<Variable>>(std::move(name), std::make_shared<Variable>(get_type(it->first))));
	}
	return args;
}

void Analyzer::visit(Parameters_decl& root) {
	for (auto it = root.parameters.begin(); it != root.parameters.end(); it++) {
		manager.scopes.top()->add(it->second, std::make_shared<Variable>(get_type(it->first)));
	}
}

void Analyzer::visit(Expression_statement& root) {
	 	root.Expr->accept(*this);
}

void Analyzer::visit(Block_statement& root) {
	for (auto it = root.body.begin(); it != root.body.end(); it++) {
		(*it)->accept(*this);
	}
}
void Analyzer::visit(Decl_statement& root) {
	auto type = get_type(root.type);
	for (auto it = root.vars.begin(); it != root.vars.end(); it++) {
		if (it->second) it->second->accept(*this);
		else currType = type;
		if (currType != type) throw std::runtime_error("Incorrect types declaration");
		manager.scopes.top()->add(it->first, std::make_shared<Variable>(type));
	}
}

void Analyzer::visit(While_statement& root) {
	count++;
	manager.enterScope();
	root.cond->accept(*this);
	root.body->accept(*this);
	manager.exitScope();
	count--;
}

void Analyzer::visit(For_statement& root) {
	count++;
	manager.enterScope();
	root.var->accept(*this);
	root.cond->accept(*this);
	root.Expr->accept(*this);
	root.body->accept(*this);
	manager.exitScope();
	count--;
}

void Analyzer::visit(If_statement& root) {
	manager.enterScope();
	root.cond->accept(*this);
	root.body->accept(*this);
	manager.exitScope();
	if (root.other_cond) root.other_cond->accept(*this);
}
void Analyzer::visit(Else_statement& root) {
	manager.enterScope();
	root.body->accept(*this);
	manager.exitScope();
}
void Analyzer::visit(Continue_st&) {
	if (count == 0) throw std::runtime_error("break statement not within loop");
}
void Analyzer::visit(Break_st&) {
	if (count == 0) throw std::runtime_error("continue statement not within loop");
}

void Analyzer::visit(Return_st& root) {
	if (!root.Expr) currType = Type::VOID;
	else root.Expr->accept(*this);
	if (currType != returnType) throw std::runtime_error("Incorrect returned type");	
}


void Analyzer::visit(BinaryNode& root) {
	if (!(binary_operators.contains(root.op))) {
		throw std::runtime_error("Unexpected operator" + root.op);
	}
	if (assignment_operators.contains(root.op) && std::dynamic_pointer_cast<Literal>(root.left_branch)) {
		throw std::runtime_error("Incorrect operation: assignment to rvalue object");
	}

	root.left_branch->accept(*this);
	auto lhs = currType;
	root.right_branch->accept(*this);
	if (lhs != currType) throw std::runtime_error("Incorrect operation");
}

void Analyzer::visit(PrefixNode& root) {
	if (!(unary_operators.contains(root.op))) {
		throw std::runtime_error("Unexpected operator " + root.op);
	}
	if (std::dynamic_pointer_cast<Literal>(root.branch) && (root.op == "++" || root.op == "--")) throw std::runtime_error("lvalue object is required");
	root.branch->accept(*this);
	if (currType == Type::BOOL && root.op != "!") throw std::runtime_error("Incorrect operation with type bool");
}

void Analyzer::visit(PostfixNode& root) {
	if (!(unary_operators.contains(root.op))) {
		throw std::runtime_error("Unexpected operator " + root.op);
	}
	if (std::dynamic_pointer_cast<Literal>(root.branch)) throw std::runtime_error("lvalue required as increment operand");
	root.branch->accept(*this);
}

void Analyzer::visit(FunctionNode& root) {
	if (builtin_funcs.contains(root.name)) {
		for (std::size_t i = 0; i != root.branches.size(); i++) {
			root.branches[i]->accept(*this);
		}
		currType = Type::VOID;
		return;
	} 
	if (!(manager.scopes.top()->lookup(root.name))) throw std::runtime_error(root.name + " was not declared");
	auto func = manager.scopes.top()->get_symbol(root.name);
	if (auto symbol = std::dynamic_pointer_cast<Function>(func); symbol) {
		if (root.branches.size() != symbol->arguments.size()) throw std::runtime_error("wrong number of arguments");
		for (std::size_t i = 0; i != root.branches.size(); i++) {
			root.branches[i]->accept(*this);
			if (currType != symbol->arguments[i].second->type)
				throw std::runtime_error("Incorrect argument");
		}
		currType = symbol->returnType;
	} else throw std::runtime_error(root.name + " is not a function");
}

void Analyzer::visit(Literal& root) {
	currType = static_cast<Type>(root.value.index());
}


void Analyzer::visit(IdentifierNode& root) {
	if (!(manager.scopes.top()->lookup(root.name))) throw std::runtime_error(root.name + " was not declared in this scope");
	auto var = manager.scopes.top()->get_symbol(root.name);
	if (auto symbol = std::dynamic_pointer_cast<Variable>(var); symbol) {
		currType = symbol->type;
	} else throw std::runtime_error(root.name + " is not a variable");
}

void Analyzer::visit(ParenthesizedNode& root) {
	root.Expr->accept(*this);
}

const std::unordered_set<std::string> Analyzer::builtin_funcs = {"print", "scan"}; 

const std::unordered_set<std::string> Analyzer::unary_operators = {"-", "+", "!", "++", "--"};

const std::unordered_set<std::string> Analyzer::assignment_operators = {"=", "+=", "-=", "*=", "/="};

const std::unordered_set<std::string> Analyzer::binary_operators = {"+", "-", "*", "/", "=", "+=", "-=", "*=", "/=", "==","!=", "||", "&&", ">", ">=", "<", "<="};


