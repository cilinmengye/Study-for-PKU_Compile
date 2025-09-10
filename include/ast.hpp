#pragma once

#include <iostream>
#include <string>

namespace ast {
    class BaseAST {
        public:
            // 这是 C++11 的语法，表示"使用编译器自动生成的默认实现"
            // 等价于写一个空的析构函数 {}，但更简洁，而且能保证函数是 隐式声明的析构函数（有一些优化）
            // 表示这是一个 虚函数。
            // 虚函数允许 运行时多态，也就是：通过基类指针/引用调用，实际执行的是派生类的实现。
            virtual ~BaseAST() = default;
            // 放在函数后面表示这是一个 常成员函数。
            // 含义：函数内部不能修改对象的成员变量（除了 mutable 成员）。
            // = 0 这是 C++ 里 纯虚函数 的写法。BaseAST 类 不提供 Dump 的实现，派生类必须实现它。
            // 使 BaseAST 成为 抽象类（不能直接创建对象）。
            virtual void Dump() const = 0;
            virtual void DumpKoopaIr(std::string &str) const = 0;
    };

    class CompUnitAST : public BaseAST {
        public:
            std::unique_ptr<BaseAST> func_def;
            
            void Dump() const override {
                std::cout << "CompUnit { ";
                func_def->Dump();
                std::cout << " }";
            }

            void DumpKoopaIr(std::string &str) const override {
                func_def->DumpKoopaIr(str);
            }
    };

    class FuncDefAST : public BaseAST {
        public:
            std::unique_ptr<BaseAST> func_type;
            std::string ident;
            std::unique_ptr<BaseAST> block;
            
            void Dump() const override {
                std::cout << "FuncDefAST { ";
                func_type->Dump();
                std::cout << ", " << ident << ", ";
                block->Dump();
                std::cout<<" }";
            }

            void DumpKoopaIr(std::string &str) const override {
                str += "fun";
                str += " @" + ident + "():";
                func_type->DumpKoopaIr(str);
                block->DumpKoopaIr(str);
            }
    };

    class FuncTypeAST : public BaseAST {
        public:
            std::string token_int;

            void Dump() const override {
                std::cout << "FuncTypeAST { ";
                std::cout << token_int;
                std::cout << " }";
            }

            void DumpKoopaIr(std::string &str) const override {
                str += " ";
                if (!token_int.empty()) str += "i32";
                str += " ";
            }
    };

    class BlockAST : public BaseAST {
        public:
            std::unique_ptr<BaseAST> stmt;

            void Dump() const override {
                std::cout << "BlockAST { ";
                stmt->Dump();
                std::cout << " }";
            }

            void DumpKoopaIr(std::string &str) const override {
                str += "{ ";
                stmt->DumpKoopaIr(str);
                str += " }";
            }
    };

    class StmtAST : public BaseAST {
        public:
            int number;

            void Dump() const override {
                std::cout << "StmtAST { ";
                std::cout << number;
                std::cout << " }";
            }

            void DumpKoopaIr(std::string &str) const override {
                str += "%entry: ret " + std::to_string(number);
            }
    };
}