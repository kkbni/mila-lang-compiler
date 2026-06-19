#include "AST.hpp"

#include <utility>

// EXPRESSIONS:
ExprNum::ExprNum(int val) : m_val(val) {}

ExprVar::ExprVar(std::string varName) : m_varName(std::move(varName)) {}

ExprBinOp::ExprBinOp(
    int op,
    std::unique_ptr<Expr> lhs,
    std::unique_ptr<Expr> rhs ) :
    m_op(op),
    m_lhs(std::move(lhs)),
    m_rhs(std::move(rhs)) {}

// STATEMENTS:
StmtVarDecl::StmtVarDecl(
    std::string varName,
    varType type ) :
    m_varName(std::move(varName)), m_type(type) {}

StmtConstDecl::StmtConstDecl(std::string varName, int val) :
    m_varName(std::move(varName)), m_val(val) {}

StmtAssign::StmtAssign(
    std::string varName,
    std::unique_ptr<Expr> expr) :
    m_varName(std::move(varName)), m_expr(std::move(expr)) {}

StmtBlock::StmtBlock(std::vector<std::unique_ptr<Stmt>> stmts) :
    m_stmts(std::move(stmts)) {}

StmtIf::StmtIf(
    std::unique_ptr<Expr> cond,
    std::unique_ptr<StmtBlock> then,
    std::unique_ptr<StmtBlock> else_ ) :
    m_cond(std::move(cond)),
    m_then(std::move(then)),
    m_else_(std::move(else_)) {}

StmtFor::StmtFor(bool reg,
                std::string varName,
                std::unique_ptr<Expr> beg,
                std::unique_ptr<Expr> end,
                std::unique_ptr<StmtBlock> body) :
    m_reg(reg),
    m_varName(std::move(varName)),
    m_beg(std::move(beg)),
    m_end(std::move(end)),
    m_body(std::move(body)) {}

StmtWhile::StmtWhile(std::unique_ptr<Expr> cond,
                    std::unique_ptr<StmtBlock> body) :
    m_cond(std::move(cond)), m_body(std::move(body)) {}

StmtReadLn::StmtReadLn(std::string varName) : m_varName(std::move(varName)) {}

StmtWriteLn::StmtWriteLn(std::unique_ptr<Expr> expr) : m_expr(std::move(expr)) {}

// PROGRAM NODE:
ProgramNode::ProgramNode(std::string progName,
                         std::vector<std::unique_ptr<StmtVarDecl>> globalVars,
                         std::vector<std::unique_ptr<StmtConstDecl>> consts,
                         std::unique_ptr<StmtBlock> main) :
    m_progName(std::move(progName)),
    m_globalVars(std::move(globalVars)),
    m_consts(std::move(consts)),
    m_main(std::move(main)) {}