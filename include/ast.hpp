#pragma once

#include <iostream>
#include <string>

namespace ast {
    // 为Koopa IR分配临时变量
    class Temp {
        private:
            // inline：允许在类内部直接初始化，避免写一份额外的定义
            inline static int temp_count = 0; // 静态成员变量，所有实例共享
        public:
            static std::string get_temp() {
                return "%" + std::to_string(temp_count++);
            }
    };

    class BaseAST {
        private:
        public:
            // 这是 C++11 的语法，表示"使用编译器自动生成的默认实现"
            // 等价于写一个空的析构函数 {}，但更简洁，而且能保证函数是 隐式声明的析构函数（有一些优化）
            // 表示这是一个 虚函数。
            // 虚函数允许 运行时多态，也就是：通过基类指针/引用调用，实际执行的是派生类的实现。
            virtual ~BaseAST() = default;
            // 放在函数后面表示这是一个 常成员函数。
            // 含义：函数内部不能修改对象的成员变量（除了 mutable 成员）。
            // = 0 这是 C++ 里 纯虚函数 的写法。BaseAST 类 不提供 Dump 的实现，派生类必须实现它。
            // 如果没有添加 = 0, 则表示一个普通的虚函数，派生类可以选择不实现它 
            // 使 BaseAST 成为 抽象类（不能直接创建对象）。
            virtual void Dump(int deep) const = 0;
            virtual void DumpKoopaIr(std::string &str) = 0;
            virtual std::string getAddr() const { return ""; }
            virtual std::string getUnaryOp() const { return ""; }
            void DumpDeep(int deep) const {
                for (int i = 0; i < deep; i++) {
                    std::cout << "  "; // 两个空格缩进
                }
            }
    };

    // public BaseAST → 表示 公有继承 表示“是一个”关系，外部可以把 CompUnitAST* 当成 BaseAST*
    class CompUnitAST : public BaseAST {
        public:
            std::unique_ptr<BaseAST> func_def;
            
            void Dump(int deep) const override {
                std::cout << "CompUnit {\n";
                DumpDeep(deep + 1); std::cout << "func_def: "; func_def->Dump(deep + 1);
                DumpDeep(deep); std::cout << "}\n";
            }

            void DumpKoopaIr(std::string &str) override {
                func_def->DumpKoopaIr(str);
            }
    };

    class FuncDefAST : public BaseAST {
        public:
            std::unique_ptr<BaseAST> func_type;
            std::string ident;
            std::unique_ptr<BaseAST> block;
            
            void Dump(int deep) const override {
                std::cout << "FuncDefAST {\n";
                DumpDeep(deep + 1); std::cout << "func_type: "; func_type->Dump(deep + 1);
                DumpDeep(deep + 1); std::cout << "ident: " << ident << "\n";
                DumpDeep(deep + 1); std::cout << "block: "; block->Dump(deep + 1);
                DumpDeep(deep); std::cout << "}\n";
            }

            void DumpKoopaIr(std::string &str) override {
                str += "fun"; str += " ";
                str += "@" + ident + "():" + " ";
                func_type->DumpKoopaIr(str);
                block->DumpKoopaIr(str);
            }
    };

    class FuncTypeAST : public BaseAST {
        public:
            std::string token_int;

            void Dump(int deep) const override {
                std::cout << "FuncTypeAST {\n";
                DumpDeep(deep + 1); std::cout << "token_int: " << token_int << "\n";
                DumpDeep(deep); std::cout << "}\n";
            }

            void DumpKoopaIr(std::string &str) override {
                if (!token_int.empty()) str += "i32";
                str += " ";
            }
    };

    class BlockAST : public BaseAST {
        public:
            std::unique_ptr<BaseAST> stmt;

            void Dump(int deep) const override {
                std::cout << "BlockAST {\n";
                DumpDeep(deep + 1); std::cout << "stmt: "; stmt->Dump(deep + 1);
                DumpDeep(deep); std::cout << "}\n";
            }

            void DumpKoopaIr(std::string &str) override {
                str += "{\n";
                stmt->DumpKoopaIr(str);
                str += "}\n";
            }
    };

    class StmtAST : public BaseAST {
        public:
            std::unique_ptr<BaseAST> exp;

            void Dump(int deep) const override {
                std::cout << "StmtAST {\n";
                DumpDeep(deep + 1); std::cout << "exp: "; exp->Dump(deep + 1);
                DumpDeep(deep); std::cout << "}\n";
            }

            void DumpKoopaIr(std::string &str) override {
                str += "%entry:\n";
                exp->DumpKoopaIr(str);
                str += "  ret " + exp->getAddr() + "\n";
            }
    };

    class ExpAST : public BaseAST {
        public:
            std::unique_ptr<BaseAST> unaryExp;
            std::string addr;

            void Dump(int deep) const override {
                std::cout << "ExpAST {\n";
                DumpDeep(deep + 1); std::cout << "unaryExp: "; unaryExp->Dump(deep + 1);
                DumpDeep(deep); std::cout << "}\n";
            }

            void DumpKoopaIr(std::string &str) override {
                unaryExp->DumpKoopaIr(str);
                addr = unaryExp->getAddr();
            }

            std::string getAddr() const override {
                return addr;
            }
    };

    class UnaryExpAST : public BaseAST {
        public:
            std::unique_ptr<BaseAST> primaryExp;
            std::string unaryOp;
            std::unique_ptr<BaseAST> unaryExp;
            std::string addr;

            void Dump(int deep) const override {
                std::cout << "UnaryExpAST {\n";
                if (primaryExp) {
                    DumpDeep(deep + 1); std::cout << "primaryExp: "; primaryExp->Dump(deep + 1);
                } else {
                    DumpDeep(deep + 1); std::cout << "unaryOp: " << unaryOp << "\n";
                    DumpDeep(deep + 1); std::cout<< "unaryExp: "; unaryExp->Dump(deep + 1);
                }
                DumpDeep(deep); std::cout << "}\n";
            }

            void DumpKoopaIr(std::string &str) override {
                if (primaryExp) {
                    primaryExp->DumpKoopaIr(str);
                    addr = primaryExp->getAddr();
                } else {
                    unaryExp->DumpKoopaIr(str);
                    if (unaryOp == "-") {                    
                        addr = Temp::get_temp();
                        str += "  " + addr + " = ";
                        str += "sub 0, " + unaryExp->getAddr();
                        str += "\n";
                    } else if (unaryOp == "!") {
                        addr = Temp::get_temp();
                        str += "  " + addr + " = ";
                        str += "eq " + unaryExp->getAddr() + ", 0";
                        str += "\n";
                    } else if (unaryOp == "+") {
                        addr = unaryExp->getAddr();
                    }

                }
            }

            std::string getAddr() const override {
                return addr;
            }

            std::string getUnaryOp() const override {
                return unaryOp;
            }
    };

    class PrimaryExpAST : public BaseAST {
        public:
            std::unique_ptr<BaseAST> exp;
            int number;
            std::string addr;

            void Dump(int deep) const override {
                std::cout << "PrimaryExpAST {\n";
                if (exp) {
                    DumpDeep(deep + 1); std::cout<< "exp: "; exp->Dump(deep + 1);
                } else {
                    DumpDeep(deep + 1); std::cout << "number: " << number << "\n";
                }
                DumpDeep(deep); std::cout << "}\n";
            }

            void DumpKoopaIr(std::string &str) override {
                if (exp) {
                    exp->DumpKoopaIr(str);
                    addr = exp->getAddr();
                } else {
                    addr = std::to_string(number);
                }
            }

            std::string getAddr() const override {
                return addr;
            }
    };
}