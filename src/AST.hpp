#ifndef AST_HPP
#define AST_HPP

#include <memory>
#include <string>
#include <vector>

enum varType {
    Integer
};

class ASTNode { // base Node -> expr | stmt
public:
    virtual ~ASTNode() = default;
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
};

class ExprVar : public Expr {
    std::string m_varName;
public:
    explicit ExprVar(std::string varName);
};

class ExprBinOp : public Expr {
    int m_op;
    std::unique_ptr<Expr> m_lhs, m_rhs;
public:
    ExprBinOp(int op, std::unique_ptr<Expr> lhs, std::unique_ptr<Expr> rhs);
};

// STATEMENTS:
class StmtVarDecl : public Stmt {
    std::string m_varName;
    varType m_type;
public:
    StmtVarDecl(std::string varName, varType type);
};

class StmtConstDecl : public Stmt {
    std::string m_varName;
    int m_val;
public:
    StmtConstDecl(std::string varName, int val);
};

class StmtAssign : public Stmt {
    std::string m_varName;
    std::unique_ptr<Expr> m_expr;
public:
    StmtAssign(std::string varName, std::unique_ptr<Expr> expr);
};

class StmtBlock : public Stmt {
    std::vector<std::unique_ptr<Stmt>> m_stmts;
public:
    explicit StmtBlock(std::vector<std::unique_ptr<Stmt>> stmts);
};

class StmtIf : public Stmt {
    std::unique_ptr<Expr> m_cond;
    std::unique_ptr<StmtBlock> m_then;
    std::unique_ptr<StmtBlock> m_else_;  // can be null
public:
    StmtIf( std::unique_ptr<Expr> cond,
            std::unique_ptr<StmtBlock> then,
            std::unique_ptr<StmtBlock> else_ );
};

class StmtFor : public Stmt {
    bool m_reg; // regular ( with keyword: to )
    std::string m_varName;
    std::unique_ptr<Expr> m_beg, m_end;
    std::unique_ptr<StmtBlock> m_body;
public:
    StmtFor(bool reg,
            std::string varName,
            std::unique_ptr<Expr> beg,
            std::unique_ptr<Expr> end,
            std::unique_ptr<StmtBlock> body);
};

class StmtWhile : public Stmt {
    std::unique_ptr<Expr> m_cond;
    std::unique_ptr<StmtBlock> m_body;
public:
    StmtWhile(std::unique_ptr<Expr> cond, std::unique_ptr<StmtBlock> body);
};

class StmtReadLn : public Stmt {
    std::string m_varName;
public:
    explicit StmtReadLn(std::string varName);
};

class StmtWriteLn : public Stmt {
    std::unique_ptr<Expr> m_expr;
public:
    explicit StmtWriteLn(std::unique_ptr<Expr> expr);
};

// PROGRAM NODE:
class ProgramNode : public ASTNode {
    std::string m_progName;
    std::vector<std::unique_ptr<StmtVarDecl>> m_globalVars;
    std::vector<std::unique_ptr<StmtConstDecl>> m_consts;
    std::unique_ptr<StmtBlock> m_main;
public:
    ProgramNode(std::string progName,
                std::vector<std::unique_ptr<StmtVarDecl>> globalVars,
                std::vector<std::unique_ptr<StmtConstDecl>> consts,
                std::unique_ptr<StmtBlock> main);
};

#endif //AST_HPP
