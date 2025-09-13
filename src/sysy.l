%option noyywrap
%option nounput
%option noinput

%{
// ↑
// 这里写一些选项, 可以控制 Flex/Bison 的某些行为
// 文件最开头我们设置了一些选项, 你可以 RTFM 这些选项的含义. 如果不设置这些选项, Flex 就会要求我们在代码里定义一些额外的东西, 但我们实际上用不到这些东西.

// 这里写一些全局的代码
// 因为最后要生成 C/C++ 文件, 实现主要逻辑的部分都是用 C/C++ 写的
// 难免会用到头文件, 所以通常头文件和一些全局声明/定义写在这里

#include <cstdlib>
#include <string>

// 因为 Flex 会用到 Bison 中关于 token 的定义
// 所以需要 include Bison 生成的头文件
#include "sysy.tab.hpp"

using namespace std;

%}

/* 
 * 这里写一些 Flex/Bison 相关的定义
 * 对于 Flex, 这里可以定义某个符号对应的正则表达式
 * 对于 Bison, 这里可以定义终结符/非终结符的类型
 * 空白符和注释
 * 此处我们只处理了形如 // ... 的行注释, 你需要自行处理形如 的块注释. 块注释也可以用正则表达式表达, 但会稍微复杂一些. 
 */

WhiteSpace    [ \t\n\r]*
LineComment   "//".*

/* 标识符 */
Identifier    [a-zA-Z_][a-zA-Z0-9_]*

/* 整数字面量 */
Decimal       [1-9][0-9]*
Octal         0[0-7]*
Hexadecimal   0[xX][0-9a-fA-F]+

/* 一元运算符 */
UnaryOp       [+\-!]

%%

{WhiteSpace}    { /* 忽略, 不做任何操作 */ }
{LineComment}   { /* 忽略, 不做任何操作 */ }

"int"           {
/* 
 * INT、RETURN、IDENT、INT_CONST 这些是token 名称（符号名），在 Bison（或手写的解析器接口）中被定义为整数常量
 * 词法器（Flex）通过 return TOKEN_NAME; 把一个整数 token 返回给解析器（Bison），解析器根据这个整数去匹配语法规则。
 * （通常由 bison -d 在生成的头文件里声明，或者你自己用 #define / enum 声明）
 */
    return INT;
}
"return"        { return RETURN; }

{Identifier}    { 
/*
 * yytext 是 Flex 提供的 指向当前匹配文本的 C 字符串（char *）
 * 当某条规则被匹配时，yytext 指向被匹配的文本（以 '\0' 结尾）。
 * new string(yytext) 调用的是 带参数的构造函数（也叫拷贝构造 / 转换构造）表示在堆上新建一个 std::string 对象，并用 yytext 的内容初始化它。
 */
    yylval.str_val = new string(yytext); return IDENT; 
}

{Decimal}       {
/*
 * long strtol(const char* str, char** endptr, int base); 把字符串转成长整型，0 表示自动识别进制。
 *
 * yylval 是词法器与解析器之间用于传递语义值（semantic value）的全局变量（或在可重入扫描器中作为参数传递）。
 * 在 Bison 中你会用 %union { ... } 声明不同 token / 非终结符的可用类型；这个 union 的实例在 C 中叫 yylval（类型名通常是 YYSTYPE）。
 * 也就是说 yylval 是一个联合体，包含了不同类型的字段（如 int int_val;、std::string* str_val; 等）。
 */
    yylval.int_val = strtol(yytext, nullptr, 0); return INT_CONST; 
}
{Octal}         { yylval.int_val = strtol(yytext, nullptr, 0); return INT_CONST; }
{Hexadecimal}   { yylval.int_val = strtol(yytext, nullptr, 0); return INT_CONST; }

{UnaryOp}       { yylval.str_val = new string(yytext); return UNARYOP; }

.               {
/*这表示：匹配任意单个字符（任何未被其他规则捕获的单字符），并把它的字符代码（作为一个整数）返回给解析器。*/
    return yytext[0]; 
}

%%
