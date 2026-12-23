#include "compiler/node.h"

CallExprNode::CallExprNode(std::string name, std::vector<std::unique_ptr<Node>> &arguments, int line)
{
    this->name = name;
    this->arguments = std::move(arguments);
    this->line = line;
    this->returnType = std::make_unique<TypeNode>();
    this->returnType->setType("void");
    imported = false;
    isConstructor = false;
    callingMethod = false;
}
CallExprNode::~CallExprNode()
{
}
std::string CallExprNode::getName() const
{
    return name;
}
std::string CallExprNode::getReturnType() const
{
    return returnType->getType();
}
std::string CallExprNode::getModName() const
{
    return returnType->getModuleAlias();
}
std::string CallExprNode::getBundle() const
{
    return bundle;
}
void CallExprNode::setBundle(std::string bundle)
{
    this->bundle = bundle;
}
std::string CallExprNode::getBundleType() const
{
    return bundleType;
}
void CallExprNode::setAssignmentName(std::string inAssignment)
{
    this->inAssignment = inAssignment;
}
void CallExprNode::setImported(std::string moduleAlias)
{
    imported = true;
    this->moduleAlias = moduleAlias;
}
bool CallExprNode::isCallingMethod() const
{
    return callingMethod;
}
void CallExprNode::print(int depth) const
{
    std::string depthTabs = repeat_string("\t", depth);
    if (imported)
    {
        std::cout << depthTabs << "Imported CallExpressionNode: " << name << std::endl;
        std::cout << depthTabs << "\tFrom Module: " + moduleAlias << std::endl;
    }
    else
        std::cout << depthTabs << "CallExpressionNode: " << name << std::endl;

    std::cout << depthTabs << "\tArguments: " << std::endl;
    for (int i = 0; i < arguments.size(); i++)
        arguments[i]->print(depth + 2);
}
void CallExprNode::lookForCallExprs(SemanticsInfo &semanticsInfo, std::string bundleName)
{
    if (name == "toChar" || name == "toBool" || name == "toInt" || name == "toDecimal")
        return;

    argTypes = {};
    FuncSymbol *funcSymbol = nullptr;
    std::vector<int> funcArgs;
    bool ambiguous = false;

    if (imported)
    {
        if (semanticsInfo.getPrefixSymbols().count(moduleAlias) == 0)
            throwSemanticError(line, "Module '" + moduleAlias + "' was not found.");

        auto &scope = semanticsInfo.getPrefixSymbols().at(moduleAlias).at("1");
        checkCallExprInScope(scope, semanticsInfo, returnType.get(), funcSymbol, funcArgs, ambiguous, true, bundleName);

        if (ambiguous)
            throwSemanticError(line, "Couldn't decide on the correct function signature to use, functions are ambiguous.");

        if (funcSymbol == nullptr)
            throwSemanticError(line, "Couldn't find proper function signature for '" + name + "' call expression in Module '" + moduleAlias + "'.");

        for (int i = 0; i < funcSymbol->getNumParameters(); i++)
            this->argTypes.push_back(funcSymbol->getParameters()[i]);

        return;
    }

    for (int i = semanticsInfo.getVisibleScope().size() - 1; i >= 0; i--)
    {
        auto &scope = semanticsInfo.getScope(semanticsInfo.getVisibleScope()[i]);
        checkCallExprInScope(scope, semanticsInfo, returnType.get(), funcSymbol, funcArgs, ambiguous, false, bundleName);
    }

    if (ambiguous)
        throwSemanticError(line, "Couldn't decide on the correct function signature to use, functions are ambiguous.");

    if (funcSymbol == nullptr)
        throwSemanticError(line, "Couldn't find proper function signature for '" + name + "' call expression.");

    for (int i = 0; i < funcSymbol->getNumParameters(); i++)
        this->argTypes.push_back(funcSymbol->getParameters()[i]);
}
std::vector<int> CallExprNode::checkFuncArgs(SemanticsInfo &semanticsInfo, FuncSymbol *&funcSymbol, std::string bundleName)
{
    std::vector<int> result;
    for (int k = 0; k < funcSymbol->getParameters().size(); k++)
    {
        std::string p = funcSymbol->getParameters()[k];
        if (p.substr(0, 7) == "BORROW.")
            p = p.substr(7);

        std::unique_ptr<TypeNode> pType = std::make_unique<TypeNode>(p);
        arguments[k]->checkType(semanticsInfo, pType.get(), bundleName);
        if (!canCoerce(arguments[k]->inferType(semanticsInfo, bundleName)->getType(), pType->getType()))
        {
            if (arguments[k]->inferType(semanticsInfo, bundleName)->getType() == pType->getType())
                result.push_back(0);
            else if (canCoerceLossless(arguments[k]->inferType(semanticsInfo, bundleName)->getType(), pType->getType()))
                result.push_back(1);
            else if (canCoerceLossy(arguments[k]->inferType(semanticsInfo, bundleName)->getType(), pType->getType()))
                result.push_back(2);
            else
                result.push_back(-1);
        }
    }

    this->returnType->setType(funcSymbol->getDataType());
    funcSymbol->setUsed(true);

    return result;
}
bool CallExprNode::validFunc(std::vector<int> current)
{
    for (int i = 0; i < current.size(); i++)
    {
        if (current[i] == -1)
            return false;
    }

    return true;
}
bool CallExprNode::betterFunc(std::vector<int> current, std::vector<int> next)
{
    if (current.size() != next.size())
        return false;

    bool betterThan = false;
    for (int i = 0; i < current.size(); i++)
    {
        if (next[i] > current[i])
            betterThan = true;

        if (next[i] < current[i])
            return false;
    }

    return betterThan;
}
bool CallExprNode::isAmbiguousFunc(std::vector<int> current, std::vector<int> next)
{
    if (current.size() != next.size())
        return false;

    bool betterThanA = false, betterThanB = false;
    for (int i = 0; i < current.size(); i++)
    {
        if (next[i] > current[i])
            betterThanA = true;

        if (next[i] < current[i])
            betterThanB = true;
    }

    return (!betterThanA && !betterThanB) || (betterThanA && betterThanB);
}
void CallExprNode::checkCallExprInScope(Scope &scope, SemanticsInfo &semanticsInfo, TypeNode *type, FuncSymbol *&funcSymbol, std::vector<int> &funcArgs, bool &ambiguous, bool importing, std::string bundleName)
{
    if (bundle.size() > 0)
    {
        callingMethod = true;
        if (bundle == "self")
        {
            bundleType = bundleName;
            for (std::unique_ptr<Symbol> &symbol : scope.getSymbols())
            {
                if (symbol->getType() == "BUNDLE" && symbol->getName() == bundleName)
                {
                    if (name == symbol->getName())
                        isConstructor = true;

                    BundleSymbol *bundleSymbol = static_cast<BundleSymbol *>(symbol.get());
                    for (std::unique_ptr<FuncSymbol> &func : bundleSymbol->getFunctions())
                    {
                        if (func->getType() == "FUNC" && func->getName() == name)
                        {
                            auto *derivedFuncSymbol = static_cast<FuncSymbol *>(func.get());
                            if ((type->getType() == "" || func->getDataType() == type->getType() || canCoerce(func->getDataType(), type->getType())) && arguments.size() == func->getNumParameters())
                            {
                                std::vector<int> next = checkFuncArgs(semanticsInfo, derivedFuncSymbol, bundleName);
                                if (validFunc(next) && (betterFunc(funcArgs, next) || funcArgs.size() == 0))
                                {
                                    funcSymbol = derivedFuncSymbol;
                                    funcArgs = next;
                                }
                            }
                        }
                    }
                    return;
                }
            }
        }
        else
        {
            bool found = false;
            for (int i = semanticsInfo.getVisibleScope().size() - 1; i >= 0; i--)
            {
                auto &innerScope = semanticsInfo.getScope(semanticsInfo.getVisibleScope()[i]);
                for (std::unique_ptr<Symbol> &symbol : innerScope.getSymbols())
                {
                    if (symbol->getType() == "VAR" && symbol->getName() == bundle)
                    {
                        symbol->setUsed(true);
                        bundleName = symbol->getDataType();
                        bundleType = bundleName;
                        found = true;
                    }
                }
            }

            if (!found)
                throwSemanticError(line, "'" + bundle + "' hasn't been declared.");

            auto &innerScope = semanticsInfo.getScope(semanticsInfo.getVisibleScope()[0]);
            for (std::unique_ptr<Symbol> &symbol : innerScope.getSymbols())
            {
                if (symbol->getType() == "BUNDLE" && symbol->getName() == bundleName)
                {
                    if (name == symbol->getName())
                        isConstructor = true;

                    BundleSymbol *bundleSymbol = static_cast<BundleSymbol *>(symbol.get());
                    for (std::unique_ptr<FuncSymbol> &func : bundleSymbol->getFunctions())
                    {
                        if (func->getType() == "FUNC" && func->getName() == name)
                        {
                            if (func->getAccessModifier() != "public")
                                throwSemanticError(line, "'" + name + "' isn't a public method in " + bundleName + ".");

                            auto *derivedFuncSymbol = static_cast<FuncSymbol *>(func.get());
                            if ((type->getType() == "" || func->getDataType() == type->getType() || canCoerce(func->getDataType(), type->getType())) && arguments.size() == func->getNumParameters())
                            {
                                std::vector<int> next = checkFuncArgs(semanticsInfo, derivedFuncSymbol, bundleName);
                                if (validFunc(next) && (betterFunc(funcArgs, next) || funcArgs.size() == 0))
                                {
                                    funcSymbol = derivedFuncSymbol;
                                    funcArgs = next;
                                }
                            }
                        }
                    }
                    return;
                }
            }

            throwSemanticError(line, "'" + name + "' isn't a method in " + getDataTypeStr(bundleType) + ".");
        }
    }

    for (std::unique_ptr<Symbol> &symbol : scope.getSymbols())
    {
        if (symbol->getType() == "BUNDLE" && symbol->getName() == name)
        {
            if (name == symbol->getName())
                isConstructor = true;

            callingMethod = true;
            auto *derivedSymbol = static_cast<BundleSymbol *>(symbol.get());
            for (std::unique_ptr<FuncSymbol> &func : derivedSymbol->getFunctions())
            {
                auto *derivedFuncSymbol = static_cast<FuncSymbol *>(func.get());
                if (func->getName() == name && (type->getType() == "" || func->getDataType() == type->getType() || canCoerce(func->getDataType(), type->getType())) && arguments.size() == func->getNumParameters())
                {
                    if (func->getAccessModifier() != "public")
                        throwSemanticError(line, "'" + name + "' isn't a public method in " + name + ".");

                    std::vector<int> next = checkFuncArgs(semanticsInfo, derivedFuncSymbol, bundleName);
                    if (next.size() > 0 && isAmbiguousFunc(funcArgs, next))
                    {
                        ambiguous = true;
                        continue;
                    }
                    if (validFunc(next) && (betterFunc(funcArgs, next) || funcArgs.size() == 0))
                    {
                        ambiguous = false;
                        funcSymbol = derivedFuncSymbol;
                        funcArgs = next;
                    }
                }
            }

            return;
        }
    }

    for (std::unique_ptr<Symbol> &symbol : scope.getSymbols())
    {
        if (importing)
        {
            if (!symbol->isExported())
                continue;
        }

        if (symbol->getType() == "FUNC" && symbol->getName() == name)
        {
            auto *derivedSymbol = static_cast<FuncSymbol *>(symbol.get());
            if ((type->getType() == "" || symbol->getDataType() == type->getType() || canCoerce(symbol->getDataType(), type->getType())) && arguments.size() == derivedSymbol->getNumParameters())
            {
                std::vector<int> next = checkFuncArgs(semanticsInfo, derivedSymbol, bundleName);
                if (next.size() > 0 && isAmbiguousFunc(funcArgs, next))
                {
                    ambiguous = true;
                    continue;
                }
                if (validFunc(next) && (betterFunc(funcArgs, next) || funcArgs.size() == 0))
                {
                    ambiguous = false;
                    funcSymbol = derivedSymbol;
                    funcArgs = next;
                }
            }
        }
    }
}
bool CallExprNode::checkType(SemanticsInfo &semanticsInfo, TypeNode *type, std::string bundleName)
{
    argTypes = {};

    if (name == "toChar" || name == "toBool" || name == "toInt" || name == "toDecimal")
    {
        if (arguments.size() == 1)
        {
            std::unique_ptr<TypeNode> argType = arguments[0]->inferType(semanticsInfo, bundleName);
            if (name == "toChar")
                if (argType->getType() == "INTTYPE")
                    returnType->setType("CHARTYPE");
                else
                    throwSemanticError(line, "'" + name + "' can't be used with type '" + getDataTypeStr(argType->getType()) + "'.");
            if (name == "toBool")
                if (argType->getType() == "INTTYPE")
                    returnType->setType("BOOLTYPE");
                else
                    throwSemanticError(line, "'" + name + "' can't be used with type '" + getDataTypeStr(argType->getType()) + "'.");
            if (name == "toInt")
                if (argType->getType() == "DECIMALTYPE" || argType->getType() == "CHARTYPE" || argType->getType() == "BOOLTYPE")
                    returnType->setType("INTTYPE");
                else
                    throwSemanticError(line, "'" + name + "' can't be used with type '" + getDataTypeStr(argType->getType()) + "'.");
            if (name == "toDecimal")
                if (argType->getType() == "INTTYPE")
                    returnType->setType("DECIMALTYPE");
                else
                    throwSemanticError(line, "'" + name + "' can't be used with type '" + getDataTypeStr(argType->getType()) + "'.");

            argTypes.push_back(argType->getType());
            arguments[0]->checkType(semanticsInfo, argType.get(), bundleName);
            return true;
        }
        else
            throwSemanticError(line, "'" + name + "' has the wrong arguments passed in.");
    }

    bool found = true;
    if (name == "print" || name == "input" || name == "exit")
    {
        this->returnType->setType("void");

        for (int i = 0; i < Token::builtInFunctions.size(); i++)
        {
            found = true;
            if (Token::builtInFunctions[i][0] != name)
                continue;
            else
            {
                if (arguments.size() != Token::builtInFunctions[i].size() - 1)
                    continue;

                for (int j = 1; j < Token::builtInFunctions[i].size(); j++)
                {
                    std::string currentType = arguments[j - 1]->inferType(semanticsInfo, bundleName)->getType();
                    if ((Token::builtInFunctions[i][j] == "infer" || Token::builtInFunctions[i][j] == currentType))
                    {
                        argTypes.push_back(currentType);
                        continue;
                    }
                    else
                        found = false;
                }

                for (std::unique_ptr<Node> &arg : arguments)
                    arg->checkType(semanticsInfo, arg->inferType(semanticsInfo, bundleName).get(), bundleName);

                if (found)
                    return true;
            }
        }
    }

    if (name == "print" || name == "input" || name == "exit")
        throwSemanticError(line, "function '" + name + "' has the wrong arguments passed in.");

    FuncSymbol *funcSymbol = nullptr;
    std::vector<int> funcArgs;
    bool ambiguous = false;
    if (imported)
    {
        if (semanticsInfo.getPrefixSymbols().count(moduleAlias) == 0)
            throwSemanticError(line, "Module '" + moduleAlias + "' was not found.");

        auto &scope = semanticsInfo.getPrefixSymbols().at(moduleAlias).at("1");
        checkCallExprInScope(scope, semanticsInfo, type, funcSymbol, funcArgs, ambiguous, true, bundleName);

        if (ambiguous)
            throwSemanticError(line, "Couldn't decide on the correct function signature to use, functions are ambiguous.");

        if (funcSymbol == nullptr)
            throwSemanticError(line, "Couldn't find proper function signature for '" + name + "' call expression in Module '" + moduleAlias + "'.");

        for (int i = 0; i < funcSymbol->getNumParameters(); i++)
        {
            if (funcSymbol->getParameters()[i].substr(0, 7) == "BORROW." && !dynamic_cast<IdentifierNode *>(arguments[i].get()))
                throwSemanticError(line, "Cannot pass rvalue expression to 'ref' paramter in call '" + name + "' in Module '" + moduleAlias + "'");

            this->argTypes.push_back(funcSymbol->getParameters()[i]);
        }

        return true;
    }

    for (int i = semanticsInfo.getVisibleScope().size() - 1; i >= 0; i--)
    {
        auto &scope = semanticsInfo.getScope(semanticsInfo.getVisibleScope()[i]);
        checkCallExprInScope(scope, semanticsInfo, type, funcSymbol, funcArgs, ambiguous, false, bundleName);
    }

    if (ambiguous)
        throwSemanticError(line, "Couldn't decide on the correct function signature to use, functions are ambiguous.");

    if (funcSymbol == nullptr)
        throwSemanticError(line, "Couldn't find proper function signature for '" + name + "' call expression.");

    for (int i = 0; i < funcSymbol->getNumParameters(); i++)
    {
        if (funcSymbol->getParameters()[i].substr(0, 7) == "BORROW." && !dynamic_cast<IdentifierNode *>(arguments[i].get()))
            throwSemanticError(line, "Cannot pass rvalue expression to 'ref' paramter in call '" + name + "'");

        this->argTypes.push_back(funcSymbol->getParameters()[i]);
    }

    return true;
}
void CallExprNode::checkSemantics(SemanticsInfo &semanticsInfo, std::string bundleName)
{
    std::unique_ptr<TypeNode> type = std::make_unique<TypeNode>();
    checkType(semanticsInfo, type.get(), bundleName);
}

std::unique_ptr<TypeNode> CallExprNode::inferType(SemanticsInfo &semanticsInfo, std::string bundleName)
{
    if (name == "print" || name == "input" || name == "exit")
        return nullptr;

    std::unique_ptr<TypeNode> inferredType = std::make_unique<TypeNode>();

    if (name == "toChar")
    {
        inferredType->setType("CHARTYPE");
        return inferredType;
    }
    if (name == "toBool")
    {
        inferredType->setType("BOOLTYPE");
        return inferredType;
    }
    if (name == "toInt")
    {
        inferredType->setType("INTTYPE");
        return inferredType;
    }
    if (name == "toDecimal")
    {
        inferredType->setType("DECIMALTYPE");
        return inferredType;
    }

    FuncSymbol *funcSymbol = nullptr;
    std::vector<int> funcArgs;
    bool ambiguous = false;
    if (imported)
    {
        if (semanticsInfo.getPrefixSymbols().count(moduleAlias) == 0)
            throwSemanticError(line, "Module '" + moduleAlias + "' was not found.");

        auto &scope = semanticsInfo.getPrefixSymbols().at(moduleAlias).at("1");
        checkCallExprInScope(scope, semanticsInfo, inferredType.get(), funcSymbol, funcArgs, ambiguous, true, bundleName);

        if (ambiguous)
            throwSemanticError(line, "Couldn't decide on the correct function signature to use, functions are ambiguous.");

        if (funcSymbol == nullptr)
            throwSemanticError(line, "Couldn't find proper function signature for '" + name + "' call expression in Module '" + moduleAlias + "'.");

    inferredType->setType(funcSymbol->getDataType());
        return inferredType;
    }

    for (int i = semanticsInfo.getVisibleScope().size() - 1; i >= 0; i--)
    {
        auto &scope = semanticsInfo.getScope(semanticsInfo.getVisibleScope()[i]);
        checkCallExprInScope(scope, semanticsInfo, inferredType.get(), funcSymbol, funcArgs, ambiguous, false, bundleName);
    }

    if (ambiguous)
        throwSemanticError(line, "Couldn't decide on the correct function signature to use, functions are ambiguous.");

    if (funcSymbol == nullptr)
        throwSemanticError(line, "Couldn't find proper function signature for '" + name + "' call expression.");

    inferredType->setType(funcSymbol->getDataType());
    return inferredType;
}
void CallExprNode::storeValue(std::string &ir, std::string &newType, const std::string &assignmentName, const std::string &bundlePrefix, LLVMInfo &llvmInfo, bool global, std::string prefix, std::string bundleName)
{
    mapToIR(ir, llvmInfo, global, prefix, bundleName);

    if (!isDataType(returnType->getType()))
        return;

    if (imported)
        prefix = "." + llvmInfo.getImportName(moduleAlias) + ".";

    std::string tempVarName = std::to_string(llvmInfo.getCurrentTempVar());
    std::string llvmType = (returnType->getType() != newType) ? newType : returnType->getType();

    if (returnType->getType() != newType)
    {
        coerceValue(ir, llvmInfo, name, tempVarName, std::to_string(llvmInfo.getCurrentTempVar()), returnType->getType(), newType);
    }

    if (global)
    {
        ir += "store " + mapTypeIR(llvmType) + " %" + tempVarName + ", ptr @" + prefix + assignmentName + ", align " + mapNumBytesIR(llvmType) + "\n";
        return;
    }

    bool globalVar = true;
    int outOfScope = 0;
    auto tempVarMap = llvmInfo.getTempVars();
    for (int i = tempVarMap.size() - 1; i >= 0; i--)
    {
        for (int j = tempVarMap[i].size() - 1; j >= 0; j--)
        {
            bool inScope = checkTempVarInScope(tempVarMap[i][j][0], outOfScope);
            if (!inScope)
                continue;

            if (tempVarMap[i][j].size() == 2 && ((bundlePrefix == "" && tempVarMap[i][j][0] == assignmentName && tempVarMap[i][j][1] == "ptr") || (tempVarMap[i][j][0] == assignmentName && tempVarMap[i][j][1] == bundlePrefix + "ptr") || (bundlePrefix == "self" && tempVarMap[i][j][0] == assignmentName && tempVarMap[i][j][1] == "selfptr")))
            {
                globalVar = false;
                ir += "store " + mapTypeIR(llvmType) + " %" + tempVarName + ", ptr %" + std::to_string(j + 1) + ", align " + mapNumBytesIR(llvmType) + "\n";
                break;
            }
        }

        if (!globalVar)
            break;
    }

    if (globalVar)
        ir += "store " + mapTypeIR(llvmType) + " %" + tempVarName + ", ptr @" + prefix + assignmentName + ", align " + mapNumBytesIR(llvmType) + "\n";
}
std::string CallExprNode::getPtrTempVariable(LLVMInfo &llvmInfo, bool global)
{
    std::string checkName = (inAssignment.size() == 0) ? name : inAssignment;
    if (global)
        return "@" + checkName;

    bool globalVar = true;
    int outOfScope = 0;
    auto tempVarMap = llvmInfo.getTempVars();
    for (int i = tempVarMap.size() - 1; i >= 0; i--)
    {
        for (int j = tempVarMap[i].size() - 1; j >= 0; j--)
        {
            bool inScope = checkTempVarInScope(tempVarMap[i][j][0], outOfScope);
            if (!inScope)
                continue;

            if (tempVarMap[i][j].size() == 2 && ((tempVarMap[i][j][0] == checkName && tempVarMap[i][j][1] == "ptr")))
                return "%" + std::to_string(j + 1);
        }

        if (!globalVar)
            break;
    }

    if (globalVar)
        return "@" + checkName;

    return "";
}
void CallExprNode::mapToIR(std::string &ir, LLVMInfo &llvmInfo, bool global, std::string prefix, std::string bundleName)
{
    if (!isDataType(returnType->getType()) && returnType->getType() != "void" && inAssignment == "")
    {
        ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = alloca " + mapTypeIR(returnType->getType()) + ", align " + mapNumBytesIR(returnType->getType()) + "\n";
        llvmInfo.addTempVar({name, bundle + "ptr"});
    }

    if (imported)
        prefix = "." + llvmInfo.getImportName(moduleAlias) + ".";

    std::string callName = prefix + name;

    if (bundle == "self" && bundleName != "")
        callName += "." + bundleName;

    if (bundle != "" && bundle != "self")
        callName += "." + bundleType;

    for (int i = 0; i < argTypes.size(); i++)
        callName += "." + argTypes[i];

    if (name == "print")
    {
        if (argTypes[0] == "CHARTYPE")
            callName = "print_char";
        else if (argTypes[0] == "DECIMALTYPE")
            callName = "print_double";
        else
            callName = "print_int";

        if (argTypes.size() > 1)
            callName += "_end";
    }
    else if (name == "input")
        callName = name;
    else if (name == "exit")
        callName = "myst_exit";
    else if (name == "main")
        callName = "__main__";

    if (name == "toInt" || name == "toDecimal" || name == "toChar" || name == "toBool")
        callName = name;

    std::vector<std::string> args;
    for (int i = 0; i < arguments.size(); i++)
    {
        bool isRef = argTypes[i].substr(0, 7) == "BORROW.";
        if (!isRef)
        {
            if (isDataType(argTypes[i]))
            {
                std::string callArg = ".callarg_" + std::to_string(llvmInfo.getNextTempVar());
                std::string loadTemp = std::to_string(llvmInfo.getNextTempVar());
                ir += "%" + loadTemp + " = alloca " + mapTypeIR(argTypes[i]) + ", align " + mapNumBytesIR(argTypes[i]) + "\n";
                llvmInfo.addTempVar({callArg, "ptr"});

                std::vector<std::string> loadedVars;
                arguments[i]->loadVariables(ir, argTypes[i], loadedVars, llvmInfo, global, prefix);
                arguments[i]->storeValue(ir, argTypes[i], callArg, "", llvmInfo, false, prefix, bundleName);

                ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = load " + mapTypeIR(argTypes[i]) + ", ptr %" + loadTemp + ", align " + mapNumBytesIR(argTypes[i]) + "\n";
                llvmInfo.addTempVar({callArg, "ptr"});
                args.push_back("%" + std::to_string(llvmInfo.getCurrentTempVar()));
            }
            else
            {
                if (dynamic_cast<CallExprNode *>(arguments[i].get()))
                {
                    std::string type = returnType->getType();
                    arguments[i]
                        ->storeValue(ir, type, ".return_" + std::to_string(llvmInfo.getCurrentTempVar()), "", llvmInfo, false, prefix, bundleName);
                    args.push_back(arguments[i]->getPtrTempVariable(llvmInfo, false));
                }
                else
                {
                    std::string callArg = ".callarg_" + std::to_string(llvmInfo.getNextTempVar());
                    std::string loadTemp = std::to_string(llvmInfo.getNextTempVar());
                    ir += "%" + loadTemp + " = alloca " + mapTypeIR(argTypes[i]) + ", align 8" + "\n";
                    llvmInfo.addTempVar({callArg, "ptr"});

                    ir += "call void @" + argTypes[i] + ".copy(ptr " + arguments[i]->getPtrTempVariable(llvmInfo, false) + ", ptr %" + loadTemp + ")\n";
                    args.push_back("%" + std::to_string(llvmInfo.getCurrentTempVar()));
                }
            }
        }
        else
        {
            if (isDataType(argTypes[i]))
            {
                IdentifierNode *identifier = static_cast<IdentifierNode *>(arguments[i].get());
                if (global)
                    args.push_back("@" + identifier->getName());
                else
                {
                    bool globalVar = true;
                    auto tempVarMap = llvmInfo.getTempVars();
                    for (int i = tempVarMap.size() - 1; i >= 0; i--)
                    {
                        for (int j = tempVarMap[i].size() - 1; j >= 0; j--)
                        {
                            if (tempVarMap[i][j].size() == 2 && tempVarMap[i][j][0] == identifier->getName() && tempVarMap[i][j][1] == "ptr")
                            {
                                globalVar = false;
                                args.push_back("%" + std::to_string(j + 1));
                                break;
                            }
                        }

                        if (!globalVar)
                            break;
                    }

                    if (globalVar)
                        args.push_back("@" + identifier->getName());
                }
            }
            else
            {
                args.push_back(arguments[i]->getPtrTempVariable(llvmInfo, false));
            }
        }
    }

    if (name == "toInt" || name == "toDecimal" || name == "toChar" || name == "toBool")
    {
        std::string newType;
        if (name == "toInt")
            newType = "INTTYPE";
        if (name == "toDecimal")
            newType = "DECIMALTYPE";
        if (name == "toChar")
            newType = "CHARTYPE";
        if (name == "toBool")
            newType = "BOOLTYPE";

        coerceValue(ir, llvmInfo, name, std::to_string(llvmInfo.getNextTempVar()), std::to_string(llvmInfo.getCurrentTempVar()), argTypes[0], newType);
    }
    else
    {
        std::string copy;
        if (!isDataType(returnType->getType()) && returnType->getType() != "void" && !isConstructor)
        {
            if (inAssignment == "")
            {
                ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = alloca %" + returnType->getType() + ", align 8\n";
                copy = "%" + std::to_string(llvmInfo.getNextTempVar());
                llvmInfo.addTempVar({copy, "ptr"});
            }
            else
                copy = getPtrTempVariableFromName(llvmInfo, inAssignment);
        }

        if (returnType->getType() != "void" && isDataType(returnType->getType()))
        {
            ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = call " + mapTypeIR(returnType->getType()) + " @" + callName + "(";
            llvmInfo.addTempVar({name, bundle + "ptr"});
        }
        else
            ir += "call " + ((isDataType(returnType->getType())) ? mapTypeIR(returnType->getType()) : "void") + " @" + callName + "(";

        if (copy.size() > 0)
            ir += "ptr " + copy + ((args.size() > 0 || (bundle == "self" || callingMethod)) ? ", " : "");

        if (bundle == "self")
            ir += (args.size() > 0) ? "ptr %self, " : "ptr %self, ";
        else if (callingMethod)
        {
            std::string ptr = (bundle != "") ? getPtrTempVariableFromName(llvmInfo, bundle) : getPtrTempVariable(llvmInfo);
            ir += "ptr " + ptr + ((args.size() > 0) ? ", " : "");
        }

        for (int i = 0; i < args.size(); i++)
        {
            if (argTypes[i].substr(0, 7) == "BORROW." || !isDataType(argTypes[i]))
            {
                if (i == args.size() - 1)
                    ir += "ptr " + args[i];
                else
                    ir += "ptr " + args[i] + ", ";
            }
            else
            {
                if (i == args.size() - 1)
                    ir += mapTypeIR(argTypes[i]) + " " + args[i];
                else
                    ir += mapTypeIR(argTypes[i]) + " " + args[i] + ", ";
            }
        }
        ir += ")\n";
    }
}

AssignNode::AssignNode(std::string name, std::string type, std::unique_ptr<Node> &value, int line)
{
    declared = true;
    if (type == "")
        declared = false;
    this->identifier = std::make_unique<IdentifierNode>(name, type, line);
    this->value = std::move(value);
    this->line = line;

    if (name == "self")
        throwSyntaxError(line, "`self` can't be used as a variable name.");
}
AssignNode::AssignNode(std::unique_ptr<IdentifierNode> &identifier, std::unique_ptr<Node> &value, int line)
{
    declared = true;
    declared = false;
    this->identifier = std::move(identifier);
    this->value = std::move(value);
    this->line = line;

    if (this->identifier->getName() == "self")
        throwSyntaxError(line, "`self` can't be used as a variable name.");
}
AssignNode::~AssignNode()
{
}
std::string AssignNode::getName() const
{
    return identifier->getName();
}
TypeNode *AssignNode::getType() const
{
    return identifier->getType();
}
std::string AssignNode::getTypeStr() const
{
    return identifier->getTypeStr();
}
std::unique_ptr<Node> &AssignNode::getValue()
{
    return value;
}
bool AssignNode::isDeclared() const
{
    return declared;
}
void AssignNode::print(int depth) const
{
    std::string depthTabs = repeat_string("\t", depth);
    std::cout << depthTabs << "AssignmentNode: " << std::endl;
    std::cout << depthTabs << "\tLeft Side: " << getDataTypeStr(identifier->getTypeStr()) << " " << identifier->getName() << std::endl;
    std::cout << depthTabs << "\tRight Side: " << std::endl;
    value->print(depth + 2);
}
void AssignNode::lookForCallExprs(SemanticsInfo &semanticsInfo, std::string bundleName)
{
    value->lookForCallExprs(semanticsInfo, bundleName);
}
void AssignNode::getBundleVariableType(SemanticsInfo &semanticsInfo, std::string bundleName)
{
    if (identifier->getBundle() == "self")
                {
                    auto &scope = semanticsInfo.getScope(semanticsInfo.getVisibleScope()[0]);
                    for (std::unique_ptr<Symbol> &symbol : scope.getSymbols())
                    {
                        if (symbol->getType() == "BUNDLE" && symbol->getName() == bundleName)
                        {
                            BundleSymbol *bundleSymbol = static_cast<BundleSymbol *>(symbol.get());
                            for (std::unique_ptr<VarSymbol> &varSymbol : bundleSymbol->getVariables())
                            {
                                if (varSymbol->getType() == "VAR" && varSymbol->getName() == identifier->getName())
                                {
                                    identifier->setType(varSymbol->getDataType());
                                    return;
                                }
                            }
                        }
                    }
                }
                else
                {
                    bool found = false;
                    for (int i = semanticsInfo.getVisibleScope().size() - 1; i >= 0; i--)
                    {
                        auto &scope = semanticsInfo.getScope(semanticsInfo.getVisibleScope()[i]);
                        for (std::unique_ptr<Symbol> &symbol : scope.getSymbols())
                        {
                            if (symbol->getType() == "VAR" && symbol->getName() == identifier->getBundle())
                            {
                                symbol->setUsed(true);
                                bundleName = symbol->getDataType();
                                found = true;
                            }
                        }
                    }

                    if (!found)
                        throwSemanticError(line, "'" + identifier->getName() + "' hasn't been declared.");

                    for (std::unique_ptr<Symbol> &symbol : semanticsInfo.getScope(semanticsInfo.getVisibleScope()[0]).getSymbols())
                    {
                        if (symbol->getType() == "BUNDLE" && symbol->getName() == bundleName)
                        {
                            BundleSymbol *bundleSymbol = static_cast<BundleSymbol *>(symbol.get());
                            for (std::unique_ptr<VarSymbol> &varSymbol : bundleSymbol->getVariables())
                            {
                                if (varSymbol->getType() == "VAR" && varSymbol->getName() == identifier->getName())
                                {
                                    if (value->checkType(semanticsInfo, varSymbol->getDataType(), bundleName) || canCoerce(varSymbol->getDataType(), value->inferType(semanticsInfo, bundleName)->getType()))
                                    {
                                        identifier->setBundleType(bundleName);
                                        identifier->setType(varSymbol->getDataType());
                                        return;
                                    }
                                    else
                                        throwSemanticError(line, "'" + identifier->getName() + "' has already been declared with type '" + getDataTypeStr(varSymbol->getDataType()) + "' in bundle " + bundleName + ".");
                                }
                            }
                        }
                    }

                    throwSemanticError(line, "'" + identifier->getName() + "' isn't a parameter in " + bundleName + ".");
                }
}
void AssignNode::checkSemantics(SemanticsInfo &semanticsInfo, std::string bundleName)
{
    if (CallExprNode *callExpr = dynamic_cast<CallExprNode *>(value.get()))
        callExpr->setAssignmentName(identifier->getName());

    if (identifier->getTypeStr() != "")
    {
        std::string visibleScope = semanticsInfo.getLatestVisibleScope();
        auto &scope = semanticsInfo.getScope(visibleScope);
        for (const std::unique_ptr<Symbol> &symbol : scope.getSymbols())
        {
            if (symbol->getType() == "BUNDLE" && symbol->getName() == identifier->getName())
                throwSemanticError(line, "'" + identifier->getName() + "' has already been declared as a bundle.");

            if (symbol->getType() == "VAR" && symbol->getName() == identifier->getName() && !(semanticsInfo.getVisibleScope().size() > 1))
                throwSemanticError(line, "'" + identifier->getName() + "' has already been declared.");

            if (symbol->getType() == "FUNC" && symbol->getName() == identifier->getName())
                throwSemanticError(line, "'" + identifier->getName() + "' has already been declared as a function.");
        }

        if (identifier->getTypeStr() == "INFER")
        {
            std::string t = value->inferType(semanticsInfo, bundleName)->getType();
            identifier->setType(t);
            value->checkType(semanticsInfo, identifier->getType(), bundleName);
            std::unique_ptr<VarSymbol> varSymbol = std::make_unique<VarSymbol>(line, false, identifier->getName(), t);
            semanticsInfo.addSymbol(semanticsInfo.getLatestVisibleScope(), std::move(varSymbol));
        }
        else if (value->checkType(semanticsInfo, identifier->getType(), bundleName) || canCoerce(value->inferType(semanticsInfo, bundleName)->getType(), identifier->getTypeStr()))
        {
            std::unique_ptr<VarSymbol> varSymbol = std::make_unique<VarSymbol>(line, false, identifier->getName(), identifier->getType());
            semanticsInfo.addSymbol(semanticsInfo.getLatestVisibleScope(), std::move(varSymbol));
        }
        else
            throwSemanticError(line, "Value in '" + identifier->getName() + "' must have type '" + getDataTypeStr(identifier->getTypeStr()) + "'.");
    }
    else
    {
        for (int i = semanticsInfo.getVisibleScope().size() - 1; i >= 0; i--)
        {
            if (identifier->getBundle().size() > 0)
            {
                getBundleVariableType(semanticsInfo, bundleName);
            }

            auto &scope = semanticsInfo.getScope(semanticsInfo.getVisibleScope()[i]);
            for (std::unique_ptr<Symbol> &symbol : scope.getSymbols())
            {
                if (symbol->getType() == "VAR" && symbol->getName() == identifier->getName())
                {
                    if (value->checkType(semanticsInfo, symbol->getDataType(), bundleName) || canCoerce(symbol->getDataType(), value->inferType(semanticsInfo, bundleName)->getType()))
                    {
                        identifier->setType(symbol->getDataType());
                        return;
                    }
                    else
                        throwSemanticError(line, "'" + identifier->getName() + "' has already been declared with type '" + getDataTypeStr(symbol->getDataType()) + "'.");
                }

                if (symbol->getType() == "FUNC" && symbol->getName() == identifier->getName())
                    throwSemanticError(line, "'" + identifier->getName() + "' has already been declared as a function.");
            }
        }

        throwSemanticError(line, "'" + identifier->getName() + "' hasn't been declared.");
    }
}
void AssignNode::mapToIR(std::string &ir, LLVMInfo &llvmInfo, bool global, std::string prefix, std::string bundleName)
{
    if (!global && declared)
    {
        ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = alloca " + mapTypeIR(identifier->getTypeStr()) + ", align " + mapNumBytesIR(identifier->getTypeStr()) + "\n";
        llvmInfo.addTempVar({identifier->getName(), identifier->getBundle() + "ptr"});
    }

    std::vector<std::string> loadedVars;
    std::string newType = identifier->getTypeStr();

    if (identifier->getBundle().size() > 0 && identifier->getBundle() != "self")
    {
        identifier->loadVariables(ir, newType, loadedVars, llvmInfo, global, prefix);
        loadedVars.clear();
    }

    value->loadVariables(ir, newType, loadedVars, llvmInfo, global, prefix);
    value->storeValue(ir, newType, identifier->getName(), identifier->getBundle(), llvmInfo, global, prefix, bundleName);
}

ReturnStmtNode::ReturnStmtNode(int line, std::unique_ptr<Node> identifier)
{
    this->identifier = std::move(identifier);
    this->returnType = std::make_unique<TypeNode>();
    this->line = line;
}
ReturnStmtNode::~ReturnStmtNode()
{
}
void ReturnStmtNode::setType(TypeNode *type)
{
    returnType->setType(type->getType());
    returnType->setModuleAlias(type->getModuleAlias());
}
void ReturnStmtNode::setTypeModuleAlias(std::string moduleAlias)
{
    this->returnType->setModuleAlias(moduleAlias);
}
void ReturnStmtNode::setInFuncName(std::string funcName)
{
    this->inFuncName = funcName;
}
void ReturnStmtNode::print(int depth) const
{
    std::string depthTabs = repeat_string("\t", depth);
    std::cout << depthTabs << "ReturnNode:" << std::endl;
    std::cout << depthTabs << "\tReturning:" << std::endl;
    if (identifier == nullptr)
        std::cout << depthTabs << "\t\tVoid" << std::endl;
    else
        identifier->print(depth + 2);
}
void ReturnStmtNode::checkSemantics(SemanticsInfo &semanticsInfo, const std::string &funcName, const std::string &bundleName)
{
    if (IdentifierNode *isSelf = dynamic_cast<IdentifierNode *>(identifier.get()))
    {
        if (isSelf->getName() == "self")
        {
            if (bundleName.size() == 0)
                throwSemanticError(line, "Self can't be returned outside of a bundle.");

            if (bundleName != returnType->getType())
                throwSemanticError(line, "Return statement doesn't return the required return type.");

            return;
        }
    }

    for (int i = semanticsInfo.getVisibleScope().size() - 1; i >= 0; i--)
    {
        auto &scope = semanticsInfo.getScope(semanticsInfo.getVisibleScope()[i]);
        if (bundleName.size() > 0)
        {
            for (std::unique_ptr<Symbol> &symbol : scope.getSymbols())
            {
                if (symbol->getType() == "BUNDLE" && symbol->getName() == bundleName)
                {
                    BundleSymbol *bundle = static_cast<BundleSymbol *>(symbol.get());
                    for (std::unique_ptr<FuncSymbol> &funcSymbol : bundle->getFunctions())
                    {
                        if (funcSymbol->getName() == funcName)
                        {
                            if (identifier == nullptr && returnType->getType() != "void")
                                throwSemanticError(line, "Return statement found without an identifier.");

                            if (identifier != nullptr && !identifier->checkType(semanticsInfo, returnType->getType(), bundleName) && !canCoerce(identifier->inferType(semanticsInfo, bundleName)->getType(), returnType->getType()))
                                throwSemanticError(line, "Return statement doesn't return the required return type.");

                            if (returnType->getType() == "void" && identifier != nullptr)
                                throwSemanticError(line, "Return statement found in a function that doesn't have a return type.");
                        }
                    }
                }
            }
        }
        else
        {
            for (std::unique_ptr<Symbol> &symbol : scope.getSymbols())
            {
                if (symbol->getType() == "FUNC" && symbol->getName() == funcName)
                {
                    if (identifier == nullptr && returnType->getType() != "void")
                        throwSemanticError(line, "Return statement found without an identifier.");

                    if (returnType->getType() == "void" && identifier != nullptr)
                        throwSemanticError(line, "Return statement found in a function that doesn't have a return type.");

                    if (identifier != nullptr && !identifier->checkType(semanticsInfo, returnType->getType(), bundleName) && !canCoerce(identifier->inferType(semanticsInfo, bundleName)->getType(), returnType->getType()))
                        throwSemanticError(line, "Return statement doesn't return the required return type.");
                }
            }
        }
    }
}
void ReturnStmtNode::mapToIR(std::string &ir, LLVMInfo &llvmInfo, bool global, std::string prefix, std::string bundleName)
{
    bool isConstructor = (bundleName == this->inFuncName) && bundleName != "";
    std::vector<std::string> loadedVars;
    std::string type = returnType->getType();

    if (identifier != nullptr)
    {
        if (IdentifierNode *self = dynamic_cast<IdentifierNode *>(identifier.get()))
        {
            if (self->getName() == "self")
            {
                if (!isConstructor)
                    ir += "call void @" + type + ".copy(ptr %self, ptr %sret)\n";
                ir += "ret void\n";
                return;
            }
        }

        if (!isDataType(type))
        {
            if (dynamic_cast<CallExprNode *>(identifier.get()))
                identifier->storeValue(ir, type, ".return_" + std::to_string(llvmInfo.getCurrentTempVar()), "", llvmInfo, false, prefix, bundleName);

            if (isConstructor)
                ir += "call void @" + type + ".copy(ptr " + identifier->getPtrTempVariable(llvmInfo, false) + ", ptr %self)\n";
            else
                ir += "call void @" + type + ".copy(ptr " + identifier->getPtrTempVariable(llvmInfo, false) + ", ptr %sret)\n";
            ir += "ret void\n";
        }
        else
        {
            std::string loadTemp = std::to_string(llvmInfo.getNextTempVar());
            ir += "%" + loadTemp + " = alloca " + mapTypeIR(type) + ", align " + mapNumBytesIR(type) + "\n";
            llvmInfo.addTempVar({".return_" + loadTemp, "ptr"});

            identifier->loadVariables(ir, type, loadedVars, llvmInfo, false, prefix);
            identifier->storeValue(ir, type, ".return_" + loadTemp, "", llvmInfo, false, prefix, bundleName);

            ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = load " + mapTypeIR(type) + ", ptr %" + loadTemp + ", align " + mapNumBytesIR(type) + "\n";
            ir += "ret " + mapTypeIR(type) + " %" + std::to_string(llvmInfo.getNextTempVar()) + "\n";

            llvmInfo.addTempVar({".return_" + std::to_string(llvmInfo.getNextTempVar()), "ptr"});
        }
    }
}
void ReturnStmtNode::findReturnStmts(std::vector<Node *> &stmts)
{
    stmts.push_back(this);
}
bool ReturnStmtNode::returnValueInPath()
{
    return true;
}

StopNode::StopNode(int line)
{
    this->line = line;
    currentWhileStmt = 0;
}
StopNode::~StopNode()
{
}
void StopNode::setCurrentWhile(int currentStmt)
{
    currentWhileStmt = currentStmt;
}
void StopNode::print(int depth) const
{
    std::string depthTabs = repeat_string("\t", depth);
    std::cout << depthTabs << "Break Statement\n";
}
void StopNode::mapToIR(std::string &ir, LLVMInfo &llvmInfo, bool global, std::string prefix, std::string bundleName)
{
    ir += "br label %while_end_" + std::to_string(currentWhileStmt) + "\n";
}

SkipNode::SkipNode(int line)
{
    this->line = line;
    currentWhileStmt = 0;
}
SkipNode::~SkipNode()
{
}
void SkipNode::setCurrentWhile(int currentStmt)
{
    currentWhileStmt = currentStmt;
}
void SkipNode::print(int depth) const
{
    std::string depthTabs = repeat_string("\t", depth);
    std::cout << depthTabs << "Skip Statement\n";
}
void SkipNode::mapToIR(std::string &ir, LLVMInfo &llvmInfo, bool global, std::string prefix, std::string bundleName)
{
    ir += "br label %while_cond_" + std::to_string(currentWhileStmt) + "\n";
}
