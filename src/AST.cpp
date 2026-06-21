#include "AST.hpp"

#include <utility>

#include "Lexer.hpp"

// EXPRESSIONS:
ExprNum::ExprNum(int val) : m_val(val) {}

llvm::Value * ExprNum::codegen(codegenContext &ctx) {
    return llvm::ConstantInt::get(ctx.context, llvm::APInt(32, m_val, true));
}

ExprReal::ExprReal(double val) : m_val(val) {}

llvm::Value * ExprReal::codegen(codegenContext &ctx)
{
    return llvm::ConstantFP::get(ctx.context, llvm::APFloat(m_val));
}

ExprVar::ExprVar(std::string varName) : m_varName(std::move(varName)) {}

llvm::Value * ExprVar::codegen(codegenContext &ctx)
{
    llvm::AllocaInst* addr = (llvm::AllocaInst*) ctx.symbolTable[ m_varName ];
    if( !addr ) {
        fprintf(stderr, "Unknown variable: %s\n", m_varName.c_str());
        return nullptr;
    }
    llvm::Type* varType = addr->getAllocatedType();
    return ctx.builder.CreateLoad(varType, addr, m_varName);
}

ExprBinOp::ExprBinOp(
    int op,
    std::unique_ptr<Expr> lhs,
    std::unique_ptr<Expr> rhs ) :
    m_op(op),
    m_lhs(std::move(lhs)),
    m_rhs(std::move(rhs)) {}

llvm::Value * ExprBinOp::codegen(codegenContext &ctx)
{
    llvm::Value* LHS = m_lhs->codegen(ctx);
    llvm::Value* RHS = m_rhs->codegen(ctx);
    if( !LHS || !RHS )
        return nullptr;

    // float math
    if( LHS->getType()->isDoubleTy() || RHS->getType()->isDoubleTy() ) {
        if( LHS->getType()->isIntegerTy(32) )
            LHS = ctx.builder.CreateSIToFP(LHS, llvm::Type::getDoubleTy(ctx.context), "cast");
        if( RHS->getType()->isIntegerTy(32) )
            RHS = ctx.builder.CreateSIToFP(RHS, llvm::Type::getDoubleTy(ctx.context), "cast");
        if( LHS->getType()->isIntegerTy(1) )
            LHS = ctx.builder.CreateUIToFP(LHS, llvm::Type::getDoubleTy(ctx.context), "cast");
        if( RHS->getType()->isIntegerTy(1) )
            RHS = ctx.builder.CreateUIToFP(RHS, llvm::Type::getDoubleTy(ctx.context), "cast");

        switch ( m_op ) {
            case '+': return ctx.builder.CreateFAdd(LHS, RHS, "fadd");
            case '-': return ctx.builder.CreateFSub(LHS, RHS, "fsub");
            case '*': return ctx.builder.CreateFMul(LHS, RHS, "fmul");
            case tok_div: return ctx.builder.CreateFDiv(LHS, RHS, "fdiv");
            case '=': return ctx.builder.CreateFCmpOEQ(LHS, RHS, "feq");
            case '<': return ctx.builder.CreateFCmpOLT(LHS, RHS, "flt");
            case '>': return ctx.builder.CreateFCmpOGT(LHS, RHS, "fgt");
            case tok_notequal: return ctx.builder.CreateFCmpONE(LHS, RHS, "fneq");
            case tok_lessequal: return ctx.builder.CreateFCmpOLE(LHS, RHS, "fle");
            case tok_greaterequal: return ctx.builder.CreateFCmpOGE(LHS, RHS, "fge");
            default:
                fprintf(stderr, "Invalid operator\n");
                return nullptr;
        }
    }
    if( m_op == tok_and ||
        m_op == tok_or ||
        m_op == tok_xor )
        {
        // boolean math
        if( !LHS->getType()->isIntegerTy(1) )
            LHS = ctx.builder.CreateIntCast(LHS, llvm::Type::getInt1Ty(ctx.context), false, "cast");
        if( !RHS->getType()->isIntegerTy(1) )
            RHS = ctx.builder.CreateIntCast(RHS, llvm::Type::getInt1Ty(ctx.context), false, "cast");

        switch ( m_op ) {
            case tok_and: return ctx.builder.CreateAnd(LHS, RHS, "and");
            case tok_or:  return ctx.builder.CreateOr(LHS, RHS, "or");
            case tok_xor:     return ctx.builder.CreateXor(LHS, RHS, "xor");
            default:
        }
    }

    switch ( m_op ) {
        case '+': return ctx.builder.CreateAdd(LHS, RHS, "add");
        case '-': return ctx.builder.CreateSub(LHS, RHS, "sub");
        case '*': return ctx.builder.CreateMul(LHS, RHS, "mul");
        case tok_div: return ctx.builder.CreateSDiv(LHS, RHS, "div");
        case tok_mod: return ctx.builder.CreateSRem(LHS, RHS, "mod");

        case '=':
        case '<':
        case '>':
        case tok_notequal:
        case tok_lessequal:
        case tok_greaterequal: {
            if (LHS->getType() != RHS->getType()) {
                if (LHS->getType()->isIntegerTy(1))
                    LHS = ctx.builder.CreateZExt(LHS, RHS->getType(), "cast");
                else if (RHS->getType()->isIntegerTy(1))
                    RHS = ctx.builder.CreateZExt(RHS, LHS->getType(), "cast");
            }
            switch ( m_op ) {
                case '=': return ctx.builder.CreateICmpEQ(LHS, RHS, "eq");
                case '<': return ctx.builder.CreateICmpSLT(LHS, RHS, "slt");
                case '>': return ctx.builder.CreateICmpSGT(LHS, RHS, "sgt");
                case tok_notequal: return ctx.builder.CreateICmpNE(LHS, RHS, "neq");
                case tok_lessequal: return ctx.builder.CreateICmpSLE(LHS, RHS, "sle");
                case tok_greaterequal: return ctx.builder.CreateICmpSGE(LHS, RHS, "sge");
            }
        }
        default:
            fprintf(stderr, "Invalid operator\n");
    }
    return nullptr;
}

llvm::Value * StmtBreak::codegen(codegenContext &ctx)
{
    if( ctx.condBlocks.empty() ) {
        fprintf(stderr, "'break' not in a loop\n");
        return nullptr;
    }
    ctx.builder.CreateBr(ctx.afterBlocks.back());
    return llvm::Constant::getNullValue(llvm::Type::getInt32Ty(ctx.context));
}

llvm::Value * StmtContinue::codegen(codegenContext &ctx)
{
    if( ctx.condBlocks.empty() ) {
        fprintf(stderr, "'continue' not in a loop\n");
        return nullptr;
    }
    ctx.builder.CreateBr(ctx.condBlocks.back());
    return llvm::Constant::getNullValue(llvm::Type::getInt32Ty(ctx.context));
}

// STATEMENTS:
StmtVarDecl::StmtVarDecl(
    std::string varName,
    varType type ) :
    m_varName(std::move(varName)), m_type(type) {}

llvm::Value * StmtVarDecl::codegen(codegenContext &ctx)
{
    llvm::AllocaInst* addr;

    switch ( m_type ) {
        case Integer:
            addr = ctx.builder.CreateAlloca(llvm::Type::getInt32Ty(ctx.context), nullptr, m_varName);
            break;
        case Boolean:
            addr = ctx.builder.CreateAlloca(llvm::Type::getInt1Ty(ctx.context), nullptr, m_varName);
            break;
        case Real:
            addr = ctx.builder.CreateAlloca(llvm::Type::getDoubleTy(ctx.context), nullptr, m_varName);
            break;
        default:
            fprintf(stderr, "Unknown type\n");
            return nullptr;
    }
    ctx.symbolTable[ m_varName ] = addr;
    return addr;
}

StmtConstDecl::StmtConstDecl(std::string varName, int val) :
    m_varName(std::move(varName)), m_val(val) {}

llvm::Value * StmtConstDecl::codegen(codegenContext &ctx) {
    llvm::AllocaInst* addr = ctx.builder.CreateAlloca(llvm::Type::getInt32Ty(ctx.context), nullptr, m_varName);

    llvm::Value* val = llvm::ConstantInt::get(ctx.context, llvm::APInt(32, m_val, true));
    ctx.builder.CreateStore(val, addr);

    ctx.symbolTable[ m_varName ] = addr;
    return addr;
}

StmtAssign::StmtAssign(
    std::string varName,
    std::unique_ptr<Expr> expr) :
    m_varName(std::move(varName)), m_expr(std::move(expr)) {}

llvm::Value * StmtAssign::codegen(codegenContext &ctx) {
    llvm::Value* val = m_expr->codegen(ctx);
    if( !val )
        return nullptr;

    llvm::Value* var = ctx.symbolTable[ m_varName ];
    if( !var ) {
        fprintf(stderr, "Unknown variable: %s\n", m_varName.c_str());
        return nullptr;
    }

    llvm::Type* varType = ((llvm::AllocaInst*)var)->getAllocatedType();
    llvm::Type* valType = val->getType();

    // cast double -> int
    if( varType->isIntegerTy(32) && valType->isDoubleTy() )
        val = ctx.builder.CreateFPToSI(val, llvm::Type::getInt32Ty(ctx.context), "cast");
    // cast int -> double
    else if( varType->isDoubleTy() && valType->isIntegerTy(32) )
        val = ctx.builder.CreateSIToFP(val, llvm::Type::getDoubleTy(ctx.context), "cast");
    // cast int -> bool
    else if( varType->isIntegerTy(1) && valType->isIntegerTy(32) )
        val = ctx.builder.CreateTrunc(val, llvm::Type::getInt1Ty(ctx.context), "cast");
    // cast bool -> int
    else if( varType->isIntegerTy(32) && valType->isIntegerTy(1) )
        val = ctx.builder.CreateZExt(val, llvm::Type::getInt32Ty(ctx.context), "cast");
    // cast bool -> double
    else if( varType->isDoubleTy() && valType->isIntegerTy(1) )
        val = ctx.builder.CreateUIToFP(val, llvm::Type::getDoubleTy(ctx.context), "cast");
    // cast double -> bool
    else if( varType->isIntegerTy(1) && valType->isDoubleTy() )
        val = ctx.builder.CreateFCmpONE(val, llvm::ConstantFP::get(ctx.context, llvm::APFloat(0.0)), "cast");

    ctx.builder.CreateStore(val, var);
    return val;
}

StmtBlock::StmtBlock(std::vector<std::unique_ptr<Stmt>> stmts) :
    m_stmts(std::move(stmts)) {}

llvm::Value * StmtBlock::codegen(codegenContext &ctx) {
    llvm::Value* returnVal =
        llvm::Constant::getNullValue(llvm::Type::getInt32Ty(ctx.context)); // in case the block is empty

    for( auto & stmt : m_stmts ) {
        returnVal = stmt->codegen(ctx);
        if( !returnVal )
            return nullptr;
    }
    return returnVal;
}

StmtIf::StmtIf(
    std::unique_ptr<Expr> cond,
    std::unique_ptr<Stmt> then,
    std::unique_ptr<Stmt> else_ ) :
    m_cond(std::move(cond)),
    m_then(std::move(then)),
    m_else_(std::move(else_)) {}

llvm::Value * StmtIf::codegen(codegenContext &ctx)
{
    llvm::Value* condRes = m_cond->codegen(ctx);
    if( !condRes )
        return nullptr;

    if( condRes->getType()->isIntegerTy(32) ) {
        condRes = ctx.builder.CreateICmpNE(
            condRes,
            llvm::ConstantInt::get(llvm::Type::getInt32Ty(ctx.context), 0),
            "cast"
        );
    }
    else if( condRes->getType()->isDoubleTy() ) {
        condRes = ctx.builder.CreateFCmpONE(
            condRes,
            llvm::ConstantFP::get(ctx.context, llvm::APFloat(0.0)),
            "cast"
        );
    }

    llvm::Function* curFun = ctx.builder.GetInsertBlock()->getParent();

    llvm::BasicBlock* thenBlock = llvm::BasicBlock::Create(ctx.context, "then", curFun);
    llvm::BasicBlock* elseBlock = llvm::BasicBlock::Create(ctx.context, "else");
    llvm::BasicBlock* afterBlock = llvm::BasicBlock::Create(ctx.context, "after");

    if( m_else_ )
        ctx.builder.CreateCondBr(condRes, thenBlock, elseBlock);
    else
        ctx.builder.CreateCondBr(condRes, thenBlock, afterBlock);

    ctx.builder.SetInsertPoint(thenBlock);
    if( !m_then->codegen(ctx) )
        return nullptr;
    ctx.builder.CreateBr(afterBlock);

    if( m_else_ ) {
        curFun->insert(curFun->end(), elseBlock);
        ctx.builder.SetInsertPoint(elseBlock);
        if( !m_else_->codegen(ctx) )
            return nullptr;
        ctx.builder.CreateBr(afterBlock);
    }

    curFun->insert(curFun->end(), afterBlock);
    ctx.builder.SetInsertPoint(afterBlock);

    return llvm::Constant::getNullValue(llvm::Type::getInt32Ty(ctx.context)); // ret dummy
}

StmtFor::StmtFor(bool reg,
                 std::string varName,
                 std::unique_ptr<Expr> beg,
                 std::unique_ptr<Expr> end,
                 std::unique_ptr<Stmt> body) :
    m_reg(reg),
    m_varName(std::move(varName)),
    m_beg(std::move(beg)),
    m_end(std::move(end)),
    m_body(std::move(body)) {}

llvm::Value * StmtFor::codegen(codegenContext &ctx) {
    llvm::Value* cntVar = ctx.symbolTable[ m_varName ];
    if( !cntVar ) {
        fprintf(stderr, "Unknown variable: %s\n", m_varName.c_str());
        return nullptr;
    }
    
    llvm::Value* begVal = m_beg->codegen(ctx);
    llvm::Value* endVal = m_end->codegen(ctx);
    if( !begVal || !endVal )
        return nullptr;
    
    ctx.builder.CreateStore(begVal, cntVar);
    
    llvm::Function* curFun = ctx.builder.GetInsertBlock()->getParent();
    llvm::BasicBlock* condBlock = llvm::BasicBlock::Create(ctx.context, "cond", curFun);
    llvm::BasicBlock* bodyBlock = llvm::BasicBlock::Create(ctx.context, "body");
    llvm::BasicBlock* afterBlock = llvm::BasicBlock::Create(ctx.context, "after");
    
    ctx.builder.CreateBr(condBlock);
    ctx.builder.SetInsertPoint(condBlock);
    llvm::Value* CurVal = ctx.builder.CreateLoad(llvm::Type::getInt32Ty(ctx.context), cntVar, m_varName);
    
    llvm::Value* condRes;
    if( m_reg ) // 'to'
        condRes = ctx.builder.CreateICmpSLE(CurVal, endVal, "cond");
    else // 'downto'
        condRes = ctx.builder.CreateICmpSGE(CurVal, endVal, "cond");

    ctx.builder.CreateCondBr(condRes, bodyBlock, afterBlock);

    curFun->insert(curFun->end(), bodyBlock);
    ctx.builder.SetInsertPoint(bodyBlock);
    if( !m_body->codegen(ctx) )
        return nullptr;

    llvm::Value* counter = ctx.builder.CreateLoad(llvm::Type::getInt32Ty(ctx.context), cntVar, m_varName);
    llvm::Value* step = llvm::ConstantInt::get(ctx.context, llvm::APInt(32, 1, true));
    
    llvm::Value* next;
    if( m_reg ) // 'to'
        next = ctx.builder.CreateAdd(counter, step, "next");
    else // 'downto'
        next = ctx.builder.CreateSub(counter, step, "next");

    ctx.builder.CreateStore(next, cntVar);
    ctx.builder.CreateBr(condBlock);

    curFun->insert(curFun->end(), afterBlock);
    ctx.builder.SetInsertPoint(afterBlock);

    return llvm::Constant::getNullValue(llvm::Type::getInt32Ty(ctx.context)); // return dummy
}

StmtWhile::StmtWhile(std::unique_ptr<Expr> cond,
                     std::unique_ptr<Stmt> body) :
    m_cond(std::move(cond)), m_body(std::move(body)) {}

llvm::Value * StmtWhile::codegen(codegenContext &ctx)
{
    llvm::Function* curFun = ctx.builder.GetInsertBlock()->getParent();
    llvm::BasicBlock* condBlock = llvm::BasicBlock::Create(ctx.context, "cond", curFun);
    llvm::BasicBlock* bodyBlock = llvm::BasicBlock::Create(ctx.context, "body");
    llvm::BasicBlock* afterBlock = llvm::BasicBlock::Create(ctx.context, "after");


    ctx.builder.CreateBr(condBlock);
    ctx.builder.SetInsertPoint(condBlock);
    llvm::Value* condRes = m_cond->codegen(ctx);
    if( !condRes )
        return nullptr;

    if( condRes->getType()->isIntegerTy(32) ) {
        condRes = ctx.builder.CreateICmpNE(
            condRes,
            llvm::ConstantInt::get(llvm::Type::getInt32Ty(ctx.context), 0),
            "cast"
        );
    }
    else if( condRes->getType()->isDoubleTy() ) {
        condRes = ctx.builder.CreateFCmpONE(
            condRes,
            llvm::ConstantFP::get(ctx.context, llvm::APFloat(0.0)),
            "cast"
        );
    }
    
    ctx.builder.CreateCondBr(condRes, bodyBlock, afterBlock);
    curFun->insert(curFun->end(), bodyBlock);
    ctx.builder.SetInsertPoint(bodyBlock);

    {
        ctx.condBlocks.push_back(condBlock);
        ctx.afterBlocks.push_back(afterBlock);

        llvm::Value* bodyCode = m_body->codegen(ctx);
        if( !bodyCode )
            return nullptr;

        ctx.condBlocks.pop_back();
        ctx.afterBlocks.pop_back();
    }

    ctx.builder.CreateBr(condBlock);
    curFun->insert(curFun->end(), afterBlock);
    ctx.builder.SetInsertPoint(afterBlock);

    return llvm::Constant::getNullValue(llvm::Type::getInt32Ty(ctx.context)); // ret dummy
}

StmtReadLn::StmtReadLn(std::string varName) : m_varName(std::move(varName)) {}

llvm::Value * StmtReadLn::codegen(codegenContext &ctx)
{
    llvm::Value* var = ctx.symbolTable[ m_varName ];
    if( !var ) {
        fprintf(stderr, "Unknown variable: %s\n", m_varName.c_str());
        return nullptr;
    }

    llvm::Function* readFun;
    llvm::Type* varType = ((llvm::AllocaInst*)var)->getAllocatedType();

    if( varType->isDoubleTy() ) // real
        readFun = ctx.module.getFunction("readln_real");
    else // int / bool
        readFun = ctx.module.getFunction("readln");
    if( !readFun ) {
        fprintf(stderr, "readln function not found\n");
        return nullptr;
    }

    ctx.builder.CreateCall(readFun, {var}, "readln");

    return llvm::Constant::getNullValue(llvm::Type::getInt32Ty(ctx.context)); // ret dummy
}

StmtWriteLn::StmtWriteLn(std::unique_ptr<Expr> expr) : m_expr(std::move(expr)) {}

llvm::Value * StmtWriteLn::codegen(codegenContext &ctx)
{
    llvm::Value* exprRes = m_expr->codegen(ctx);
    if( !exprRes )
        return nullptr;

    llvm::Function* writeFun;
    if( exprRes->getType()->isDoubleTy() ) // real
        writeFun = ctx.module.getFunction("writeln_real");
    else { // int / bool
        if( exprRes->getType()->isIntegerTy(1) )
            exprRes = ctx.builder.CreateZExt(exprRes, llvm::Type::getInt32Ty(ctx.context), "cast");
        writeFun = ctx.module.getFunction("writeln");
    }
    if( !writeFun ) {
        fprintf(stderr, "writeln function not found\n");
        return nullptr;
    }
    ctx.builder.CreateCall(writeFun, {exprRes}, "writeln");

    return llvm::Constant::getNullValue(llvm::Type::getInt32Ty(ctx.context)); // ret dummy
}

// PROGRAM NODE:
ProgramNode::ProgramNode(std::string progName,
                         std::vector<std::unique_ptr<StmtVarDecl>> globalVars,
                         std::vector<std::unique_ptr<StmtConstDecl>> consts,
                         std::unique_ptr<Stmt> main) :
    m_progName(std::move(progName)),
    m_globalVars(std::move(globalVars)),
    m_consts(std::move(consts)),
    m_main(std::move(main)) {}

llvm::Value * ProgramNode::codegen(codegenContext &ctx)
{
    for(auto & constDecl : m_consts) {
        if( !constDecl->codegen(ctx) ) {
            fprintf(stderr, "Unable to gen consts\n");
            return nullptr;
        }
    }
    for(auto & varDecl : m_globalVars) {
        if( !varDecl->codegen(ctx) ) {
            fprintf(stderr, "Unable to gen vars\n");
            return nullptr;
        }
    }
    if( !m_main->codegen(ctx) ) {
        fprintf(stderr, "Unable to gen main block\n");
        return nullptr;
    }
    return llvm::Constant::getNullValue(llvm::Type::getInt32Ty(ctx.context)); // ret dummy
}
