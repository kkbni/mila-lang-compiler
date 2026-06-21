#ifndef AST_HPP
#define AST_HPP

#include <map>
#include <memory>
#include <string>
#include <vector>

#include <llvm/IR/Value.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/LLVMContext.h>

struct codegenContext
{
    llvm::LLVMContext & context;
    llvm::IRBuilder< > & builder;
    llvm::Module & module;

    std::map<std::string, llvm::Value*> & symbolTable;

    // support for break and continue
    std::vector<llvm::BasicBlock*> condBlocks;
    std::vector<llvm::BasicBlock*> afterBlocks;
};

enum varType {
    Integer,
    Boolean,
    Real
};

class ASTNode { // base Node -> expr | stmt
public:
    virtual ~ASTNode() = default;
    virtual llvm::Value* codegen( codegenContext & ctx ) = 0;
};

class Expr : public ASTNode { // expression
public:
    ~Expr() override = default;
};

class Stmt : public ASTNode { // statement
public:
    ~Stmt() override = default;
};

// EXPRESSIONS:
class ExprNum : public Expr {
    int m_val;
public:
    explicit ExprNum(int val);
    llvm::Value* codegen( codegenContext & ctx ) override;
};

class ExprReal : public Expr {
    double m_val;
public:
    explicit ExprReal(double val);
    llvm::Value* codegen( codegenContext & ctx ) override;
};

class ExprVar : public Expr {
    std::string m_varName;
public:
    explicit ExprVar(std::string varName);
    llvm::Value* codegen( codegenContext & ctx ) override;
};

class ExprBinOp : public Expr {
    int m_op;
    std::unique_ptr<Expr> m_lhs, m_rhs;
public:
    ExprBinOp(int op, std::unique_ptr<Expr> lhs, std::unique_ptr<Expr> rhs);
    llvm::Value* codegen( codegenContext & ctx ) override;
};

// STATEMENTS:
class StmtBreak : public Stmt {
public:
    llvm::Value* codegen( codegenContext & ctx ) override;
};

class StmtContinue : public Stmt {
public:
    llvm::Value* codegen( codegenContext & ctx ) override;
};

class StmtVarDecl : public Stmt {
    std::string m_varName;
    varType m_type;
public:
    StmtVarDecl(std::string varName, varType type);
    llvm::Value* codegen( codegenContext & ctx ) override;
};

class StmtConstDecl : public Stmt {
    std::string m_varName;
    int m_val;
public:
    StmtConstDecl(std::string varName, int val);
    llvm::Value* codegen( codegenContext & ctx ) override;
};

class StmtAssign : public Stmt {
    std::string m_varName;
    std::unique_ptr<Expr> m_expr;
public:
    StmtAssign(std::string varName, std::unique_ptr<Expr> expr);
    llvm::Value* codegen( codegenContext & ctx ) override;
};

class StmtBlock : public Stmt {
    std::vector<std::unique_ptr<Stmt>> m_stmts;
public:
    explicit StmtBlock(std::vector<std::unique_ptr<Stmt>> stmts);
    llvm::Value* codegen( codegenContext & ctx ) override;
};

class StmtIf : public Stmt {
    std::unique_ptr<Expr> m_cond;
    std::unique_ptr<Stmt> m_then;
    std::unique_ptr<Stmt> m_else_;  // can be null
public:
    StmtIf( std::unique_ptr<Expr> cond,
            std::unique_ptr<Stmt> then,
            std::unique_ptr<Stmt> else_ );
    llvm::Value* codegen( codegenContext & ctx ) override;
};

class StmtFor : public Stmt {
    bool m_reg; // regular ( with keyword: to )
    std::string m_varName;
    std::unique_ptr<Expr> m_beg, m_end;
    std::unique_ptr<Stmt> m_body;
public:
    StmtFor(bool reg,
            std::string varName,
            std::unique_ptr<Expr> beg,
            std::unique_ptr<Expr> end,
            std::unique_ptr<Stmt> body);
    llvm::Value* codegen( codegenContext & ctx ) override;
};

class StmtWhile : public Stmt {
    std::unique_ptr<Expr> m_cond;
    std::unique_ptr<Stmt> m_body;
public:
    StmtWhile(std::unique_ptr<Expr> cond, std::unique_ptr<Stmt> body);
    llvm::Value* codegen( codegenContext & ctx ) override;
};

class StmtReadLn : public Stmt {
    std::string m_varName;
public:
    explicit StmtReadLn(std::string varName);
    llvm::Value* codegen( codegenContext & ctx ) override;
};

class StmtWriteLn : public Stmt {
    std::unique_ptr<Expr> m_expr;
public:
    explicit StmtWriteLn(std::unique_ptr<Expr> expr);
    llvm::Value* codegen( codegenContext & ctx ) override;
};

// PROGRAM NODE:
class ProgramNode : public ASTNode {
    std::string m_progName;
    std::vector<std::unique_ptr<StmtVarDecl>> m_globalVars;
    std::vector<std::unique_ptr<StmtConstDecl>> m_consts;
    std::unique_ptr<Stmt> m_main;
public:
    ProgramNode(std::string progName,
                std::vector<std::unique_ptr<StmtVarDecl>> globalVars,
                std::vector<std::unique_ptr<StmtConstDecl>> consts,
                std::unique_ptr<Stmt> main);
    llvm::Value* codegen( codegenContext & ctx ) override;
};

#endif //AST_HPP
