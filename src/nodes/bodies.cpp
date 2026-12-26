#include "compiler/node.h"

ParamNode::ParamNode(std::vector<std::string> identifier, int line)
{
    std::string typeStr;
    this->type = std::make_unique<TypeNode>();
    reference = false;
    name = identifier[identifier.size() - 1];
    if (identifier[0] == "borrow")
    {
        reference = true;
        if (identifier.size() == 3)
            typeStr = identifier[1];
        else if (identifier.size() == 5 && identifier[2] == "::")
        {
            this->type->setModuleAlias(identifier[1]);
            typeStr = identifier[3];
        }
        else
            throwSyntaxError(line, "Couldn't parse parameters.");
    }
    else
    {
        if (identifier.size() == 2)
            typeStr = identifier[0];
        else if (identifier.size() == 4 && identifier[1] == "::")
        {
            this->type->setModuleAlias(identifier[0]);
            typeStr = identifier[2];
        }
        else
            throwSyntaxError(line, "Couldn't parse parameters.");
    }

    if (name == "self")
        throwSyntaxError(line, "'self' can't be used as a parameter name.");

    if (typeStr == "char")
        typeStr = "CHARTYPE";
    else if (typeStr == "int")
        typeStr = "INTTYPE";
    else if (typeStr == "decimal")
        typeStr = "DECIMALTYPE";
    else if (typeStr == "bool")
        typeStr = "BOOLTYPE";

    this->type->setType(typeStr);
    this->line = line;
}
ParamNode::~ParamNode()
{
}
std::string ParamNode::getName() const
{
    return name;
}
TypeNode *ParamNode::getType() const
{
    return type.get();
}
std::string ParamNode::getTypeStr() const
{
    return type->getType();
}
bool ParamNode::isReference() const
{
    return reference;
}
void ParamNode::print(int depth) const
{
    std::string depthTabs = repeat_string("\t", depth);
    std::cout << depthTabs << "ParameterNode: " << getDataTypeStr(type->getType()) << " " << name << (reference ? ", Borrowing" : "") << std::endl;
}

FuncNode::FuncNode(std::string name, std::string returnType, std::vector<std::unique_ptr<ParamNode>> &parameters, std::unique_ptr<BlockNode> &body, int line, std::string accessMod)
{
    this->name = name;
    this->returnType = std::make_unique<TypeNode>(returnType);
    this->accessModifier = accessMod;
    this->parameters = std::move(parameters);
    this->body = std::move(body);
    this->line = line;

    emptyFunction = false;
    if (this->body->getNumStatements() == 0)
        emptyFunction = true;

    if (this->returnType->getType() == "char")
        returnType = "CHARTYPE";
    else if (this->returnType->getType() == "int")
        returnType = "INTTYPE";
    else if (this->returnType->getType() == "decimal")
        returnType = "DECIMALTYPE";
    else if (this->returnType->getType() == "bool")
        returnType = "BOOLTYPE";
    else if (this->returnType->getType() == "")
        returnType = "void";

    this->returnType->setType(returnType);

    if (!emptyFunction)
    {
        findReturnStmts(returnStmts);

        if (!returnStmts.empty())
        {
            for (Node *returnStmt : returnStmts)
            {
                if (ReturnStmtNode *r = dynamic_cast<ReturnStmtNode *>(returnStmt))
                {
                    r->setInFuncName(name);
                    r->setType(this->returnType.get());
                }
            }
        }
        else
        {
            if (this->returnType->getType() != "void")
                throwSemanticError(line, "Return Statement not found in function.");
        }
    }
    else
    {
        if (this->returnType->getType() != "void")
            throwSemanticError(line, "An Empty Function can't be declared with a return type.");
    }
}
FuncNode::~FuncNode()
{
}
std::string FuncNode::getName() const
{
    return name;
}
std::string FuncNode::getReturnType() const
{
    return returnType->getType();
}
std::string FuncNode::getAccessModifier() const
{
    return accessModifier;
}
void FuncNode::setReturnType(TypeNode *type)
{
    returnType->setType(type->getType());
    returnType->setModuleAlias(type->getModuleAlias());
}
std::vector<std::unique_ptr<ParamNode>> &FuncNode::getParameters()
{
    return parameters;
}
std::vector<std::unique_ptr<Node>> &FuncNode::getStatements()
{
    return body->getStatements();
}
std::vector<Node *> &FuncNode::getReturnStatements()
{
    return returnStmts;
}
void FuncNode::print(int depth) const
{
    std::string depthTabs = repeat_string("\t", depth);
    std::cout << depthTabs << "FunctionNode: " << name << std::endl;
    std::cout << depthTabs << "\tReturn Type: " << getDataTypeStr(returnType->getType()) << std::endl;
    std::cout << depthTabs << "\tParameters: " << std::endl;
    for (int i = 0; i < parameters.size(); i++)
        parameters[i]->print(depth + 2);
    if (!emptyFunction)
        body->print(depth + 1);
}
void FuncNode::addSignatureToTable(SemanticsInfo &semanticsInfo, bool includeParams)
{
    std::vector<std::string> parameterTypes;
    for (std::unique_ptr<ParamNode> &parameter : parameters)
    {
        if (parameter->isReference())
            parameterTypes.push_back("BORROW." + parameter->getTypeStr());
        else
            parameterTypes.push_back(parameter->getTypeStr());
    }

    int hasReturn = (returnStmts.size() > 0) ? true : false;
    semanticsInfo.addSymbol(semanticsInfo.getVisibleScope()[0], std::make_unique<FuncSymbol>(FuncSymbol(line, false, name, returnType->getType(), hasReturn, parameterTypes)));
    if (includeParams)
    {
        semanticsInfo.addVisibleScope();
        std::string scope = semanticsInfo.getLatestVisibleScope();
        for (std::unique_ptr<ParamNode> &parameter : parameters)
            semanticsInfo.addSymbol(scope, std::make_unique<VarSymbol>(parameter->getLine(), false, parameter->getName(), parameter->getTypeStr()));
    }
}
void FuncNode::checkSemantics(SemanticsInfo &semanticsInfo, std::string bundleName)
{
    for (int i = semanticsInfo.getVisibleScope().size() - 1; i >= 0; i--)
    {
        auto &scope = semanticsInfo.getScope(semanticsInfo.getVisibleScope()[i]);
        for (std::unique_ptr<Symbol> &symbol : scope.getSymbols())
        {
            if (symbol->getType() == "FUNC" && symbol->getName() == name)
            {
                auto *derivedSymbol = static_cast<FuncSymbol *>(symbol.get());
                if (derivedSymbol->getNumParameters() == parameters.size())
                {
                    bool sameFuncFlag = true;
                    for (int i = 0; i < parameters.size(); i++)
                    {
                        std::string parameter = (parameters[i]->isReference()) ? "BORROW." + parameters[i]->getTypeStr() : parameters[i]->getTypeStr();
                        if (parameter != derivedSymbol->getParameters()[i])
                        {
                            sameFuncFlag = false;
                            break;
                        }
                    }

                    if (sameFuncFlag)
                        throwSemanticError(line, "'" + name + "' has already been declared as a function.");
                }
            }

            if (symbol->getType() == "VAR" && symbol->getName() == name)
                throwSemanticError(line, "'" + name + "' has already been declared as a variable.");
        }
    }

    addSignatureToTable(semanticsInfo);

    if (!emptyFunction)
        body->checkSemantics(semanticsInfo, bundleName);

    for (Node *returnStmt : returnStmts)
    {
        if (ReturnStmtNode *r = dynamic_cast<ReturnStmtNode *>(returnStmt))
            r->checkSemantics(semanticsInfo, name);
    }

    semanticsInfo.removeScope();
    semanticsInfo.removeVisibleScope();
}
void FuncNode::mapToIR(std::string &ir, LLVMInfo &llvmInfo, bool global, std::string prefix, std::string bundleName)
{
    std::string callName = name;
    if (name == "main")
        callName = "__main__";

    std::string funcName = prefix + callName;
    for (int i = 0; i < parameters.size(); i++)
    {
        funcName += (parameters[i]->isReference()) ? ".BORROW." + parameters[i]->getTypeStr() : "." + parameters[i]->getTypeStr();
    }

    ir += "define " + ((!isDataType(returnType->getType()) && returnType->getType() != "void") ? "void" : mapTypeIR(returnType->getType())) + " @" + funcName + "(";
    llvmInfo.addScope();

    if (returnType->getType() != "void" && !isDataType(returnType->getType()))
        ir += (parameters.size() == 0) ? "ptr %sret" : "ptr %sret, ";

    for (int i = 0; i < parameters.size(); i++)
    {
        if (parameters[i]->isReference() && isDataType(parameters[i]->getTypeStr()))
            ir += (i == parameters.size() - 1) ? "ptr %" + std::to_string(i + 1) : "ptr %" + std::to_string(i + 1) + ", ";
        else
        {
            if (!isDataType(parameters[i]->getTypeStr()))
            {
                ir += "ptr %" + std::to_string(llvmInfo.getNextTempVar()) + ((i == parameters.size() - 1) ? "" : ", ");
                llvmInfo.addTempVar({parameters[i]->getName(), "ptr"});
            }
            else
            {
                ir += mapTypeIR(parameters[i]->getTypeStr()) + " %" + parameters[i]->getName() + ((i == parameters.size() - 1) ? "" : ", ");
            }
        }
    }

    ir += ") {\nentry:\n";
    for (int i = 0; i < parameters.size(); i++)
    {
        if (!isDataType(parameters[i]->getTypeStr()))
            continue;

        if (!parameters[i]->isReference())
        {
            ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = alloca " + mapTypeIR(parameters[i]->getTypeStr()) + ", align " + mapNumBytesIR(parameters[i]->getTypeStr()) + "\n";
            ir += "store " + mapTypeIR(parameters[i]->getTypeStr()) + " %" + parameters[i]->getName() + ", ptr %" + std::to_string(llvmInfo.getNextTempVar()) + ", align " + mapNumBytesIR(parameters[i]->getTypeStr()) + "\n";
        }

        llvmInfo.addTempVar({parameters[i]->getName(), "ptr"});
    }

    if (!emptyFunction)
    {
        for (std::unique_ptr<Node> &node : body->getStatements())
        {
            node->mapToIR(ir, llvmInfo, false, prefix, bundleName);
        }
    }

    if (returnType->getType() == "void")
        ir += "ret void\n";

    if (returnType->getType() != "void" && !body->getStatements()[body->getNumStatements() - 1]->returnValueInPath())
        throwSemanticError(line, "Code Path without a Return Value Detected.");

    if (ir[ir.size() - 2] == ':')
    {
        ir.pop_back();
        for (int i = ir.size() - 1; i >= 0; i--)
        {
            if (ir[i] != '\n')
                ir.pop_back();
            else
                break;
        }
    }

    ir += "}\n\n";

    llvmInfo.removeScope();
}
void FuncNode::findReturnStmts(std::vector<Node *> &stmts)
{
    for (int i = 0; i < body->getStatements().size(); i++)
    {
        if (auto *returnStmt = dynamic_cast<ReturnStmtNode *>(body->getStatements()[i].get()))
        {
            if (i != body->getStatements().size() - 1)
                throwSemanticError(returnStmt->getLine(), "Unreachable code detected after return statement.");
        }
    }

    for (int i = 0; i < body->getStatements().size(); i++)
    {
        body->getStatements()[i]->findReturnStmts(stmts);
    }
}

BlockNode::BlockNode(int line)
{
    this->line = line;
}
BlockNode::~BlockNode()
{
}
void BlockNode::addStatement(std::unique_ptr<Node> stmt)
{
    statements.push_back(std::move(stmt));
}
void BlockNode::clearStatments()
{
    statements.clear();
}
int BlockNode::getNumStatements() const
{
    return statements.size();
}
std::vector<std::unique_ptr<Node>> &BlockNode::getStatements()
{
    return statements;
}
bool BlockNode::returnValueInPath()
{
    return statements[statements.size() - 1]->returnValueInPath();
}
void BlockNode::print(int depth) const
{
    std::string depthTabs = repeat_string("\t", depth);
    std::cout << depthTabs << "BlockNode:" << std::endl;
    for (int i = 0; i < statements.size(); i++)
        statements[i]->print(depth + 1);
}
void BlockNode::checkSemantics(SemanticsInfo &semanticsInfo, std::string bundleName)
{
    for (std::unique_ptr<Node> &statement : statements)
        statement->checkSemantics(semanticsInfo, bundleName);
}
void BlockNode::mapToGlobalIR(std::string &ir, std::string prefix)
{
    for (std::unique_ptr<Node> &node : statements)
    {
        if (auto *assignment = dynamic_cast<AssignNode *>(node.get()))
        {
            if (!assignment->isDeclared())
                continue;

            if (assignment->getTypeStr() == "CHARTYPE")
                ir += "@" + prefix + assignment->getName() + " = global i8 0, align 1\n";
            else if (assignment->getTypeStr() == "INTTYPE")
                ir += "@" + prefix + assignment->getName() + " = global i32 0, align 4\n";
            else if (assignment->getTypeStr() == "DECIMALTYPE")
                ir += "@" + prefix + assignment->getName() + " = global double 0.0, align 8\n";
            else if (assignment->getTypeStr() == "BOOLTYPE")
                ir += "@" + prefix + assignment->getName() + " = global i1 0, align 1\n";
            else
                ir += "@" + prefix + assignment->getName() + " = global %" + assignment->getTypeStr() + " zeroinitializer, align 8\n";
        }
    }

    ir += "\n";
}
void BlockNode::mapToIR(std::string &ir, LLVMInfo &llvmInfo, bool global, std::string prefix, std::string bundleName)
{
    ir += "define i32 @" + prefix + "main() {\nentry:\n";

    for (std::unique_ptr<Node> &node : statements)
    {
        node->mapToIR(ir, llvmInfo, true, prefix, bundleName);
    }

    ir += "ret i32 0\n";
    ir += "}\n\n";
}
void BlockNode::mapImportsToIR(std::string &ir, LLVMInfo &llvmInfo, bool global, std::vector<std::string> imports)
{
    ir += "define i32 @main() {\nentry:\n";

    for (const std::string &import : imports)
        ir += "call i32 @." + import + ".main()\n";

    for (std::unique_ptr<Node> &node : statements)
    {
        node->mapToIR(ir, llvmInfo, true, "");
    }

    ir += "ret i32 0\n";
    ir += "}\n\n";
}
void BlockNode::findReturnStmts(std::vector<Node *> &stmts)
{
    for (int i = 0; i < statements.size(); i++)
    {
        if (auto *returnStmt = dynamic_cast<ReturnStmtNode *>(statements[i].get()))
        {
            if (i != statements.size() - 1)
                throwSemanticError(returnStmt->getLine(), "Unreachable code detected after return statement.");
        }
    }

    for (int i = 0; i < statements.size(); i++)
        statements[i]->findReturnStmts(stmts);
}

BundleNode::BundleNode(std::string name, std::vector<std::string> templateTypes, std::vector<std::unique_ptr<Node>> body, int line)
{
    this->name = name;
    this->body = std::move(body);
    this->line = line;

    for (const std::string &templateType : templateTypes)
    {
        std::unique_ptr<TypeNode> type = std::make_unique<TypeNode>(templateType);
        this->templateTypes.push_back(std::move(type));
    }

    for (const std::unique_ptr<Node> &node : this->body)
    {
        if (auto *variable = dynamic_cast<IdentifierNode *>(node.get()))
        {
            variables.push_back(variable);
        }
        else if (auto *function = dynamic_cast<FuncNode *>(node.get()))
        {
            functions.push_back(function);
        }
    }
}

BundleNode::~BundleNode()
{
}

void BundleNode::print(int depth) const
{
    std::string depthTabs = repeat_string("\t", depth);
    std::cout << depthTabs << "BundleNode: " << name << std::endl;

    std::cout << depthTabs << "\tTemplates: " << std::endl;
    for (const std::unique_ptr<TypeNode> &type : templateTypes)
        type->print(depth + 2);

    std::cout << depthTabs << "\tVariables: " << std::endl;
    for (IdentifierNode *node : variables)
        node->print(depth + 2);

    std::cout << depthTabs << "\tMethods: " << std::endl;
    for (FuncNode *node : functions)
        node->print(depth + 2);
}
int BundleNode::getAlignSize()
{
    int maxSize = 1;
    for (IdentifierNode *identifier : variables)
    {
        if (identifier->getTypeStr() == "INTTYPE" && maxSize < 4)
            maxSize = 4;
        if (identifier->getTypeStr() == "DECIMALTYPE" && maxSize < 8)
            maxSize = 8;
    }

    return maxSize;
}
std::string BundleNode::getName() const
{
    return name;
}
std::vector<IdentifierNode *> &BundleNode::getVariables()
{
    return variables;
}
void BundleNode::checkSemantics(SemanticsInfo &semanticsInfo, std::string bundleName)
{
    for (int i = semanticsInfo.getVisibleScope().size() - 1; i >= 0; i--)
    {
        auto &scope = semanticsInfo.getScope(semanticsInfo.getVisibleScope()[i]);
        for (const std::unique_ptr<Symbol> &symbol : scope.getSymbols())
        {
            if (symbol->getName() == "BUNDLE" && symbol->getName() == name)
                throwSemanticError(line, "'" + name + "' has already been declared as a bundle.");
        }
    }

    std::vector<std::unique_ptr<VarSymbol>> varSymbols;
    for (IdentifierNode *identifier : variables)
    {
        for (std::unique_ptr<VarSymbol> &symbol : varSymbols)
        {
            if (symbol->getName() == identifier->getName() && symbol->getType() == "VAR")
                throwSemanticError(line, "'" + identifier->getName() + "' has already been declared as a variable in bundle '" + name + "'.");
        }

        auto varSymbol = std::make_unique<VarSymbol>(identifier->getLine(), true, identifier->getName(), identifier->getTypeStr(), identifier->getAccessModifier());
        varSymbols.push_back(std::move(varSymbol));
    }

    bool foundConstructor = false;
    std::vector<std::unique_ptr<FuncSymbol>> funcSymbols;

    for (FuncNode *func : functions)
    {
        if (func->getName() == name)
            foundConstructor = true;

        for (std::unique_ptr<VarSymbol> &symbol : varSymbols)
        {
            if (symbol->getName() == func->getName() && symbol->getType() == "VAR")
                throwSemanticError(func->getLine(), "'" + func->getName() + "' has already been declared as a variable in bundle '" + name + "'.");
        }

        for (std::unique_ptr<FuncSymbol> &symbol : funcSymbols)
        {
            if (symbol->getName() == func->getName() && symbol->getType() == "FUNC")
            {
                auto *derivedSymbol = static_cast<FuncSymbol *>(symbol.get());
                if (derivedSymbol->getNumParameters() == func->getParameters().size())
                {
                    bool sameFuncFlag = true;
                    for (int i = 0; i < func->getParameters().size(); i++)
                    {
                        if (func->getParameters()[i]->getTypeStr() != derivedSymbol->getParameters()[i])
                        {
                            sameFuncFlag = false;
                            break;
                        }
                    }

                    if (sameFuncFlag)
                        throwSemanticError(func->getLine(), "'" + func->getName() + "' has already been declared as a function in bundle '" + name + "' with the same parameters.");
                }
            }
        }

        if (func->getName() == name)
        {
            if (func->getReturnType() != name && func->getReturnType() != "void")
                throwSemanticError(func->getLine(), "'" + func->getName() + "' must return a class object.");

            std::unique_ptr<TypeNode> returnTypeNode = std::make_unique<TypeNode>(name);
            func->setReturnType(returnTypeNode.get());
        }

        std::vector<std::string> parameters;
        for (int i = 0; i < func->getParameters().size(); i++)
        {
            if (func->getParameters()[i]->isReference())
                parameters.push_back("BORROW." + func->getParameters()[i]->getTypeStr());
            else
                parameters.push_back(func->getParameters()[i]->getTypeStr());
        }

        auto funcSymbol = std::make_unique<FuncSymbol>(func->getLine(), true, func->getName(), func->getReturnType(), true, parameters, func->getAccessModifier());
        funcSymbols.push_back(std::move(funcSymbol));
    }

    for (FuncNode *func : functions)
    {
        auto bundle = std::make_unique<BundleSymbol>(line, name, varSymbols, funcSymbols);
        semanticsInfo.addSymbol(semanticsInfo.getVisibleScope()[0], std::move(bundle));

        semanticsInfo.addVisibleScope();

        for (std::unique_ptr<ParamNode> &parameter : func->getParameters())
            semanticsInfo.addSymbol(semanticsInfo.getLatestVisibleScope(), std::make_unique<VarSymbol>(parameter->getLine(), false, parameter->getName(), parameter->getTypeStr()));

        for (std::unique_ptr<Node> &node : func->getStatements())
            node->checkSemantics(semanticsInfo, name);

        for (Node *returnStmt : func->getReturnStatements())
        {
            if (ReturnStmtNode *r = dynamic_cast<ReturnStmtNode *>(returnStmt))
            {
                std::unique_ptr<TypeNode> funcReturnType = std::make_unique<TypeNode>(func->getReturnType());
                r->setInFuncName(func->getName());
                r->setType(funcReturnType.get());
                r->checkSemantics(semanticsInfo, func->getName(), name);
            }
        }

        semanticsInfo.removeScope();
        semanticsInfo.removeVisibleScope();
    }

    if (!foundConstructor || functions.size() == 0)
        throwSemanticError(line, "No constructor was found in bundle '" + name + "'.");

    for (FuncNode *func : functions)
    {
    }
}
void BundleNode::mapToIR(std::string &ir, LLVMInfo &llvmInfo, bool global, std::string prefix, std::string bundleName)
{
    std::string funcName = prefix + name;
    ir += "%" + funcName + " = type {\n";
    for (int i = 0; i < variables.size(); i++)
        ir += mapTypeIR(variables[i]->getTypeStr()) + ((i == variables.size() - 1) ? "\n" : ", \n");

    ir += "}\n\n";

    ir += "define void @" + funcName + ".empty(ptr %self) {\nentry:\n";
    for (int i = 0; i < variables.size(); i++)
    {
        ir += "%" + variables[i]->getName() + "_ptr = getelementptr inbounds %" + funcName + ", ptr %self, i32 0, i32 " + std::to_string(i) + "\n";

        if (variables[i]->getTypeStr() == "INTTYPE")
            ir += "store i32 0, ptr %" + variables[i]->getName() + "_ptr, align 4\n";
        else if (variables[i]->getTypeStr() == "DECIMALTYPE")
            ir += "store double 0.0, ptr %" + variables[i]->getName() + "_ptr, align 8\n";
        else if (variables[i]->getTypeStr() == "BOOLTYPE")
            ir += "store i1 0, ptr %" + variables[i]->getName() + "_ptr, align 1\n";
        else if (variables[i]->getTypeStr() == "CHARTYPE")
            ir += "store i8 0, ptr %" + variables[i]->getName() + "_ptr, align 1\n";
        else
        {
            ir += "call void @" + variables[i]->getTypeStr() + ".empty(ptr %" + variables[i]->getName() + "_ptr)\n";
        }
    }
    ir += "ret void\n}\n\n";

    ir += "define void @" + funcName + ".copy(ptr %orig, ptr %copy) {\n";
    for (int i = 0; i < variables.size(); i++)
    {
        ir += "%" + variables[i]->getName() + "_ptr = getelementptr inbounds %" + funcName + ", ptr %orig, i32 0, i32 " + std::to_string(i) + "\n";
        ir += "%" + variables[i]->getName() + "_ptr_copy = getelementptr inbounds %" + funcName + ", ptr %copy, i32 0, i32 " + std::to_string(i) + "\n";

        if (variables[i]->getTypeStr() == "INTTYPE")
        {
            ir += "%" + variables[i]->getName() + "_val = load i32, ptr %" + variables[i]->getName() + "_ptr, align 4\n";
            ir += "store i32 %" + variables[i]->getName() + "_val, ptr %" + variables[i]->getName() + "_ptr_copy, align 4\n";
        }
        else if (variables[i]->getTypeStr() == "DECIMALTYPE")
        {
            ir += "%" + variables[i]->getName() + "_val = load double, ptr %" + variables[i]->getName() + "_ptr, align 8\n";
            ir += "store double %" + variables[i]->getName() + "_val, ptr %" + variables[i]->getName() + "_ptr_copy, align 8\n";
        }
        else if (variables[i]->getTypeStr() == "BOOLTYPE")
        {
            ir += "%" + variables[i]->getName() + "_val = load i1, ptr %" + variables[i]->getName() + "_ptr, align 1\n";
            ir += "store i1 %" + variables[i]->getName() + "_val, ptr %" + variables[i]->getName() + "_ptr_copy, align 1\n";
        }
        else if (variables[i]->getTypeStr() == "CHARTYPE")
        {
            ir += "%" + variables[i]->getName() + "_val = load i8, ptr %" + variables[i]->getName() + "_ptr, align 1\n";
            ir += "store i8 %" + variables[i]->getName() + "_val, ptr %" + variables[i]->getName() + "_ptr_copy, align 1\n";
        }
        else
        {
            ir += "call void @" + variables[i]->getTypeStr() + ".copy(ptr %" + variables[i]->getName() + "_ptr, ptr %" + variables[i]->getName() + "_ptr_copy)\n";
        }
    }
    ir += "ret void\n}\n\n";

    for (FuncNode *func : functions)
    {
        funcName = prefix + func->getName();

        llvmInfo.addScope();

        ir += "define " + (isDataType(func->getReturnType()) ? mapTypeIR(func->getReturnType()) : "void") + " @" + funcName + ((func->getName() == name) ? "" : "." + name);
        if (func->getParameters().size() > 0)
            ir += ".";
        for (int i = 0; i < func->getParameters().size(); i++)
            if (func->getParameters()[i]->isReference())
                ir += (i == func->getParameters().size() - 1) ? ("BORROW." + func->getParameters()[i]->getTypeStr()) : ("BORROW." + func->getParameters()[i]->getTypeStr() + ".");
            else
                ir += (i == func->getParameters().size() - 1) ? (func->getParameters()[i]->getTypeStr()) : (func->getParameters()[i]->getTypeStr() + ".");

        ir += "(";
        if (!isDataType(func->getReturnType()) && func->getReturnType() != "void" && func->getName() != name)
            ir += "ptr %sret, ";
        ir += (func->getParameters().size() != 0) ? "ptr %self, " : "ptr %self";

        for (int i = 0; i < func->getParameters().size(); i++)
        {
            if (func->getParameters()[i]->isReference() && isDataType(func->getParameters()[i]->getTypeStr()))
            {
                ir += "ptr %" + std::to_string(llvmInfo.getNextTempVar()) + ((i == func->getParameters().size() - 1) ? "" : ", ");
                llvmInfo.addTempVar({func->getParameters()[i]->getName(), "ptr"});
            }
            else
            {
                if (!isDataType(func->getParameters()[i]->getTypeStr()))
                {
                    ir += "ptr %" + std::to_string(llvmInfo.getNextTempVar()) + ((i == func->getParameters().size() - 1) ? "" : ", ");
                    llvmInfo.addTempVar({func->getParameters()[i]->getName(), "ptr"});
                }
                else
                    ir += mapTypeIR(func->getParameters()[i]->getTypeStr()) + " %" + func->getParameters()[i]->getName() + ((i == func->getParameters().size() - 1) ? "" : ", ");
            }
        }
        ir += ") {\nentry:\n";

        if (func->getName() == (prefix + name))
            ir += "call void @" + (prefix + name) + ".empty(ptr %self)\n";

        for (int i = 0; i < variables.size(); i++)
        {
            ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = getelementptr inbounds %" + (prefix + name) + ", ptr %self, i32 0, i32 " + std::to_string(i) + "\n";
            llvmInfo.addTempVar({variables[i]->getName(), "selfptr"});
        }

        for (int i = 0; i < func->getParameters().size(); i++)
        {
            if (!func->getParameters()[i]->isReference() && isDataType(func->getParameters()[i]->getTypeStr()))
            {
                ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = alloca " + mapTypeIR(func->getParameters()[i]->getTypeStr()) + ", align " + mapNumBytesIR(func->getParameters()[i]->getTypeStr()) + "\n";
                ir += "store " + mapTypeIR(func->getParameters()[i]->getTypeStr()) + " %" + func->getParameters()[i]->getName() + ", ptr %" + std::to_string(llvmInfo.getNextTempVar()) + ", align " + mapNumBytesIR(func->getParameters()[i]->getTypeStr()) + "\n";
                llvmInfo.addTempVar({func->getParameters()[i]->getName(), "ptr"});
            }
        }

        for (std::unique_ptr<Node> &node : func->getStatements())
        {
            node->mapToIR(ir, llvmInfo, false, prefix, name);
        }

        if ((func->getReturnStatements().size() == 0 || !dynamic_cast<ReturnStmtNode *>(func->getStatements()[func->getStatements().size() - 1].get())) && func->getName() == name)
        {
            ir += "ret void\n";
        }

        if (func->getReturnType() == "void")
            ir += "ret void\n}\n\n";
        else
            ir += "}\n\n";

        llvmInfo.removeScope();
    }
}

IfStmtNode::IfStmtNode(std::unique_ptr<Node> &condition, std::unique_ptr<BlockNode> &body, int line)
{
    this->condition = std::move(condition);
    this->body = std::move(body);
    this->line = line;
}
IfStmtNode::~IfStmtNode()
{
}
void IfStmtNode::print(int depth) const
{
    std::string depthTabs = repeat_string("\t", depth);
    std::cout << depthTabs << "IfStatementNode: \n";
    std::cout << depthTabs << "\tCondition:" << std::endl;
    condition->print(depth + 2);
    std::cout << depthTabs << "\tBody:" << std::endl;
    body->print(depth + 2);
}
void IfStmtNode::setCurrentWhile(int currentStmt)
{
    for (std::unique_ptr<Node> &stmt : body->getStatements())
    {
        if (auto *breakStmt = dynamic_cast<StopNode *>(stmt.get()))
        {
            breakStmt->setCurrentWhile(currentStmt);

            if (body->getStatements()[body->getNumStatements() - 1] != stmt)
                throwSemanticError(stmt->getLine(), "Unreachable code detected after 'break' statement.");
        }

        if (auto *skipStmt = dynamic_cast<SkipNode *>(stmt.get()))
        {
            skipStmt->setCurrentWhile(currentStmt);

            if (body->getStatements()[body->getNumStatements() - 1] != stmt)
                throwSemanticError(stmt->getLine(), "Unreachable code detected after 'skip' statement.");
        }

        if (auto *branchBlock = dynamic_cast<BranchBlockNode *>(stmt.get()))
            branchBlock->setCurrentWhile(currentStmt);
    }
}
void IfStmtNode::checkSemantics(SemanticsInfo &semanticsInfo, std::string bundleName)
{
    std::unique_ptr<TypeNode> type = std::make_unique<TypeNode>("BOOLTYPE");
    if (!condition->checkType(semanticsInfo, type.get(), bundleName))
        throwSemanticError(line, "If Statement condition doesn't evaluate to a boolean.");

    semanticsInfo.addVisibleScope();

    for (std::unique_ptr<Node> &stmtNode : body->getStatements())
        stmtNode->checkSemantics(semanticsInfo, bundleName);

    semanticsInfo.removeScope();
    semanticsInfo.removeVisibleScope();
}
bool IfStmtNode::endsWithBranchStmt()
{
    return (dynamic_cast<ReturnStmtNode *>(body->getStatements()[body->getNumStatements() - 1].get()) != nullptr) || (dynamic_cast<StopNode *>(body->getStatements()[body->getNumStatements() - 1].get()) != nullptr) || (dynamic_cast<SkipNode *>(body->getStatements()[body->getNumStatements() - 1].get()) != nullptr);
}
void IfStmtNode::mapCondition(std::string &ir, LLVMInfo &llvmInfo, bool global, std::string prefix, std::string bundleName)
{
    std::string currentCount = std::to_string(BranchBlockNode::getNumberIf());
    std::vector<std::string> loadedVars;
    std::string loadTemp = std::to_string(llvmInfo.getNextTempVar());
    ir += "%" + loadTemp + " = alloca i1, align 1" + "\n";
    llvmInfo.addTempVar({".ifcondition_" + loadTemp, "ptr"});

    std::string newType = "BOOLTYPE";
    condition->loadVariables(ir, newType, loadedVars, llvmInfo, global, prefix);
    condition->storeValue(ir, newType, ".ifcondition_" + loadTemp, "", llvmInfo, false, prefix, bundleName);
    ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = load i1" + ", ptr %" + loadTemp + ", align 1" + "\n";
    llvmInfo.addTempVar({".ifnode_" + loadTemp, "ptr"});
}
void IfStmtNode::mapToIR(std::string &ir, LLVMInfo &llvmInfo, bool global, std::string prefix, std::string bundleName)
{
    for (std::unique_ptr<Node> &stmt : body->getStatements())
        stmt->mapToIR(ir, llvmInfo, global, prefix, bundleName);

    llvmInfo.addTempVar({".endScope", "ptr"});
}
void IfStmtNode::findReturnStmts(std::vector<Node *> &stmts)
{
    for (int i = 0; i < body->getStatements().size(); i++)
    {
        if (auto *returnStmt = dynamic_cast<ReturnStmtNode *>(body->getStatements()[i].get()))
        {
            if (i != body->getStatements().size() - 1)
                throwSemanticError(returnStmt->getLine(), "Unreachable code detected after return statement.");
        }
    }

    for (int i = 0; i < body->getStatements().size(); i++)
    {
        body->getStatements()[i]->findReturnStmts(stmts);
    }
}

ElseIfStmtNode::ElseIfStmtNode(std::unique_ptr<Node> &condition, std::unique_ptr<BlockNode> &body, int line)
{
    this->condition = std::move(condition);
    this->body = std::move(body);
    this->line = line;
}
ElseIfStmtNode::~ElseIfStmtNode()
{
}
void ElseIfStmtNode::print(int depth) const
{
    std::string depthTabs = repeat_string("\t", depth);
    std::cout << depthTabs << "ElseIfStatementNode:" << std::endl;
    std::cout << depthTabs << "\tCondition:" << std::endl;
    condition->print(depth + 2);
    std::cout << depthTabs << "\tBody:" << std::endl;
    body->print(depth + 2);
}
void ElseIfStmtNode::setCurrentWhile(int currentStmt)
{
    for (std::unique_ptr<Node> &stmt : body->getStatements())
    {
        if (auto *breakStmt = dynamic_cast<StopNode *>(stmt.get()))
        {
            breakStmt->setCurrentWhile(currentStmt);

            if (body->getStatements()[body->getNumStatements() - 1] != stmt)
                throwSemanticError(stmt->getLine(), "Unreachable code detected after 'break' statement.");
        }

        if (auto *skipStmt = dynamic_cast<SkipNode *>(stmt.get()))
        {
            skipStmt->setCurrentWhile(currentStmt);

            if (body->getStatements()[body->getNumStatements() - 1] != stmt)
                throwSemanticError(stmt->getLine(), "Unreachable code detected after 'skip' statement.");
        }

        if (auto *branchBlock = dynamic_cast<BranchBlockNode *>(stmt.get()))
            branchBlock->setCurrentWhile(currentStmt);
    }
}
bool ElseIfStmtNode::endsWithBranchStmt()
{
    return (dynamic_cast<ReturnStmtNode *>(body->getStatements()[body->getNumStatements() - 1].get()) != nullptr) || (dynamic_cast<StopNode *>(body->getStatements()[body->getNumStatements() - 1].get()) != nullptr) || (dynamic_cast<SkipNode *>(body->getStatements()[body->getNumStatements() - 1].get()) != nullptr);
}
void ElseIfStmtNode::checkSemantics(SemanticsInfo &semanticsInfo, std::string bundleName)
{
    std::unique_ptr<TypeNode> type = std::make_unique<TypeNode>("BOOLTYPE");
    if (!condition->checkType(semanticsInfo, type.get(), bundleName))
        throwSemanticError(line, "Else If Statement condition doesn't evaluate to a boolean.");

    semanticsInfo.addVisibleScope();
    for (std::unique_ptr<Node> &stmtNode : body->getStatements())
        stmtNode->checkSemantics(semanticsInfo, bundleName);

    semanticsInfo.removeScope();
    semanticsInfo.removeVisibleScope();
}
void ElseIfStmtNode::findReturnStmts(std::vector<Node *> &stmts)
{
    for (int i = 0; i < body->getStatements().size(); i++)
    {
        if (auto *returnStmt = dynamic_cast<ReturnStmtNode *>(body->getStatements()[i].get()))
        {
            if (i != body->getStatements().size() - 1)
                throwSemanticError(returnStmt->getLine(), "Unreachable code detected after return statement.");
        }
    }

    for (int i = 0; i < body->getStatements().size(); i++)
    {
        body->getStatements()[i]->findReturnStmts(stmts);
    }
}
void ElseIfStmtNode::mapCondition(std::string &ir, LLVMInfo &llvmInfo, bool global, std::string prefix, std::string bundleName)
{
    std::string currentCount = std::to_string(BranchBlockNode::getNumberIf());
    std::vector<std::string> loadedVars;
    std::string loadTemp = std::to_string(llvmInfo.getNextTempVar());
    ir += "%" + loadTemp + " = alloca i1, align 1" + "\n";
    llvmInfo.addTempVar({".elseifcondition_" + loadTemp, "ptr"});

    std::string newType = "BOOLTYPE";
    condition->loadVariables(ir, newType, loadedVars, llvmInfo, global, prefix);
    condition->storeValue(ir, newType, ".elseifcondition_" + loadTemp, "", llvmInfo, false, prefix, bundleName);
    ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = load i1" + ", ptr %" + loadTemp + ", align 1" + "\n";
    llvmInfo.addTempVar({".elseifnode_" + loadTemp, "ptr"});
}
void ElseIfStmtNode::mapToIR(std::string &ir, LLVMInfo &llvmInfo, bool global, std::string prefix, std::string bundleName)
{
    for (std::unique_ptr<Node> &stmt : body->getStatements())
    {
        stmt->mapToIR(ir, llvmInfo, global, prefix, bundleName);
    }
}

ElseStmtNode::ElseStmtNode(std::unique_ptr<BlockNode> &body, int line)
{
    this->body = std::move(body);
    this->line = line;
}
ElseStmtNode::~ElseStmtNode()
{
}
void ElseStmtNode::print(int depth) const
{
    std::string depthTabs = repeat_string("\t", depth);
    std::cout << depthTabs << "ElseStatementNode:" << std::endl;
    std::cout << depthTabs << "\tBody:" << std::endl;
    body->print(depth + 2);
}
void ElseStmtNode::setCurrentWhile(int currentStmt)
{
    for (std::unique_ptr<Node> &stmt : body->getStatements())
    {
        if (auto *breakStmt = dynamic_cast<StopNode *>(stmt.get()))
        {
            breakStmt->setCurrentWhile(currentStmt);

            if (body->getStatements()[body->getNumStatements() - 1] != stmt)
                throwSemanticError(stmt->getLine(), "Unreachable code detected after 'break' statement.");
        }

        if (auto *skipStmt = dynamic_cast<SkipNode *>(stmt.get()))
        {
            skipStmt->setCurrentWhile(currentStmt);

            if (body->getStatements()[body->getNumStatements() - 1] != stmt)
                throwSemanticError(stmt->getLine(), "Unreachable code detected after 'skip' statement.");
        }

        if (auto *branchBlock = dynamic_cast<BranchBlockNode *>(stmt.get()))
            branchBlock->setCurrentWhile(currentStmt);
    }
}
bool ElseStmtNode::endsWithBranchStmt()
{
    return (dynamic_cast<ReturnStmtNode *>(body->getStatements()[body->getNumStatements() - 1].get()) != nullptr) || (dynamic_cast<StopNode *>(body->getStatements()[body->getNumStatements() - 1].get()) != nullptr) || (dynamic_cast<SkipNode *>(body->getStatements()[body->getNumStatements() - 1].get()) != nullptr);
}
void ElseStmtNode::checkSemantics(SemanticsInfo &semanticsInfo, std::string bundleName)
{
    semanticsInfo.addVisibleScope();
    for (std::unique_ptr<Node> &stmtNode : body->getStatements())
        stmtNode->checkSemantics(semanticsInfo, bundleName);

    semanticsInfo.removeScope();
    semanticsInfo.removeVisibleScope();
}
void ElseStmtNode::mapToIR(std::string &ir, LLVMInfo &llvmInfo, bool global, std::string prefix, std::string bundleName)
{
    std::string loadTemp = std::to_string(llvmInfo.getNextTempVar());
    llvmInfo.addTempVar({".elsenode_" + loadTemp, "ptr"});

    for (std::unique_ptr<Node> &stmt : body->getStatements())
    {
        stmt->mapToIR(ir, llvmInfo, global, prefix, bundleName);
    }
}
void ElseStmtNode::findReturnStmts(std::vector<Node *> &stmts)
{
    for (int i = 0; i < body->getStatements().size(); i++)
    {
        if (auto *returnStmt = dynamic_cast<ReturnStmtNode *>(body->getStatements()[i].get()))
        {
            if (i != body->getStatements().size() - 1)
                throwSemanticError(returnStmt->getLine(), "Unreachable code detected after return statement.");
        }
    }

    for (int i = 0; i < body->getStatements().size(); i++)
    {
        body->getStatements()[i]->findReturnStmts(stmts);
    }
}

int BranchBlockNode::numIfStmt = 0;
BranchBlockNode::BranchBlockNode(int line)
{
    this->line = line;
    branches = std::make_unique<BlockNode>(line);
}

BranchBlockNode::~BranchBlockNode()
{
}

void BranchBlockNode::print(int depth) const
{
    std::string depthTabs = repeat_string("\t", depth);
    std::cout << depthTabs << "BranchBlockNode:" << std::endl;
    branches->print(depth + 1);
}
int BranchBlockNode::getNumberIf()
{
    return numIfStmt;
}
void BranchBlockNode::addBranch(std::unique_ptr<Node> branch)
{
    branches->addStatement(std::move(branch));
}
void BranchBlockNode::setCurrentWhile(int currentWhile)
{
    for (std::unique_ptr<Node> &stmt : branches->getStatements())
    {
        if (dynamic_cast<IfStmtNode *>(stmt.get()) != nullptr)
        {
            auto *ifStmt = static_cast<IfStmtNode *>(stmt.get());
            ifStmt->setCurrentWhile(currentWhile);
        }

        if (dynamic_cast<ElseIfStmtNode *>(stmt.get()) != nullptr)
        {
            auto *elseifStmt = static_cast<ElseIfStmtNode *>(stmt.get());
            elseifStmt->setCurrentWhile(currentWhile);
        }

        if (dynamic_cast<ElseStmtNode *>(stmt.get()) != nullptr)
        {
            auto *elseStmt = static_cast<ElseStmtNode *>(stmt.get());
            elseStmt->setCurrentWhile(currentWhile);
        }
    }
}
void BranchBlockNode::checkSemantics(SemanticsInfo &semanticsInfo, std::string bundleName)
{
    for (std::unique_ptr<Node> &node : branches->getStatements())
        node->checkSemantics(semanticsInfo, bundleName);
}
void BranchBlockNode::mapToIR(std::string &ir, LLVMInfo &llvmInfo, bool global, std::string prefix, std::string bundleName)
{
    BranchBlockNode::numIfStmt++;
    int numElseIfStmt = 1;
    std::string currentIf = std::to_string(numIfStmt);
    std::string currentElseIf = std::to_string(numElseIfStmt);
    std::string nextElseIf = std::to_string(numElseIfStmt + 1);
    for (int i = 0; i < branches->getNumStatements(); i++)
    {
        if (dynamic_cast<IfStmtNode *>(branches->getStatements()[i].get()) != nullptr)
        {
            auto *ifStmt = static_cast<IfStmtNode *>(branches->getStatements()[i].get());
            ifStmt->mapCondition(ir, llvmInfo, global, prefix, bundleName);

            if (branches->getNumStatements() == 1)
                ir += "br i1 %" + std::to_string(llvmInfo.getCurrentTempVar()) + ", label %if_true_" + currentIf + ", label %if_end_" + currentIf + "\n";
            else if (branches->getNumStatements() == 2 && dynamic_cast<ElseStmtNode *>(branches->getStatements()[i + 1].get()) != nullptr)
                ir += "br i1 %" + std::to_string(llvmInfo.getCurrentTempVar()) + ", label %if_true_" + currentIf + ", label %else_" + currentIf + "\n";
            else
                ir += "br i1 %" + std::to_string(llvmInfo.getCurrentTempVar()) + ", label %if_true_" + currentIf + ", label %if_next_" + currentIf + "_" + currentElseIf + "\n";

            ir += "if_true_" + currentIf + ":\n";
            ifStmt->mapToIR(ir, llvmInfo, global, prefix, bundleName);

            if (!ifStmt->endsWithBranchStmt())
                ir += "br label %if_end_" + currentIf + "\n";
        }

        if (dynamic_cast<ElseIfStmtNode *>(branches->getStatements()[i].get()) != nullptr)
        {
            ir += "if_next_" + currentIf + "_" + currentElseIf + ":\n";
            auto *elseifStmt = static_cast<ElseIfStmtNode *>(branches->getStatements()[i].get());
            elseifStmt->mapCondition(ir, llvmInfo, false, prefix);

            if (i == branches->getNumStatements() - 1)
                ir += "br i1 %" + std::to_string(llvmInfo.getCurrentTempVar()) + ", label %elseif_true_" + currentIf + "_" + currentElseIf + ", label %if_end_" + currentIf + "\n";
            else if (branches->getNumStatements() >= 3 && dynamic_cast<ElseStmtNode *>(branches->getStatements()[i + 1].get()) != nullptr)
                ir += "br i1 %" + std::to_string(llvmInfo.getCurrentTempVar()) + ", label %elseif_true_" + currentIf + "_" + currentElseIf + ", label %else_" + currentIf + "\n";
            else
                ir += "br i1 %" + std::to_string(llvmInfo.getCurrentTempVar()) + ", label %elseif_true_" + currentIf + "_" + currentElseIf + ", label %if_next_" + currentIf + "_" + nextElseIf + "\n";

            ir += "elseif_true_" + currentIf + "_" + currentElseIf + ":\n";
            elseifStmt->mapToIR(ir, llvmInfo, false, prefix, bundleName);
            if (!elseifStmt->endsWithBranchStmt())
                ir += "br label %if_end_" + currentIf + "\n";

            numElseIfStmt++;
            currentElseIf = std::to_string(numElseIfStmt);
            nextElseIf = std::to_string(numElseIfStmt + 1);
        }

        if (dynamic_cast<ElseStmtNode *>(branches->getStatements()[i].get()) != nullptr)
        {
            auto *elseStmt = static_cast<ElseStmtNode *>(branches->getStatements()[i].get());
            ir += "else_" + currentIf + ":\n";
            elseStmt->mapToIR(ir, llvmInfo, false, prefix, bundleName);
            if (!elseStmt->endsWithBranchStmt())
                ir += "br label %if_end_" + currentIf + "\n";
        }
    }

    ir += "if_end_" + currentIf + ":\n";
}
void BranchBlockNode::findReturnStmts(std::vector<Node *> &stmts)
{
    for (int i = 0; i < branches->getStatements().size(); i++)
    {
        if (auto *returnStmt = dynamic_cast<ReturnStmtNode *>(branches->getStatements()[i].get()))
        {
            if (i != branches->getStatements().size() - 1)
                throwSemanticError(returnStmt->getLine(), "Unreachable code detected after return statement.");
        }
    }

    for (int i = 0; i < branches->getStatements().size(); i++)
    {
        branches->getStatements()[i]->findReturnStmts(stmts);
    }
}
bool BranchBlockNode::returnValueInPath()
{
    if (dynamic_cast<ElseStmtNode *>(branches->getStatements()[branches->getStatements().size() - 1].get()))
    {
        return true;
    }

    return false;
}

int WhileNode::numWhileStmt = 0;
WhileNode::WhileNode(std::unique_ptr<Node> &condition, std::unique_ptr<BlockNode> &body, int line)
{
    this->condition = std::move(condition);
    this->body = std::move(body);
    this->line = line;
}
WhileNode::~WhileNode()
{
}
bool WhileNode::getSkip()
{
    return skip;
}

void WhileNode::setSkip(bool skip)
{
    this->skip = skip;
}
void WhileNode::print(int depth) const
{
    std::string depthTabs = repeat_string("\t", depth);
    std::cout << depthTabs << "WhileStatementNode:" << std::endl;
    std::cout << depthTabs << "\tCondition:" << std::endl;
    condition->print(depth + 2);
    std::cout << depthTabs << "\tBody:" << std::endl;
    body->print(depth + 2);
}

bool WhileNode::endsWithBranchStmt()
{
    return (dynamic_cast<ReturnStmtNode *>(body->getStatements()[body->getNumStatements() - 1].get()) != nullptr) || (dynamic_cast<StopNode *>(body->getStatements()[body->getNumStatements() - 1].get()) != nullptr) || (dynamic_cast<SkipNode *>(body->getStatements()[body->getNumStatements() - 1].get()) != nullptr);
}
void WhileNode::checkSemantics(SemanticsInfo &semanticsInfo, std::string bundleName)
{
    std::unique_ptr<TypeNode> type = std::make_unique<TypeNode>("BOOLTYPE");
    if (!condition->checkType(semanticsInfo, type.get(), bundleName))
        throwSemanticError(line, "While loop condition doesn't evaluate to a boolean.");

    semanticsInfo.addVisibleScope();
    for (std::unique_ptr<Node> &stmtNode : body->getStatements())
        stmtNode->checkSemantics(semanticsInfo, bundleName);

    semanticsInfo.removeScope();
    semanticsInfo.removeVisibleScope();
}
void WhileNode::mapToIR(std::string &ir, LLVMInfo &llvmInfo, bool global, std::string prefix, std::string bundleName)
{
    numWhileStmt++;
    std::string currentCount = std::to_string(WhileNode::numWhileStmt);
    std::vector<std::string> loadedVars;
    std::string loadTemp = std::to_string(llvmInfo.getNextTempVar());

    ir += "br label %while_cond_" + currentCount + "\n";
    ir += "while_cond_" + currentCount + ":\n";
    ir += "%" + loadTemp + " = alloca i1, align 1" + "\n";
    llvmInfo.addTempVar({".whilenode_" + loadTemp, "ptr"});

    std::string newType = "BOOLTYPE";
    condition->loadVariables(ir, newType, loadedVars, llvmInfo, global, prefix);
    condition->storeValue(ir, newType, ".whilenode_" + loadTemp, "", llvmInfo, false, prefix, bundleName);

    std::string condTemp = std::to_string(llvmInfo.getNextTempVar());
    ir += "%" + condTemp + " = load i1" + ", ptr %" + loadTemp + ", align 1" + "\n";
    llvmInfo.addTempVar({".whilenode_" + loadTemp, "ptr"});
    ir += "br i1 %" + condTemp + ", label %while_true_" + currentCount + ", label %while_end_" + currentCount + "\n";
    ir += "while_true_" + currentCount + ":\n";

    for (std::unique_ptr<Node> &stmt : body->getStatements())
    {
        if (auto *branchBlock = dynamic_cast<BranchBlockNode *>(stmt.get()))
            branchBlock->setCurrentWhile(numWhileStmt);

        if (auto *breakStmt = dynamic_cast<StopNode *>(stmt.get()))
        {
            breakStmt->setCurrentWhile(numWhileStmt);

            if (body->getStatements()[body->getNumStatements() - 1] != stmt)
                throwSemanticError(stmt->getLine(), "Unreachable code detected after 'break' statement.");
        }

        if (auto *skipStmt = dynamic_cast<SkipNode *>(stmt.get()))
        {
            skipStmt->setCurrentWhile(numWhileStmt);

            if (body->getStatements()[body->getNumStatements() - 1] != stmt)
                throwSemanticError(stmt->getLine(), "Unreachable code detected after 'skip' statement.");
        }
    }

    for (std::unique_ptr<Node> &stmt : body->getStatements())
    {
        stmt->mapToIR(ir, llvmInfo, global, prefix, bundleName);
    }

    if (!endsWithBranchStmt())
        ir += "br label %while_cond_" + currentCount + "\n";

    ir += "while_end_" + currentCount + ":\n";
}
void WhileNode::findReturnStmts(std::vector<Node *> &stmts)
{
    for (int i = 0; i < body->getStatements().size(); i++)
    {
        if (auto *returnStmt = dynamic_cast<ReturnStmtNode *>(body->getStatements()[i].get()))
        {
            if (i != body->getStatements().size() - 1)
                throwSemanticError(returnStmt->getLine(), "Unreachable code detected after return statement.");
        }
    }

    for (int i = 0; i < body->getStatements().size(); i++)
    {
        body->getStatements()[i]->findReturnStmts(stmts);
    }
}
