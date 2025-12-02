%{
#include <cstdio>
#include <memory>
#include <string>
#include <iostream>
#include "ast/tree.hpp"
#define YYDEBUG 1
void yyerror(const char *s);
extern int yylex(void);
using namespace AST;
extern NodePtr root;
%}

// yylval 的定义, 我们把它定义成了一个联合体 (union)
// 因为 token 的值有的是字符串指针, 有的是整数
// 之前我们在 lexer 中用到的 str_val 和 int_val 就是在这里被定义的
// 这里的 union 是一种特殊的数据结构，所有成员共享相同的内存地址
// 因此只能存储一个成员的值，且占用的内存大小等于其最大成员的大小
// union 中的类型必须是 trivially copyable 的类型
// 也就是说不能包含有自定义的构造函数、析构函数、虚函数等
// 符合这个条件的类型有基本数据类型、指针、C 结构体、枚举等
// 因此我们不能使用 std::shared_ptr，而只能使用普通指针
%union{
    int int_val;
    char *str_val;
    BinaryOp op;
    AST::Node *node;
    BasicType btype;
    std::vector<AST::ParamPtr>* params;
}

%start AstRoot
%token ADD "+"
%token SUB "-"
%token ASSIGN "="
%token SEMICOLON ";"
%token COMMA ","
%token LPAREN "("
%token RPAREN ")"
%token LBRACE "{"
%token RBRACE "}"
%token INT "int"
%token RETURN "return"

%token NOT "!"
%token MUL "*"
%token DIV "/"
%token MOD "%"
%token LT "<"
%token GT ">"
%token LE "<="
%token GE ">="
%token EQ "=="
%token NE "!="
%token AND "&&"
%token OR "||"
%token LBRACKET "["
%token RBRACKET "]"
%token VOID "void"
%token IF "if"
%token ELSE "else"
%token WHILE "while"



%token <str_val> IDENT
%token <int_val> INTCONST

%type <node> AstRoot CompUnit Decl VarDecl VarDefs VarDef FuncDef Block BlockItem BlockItems Stmt Exp LVal PrimaryExp IntConst UnaryExp MulExp AddExp
%type <op> UnaryOp

%type <node> Cond LOrExp LAndExp EqExp RelExp dim_list InitVal InitValList FuncFParam FuncRParams dim_exist

%type <params> FuncFParams

%%

// 由于我们在后续代码中所有指针都是 std::shared_ptr
// 而在 union 中没法直接定义 std::shared_ptr
// 所以我们在这里需要将普通的指针转换成 std::shared_ptr
AstRoot : CompUnit { root = NodePtr($1); }
    ;


// 同样的，由于 union 中的类型不能是 std::shared_ptr
// 而 CompUnit 初始化时需要传入一个 FuncDefPtr (std::shared_ptr<FuncDef>)
// 所以我们需要通过 static_cast 来转换类型
// 在用 std::shared_ptr 包装一下
// 才能传入 CompUnit 的构造函数
  
CompUnit : FuncDef { $$ = new CompUnit(AST::NodePtr(static_cast<AST::FuncDef*>($1))); }
        | CompUnit FuncDef { 
            static_cast<CompUnit*>($1)->add_unit(AST::NodePtr(static_cast<AST::FuncDef*>($2))); 
            $$ = $1; 
        }
        | Decl { 
            $$ = new CompUnit(AST::NodePtr(static_cast<AST::VarDecl*>($1))); 
        }
        | CompUnit Decl { 
            static_cast<CompUnit*>($1)->add_unit(AST::NodePtr(static_cast<AST::VarDecl*>($2))); 
            $$ = $1; 
        }
        ;


Decl : VarDecl { 
    $$ = $1; 
    }
    ;

// 同样的，由于 union 中的类型不能是 std::shared_ptr
// 只是普通的指针，所以我们需要通过 static_cast 来转换类型
// 才能访问到对应的成员和函数
VarDecl : "int" VarDefs ";" { 
    static_cast<VarDecl *>($2)->btype = BasicType::Int; 
    $$ = $2; 
    }
    ;

VarDefs : VarDef { $$ = new VarDecl(VarDefPtr(static_cast<VarDef*>($1))); }
    | VarDefs "," VarDef { static_cast<VarDecl*>($1)->add_def(VarDefPtr(static_cast<VarDef*>($3))); }
    ;

VarDef : IDENT ASSIGN InitVal { 
          $$ = new VarDef($1);
          static_cast<VarDef*>($$)->add_d(NodePtr((NodePtr)($3))); 
      }
      | IDENT {
        $$ = new VarDef($1);
      }
    ;


/*数组处理 --- VarDef 支持数组声明和带初始化 */

VarDef : IDENT dim_list   { 
            $$ = new VarDef($1);
            static_cast<VarDef*>($$)->add_d(NodePtr($2));
        }
       | IDENT dim_list ASSIGN InitVal { 
        $$ = new VarDef($1);
        static_cast<VarDef*>($$)->add_d(NodePtr($2));
        static_cast<VarDef*>($$)->add_d(NodePtr($4));
        }
       ;




LVal : IDENT dim_list   { 
            $$ = new LVal($1);
            static_cast<LVal*>($$)->add_vals((NodePtr)($2));
        }

/* h. InitVal: 数组初始化 */
InitVal : LBRACE RBRACE { $$ = new ArrayInit(); }
        | LBRACE InitValList RBRACE { $$ = $2; }
        | Exp { $$ = $1; }
        ;

InitValList : InitVal { $$ = new ArrayInit(NodePtr($1)); }
            | InitValList COMMA InitVal { 
                  static_cast<ArrayInit*>($1)->add_init(NodePtr($3)); 
                  $$ = $1; 
              }
            ;

Block : "{" "}" { $$ = new Block(); }
    | "{" BlockItems "}" { $$ = $2; }
    ;

BlockItems : BlockItem { $$ = new Block(NodePtr($1)); }
    | BlockItems BlockItem { static_cast<Block*>($1)->add_stmt(NodePtr($2)); }
    ;

BlockItem : Stmt { $$ = $1; }
    | Decl { $$ = $1; }
    ;


LVal : IDENT { $$ = new LVal($1); }
    ;



/*关于算术优先级的表达式*/

// 单元运算
UnaryExp : PrimaryExp { $$ = $1; }
    | IDENT "(" ")" { $$ = new FuncCall($1); }
    | IDENT "(" FuncRParams ")" { static_cast<FuncCall*>($3)->name = $1; $$ = $3; }
    | UnaryOp UnaryExp { $$ = new UnaryExp($1, NodePtr($2)); }
    ;

FuncRParams : Exp { $$ = new FuncCall(NodePtr($1)); }
    | FuncRParams "," Exp { static_cast<FuncCall*>($1)->add_arg(NodePtr($3)); }
    ;

UnaryOp : ADD { $$ = BinaryOp::Add; }
    | SUB { $$ = BinaryOp::Sub; }
    | NOT { $$ = BinaryOp::Not; }
    ;


/* 1. 乘、除、模运算：最高优先级 */
MulExp:
      UnaryExp
    | MulExp MUL UnaryExp { $$ = new BinaryExp(BinaryOp::Mul, NodePtr($1), NodePtr($3)); }
    | MulExp DIV UnaryExp { $$ = new BinaryExp(BinaryOp::Div, NodePtr($1), NodePtr($3)); }
    | MulExp MOD UnaryExp { $$ = new BinaryExp(BinaryOp::Mod, NodePtr($1), NodePtr($3)); }
    ;

/* 2. 加、减运算 */
AddExp:
      MulExp
    | AddExp ADD MulExp { $$ = new BinaryExp(BinaryOp::Add, NodePtr($1), NodePtr($3)); }
    | AddExp SUB MulExp { $$ = new BinaryExp(BinaryOp::Sub, NodePtr($1), NodePtr($3)); }
    ;

/* 3. 关系运算：LT, GT, LE, GE */
RelExp:
      AddExp
    | RelExp LT AddExp { $$ = new BinaryExp(BinaryOp::Lt, NodePtr($1), NodePtr($3)); }
    | RelExp GT AddExp { $$ = new BinaryExp(BinaryOp::Gt, NodePtr($1), NodePtr($3)); }
    | RelExp LE AddExp { $$ = new BinaryExp(BinaryOp::Le, NodePtr($1), NodePtr($3)); }
    | RelExp GE AddExp { $$ = new BinaryExp(BinaryOp::Ge, NodePtr($1), NodePtr($3)); }
    ;

/* 4. 相等运算：EQ, NE */
EqExp:
      RelExp
    | EqExp EQ RelExp { $$ = new BinaryExp(BinaryOp::Eq, NodePtr($1), NodePtr($3)); }
    | EqExp NE RelExp { $$ = new BinaryExp(BinaryOp::Ne, NodePtr($1), NodePtr($3)); }
    ;

/* 5. 逻辑与运算 */
LAndExp:
      EqExp
    | LAndExp AND EqExp { $$ = new BinaryExp(BinaryOp::And, NodePtr($1), NodePtr($3)); }
    ;

/* 6. 逻辑或运算：最低优先级 */
LOrExp:
      LAndExp
    | LOrExp OR LAndExp { $$ = new BinaryExp(BinaryOp::Or, NodePtr($1), NodePtr($3)); }
    ;

/* 整个表达式入口 */
Exp:
      LOrExp { $$ = $1; }
    ;

PrimaryExp : 
        LPAREN Exp RPAREN { $$ = $2; }
    | LVal { $$ = $1; }
    | IntConst { $$ = $1; }
    ;

IntConst : INTCONST { $$ = new IntConst($1); }
    ;


/*关于函数的表达式*/

FuncDef : VOID IDENT LPAREN RPAREN Block { 
            $$ = new FuncDef(BasicType::Void, $2, std::vector<AST::ParamPtr>(), BlockPtr(static_cast<Block*>($5))); 
        }
        | INT IDENT LPAREN RPAREN Block { 
            $$ = new FuncDef(BasicType::Int, $2, std::vector<AST::ParamPtr>(), BlockPtr(static_cast<Block*>($5))); 
        }
        | INT IDENT LPAREN FuncFParams RPAREN Block { 
            $$ = new FuncDef(BasicType::Int, $2, *$4, BlockPtr(static_cast<Block*>($6))); 
        }
        | VOID IDENT LPAREN FuncFParams RPAREN Block { 
            $$ = new FuncDef(BasicType::Void, $2, *$4, BlockPtr(static_cast<Block*>($6))); 
        }
        ;

/* 函数形参列表 */
FuncFParams : FuncFParam { 
                $$ = new std::vector<ParamPtr>(); 
                $$ ->push_back(ParamPtr(static_cast<Param*>($1))); 
            }
           | FuncFParams COMMA FuncFParam { 
                 static_cast<std::vector<ParamPtr>*>($1)->push_back(ParamPtr(static_cast<Param*>($3))); 
                 $$ = $1; 
             }
           ;


/* 单个形参 */
FuncFParam : INT IDENT { $$ = new Param(BasicType::Int, $2); }
           | INT IDENT dim_list { 
            $$ = new Param(BasicType::Pointer, $2);
            static_cast<Param*>($$)->add_param((NodePtr)($3));
            }
           //| BType IDENT LBRACKET RBRACKET {
           // $$ = new Param($1, $2);
           // Dim* p = new Dim(std::make_shared<IntConst>(-1));
           // static_cast<Param*>($$)->add_param(NodePtr(p));
           //}
           ;
           

dim_list : LBRACKET IntConst RBRACKET {
    $$ = new Dim((NodePtr)$2);
}
|
LBRACKET LVal RBRACKET {
    $$ = new Dim((NodePtr)$2);
}
| dim_list LBRACKET IntConst RBRACKET {
    static_cast<Dim*>($1)->add_dims((NodePtr)$3);
    $$ = $1;
 }
| dim_list LBRACKET LVal RBRACKET {
    static_cast<Dim*>($1)->add_dims((NodePtr)$3);
    $$ = $1;
}
| LBRACKET RBRACKET dim_exist {
    $$ = $3;
}
| LBRACKET RBRACKET {
     $$ = new Dim(std::make_shared<IntConst>(-1));
}
| LBRACKET Exp RBRACKET {
    $$ = new Dim(NodePtr($2));
}
| dim_list LBRACKET Exp RBRACKET {
    static_cast<Dim*>($1)->add_dims(NodePtr($3));
    $$ = $1;
}
;



dim_exist : LBRACKET IntConst RBRACKET {
    $$ = new Dim(std::make_shared<IntConst>(-1));
    static_cast<Dim*>($$)->add_dims((NodePtr)$2);
}  | dim_exist LBRACKET IntConst RBRACKET {
    static_cast<Dim*>($1)->add_dims((NodePtr)$3);
    $$ = $1;
}
;




/* 4. if 语句: 支持带/不带 else 分支 */
Stmt : IF LPAREN Cond RPAREN Stmt { $$ = new IfStmt(NodePtr($3), NodePtr($5)); }
     | IF LPAREN Cond RPAREN Stmt ELSE Stmt { $$ = new IfStmt(NodePtr($3), NodePtr($5), NodePtr($7)); }
     ;

/* 5. Cond 作为逻辑表达式入口 */
Cond : LOrExp { $$ = $1; }
     ;


/* e. 语句块处理 */
/* 1. 空语句 */
Stmt : SEMICOLON { $$ = new EmptyStmt(); }
     ;

/* 2. 单独的语句块 */
Stmt : Block { $$ = $1; }
     ;

/* 3. 无表达式 return */
Stmt : RETURN SEMICOLON { $$ = new ReturnStmt(); }
     ;

/* f. While 语句 */
Stmt : WHILE LPAREN Cond RPAREN Stmt { $$ = new WhileStmt(NodePtr($3), NodePtr($5)); }
     ;


Stmt : LVal "=" Exp ";" { $$ = new AssignStmt(LValPtr(static_cast<LVal*>($1)), NodePtr($3)); }
    | Exp ";" { $$ = $1; }
    | "return" Exp ";" { $$ = new ReturnStmt(NodePtr($2)); }
    ;





%%

void yyerror(const char *s) {
    printf("error: %s\n", s);
}