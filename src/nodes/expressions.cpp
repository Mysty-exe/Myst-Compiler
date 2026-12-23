#include "compiler/node.h"

int DIVBYZERO = 0;

void checkForDivisionByZero(std::string tempVar, std::string type, std::string &ir)
{
    if (type == "INTTYPE")
        ir += "%.is_zero_" + std::to_string(DIVBYZERO) + " = icmp eq i32 " + tempVar + ", 0";
    else
        ir += "%.is_zero_" + std::to_string(DIVBYZERO) + " = fcmp oeq double " + tempVar + ", 0.0";

    ir += "\nbr i1 %.is_zero_" + std::to_string(DIVBYZERO) + ", label %div_error_" + std::to_string(DIVBYZERO) + ", label %div_normal_" + std::to_string(DIVBYZERO) + "\n";
    ir += "div_error_" + std::to_string(DIVBYZERO) + ":\n";
    ir += R"(call void @print_runtime_error(ptr @div_by_zero_msg)
    call void @myst_exit(i64 1)
    unreachable

)";
    ir += "div_normal_" + std::to_string(DIVBYZERO) + ":\n";
    DIVBYZERO++;
}

void coerceLiteral(std::string &ir, const std::string &operandType)
{
    if (operandType == "DECIMALTYPE")
    {
        try
        {
            ir = std::to_string(std::stod(ir));
        }
        catch (std::exception e)
        {
        }
    }
    if (operandType == "INTTYPE")
    {
        try
        {
            ir = std::to_string(std::stoi(ir));
        }
        catch (std::exception e)
        {
        }
    }
}

BinaryExprNode::BinaryExprNode(std::string op, std::unique_ptr<Node> left, std::unique_ptr<Node> right, int line)
{
    this->op = op;
    this->left = std::move(left);
    this->right = std::move(right);
    this->line = line;
}
BinaryExprNode::~BinaryExprNode()
{
}
std::string BinaryExprNode::getOperandType() const
{
    return operandType;
}
std::string BinaryExprNode::getResultType() const
{
    return resultType;
}
void BinaryExprNode::print(int depth) const
{
    std::string depthTabs = repeat_string("\t", depth);
    std::cout << depthTabs << "BinaryExpressionNode: " << op << std::endl;
    std::cout << depthTabs << "Operand Type: " << getDataTypeStr(operandType) << std::endl;
    std::cout << depthTabs << "Result Type: " << getDataTypeStr(resultType) << std::endl;
    std::cout << depthTabs << "\tLeft:\n";
    left->print(depth + 2);
    std::cout << depthTabs << "\tRight:\n";
    right->print(depth + 2);
}
void BinaryExprNode::lookForCallExprs(SemanticsInfo &semanticsInfo, std::string bundleName)
{
    left->lookForCallExprs(semanticsInfo, bundleName);
    right->lookForCallExprs(semanticsInfo, bundleName);
}
bool BinaryExprNode::checkType(SemanticsInfo &semanticsInfo, TypeNode *type, std::string bundleName)
{
    std::unique_ptr<TypeNode> leftType = left->inferType(semanticsInfo, bundleName), rightType = right->inferType(semanticsInfo, bundleName);
    if ((op == "and" || op == "or" || op == "&&" || op == "||" || op == ">" || op == "<" || op == ">=" || op == "<=") && type->getType() != "BOOLTYPE")
    {
        throwSemanticError(line, "Unexpected types used with operator '" + op + "'.");
        return false;
    }

    if (op == ">" || op == "<" || op == ">=" || op == "<=")
    {
        if (!((leftType->getType() == "INTTYPE" || leftType->getType() == "DECIMALTYPE") && (rightType->getType() == "INTTYPE" || rightType->getType() == "DECIMALTYPE")))
        {
            throwSemanticError(line, "Unexpected types used with operator '" + op + "'.");
            return false;
        }
    }

    if (op == "==" || op == "!=")
    {
        if (leftType->getType() == "BOOLTYPE" || rightType->getType() == "BOOLTYPE")
        {
            if (leftType != rightType)
                throwSemanticError(line, "Can't compare these two types with operator '" + op + "'.");
        }

        right->checkType(semanticsInfo, right->inferType(semanticsInfo, bundleName).get(), bundleName);
        left->checkType(semanticsInfo, left->inferType(semanticsInfo, bundleName).get(), bundleName);
    }
    else
    {
        right->checkType(semanticsInfo, type, bundleName);
        left->checkType(semanticsInfo, type, bundleName);
    }

    if (op == "and" || op == "or" || op == "&&" || op == "||" || op == ">" || op == "<" || op == ">=" || op == "<=" || op == "==" || op == "!=")
    {
        if (leftType->getType() == "DECIMALTYPE" || rightType->getType() == "DECIMALTYPE")
            operandType = "DECIMALTYPE";
        else if (leftType->getType() == "INTTYPE" || rightType->getType() == "INTTYPE")
            operandType = "INTTYPE";
        else if (leftType->getType() == "CHARTYPE" || rightType->getType() == "CHARTYPE")
            operandType = "CHARTYPE";
        else
            operandType = "BOOLTYPE";
    }
    else
    {
        if ((leftType->getType() != "INTTYPE" && leftType->getType() != "DECIMALTYPE") || (rightType->getType() != "INTTYPE" && rightType->getType() != "DECIMALTYPE"))
            throwSemanticError(line, "Unexpected types used with operator '" + op + "'.");

        if (leftType->getType() == "DECIMALTYPE" || rightType->getType() == "DECIMALTYPE")
            this->operandType = "DECIMALTYPE";
        else
            this->operandType = "INTTYPE";
    }

    this->resultType = type->getType();
    return true;
}
std::unique_ptr<TypeNode> BinaryExprNode::inferType(SemanticsInfo &semanticsInfo, std::string bundleName)
{
    std::unique_ptr<TypeNode> leftType = left->inferType(semanticsInfo, bundleName), rightType = right->inferType(semanticsInfo, bundleName);
    std::unique_ptr<TypeNode> returnType = std::make_unique<TypeNode>();

    if (op == "and" || op == "or" || op == "==" || op == "!=" || op == ">" || op == "<" || op == ">=" || op == "<=")
    {
        returnType->setType("BOOLTYPE");
        return returnType;
    }

    if ((op == "and" || op == "or" || op == "&&" || op == "||" || op == ">" || op == "<" || op == ">=" || op == "<=") && (leftType->getType() != "BOOLTYPE" || rightType->getType() != "BOOLTYPE"))
    {
        throwSemanticError(line, "Unexpected types used with operator '" + op + "'.");
        return nullptr;
    }
    if ((op == "+" || op == "-" || op == "*" || op == "/" || op == "%" || op == "^") && ((leftType->getType() != "INTTYPE" && leftType->getType() != "DECIMALTYPE") || (rightType->getType() != "INTTYPE" && rightType->getType() != "DECIMALTYPE")))
    {
        throwSemanticError(line, "Unexpected types used with operator '" + op + "'.");
        return nullptr;
    }

    if (canCoerce(leftType->getType(), rightType->getType()))
    {
        if (leftType->getType() == "DECIMALTYPE" || rightType->getType() == "DECIMALTYPE")
        {
            returnType->setType("DECIMALTYPE");
        }
        returnType->setType("INTTYPE");

        return returnType;
    }

    if (leftType->getType() != rightType->getType())
    {
        throwSemanticError(line, "Mismatched types found with operator '" + op + "'.");
        return nullptr;
    }

    return leftType;
}
void BinaryExprNode::traverseBinaryBinary(std::string &ir, std::string &newType, LLVMInfo &llvmInfo, bool global, std::string prefix, std::string bundleName)
{
    BinaryExprNode *leftIdentifier, *rightIdentifier;
    leftIdentifier = static_cast<BinaryExprNode *>(left.get());
    rightIdentifier = static_cast<BinaryExprNode *>(right.get());

    leftIdentifier->traverseBinary(ir, newType, llvmInfo, global, prefix, bundleName);
    std::string l = std::to_string(llvmInfo.getCurrentTempVar());
    if (leftIdentifier->getOperandType() != operandType)
    {
        coerceValue(ir, llvmInfo, std::to_string(llvmInfo.getNextTempVar()), std::to_string(llvmInfo.getNextTempVar()), std::to_string(llvmInfo.getCurrentTempVar()), leftIdentifier->getOperandType(), operandType, true);
        l = std::to_string(llvmInfo.getCurrentTempVar());
    }

    rightIdentifier->traverseBinary(ir, newType, llvmInfo, global, prefix, bundleName);
    std::string r = std::to_string(llvmInfo.getCurrentTempVar());
    if (rightIdentifier->getOperandType() != operandType)
    {
        coerceValue(ir, llvmInfo, std::to_string(llvmInfo.getNextTempVar()), std::to_string(llvmInfo.getNextTempVar()), std::to_string(llvmInfo.getCurrentTempVar()), rightIdentifier->getOperandType(), operandType, true);
        r = std::to_string(llvmInfo.getCurrentTempVar());
    }

    if (op == "/")
        checkForDivisionByZero("%" + r, operandType, ir);
    if (op == "^")
    {
        if (operandType == "INTTYPE")
            ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = " + "call i32 @pow_int(i32 %" + l + ", i32 %" + r + ")\n";
        else if (operandType == "DECIMALTYPE")
            ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = " + "call double @pow_double(double %" + l + ", double %" + r + ")\n";
    }
    else
        ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = " + mapOperatorIR(op, operandType) + " " + mapTypeIR(operandType) + " %" + l + ", %" + r + "\n";

    llvmInfo.addTempVar({op, std::to_string(llvmInfo.getPreviousTempVar()), std::to_string(llvmInfo.getCurrentTempVar())});
}
void BinaryExprNode::traverseBinaryExpr(std::string &ir, std::string &newType, LLVMInfo &llvmInfo, bool global, std::string prefix, std::string bundleName)
{
    auto *leftIdentifier = static_cast<BinaryExprNode *>(left.get());
    leftIdentifier->traverseBinary(ir, newType, llvmInfo, global, prefix, bundleName);

    if (leftIdentifier->getOperandType() != operandType)
    {
        coerceValue(ir, llvmInfo, std::to_string(llvmInfo.getNextTempVar()), std::to_string(llvmInfo.getNextTempVar()), std::to_string(llvmInfo.getCurrentTempVar()), leftIdentifier->getOperandType(), operandType, true);
    }

    std::string l = std::to_string(llvmInfo.getCurrentTempVar());
    std::string r;

    if (auto *rightIdentifier = dynamic_cast<UnaryExprNode *>(right.get()))
    {
        rightIdentifier->traverseUnary(ir, newType, llvmInfo, global, prefix, bundleName);
        r = "%" + std::to_string(llvmInfo.getCurrentTempVar());

        if (rightIdentifier->getOperandType() != operandType)
        {
            coerceValue(ir, llvmInfo, std::to_string(llvmInfo.getNextTempVar()), std::to_string(llvmInfo.getNextTempVar()), std::to_string(llvmInfo.getCurrentTempVar()), rightIdentifier->getOperandType(), operandType, true);
            r = "%" + std::to_string(llvmInfo.getCurrentTempVar());
        }
    }
    else if (auto *rightIdentifier = dynamic_cast<CallExprNode *>(right.get()))
    {
        rightIdentifier->mapToIR(ir, llvmInfo, false, prefix, bundleName);

        if (rightIdentifier->getReturnType() != operandType)
        {
            coerceValue(ir, llvmInfo, std::to_string(llvmInfo.getNextTempVar()), std::to_string(llvmInfo.getNextTempVar()), std::to_string(llvmInfo.getCurrentTempVar()), rightIdentifier->getReturnType(), operandType, true);
        }

        r = "%" + std::to_string(llvmInfo.getCurrentTempVar());
    }
    else if (auto *rightIdentifier = dynamic_cast<IdentifierNode *>(right.get()))
    {
        std::vector<std::string> loadedVars;
        rightIdentifier->loadVariables(ir, operandType, loadedVars, llvmInfo, global, prefix);
        r = "%" + std::to_string(llvmInfo.getCurrentTempVar());
    }
    else
    {
        right->mapToIR(r, llvmInfo, false, prefix, bundleName);
        coerceLiteral(r, operandType);
    }

    if (op == "/")
        checkForDivisionByZero(r, operandType, ir);
    if (op == "^")
    {
        if (operandType == "INTTYPE")
            ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = " + "call i32 @pow_int(i32 %" + l + ", i32 " + r + ")\n";
        else if (operandType == "DECIMALTYPE")
            ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = " + "call double @pow_double(double %" + l + ", double " + r + ")\n";
    }
    else
        ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = " + mapOperatorIR(op, operandType) + " " + mapTypeIR(operandType) + " %" + l + ", " + r + "\n";

    llvmInfo.addTempVar({op, std::to_string(llvmInfo.getCurrentTempVar()), r});
}
void BinaryExprNode::traverseExprBinary(std::string &ir, std::string &newType, LLVMInfo &llvmInfo, bool global, std::string prefix, std::string bundleName)
{
    auto *rightIdentifier = static_cast<BinaryExprNode *>(right.get());
    rightIdentifier->traverseBinary(ir, newType, llvmInfo, global, prefix, bundleName);

    if (rightIdentifier->getOperandType() != operandType)
    {
        coerceValue(ir, llvmInfo, std::to_string(llvmInfo.getNextTempVar()), std::to_string(llvmInfo.getNextTempVar()), std::to_string(llvmInfo.getCurrentTempVar()), rightIdentifier->getOperandType(), operandType, true);
    }

    std::string r = std::to_string(llvmInfo.getCurrentTempVar());
    std::string l;
    if (auto *leftIdentifier = dynamic_cast<UnaryExprNode *>(left.get()))
    {
        leftIdentifier->traverseUnary(ir, newType, llvmInfo, global, prefix, bundleName);

        if (leftIdentifier->getOperandType() != operandType)
            coerceValue(ir, llvmInfo, std::to_string(llvmInfo.getNextTempVar()), std::to_string(llvmInfo.getNextTempVar()), std::to_string(llvmInfo.getCurrentTempVar()), leftIdentifier->getOperandType(), operandType, true);

        l = "%" + std::to_string(llvmInfo.getCurrentTempVar());
    }
    else if (auto *leftIdentifier = dynamic_cast<CallExprNode *>(left.get()))
    {
        leftIdentifier->mapToIR(ir, llvmInfo, false, prefix, bundleName);

        if (leftIdentifier->getReturnType() != operandType)
            coerceValue(ir, llvmInfo, std::to_string(llvmInfo.getNextTempVar()), std::to_string(llvmInfo.getNextTempVar()), std::to_string(llvmInfo.getCurrentTempVar()), leftIdentifier->getReturnType(), operandType, true);

        l = "%" + std::to_string(llvmInfo.getCurrentTempVar());
    }
    else if (auto *leftIdentifier = dynamic_cast<IdentifierNode *>(left.get()))
    {
        std::vector<std::string> loadedVars;
        leftIdentifier->loadVariables(ir, operandType, loadedVars, llvmInfo, global, prefix);
        l = "%" + std::to_string(llvmInfo.getCurrentTempVar());
    }
    else
    {
        left->mapToIR(l, llvmInfo, false, prefix, bundleName);
        coerceLiteral(l, operandType);
    }

    if (op == "/")
        checkForDivisionByZero("%" + r, operandType, ir);
    if (op == "^")
    {
        if (operandType == "INTTYPE")
            ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = " + "call i32 @pow_int(i32 " + l + ", i32 %" + r + ")\n";
        else if (operandType == "DECIMALTYPE")
            ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = " + "call double @pow_double(double " + l + ", double %" + r + ")\n";
    }
    else
        ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = " + mapOperatorIR(op, operandType) + " " + mapTypeIR(operandType) + " " + l + ", %" + r + "\n";

    llvmInfo.addTempVar({op, l, r});
}
void BinaryExprNode::traverseExrpExpr(std::string &ir, std::string &newType, LLVMInfo &llvmInfo, bool global, std::string prefix, std::string bundleName)
{
    std::string l, r;

    if (auto *leftIdentifier = dynamic_cast<UnaryExprNode *>(left.get()))
    {
        leftIdentifier->traverseUnary(ir, newType, llvmInfo, global, bundleName);

        if (leftIdentifier->getOperandType() != operandType)
            coerceValue(ir, llvmInfo, std::to_string(llvmInfo.getNextTempVar()), std::to_string(llvmInfo.getNextTempVar()), std::to_string(llvmInfo.getCurrentTempVar()), leftIdentifier->getOperandType(), operandType, true);

        l = "%" + std::to_string(llvmInfo.getCurrentTempVar());
    }
    else if (auto *leftIdentifier = dynamic_cast<CallExprNode *>(left.get()))
    {
        leftIdentifier->mapToIR(ir, llvmInfo, false, prefix, bundleName);

        if (leftIdentifier->getReturnType() != operandType)
            coerceValue(ir, llvmInfo, std::to_string(llvmInfo.getNextTempVar()), std::to_string(llvmInfo.getNextTempVar()), std::to_string(llvmInfo.getCurrentTempVar()), leftIdentifier->getReturnType(), operandType, true);

        l = "%" + std::to_string(llvmInfo.getCurrentTempVar());
    }
    else if (auto *leftIdentifier = dynamic_cast<IdentifierNode *>(left.get()))
    {
        std::vector<std::string> loadedVars;
        leftIdentifier->loadVariables(ir, operandType, loadedVars, llvmInfo, global, prefix);
        l = "%" + std::to_string(llvmInfo.getCurrentTempVar());
    }
    else
    {
        left->mapToIR(l, llvmInfo, false, prefix, bundleName);
        coerceLiteral(l, operandType);
    }

    if (auto *rightIdentifier = dynamic_cast<UnaryExprNode *>(right.get()))
    {
        rightIdentifier->traverseUnary(ir, newType, llvmInfo, global, prefix, bundleName);

        if (rightIdentifier->getOperandType() != operandType)
            coerceValue(ir, llvmInfo, std::to_string(llvmInfo.getNextTempVar()), std::to_string(llvmInfo.getNextTempVar()), std::to_string(llvmInfo.getCurrentTempVar()), rightIdentifier->getOperandType(), operandType, true);

        r = "%" + std::to_string(llvmInfo.getCurrentTempVar());
    }
    else if (auto *rightIdentifier = dynamic_cast<CallExprNode *>(right.get()))
    {
        rightIdentifier->mapToIR(ir, llvmInfo, false, prefix, bundleName);

        if (rightIdentifier->getReturnType() != operandType)
            coerceValue(ir, llvmInfo, std::to_string(llvmInfo.getNextTempVar()), std::to_string(llvmInfo.getNextTempVar()), std::to_string(llvmInfo.getCurrentTempVar()), rightIdentifier->getReturnType(), operandType, true);

        r = "%" + std::to_string(llvmInfo.getCurrentTempVar());
    }
    else if (auto *rightIdentifier = dynamic_cast<IdentifierNode *>(right.get()))
    {
        std::vector<std::string> loadedVars;
        rightIdentifier->loadVariables(ir, operandType, loadedVars, llvmInfo, global, prefix);

        r = "%" + std::to_string(llvmInfo.getCurrentTempVar());
    }
    else
    {
        right->mapToIR(r, llvmInfo, false, prefix, bundleName);
        coerceLiteral(r, operandType);
    }

    if (op == "/")
        checkForDivisionByZero(r, operandType, ir);
    if (op == "^")
    {
        if (operandType == "INTTYPE")
            ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = " + "call i32 @pow_int(i32 " + l + ", i32 " + r + ")\n";
        else if (operandType == "DECIMALTYPE")
            ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = " + "call double @pow_double(double " + l + ", double " + r + ")\n";
    }
    else
        ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = " + mapOperatorIR(op, operandType) + " " + mapTypeIR(operandType) + " " + l + ", " + r + "\n";
    llvmInfo.addTempVar({op, l, r});
}
void BinaryExprNode::traverseBinary(std::string &ir, std::string &newType, LLVMInfo &llvmInfo, bool global, std::string prefix, std::string bundleName)
{
    if (dynamic_cast<BinaryExprNode *>(left.get()) != nullptr || dynamic_cast<BinaryExprNode *>(right.get()) != nullptr)
    {
        if (dynamic_cast<BinaryExprNode *>(left.get()) != nullptr && dynamic_cast<BinaryExprNode *>(right.get()) != nullptr)
        {
            traverseBinaryBinary(ir, newType, llvmInfo, global, prefix, bundleName);
        }
        else if (dynamic_cast<BinaryExprNode *>(left.get()) != nullptr)
        {
            traverseBinaryExpr(ir, newType, llvmInfo, global, prefix, bundleName);
        }
        else if (dynamic_cast<BinaryExprNode *>(right.get()) != nullptr)
        {
            traverseExprBinary(ir, newType, llvmInfo, global, prefix, bundleName);
        }
    }
    else
    {
        traverseExrpExpr(ir, newType, llvmInfo, global, prefix, bundleName);
    }
}
void BinaryExprNode::storeValue(std::string &ir, std::string &newType, const std::string &assignmentName, const std::string &bundlePrefix, LLVMInfo &llvmInfo, bool global, std::string prefix, std::string bundleName)
{
    traverseBinary(ir, newType, llvmInfo, global, prefix, bundleName);

    if (global)
    {
        if (operandType != newType)
        {
            coerceValue(ir, llvmInfo, assignmentName, std::to_string(llvmInfo.getNextTempVar()), std::to_string(llvmInfo.getCurrentTempVar()), operandType, newType, true);
        }

        ir += "store " + mapTypeIR(resultType) + " %" + std::to_string(llvmInfo.getCurrentTempVar()) + ", ptr @" + prefix + assignmentName + ", align " + mapNumBytesIR(resultType) + "\n";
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
                if (operandType != newType)
                {
                    coerceValue(ir, llvmInfo, assignmentName, std::to_string(llvmInfo.getNextTempVar()), std::to_string(llvmInfo.getCurrentTempVar()), operandType, newType, true);
                }

                ir += "store " + mapTypeIR(resultType) + " %" + std::to_string(llvmInfo.getCurrentTempVar()) + ", ptr %" + std::to_string(j + 1) + ", align " + mapNumBytesIR(resultType) + "\n";
                break;
            }
        }

        if (!globalVar)
            break;
    }

    if (globalVar)
    {
        if (operandType != newType)
        {
            coerceValue(ir, llvmInfo, assignmentName, std::to_string(llvmInfo.getNextTempVar()), std::to_string(llvmInfo.getCurrentTempVar()), operandType, newType, true);
        }

        ir += "store " + mapTypeIR(resultType) + " %" + std::to_string(llvmInfo.getCurrentTempVar()) + ", ptr @" + prefix + assignmentName + ", align " + mapNumBytesIR(resultType) + "\n";
    }
}

UnaryExprNode::UnaryExprNode(std::string op, std::unique_ptr<Node> right, int line)
{
    this->op = op;
    this->right = std::move(right);
    this->line = line;
}
UnaryExprNode::~UnaryExprNode()
{
}
std::string UnaryExprNode::getOperandType() const
{
    return operandType;
}
std::string UnaryExprNode::getResultType() const
{
    return resultType;
}
void UnaryExprNode::print(int depth) const
{
    std::string depthTabs = repeat_string("\t", depth);
    std::cout << depthTabs << "UnaryExpressionNode: " << op << std::endl;
    std::cout << depthTabs << "Operand Type: " << getDataTypeStr(operandType) << std::endl;
    std::cout << depthTabs << "Result Type: " << getDataTypeStr(resultType) << std::endl;
    std::cout << depthTabs << "\tRight:" << std::endl;
    right->print(depth + 2);
}
void UnaryExprNode::lookForCallExprs(SemanticsInfo &semanticsInfo, std::string bundleName)
{
    right->lookForCallExprs(semanticsInfo, bundleName);
}
bool UnaryExprNode::checkType(SemanticsInfo &semanticsInfo, TypeNode *type, std::string bundleName)
{
    std::unique_ptr<TypeNode> rightType = right->inferType(semanticsInfo, bundleName);
    if (((op == "!" || op == "not") && type->getType() != "BOOLTYPE"))
    {
        throwSemanticError(line, "Unexpected types used with operator '" + op + "'.");
        return false;
    }
    if ((op == "+" || op == "-") && (type->getType() != "INTTYPE" && type->getType() != "DECIMALTYPE"))
    {
        throwSemanticError(line, "Unexpected types used with operator '" + op + "'.");
        return false;
    }

    if (((op == "!" || op == "not") && rightType->getType() != "BOOLTYPE"))
    {
        throwSemanticError(line, "Unexpected types used with operator '" + op + "'.");
        return false;
    }
    if ((op == "+" || op == "-") && (rightType->getType() != "INTTYPE" && rightType->getType() != "DECIMALTYPE"))
    {
        throwSemanticError(line, "Unexpected types used with operator '" + op + "'.");
        return false;
    }

    right->checkType(semanticsInfo, type, bundleName);
    this->operandType = right->inferType(semanticsInfo, bundleName)->getType();
    this->resultType = type->getType();

    return true;
}
std::unique_ptr<TypeNode> UnaryExprNode::inferType(SemanticsInfo &semanticsInfo, std::string bundleName)
{
    std::unique_ptr<TypeNode> rightType = right->inferType(semanticsInfo, bundleName);
    std::unique_ptr<TypeNode> inferredType = std::make_unique<TypeNode>();

    if ((op == "!" || op == "not") && rightType->getType() != "BOOLTYPE")
    {
        throwSemanticError(line, "Unexpected types used with operator '" + op + "'.");
        return nullptr;
    }
    if ((op == "+" || op == "-") && (rightType->getType() != "INTTYPE" && rightType->getType() != "DECIMALTYPE"))
    {
        throwSemanticError(line, "Unexpected types used with operator '" + op + "'.");
        return nullptr;
    }

    if (op == "!" || op == "not")
    {
        inferredType->setType("BOOLTYPE");
        return inferredType;
    }

    return rightType;
}
void UnaryExprNode::traverseBinaryOrUnary(std::string &ir, std::string &newType, LLVMInfo &llvmInfo, bool global, std::string prefix, std::string bundleName)
{
    if (auto *rightIdentifier = dynamic_cast<UnaryExprNode *>(right.get()))
        rightIdentifier->traverseUnary(ir, newType, llvmInfo, global, prefix, bundleName);
    if (auto *rightIdentifier = dynamic_cast<BinaryExprNode *>(right.get()))
        rightIdentifier->traverseBinary(ir, newType, llvmInfo, global, prefix, bundleName);

    if (op == "-")
    {
        if (operandType == "INTTYPE")
            ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = sub " + mapTypeIR(operandType) + " 0, %" + std::to_string(llvmInfo.getCurrentTempVar()) + "\n";
        if (operandType == "DECIMALTYPE")
            ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = fneg " + mapTypeIR(operandType) + " %" + std::to_string(llvmInfo.getCurrentTempVar()) + "\n";
    }
    else if (op != "+")
    {
        ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = xor " + mapTypeIR(operandType) + " %" + std::to_string(llvmInfo.getCurrentTempVar()) + ", true\n";
    }
    llvmInfo.addTempVar({op, "%" + std::to_string(llvmInfo.getCurrentTempVar())});
}
void UnaryExprNode::traverseCallExpr(std::string &ir, std::string &newType, LLVMInfo &llvmInfo, bool global, std::string prefix, std::string bundleName)
{
    auto *rightIdentifier = static_cast<CallExprNode *>(right.get());
    rightIdentifier->mapToIR(ir, llvmInfo, false, prefix, bundleName);

    if (rightIdentifier->getReturnType() != operandType)
        coerceValue(ir, llvmInfo, std::to_string(llvmInfo.getNextTempVar()), std::to_string(llvmInfo.getNextTempVar()), std::to_string(llvmInfo.getCurrentTempVar()), rightIdentifier->getReturnType(), operandType, true);

    std::string r = "%" + std::to_string(llvmInfo.getCurrentTempVar());

    if (op == "-")
    {
        if (operandType == "INTTYPE")
            ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = sub " + mapTypeIR(operandType) + " 0, " + r + "\n";
        if (operandType == "DECIMALTYPE")
            ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = fneg " + mapTypeIR(operandType) + " " + r + "\n";
    }
    else if (op != "+")
        ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = xor " + mapTypeIR(operandType) + " " + r + ", true\n";
    llvmInfo.addTempVar({op, r});
}
void UnaryExprNode::traverseIdentifier(std::string &ir, std::string &newType, LLVMInfo &llvmInfo, bool global, std::string prefix, std::string bundleName)
{
    auto *rightIdentifier = static_cast<IdentifierNode *>(right.get());
    std::vector<std::string> loadedVars;
    rightIdentifier->loadVariables(ir, operandType, loadedVars, llvmInfo, global, prefix);
    std::string r = "%" + std::to_string(llvmInfo.getCurrentTempVar());

    if (op == "-")
    {
        if (operandType == "INTTYPE")
            ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = sub " + mapTypeIR(operandType) + " 0, " + r + "\n";
        if (operandType == "DECIMALTYPE")
            ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = fneg " + mapTypeIR(operandType) + " " + r + "\n";
    }
    else if (op != "+")
        ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = xor " + mapTypeIR(operandType) + " " + r + ", true\n";
    llvmInfo.addTempVar({op, r});
}
void UnaryExprNode::traverseLiteral(std::string &ir, std::string &newType, LLVMInfo &llvmInfo, bool global, std::string prefix, std::string bundleName)
{
    std::string r;
    right->mapToIR(r, llvmInfo, false, prefix, bundleName);

    if (op == "-")
    {
        if (operandType == "INTTYPE")
            ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = sub " + mapTypeIR(operandType) + " 0, " + r + "\n";
        if (operandType == "DECIMALTYPE")
            ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = fneg " + mapTypeIR(operandType) + " " + r + "\n";
    }
    else if (op != "+")
        ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = xor " + mapTypeIR(operandType) + " " + r + ", true\n";
    llvmInfo.addTempVar({op, r});
}
void UnaryExprNode::traverseUnary(std::string &ir, std::string &newType, LLVMInfo &llvmInfo, bool global, std::string prefix, std::string bundleName)
{
    if (dynamic_cast<BinaryExprNode *>(right.get()) != nullptr || dynamic_cast<UnaryExprNode *>(right.get()) != nullptr)
    {
        traverseBinaryOrUnary(ir, newType, llvmInfo, global, prefix, bundleName);
    }
    else if (dynamic_cast<CallExprNode *>(right.get()))
    {
        traverseCallExpr(ir, newType, llvmInfo, global, prefix, bundleName);
    }
    else if (dynamic_cast<IdentifierNode *>(right.get()))
    {
        traverseIdentifier(ir, newType, llvmInfo, global, prefix, bundleName);
    }
    else
    {
        traverseLiteral(ir, newType, llvmInfo, global, prefix, bundleName);
    }
}
void UnaryExprNode::storeValue(std::string &ir, std::string &newType, const std::string &assignmentName, const std::string &bundlePrefix, LLVMInfo &llvmInfo, bool global, std::string prefix, std::string bundleName)
{
    traverseUnary(ir, newType, llvmInfo, global, prefix);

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

            if (tempVarMap[i][j].size() == 2 && ((tempVarMap[i][j][0] == assignmentName && tempVarMap[i][j][1] == "ptr") || (tempVarMap[i][j][0] == assignmentName && tempVarMap[i][j][1] == bundlePrefix + "ptr") || (bundlePrefix == "self" && tempVarMap[i][j][0] == assignmentName && tempVarMap[i][j][1] == "selfptr")))
            {
                globalVar = false;

                if (operandType != newType)
                    coerceValue(ir, llvmInfo, assignmentName, std::to_string(llvmInfo.getNextTempVar()), std::to_string(llvmInfo.getCurrentTempVar()), operandType, newType, true);

                ir += "store " + mapTypeIR(resultType) + " %" + std::to_string(llvmInfo.getCurrentTempVar()) + ", ptr %" + std::to_string(j + 1) + ", align " + mapNumBytesIR(resultType) + "\n";
                break;
            }
        }

        if (!globalVar)
            break;
    }

    if (globalVar)
    {
        if (operandType != newType)
            coerceValue(ir, llvmInfo, assignmentName, std::to_string(llvmInfo.getNextTempVar()), std::to_string(llvmInfo.getCurrentTempVar()), operandType, newType, true);

        ir += "store " + mapTypeIR(resultType) + " %" + std::to_string(llvmInfo.getCurrentTempVar()) + ", ptr @" + prefix + assignmentName + ", align " + mapNumBytesIR(resultType) + "\n";
    }
}
