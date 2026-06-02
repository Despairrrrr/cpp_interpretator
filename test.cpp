#include <iostream>
#include <memory>

class Derive1;
class Derive2;

class Visitor {
public:
    virtual void visit(Derive1&) = 0;
    virtual void visit(Derive2&) = 0;
};

class Base {
public:
    virtual void accept(Visitor&) = 0;
    virtual ~Base() = default;
};

class Derive1 : public Base {
public:
    void accept(Visitor& visitor) {
        visitor.visit(*this); 
    }
};

class Derive2 : public Base {
public:
    void accept(Visitor& visitor) {
        visitor.visit(*this);
    }
};

///////////////////////////////

class Printer : public Visitor {
public:
    void visit(Derive1& obj) override {
        std::cout << "Derive1" << std::endl;
    }
    void visit(Derive2& obj) override {
        std::cout << "Derive2" << std::endl;
    }
};


int main() {
    std::shared_ptr<Base> ptr1 = std::make_shared<Derive1>();
    std::shared_ptr<Base> ptr2 = std::make_shared<Derive2>();
    Printer printer;
    ptr1->accept(printer);
    ptr2->accept(printer);
    return 0;
}