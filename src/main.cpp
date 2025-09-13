#include <cassert>
#include <cstdio>
#include <iostream>
#include <memory>
#include <string>
#include "ast.hpp"
#include "koopaIr.hpp"
#include "koopa.h"

using namespace std;

// 声明 lexer 的输入, 以及 parser 函数
// 为什么不引用 sysy.tab.hpp 呢? 因为首先里面没有 yyin 的定义
// 其次, 因为这个文件不是我们自己写的, 而是被 Bison 生成出来的
// 你的代码编辑器/IDE 很可能找不到这个文件, 然后会给你报错 (虽然编译不会出错)
// 看起来会很烦人, 于是干脆采用这种看起来 dirty 但实际很有效的手段
extern FILE *yyin;
extern int yyparse(unique_ptr<ast::BaseAST> &ast);

int main(int argc, const char *argv[]) {
  // 解析命令行参数. 测试脚本/评测平台要求你的编译器能接收如下参数:
  // compiler 模式 输入文件 -o 输出文件
  assert(argc == 5);
  auto mode = argv[1];
  auto input = argv[2];
  auto output = argv[4];

  // 打开输入文件, 并且指定 lexer 在解析的时候读取这个文件
  yyin = fopen(input, "r");
  assert(yyin);

  // 调用 parser 函数, parser 函数会进一步调用 lexer 解析输入文件的
  unique_ptr<ast::BaseAST> ast;
  auto ret = yyparse(ast);
  assert(!ret);

  // 输出AST
  ast->Dump(0);
  cout << endl;
  
  // 输出 Koopa IR
  string str_koopaIr;
  ast->DumpKoopaIr(str_koopaIr);
  cout << str_koopaIr << endl;

  if (std::string(mode) == "-koopa") {
    FILE* output_file = fopen(output, "w");
    assert(output_file);
    fprintf(output_file, "%s", str_koopaIr.c_str());
    fclose(output_file);
  }

  // // 输出 RISCV
  // string str_riscv;
  // koopaIr::KoopaIrParser parser(str_koopaIr);
  // parser.koopaIr_parse_strIr2RawIr();
  // parser.koopaIr_parse_rawIr2strRiscv(str_riscv);
  // cout<< str_riscv << endl;

  // if (std::string(mode) == "-riscv") {
  //   FILE* output_file = fopen(output, "w");
  //   assert(output_file);
  //   fprintf(output_file, "%s", str_riscv.c_str());
  //   fclose(output_file);
  // }


  return 0;
}
