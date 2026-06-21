#include "Parser.hpp"

Parser::Parser()
    : MilaContext()
    , MilaBuilder(MilaContext)
    , MilaModule("mila", MilaContext)
{

}

bool Parser::Parse()
{
    getNextToken();
    m_rootAST = Parse_PROG();
    return static_cast<bool>(m_rootAST);
}

const llvm::Module& Parser::Generate()
{
    // create readln function
    {
        std::vector<llvm::Type*> Ints(1, llvm::PointerType::getUnqual(MilaContext));
        llvm::FunctionType * FT = llvm::FunctionType::get(llvm::Type::getInt32Ty(MilaContext), Ints, false);
        llvm::Function * F = llvm::Function::Create(FT, llvm::Function::ExternalLinkage, "readln", MilaModule);
        for (auto & Arg : F->args())
            Arg.setName("x");
    }
    // create writeln function
    {
      std::vector<llvm::Type*> Ints(1, llvm::Type::getInt32Ty(MilaContext));
      llvm::FunctionType * FT = llvm::FunctionType::get(llvm::Type::getInt32Ty(MilaContext), Ints, false);
      llvm::Function * F = llvm::Function::Create(FT, llvm::Function::ExternalLinkage, "writeln", MilaModule);
      for (auto & Arg : F->args())
          Arg.setName("x");
    }
    // create readln_real function
    {
        std::vector<llvm::Type*> Doubles(1, llvm::PointerType::getUnqual(MilaContext));
        llvm::FunctionType * FT = llvm::FunctionType::get(llvm::Type::getInt32Ty(MilaContext), Doubles, false);
        llvm::Function * F = llvm::Function::Create(FT, llvm::Function::ExternalLinkage, "readln_real", MilaModule);
        for (auto & Arg : F->args())
            Arg.setName("x");
    }
    // create writeln_real function
    {
        std::vector<llvm::Type*> Doubles(1, llvm::Type::getDoubleTy(MilaContext));
        llvm::FunctionType * FT = llvm::FunctionType::get(llvm::Type::getInt32Ty(MilaContext), Doubles, false);
        llvm::Function * F = llvm::Function::Create(FT, llvm::Function::ExternalLinkage, "writeln_real", MilaModule);
        for (auto & Arg : F->args())
            Arg.setName("x");
    }
    // create main function
    {
        llvm::FunctionType * FT = llvm::FunctionType::get(llvm::Type::getInt32Ty(MilaContext), false);
        llvm::Function * MainFunction = llvm::Function::Create(FT, llvm::Function::ExternalLinkage, "main", MilaModule);

        // block
        llvm::BasicBlock * BB = llvm::BasicBlock::Create(MilaContext, "entry", MainFunction);
        MilaBuilder.SetInsertPoint(BB);

        // codegen
        std::map<std::string, llvm::Value*> NamedValues;
        codegenContext ctx{ MilaContext, MilaBuilder, MilaModule, NamedValues };
        if( !m_rootAST->codegen(ctx) )
            fprintf(stderr, "Couldn't gen AST\n");

      // return 0
      MilaBuilder.CreateRet(llvm::ConstantInt::get(llvm::Type::getInt32Ty(MilaContext), 0));
    }
    return this->MilaModule;
}

/**
 * @brief Simple token buffer.
 *
 * CurTok is the current token the parser is looking at
 * getNextToken reads another token from the lexer and updates curTok with ts result
 * Every function in the parser will assume that CurTok is the cureent token that needs to be parsed
 */
int Parser::getNextToken()
{
    return CurTok = m_Lexer.gettok();
}

std::nullptr_t Parser::LogError(const char *str) {
    fprintf(stderr, "Error: %s\n", str);
    return nullptr;
}

std::unique_ptr<ProgramNode> Parser::Parse_PROG() {
    std::string progName = Parse_PROG_NAME();
    if( progName.empty() )
        return nullptr;

    std::vector<std::unique_ptr<StmtVarDecl>> globalVars;
    std::vector<std::unique_ptr<StmtConstDecl>> consts;
    if( !Parse_DECLS(globalVars, consts) )
        return nullptr;

    auto main = Parse_STMT_BLOCK();
    if( !main )
        return nullptr;

    if( CurTok != '.' )
        return LogError("Expected '.' after program end");
    getNextToken(); // eat '.'

    return std::make_unique<ProgramNode>(
        progName,
        std::move(globalVars),
        std::move(consts),
        std::move(main)
        );
}

std::string Parser::Parse_PROG_NAME() {
    if( CurTok != tok_program ) {
        LogError("Expected 'program' keyword");
        return "";
    }
    getNextToken(); // eat 'program'

    if( CurTok != tok_identifier ) {
        LogError("Expected program name");
        return "";
    }
    std::string progName = m_Lexer.identifierStr();
    getNextToken(); // eat the name

    if( CurTok != ';' ) {
        LogError("Expected ';' after program name");
        return "";
    }
    getNextToken(); // eat ';'

    return progName;
}

bool Parser::Parse_DECLS(
    std::vector<std::unique_ptr<StmtVarDecl>> & globalVars,
    std::vector<std::unique_ptr<StmtConstDecl>> & consts
    ) {
    if( CurTok == tok_const ) {
        if( !Parse_CONST_DEF_BLOCK(consts) )
            return false;
    }
    if( CurTok == tok_var ) {
        if( !Parse_VAR_DEC_BLOCK(globalVars) )
            return false;
    }
    return true;
}

bool Parser::Parse_CONST_DEF_BLOCK(std::vector<std::unique_ptr<StmtConstDecl>> & consts)
{
    getNextToken(); // eat 'const'

    while( CurTok == tok_identifier ) {
        auto CONST_DEF = Parse_CONST_DEF();
        if( !CONST_DEF )
            return false;
        consts.push_back( std::move(CONST_DEF) );

        if( CurTok != ';' ) {
            LogError("Expected ';' after const definition");
            return false;
        }
        getNextToken(); // eat ';'
    }
    return true;
}

std::unique_ptr<StmtConstDecl> Parser::Parse_CONST_DEF()
{
    std::string varName = m_Lexer.identifierStr();
    getNextToken(); // eat the identifier

    if( CurTok != '=' )
        return LogError("Expected const assignment operator '='");
    getNextToken(); // eat '='

    if( CurTok != tok_number )
        return LogError("Expected a number");
    int val = m_Lexer.numVal();
    getNextToken(); // eat the num

    return std::make_unique<StmtConstDecl>( std::move(varName), val);
}

bool Parser::Parse_VAR_DEC_BLOCK(std::vector<std::unique_ptr<StmtVarDecl>> &globalVars)
{
    getNextToken(); // eat 'var'

    while( CurTok == tok_identifier ) {
        std::vector<std::unique_ptr<StmtVarDecl>> VAR_DECS;
        if( !Parse_VAR_DEC( VAR_DECS ) )
            return false;
        for(auto & decl : VAR_DECS)
            globalVars.push_back( std::move(decl) );

        if( CurTok != ';' ) {
            LogError("Expected ';' after var declaration");
            return false;
        }
        getNextToken(); // eat ';'
    }
    return true;
}

bool Parser::Parse_VAR_DEC(std::vector<std::unique_ptr<StmtVarDecl>> & decls)
{
    std::vector<std::string> LIST;
    if( !Parse_LIST( LIST ) )
        return false;

    if( CurTok != ':' ) {
        LogError("Expected ':' in var declaration");
        return false;
    }
    getNextToken(); // eat ':'

    varType type;
    switch ( CurTok ) {
        case tok_integer:
            type = Integer;
            break;
        case tok_boolean:
            type = Boolean;
            break;
        case tok_real:
            type = Real;
            break;
        default:
            LogError("Unknown type");
            return false;
    }
    getNextToken(); // eat the type

    for(auto varName : LIST)
        decls.push_back( std::make_unique<StmtVarDecl>( std::move(varName), type) );
    return true;
}

bool Parser::Parse_LIST(std::vector<std::string> & list)
{
    if( CurTok != tok_identifier ) {
        LogError("Expected an identifier");
        return false;
    }
    std::string varName = m_Lexer.identifierStr();
    getNextToken(); // eat the identifier
    list.push_back( std::move(varName) );

    while( CurTok == ',' ) {
        getNextToken(); // eat ','

        if( CurTok != tok_identifier ) {
            LogError("Expected an identifier");
            return false;
        }
        varName = m_Lexer.identifierStr();
        getNextToken(); // eat the identifier
        list.push_back( std::move(varName) );
    }
    return true;
}

std::unique_ptr<StmtBlock> Parser::Parse_STMT_BLOCK()
{
    if( CurTok != tok_begin )
        return LogError("Expected 'begin' keyword");
    getNextToken(); // eat 'begin'

    std::vector<std::unique_ptr<Stmt>> STMTS;
    if( !Parse_STMT_SEQ( STMTS ) )
        return nullptr;

    if( CurTok != tok_end )
        return LogError("Expected 'end' keyword");
    getNextToken(); // eat 'end'

    return std::make_unique<StmtBlock>( std::move(STMTS) );
}

bool Parser::Parse_STMT_SEQ(std::vector<std::unique_ptr<Stmt>> &stmts)
{
    if( CurTok == tok_end )
        return true;

    auto STMT = Parse_STMT();
    if( !STMT )
        return false;
    stmts.push_back( std::move(STMT) );

    while( CurTok == ';' ) {
        getNextToken(); // eat ';'
        if( CurTok == tok_end )
            return true;

        STMT = Parse_STMT();
        if( !STMT )
            return false;
        stmts.push_back( std::move(STMT) );
    }
    return true;
}

std::unique_ptr<Stmt> Parser::Parse_STMT()
{
    std::unique_ptr<Stmt> STMT;
    switch ( CurTok ) {
        case tok_identifier:
            if     ( m_Lexer.identifierStr() == "readln" )
                STMT = Parse_STMT_READLN();
            else if( m_Lexer.identifierStr() == "writeln" )
                STMT = Parse_STMT_WRITELN();
            else
                STMT = Parse_STMT_ASSIGN();
            break;
        case tok_if:
            STMT = Parse_STMT_COND();
            break;
        case tok_while:
            STMT = Parse_STMT_WHILE();
            break;
        case tok_for:
            STMT = Parse_STMT_FOR();
            break;
        case tok_begin:
            STMT = Parse_STMT_BLOCK();
            break;
        case tok_break:
            getNextToken(); // eat 'break'
            STMT = std::make_unique<StmtBreak>();
            break;
        case tok_continue:
            getNextToken(); // eat 'continue'
            STMT = std::make_unique<StmtContinue>();
            break;
        default:
            return LogError("Unknown token");
    }
    return STMT;
}

std::unique_ptr<StmtAssign> Parser::Parse_STMT_ASSIGN()
{
    std::string varName = m_Lexer.identifierStr();
    getNextToken(); // eat the identifier

    if( CurTok != tok_assign )
        return LogError("Expected assignment operator ':='");
    getNextToken(); // eat ':='

    auto EXPR = Parse_EXPR();
    if( !EXPR )
        return nullptr;
    return std::make_unique<StmtAssign>( std::move(varName), std::move(EXPR) );
}

std::unique_ptr<StmtReadLn> Parser::Parse_STMT_READLN()
{
    getNextToken(); // eat 'readln'

    if( CurTok != '(' )
        return LogError("Expected '('");
    getNextToken(); // eat '('

    if( CurTok != tok_identifier )
        return LogError("Expected an identifier");
    std::string varName = m_Lexer.identifierStr();
    getNextToken(); // eat the identifier

    if( CurTok != ')' )
        return LogError("Expected ')'");
    getNextToken(); // eat ')'

    return std::make_unique<StmtReadLn>( std::move(varName) );
}

std::unique_ptr<StmtWriteLn> Parser::Parse_STMT_WRITELN()
{
    getNextToken(); // eat 'writeln'

    if( CurTok != '(' )
        return LogError("Expected '('");
    getNextToken(); // eat '('

    auto EXPR = Parse_EXPR();
    if( !EXPR )
        return nullptr;

    if( CurTok != ')' )
        return LogError("Expected ')'");
    getNextToken(); // eat ')'

    return std::make_unique<StmtWriteLn>( std::move(EXPR) );
}

std::unique_ptr<StmtIf> Parser::Parse_STMT_COND()
{
    getNextToken(); // eat 'if'

    auto COND = Parse_EXPR();
    if( !COND )
        return nullptr;

    if( CurTok != tok_then )
        return LogError("Expected 'then' keyword");
    getNextToken(); // eat 'then'

    auto THEN_STMT = Parse_STMT();
    if( !THEN_STMT )
        return nullptr;

    std::unique_ptr<Stmt> ELSE_STMT = nullptr;
    if( CurTok == tok_else ) {
        getNextToken(); // eat 'else'

        ELSE_STMT = Parse_STMT();
        if( !ELSE_STMT )
            return nullptr;
    }
    return std::make_unique<StmtIf>(
        std::move(COND),
        std::move(THEN_STMT),
        std::move(ELSE_STMT)
        );
}

std::unique_ptr<StmtWhile> Parser::Parse_STMT_WHILE()
{
    getNextToken(); // eat 'while'

    auto COND = Parse_EXPR();
    if( !COND )
        return nullptr;

    if( CurTok != tok_do )
        return LogError("Expected 'do' keyword");
    getNextToken(); // eat 'do'

    auto BODY = Parse_STMT();
    if( !BODY )
        return nullptr;

    return std::make_unique<StmtWhile>(
        std::move(COND),
        std::move(BODY)
        );
}

std::unique_ptr<StmtFor> Parser::Parse_STMT_FOR()
{
    getNextToken(); // eat 'for'

    if( CurTok != tok_identifier )
        return LogError("Expected an identifier");
    std::string varName = m_Lexer.identifierStr();
    getNextToken(); // eat the identifier

    if( CurTok != tok_assign )
        return LogError("Expected assignment op ':='");
    getNextToken(); // eat ':='

    auto BEG_EXPR = Parse_EXPR();
    if( !BEG_EXPR )
        return nullptr;

    bool isReg = true;
    std::unique_ptr<Expr> END_EXPR;
    switch ( CurTok ) {
        case tok_to:
            getNextToken(); // eat 'to'

            END_EXPR = Parse_EXPR();
            if( !END_EXPR )
                return nullptr;
            break;
        case tok_downto:
            isReg = false;
            getNextToken(); // eat 'downto'

            END_EXPR = Parse_EXPR();
            if( !END_EXPR )
                return nullptr;
            break;
        default:
            return LogError("Unknown token");
    }

    if( CurTok != tok_do )
        return LogError("Expected 'do' keyword");
    getNextToken(); // eat 'do'

    auto BODY = Parse_STMT();
    if( !BODY )
        return nullptr;

    return std::make_unique<StmtFor>(
        isReg,
        std::move(varName),
        std::move(BEG_EXPR),
        std::move(END_EXPR),
        std::move(BODY)
        );
}

std::unique_ptr<Expr> Parser::Parse_EXPR()
{
    auto LHS = Parse_EXPR_SIMPLE();
    if( !LHS )
        return nullptr;

    if( CurTok == '=' ||
        CurTok == tok_notequal ||
        CurTok == '<' ||
        CurTok == tok_lessequal ||
        CurTok == '>' ||
        CurTok == tok_greaterequal )
        {
        int op = CurTok;
        getNextToken(); // eat the op

        auto RHS = Parse_EXPR_SIMPLE();
        if( !RHS )
            return nullptr;

        return std::make_unique<ExprBinOp>(op, std::move(LHS), std::move(RHS));
    }
    return LHS;
}

std::unique_ptr<Expr> Parser::Parse_EXPR_SIMPLE()
{
    bool minus = false;

    if     ( CurTok == '+' )
        getNextToken(); // eat '+'
    else if( CurTok == '-' ) {
        minus = true;
        getNextToken(); // eat '-'
    }

    auto LHS = Parse_TERM();
    if( !LHS )
        return nullptr;
    if( minus ) {
        // -TERM := 0 - TERM
        auto ZERO = std::make_unique<ExprNum>(0);
        LHS = std::make_unique<ExprBinOp>('-', std::move(ZERO), std::move(LHS));
    }

    while( CurTok == '-'
        || CurTok == '+'
        || CurTok == tok_or
        || CurTok == tok_xor )
        {
        int op = CurTok;
        getNextToken(); // eat the op

        auto RHS = Parse_TERM();
        if( !RHS )
            return nullptr;
        LHS = std::make_unique<ExprBinOp>(op, std::move(LHS), std::move(RHS));
    }
    return LHS;
}

std::unique_ptr<Expr> Parser::Parse_TERM()
{
    auto LHS = Parse_FACT();
    if( !LHS )
        return nullptr;

    while( CurTok == '*' ||
        CurTok == tok_div ||
        CurTok == tok_mod ||
        CurTok == tok_and )
        {
        int op = CurTok;
        getNextToken(); // eat the op

        auto RHS = Parse_FACT();
        if( !RHS )
            return nullptr;

        LHS = std::make_unique<ExprBinOp>(op, std::move(LHS), std::move(RHS));
    }
    return LHS;
}

std::unique_ptr<Expr> Parser::Parse_FACT()
{
    std::unique_ptr<Expr> FACT;
    switch ( CurTok ) {
        case tok_number:
            FACT = std::make_unique<ExprNum>( m_Lexer.numVal() );
            getNextToken(); // eat the num
            break;
        case tok_real_num:
            FACT = std::make_unique<ExprReal>( m_Lexer.realVal() );
            getNextToken(); // eat the real
            break;
        case tok_identifier:
            FACT = std::make_unique<ExprVar>( m_Lexer.identifierStr() );
            getNextToken(); // eat the identifier
            break;
        case '(':
            getNextToken(); // eat '('

            FACT = Parse_EXPR();
            if( !FACT )
                return nullptr;

            if( CurTok != ')' )
                return LogError("Expected ')'");
            getNextToken(); // eat ')'
            break;
        case tok_not: {
            getNextToken(); // eat 'not'

            auto next_FACT = Parse_FACT();
            if( !next_FACT )
                return nullptr;
            // not x := 1 xor x
            auto TRUE = std::make_unique<ExprNum>(1);
            FACT = std::make_unique<ExprBinOp>(tok_xor, std::move(TRUE), std::move(next_FACT));
            break;
        }
        default:
            return LogError("Unknown token");
    }
    return FACT;
}


/* ----------- GRAMMAR -------------------
 * ( used Pascal Grammar for ref )

PROG -> PROG_NAME DECLS STMT_BLOCK .
PROG_NAME -> program Name ;

DECLS -> [ CONST_DEF_BLOCK ] [ VAR_DEC_BLOCK ]

CONST_DEF_BLOCK -> const CONST_DEF ; { CONST_DEF ; }
CONST_DEF -> VarName = Num

VAR_DEC_BLOCK -> var VAR_DEC ; { VAR_DEC ; }
VAR_DEC -> LIST : integer
LIST -> VarName { , VarName }

STMT_BLOCK -> begin STMT_SEQ end
STMT_SEQ -> STMT { ; STMT }

STMT -> [  STMT_ASSIGN
        | STMT_READLN
        | STMT_WRITELN
        | STMT_COND
        | STMT_WHILE
        | STMT_FOR
        | STMT_BLOCK ]

STMT_ASSIGN -> VarName := EXPR
STMT_READLN -> readln \( VarName \)
STMT_WRITELN -> writeln \( EXPR \)
STMT_COND -> if EXPR then STMT [ else STMT ]
STMT_WHILE -> while EXPR do STMT
STMT_FOR -> for VarName := EXPR ( to | downto ) EXPR do STMT_BLOCK

EXPR -> EXPR_SIMPLE [ REL_OP EXPR_SIMPLE ]
EXPR_SIMPLE -> [ + | - ] TERM { ADD_OP TERM }
TERM -> FACT { MUL_OP FACT }
FACT -> Num | VarName | \( EXPR \) | not FACT

ADD_OP -> + | - | or | xor
MUL_OP -> * | div | mod | and
REL_OP -> = | <> | < | <= | > | >=

 */