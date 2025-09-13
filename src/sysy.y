// 这里写一些选项, 可以控制 Flex/Bison 的某些行为
// %code requires 会把大括号里的内容塞到 Bison 生成的头文件里
%code requires {
  #include <memory>
  #include <string>
  #include "ast.hpp"
}

// 生成的头文件会包括什么内容呢? 
// 主要是 parser 函数的定义, 和 yylval 的定义. 前者是给用户用的, 比如我们想在编译器里调用 Bison 生成的 parser 帮我们解析 SysY 文件, 就需要引用这个头文件. 
// 后者前文已经介绍过, 用来在 lexer 和 parser 之间传递信息, 我们已经在 Flex 文件中引用了这个头文件.

// %{ ... %} 会把 ... 对应的内容塞到 Bison 生成的源文件里.
%{

// 引用头文件, 声明 lexer 函数和错误处理函数. 如果不声明这些函数的话, parser 会找不到 Flex 中定义的 lexer, 也没办法正常报错.
#include <iostream>
#include <memory>
#include <string>
#include "ast.hpp"

// 声明 lexer 函数和错误处理函数
int yylex();
void yyerror(std::unique_ptr<ast::BaseAST> &ast, const char *s);

using namespace std;

%}

// 这里写一些 Flex/Bison 相关的定义
// 对于 Flex, 这里可以定义某个符号对应的正则表达式
// 对于 Bison, 这里可以定义终结符/非终结符的类型

// 在 Bison 里，以 % 开头的语句叫 指令（directive），用来告诉 Bison 一些额外的信息。

/*
 * 告诉 Bison，yyparse() 函数要额外接受什么参数。
 * Bison 在生成 yyparse() 函数时，默认签名是：int yyparse(void);
 * 有时候我们希望 yyparse() 多带一些额外参数（例如 AST 指针、符号表、上下文环境等），就用 %parse-param。
 * 写在 %parse-param { ... } 里面的，就是要添加到 yyparse() 的参数。
 * 
 * &ast：这是 引用传参。所以 yyparse() 会接收一个智能指针的引用参数。
 * 
 * yyparse() 是 Bison 自动生成的函数，它就是你的 语法分析器（parser） 的入口。
 * 当你在主程序里调用 yyparse() 时，它就会开始从 词法分析器（Flex 的 yylex()） 里不断读 token，然后根据你的语法规则进行分析。
 * 我们这样传参好处是你可以把解析结果（比如 AST 或翻译结果）传出来。
 */
// 定义 parser 函数和错误处理函数的附加参数
%parse-param {
    std::unique_ptr<ast::BaseAST> &ast
}

// yylval 的定义, 我们把它定义成了一个联合体 (union)
// 因为 token 的值有的是字符串指针, 有的是整数
// 之前我们在 lexer 中用到的 str_val 和 int_val 就是在这里被定义的
// 至于为什么要用字符串指针而不直接用 string 或者 unique_ptr<string>?
// 请自行 STFW 在 union 里写一个带析构函数的类会出现什么情况
//      即C++11前union 不能含有带析构函数的类型, 因为编译器不知道在什么时候该调用哪个成员的构造 / 析构函数。
//      C++11 及之后允许了，但编译器 不会自动调用构造函数 / 析构函数。
%union {
    std::string *str_val;
    int int_val;
    ast::BaseAST *ast_val;
}

// lexer 返回的所有 token 种类的声明
// 词法分析器调用 return TOKEN;，返回一个整数编号。语法分析器根据这个编号来决定是哪个符号。
// 注意 IDENT 和 INT_CONST 会返回 token 的值, 分别对应 str_val 和 int_val

// 只声明 token 类型（关键字、符号这种）。这些 token 本身没有额外的数据，只需要知道它是“哪个关键字”。即没有语义值的 token
%token INT RETURN
// 携带语义的token
// IDENT 这个 token，会在 yylval.str_val 里带一个字符串（变量名）。
// INT_CONST 这个 token，会在 yylval.int_val 里带一个整数（常量值）。
%token <str_val> IDENT UNARYOP
%token <int_val> INT_CONST

// 非终结符的类型定义
%type <ast_val> FuncDef FuncType Block Stmt Exp PrimaryExp UnaryExp
%type <int_val> Number

%%

// 这里写 Flex/Bison 的规则描述
// 对于 Flex, 这里写的是 lexer 扫描到某个 token 后做的操作
// 对于 Bison, 这里写的是 parser 遇到某种语法规则后做的操作

// 开始符, CompUnit ::= FuncDef, 大括号后声明了解析完成后 parser 要做的事情
// 之前我们定义了 FuncDef 会返回一个 str_val, 也就是字符串指针
// 而 parser 一旦解析完 CompUnit, 就说明所有的 token 都被解析了, 即解析结束了
// 此时我们应该把 FuncDef 返回的结果收集起来, 作为 AST 传给调用 parser 的函数
// $1 指代规则里第一个符号的返回值, 也就是 FuncDef 的返回值
CompUnit
  : FuncDef {
    auto comp_unit = make_unique<ast::CompUnitAST>();
    comp_unit->func_def = unique_ptr<ast::BaseAST>($1);
    ast = move(comp_unit);
  }
  ;

// FuncDef ::= FuncType IDENT '(' ')' Block;
// 我们这里可以直接写 '(' 和 ')', 因为之前在 lexer 里已经处理了单个字符的情况
// 解析完成后, 把这些符号的结果收集起来, 然后拼成一个新的字符串, 作为结果返回
// $$ 表示非终结符的返回值, 我们可以通过给这个符号赋值的方法来返回结果
// 你可能会问, FuncType, IDENT 之类的结果已经是字符串指针了
// 为什么还要用 unique_ptr 接住它们, 然后再解引用, 把它们拼成另一个字符串指针呢
// 因为所有的字符串指针都是我们 new 出来的, new 出来的内存一定要 delete
// 否则会发生内存泄漏, 而 unique_ptr 这种智能指针可以自动帮我们 delete
// 虽然此处你看不出用 unique_ptr 和手动 delete 的区别, 但当我们定义了 AST 之后
// 这种写法会省下很多内存管理的负担
/*
在 Bison 的规则里，每个文法符号（包括非终结符和终结符）都可以携带一个“语义值”。
对 终结符（比如 INT、IDENT），语义值来自 Flex 扫描时赋给 yylval 的值。
对 非终结符（比如 FuncDef、FuncType），语义值由对应的规则动作 { ... } 里的代码来决定。
$1、$2、... 表示 产生式右边第 n 个符号的语义值。
$$ 表示 产生式左边非终结符的语义值。
FuncDef
  : FuncType IDENT '(' ')' Block {
      // $1 是 FuncType 的语义值
      // $2 是 IDENT 的语义值
      // $5 是 Block 的语义值
      $$ = new string(*$1 + " " + *$2 + "() " + *$5);
    }
这里：
FuncDef → 产生式左边的非终结符，它的语义值用 $$ 表示。
FuncType → $1，它在另一个规则里定义为 "int" 的 string。
IDENT → $2，是 Flex 扫描到的标识符名字（保存在 yylval.str_val）。
Block → $5，函数体的语义值（一个 string）。
最终，动作代码把这些拼接成一个新的字符串，并赋值给 $$，即 FuncDef 的语义值。
 */
FuncDef
  : FuncType IDENT '(' ')' Block {
    auto ast = new ast::FuncDefAST();
    ast->func_type = unique_ptr<ast::BaseAST>($1);
    ast->ident = *unique_ptr<std::string>($2);
    ast->block = unique_ptr<ast::BaseAST>($5);
    $$ = ast;
  }

/*
 即当识别到INT时，将字符串int当做非终结符FuncType的语义值
 */
FuncType
  : INT {
    auto ast = new ast::FuncTypeAST();
    ast->token_int = *make_unique<std::string>("int");
    $$ = ast;
  }
  ;

Block 
  : '{' Stmt '}' {
    auto ast = new ast::BlockAST();
    ast->stmt = unique_ptr<ast::BaseAST>($2);
    $$ = ast;
  }

// Stmt: Statement 语句
Stmt
  : RETURN Exp ';' {
    auto ast = new ast::StmtAST();
    ast->exp = unique_ptr<ast::BaseAST>($2);
    $$ = ast;
  }
  ;

// UnaryExp 一元表达式
Exp
  : UnaryExp {
    auto ast = new ast::ExpAST();
    ast->unaryExp = unique_ptr<ast::BaseAST>($1);
    $$ = ast;
  }
  ;

// 主项表达式要么是括号包裹的子表达式（优先级最高），要么是一个数字（字面常量）
PrimaryExp
  : '(' Exp ')' {
    auto ast = new ast::PrimaryExpAST();
    ast->exp = unique_ptr<ast::BaseAST>($2);
    $$ = ast;
  }
  | Number {
    auto ast = new ast::PrimaryExpAST();
    ast->number = $1;
    $$ = ast;
  }
  ;

// 一元表达式要么直接是 PrimaryExp
// 要么是一个一元操作符（UnaryOp）后接一个一元表达式（注意这里是 右递归：UnaryOp UnaryExp）。
UnaryExp
  : PrimaryExp {
    auto ast = new ast::UnaryExpAST();
    ast->primaryExp = unique_ptr<ast::BaseAST>($1);
    $$ = ast;
  }
  | UNARYOP UnaryExp {
    auto ast = new ast::UnaryExpAST();
    ast->unaryOp = *unique_ptr<std::string>($1);
    ast->unaryExp = unique_ptr<ast::BaseAST>($2);
    $$ = ast;
  }
  ;

// to_string($1)是因为INT_CONST的语义值在lexer中为int int_val;
Number
  : INT_CONST {
    $$ = $1;
  }
  ;

%%

// 定义错误处理函数, 其中第二个参数是错误信息
// parser 如果发生错误 (例如输入的程序出现了语法错误), 就会调用这个函数
void yyerror(unique_ptr<ast::BaseAST> &ast, const char *s) {
  cerr << "error: " << s << endl;
}