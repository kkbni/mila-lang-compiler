#ifndef PJPPROJECT_PARSER_HPP
#define PJPPROJECT_PARSER_HPP

#include <map>
#include <llvm/ADT/APFloat.h>
#include <llvm/ADT/STLExtras.h>
#include <llvm/IR/BasicBlock.h>
#include <llvm/IR/Constants.h>
#include <llvm/IR/DerivedTypes.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/LegacyPassManager.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/Type.h>
#include <llvm/IR/Verifier.h>

#include "Lexer.hpp"
#include "AST.hpp"

class Parser {
public:
    Parser();
    ~Parser() = default;

    bool Parse();                    // parse
    const llvm::Module& Generate();  // generate

private:
    int getNextToken();

    Lexer m_Lexer;                   // lexer is used to read tokens
    int CurTok;                      // to keep the current token

    llvm::LLVMContext MilaContext;   // llvm context
    llvm::IRBuilder<> MilaBuilder;   // llvm builder
    llvm::Module MilaModule;         // llvm module

    std::unique_ptr<ProgramNode> m_rootAST; // AST

    static std::nullptr_t LogError(const char *str);

    std::unique_ptr<ProgramNode> Parse_PROG();
    std::string Parse_PROG_NAME();

    bool Parse_DECLS(
        std::vector<std::unique_ptr<StmtVarDecl>> & globalVars,
        std::vector<std::unique_ptr<StmtConstDecl>> & consts
        );

    bool Parse_CONST_DEF_BLOCK(std::vector<std::unique_ptr<StmtConstDecl>> & consts);
    std::unique_ptr<StmtConstDecl> Parse_CONST_DEF();

    bool Parse_VAR_DEC_BLOCK(std::vector<std::unique_ptr<StmtVarDecl>> & globalVars);
    bool Parse_VAR_DEC(std::vector<std::unique_ptr<StmtVarDecl>> & decls);
    bool Parse_LIST(std::vector<std::string> & list);

    std::unique_ptr<StmtBlock> Parse_STMT_BLOCK();
    bool Parse_STMT_SEQ(std::vector<std::unique_ptr<Stmt>> & stmts);
    std::unique_ptr<Stmt> Parse_STMT();

    std::unique_ptr<StmtAssign> Parse_STMT_ASSIGN();
    std::unique_ptr<StmtReadLn> Parse_STMT_READLN();
    std::unique_ptr<StmtWriteLn> Parse_STMT_WRITELN();
    std::unique_ptr<StmtIf> Parse_STMT_COND();
    std::unique_ptr<StmtWhile> Parse_STMT_WHILE();
    std::unique_ptr<StmtFor> Parse_STMT_FOR();

    std::unique_ptr<Expr> Parse_EXPR();
    std::unique_ptr<Expr> Parse_EXPR_SIMPLE();
    std::unique_ptr<Expr> Parse_TERM();
    std::unique_ptr<Expr> Parse_FACT();
};

#endif //PJPPROJECT_PARSER_HPP
