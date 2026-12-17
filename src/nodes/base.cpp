#include "compiler/node.h"

void throwLexicalError(int line, std::string message)
{
    throw LexicalError(RootNode::getCurrentFile() + " - Lexical Error on line " + std::to_string(line) + ": " + message);
}

void throwSyntaxError(int line, std::string message)
{
    throw SyntaxError(RootNode::getCurrentFile() + " - Syntax Error on line " + std::to_string(line) + ": " + message);
}

void throwSemanticWarning(int line, std::string message)
{
    std::cout << "\033[38;5;208m";
    std::cout << RootNode::getCurrentFile() << " - Warning on line " << line << ": ";
    std::cerr << "\033[0m";
    std::cout << message << std::endl;
}

void throwSemanticError(int line, std::string message)
{
    throw SemanticError(RootNode::getCurrentFile() + " - Semantic Error on line " + std::to_string(line) + ": " + message);
}

std::string repeat_string(const std::string &input, size_t num)
{
    std::string result;
    result.reserve(input.size() * num);

    while (num--)
    {
        result += input;
    }
    return result;
}

std::string getDataTypeStr(const std::string &str)
{
    if (str == "CHARTYPE")
        return "char";
    if (str == "STRINGTYPE")
        return "string";
    if (str == "INTTYPE")
        return "int";
    if (str == "DECIMALTYPE")
        return "decimal";
    if (str == "BOOLTYPE")
        return "bool";
    if (str == "INFER")
        return "infer";

    if (str.substr(0, 7) == "BORROW.")
        return "borrow " + getDataTypeStr(str.substr(7));

    return str;
}

bool isDataType(const std::string &type)
{
    return (type == "INTTYPE" || type == "DECIMALTYPE" || type == "CHARTYPE" || type == "BOOLTYPE");
}

std::string mapTypeIR(const std::string &type)
{
    if (type == "CHARTYPE")
        return "i8";
    if (type == "INTTYPE")
        return "i32";
    if (type == "DECIMALTYPE")
        return "double";
    if (type == "BOOLTYPE")
        return "i1";
    if (type == "void")
        return type;

    return "%" + type;
}

std::string mapNumBytesIR(const std::string &type)
{
    if (type == "CHARTYPE")
        return "1";
    if (type == "INTTYPE")
        return "4";
    if (type == "DECIMALTYPE")
        return "8";
    if (type == "BOOLTYPE")
        return "1";

    return "8";
}

bool canCoerce(std::string origType, std::string newType)
{
    if (origType == "INTTYPE" && newType == "DECIMALTYPE")
        return true;
    if (origType == "DECIMALTYPE" && newType == "INTTYPE")
        return true;
    if (origType == "CHARTYPE" && newType == "INTTYPE")
        return true;
    if (origType == "BOOLTYPE" && newType == "INTTYPE")
        return true;

    return false;
}

bool canCoerceLossy(std::string origType, std::string newType)
{
    if (origType == "DECIMALTYPE" && newType == "INTTYPE")
        return true;

    return false;
}

bool canCoerceLossless(std::string origType, std::string newType)
{
    if (origType == "INTTYPE" && newType == "DECIMALTYPE")
        return true;

    if (origType == "CHARTYPE" && newType == "INTTYPE")
        return true;

    if (origType == "BOOLTYPE" && newType == "INTTYPE")
        return true;

    return false;
}

std::string mapOperatorIR(const std::string &op, const std::string &type)
{
    if (op == "+")
    {
        if (type == "INTTYPE")
            return "add nsw";
        if (type == "DECIMALTYPE")
            return "fadd";
    }
    if (op == "-")
    {
        if (type == "INTTYPE")
            return "sub";
        if (type == "DECIMALTYPE")
            return "fsub";
    }
    if (op == "*")
    {
        if (type == "INTTYPE")
            return "mul";
        if (type == "DECIMALTYPE")
            return "fmul";
    }
    if (op == "/")
    {
        if (type == "INTTYPE")
            return "sdiv";
        if (type == "DECIMALTYPE")
            return "fdiv";
    }
    if (op == "%")
    {
        if (type == "INTTYPE")
            return "srem";
        if (type == "DECIMALTYPE")
            return "frem";
    }
    if (op == "==")
    {
        if (type == "DECIMALTYPE")
            return "fcmp oeq";
        else
            return "icmp eq";
    }
    if (op == "!=")
    {
        if (type == "DECIMALTYPE")
            return "fcmp one";
        else
            return "icmp ne";
    }
    if (op == "<")
    {
        if (type == "DECIMALTYPE")
            return "fcmp olt";
        else
            return "icmp slt";
    }
    if (op == "<=")
    {
        if (type == "DECIMALTYPE")
            return "fcmp ole";
        else
            return "icmp sle";
    }
    if (op == ">")
    {
        if (type == "DECIMALTYPE")
            return "fcmp ogt";
        else
            return "icmp sgt";
    }
    if (op == ">=")
    {
        if (type == "DECIMALTYPE")
            return "fcmp oge";
        else
            return "icmp sge";
    }
    if (op == "and" || op == "&&")
        return "and";
    if (op == "or" || op == "||")
        return "or";

    return op;
}

bool checkTempVarInScope(std::string currentTempVar, int &outOfScope)
{
    if (currentTempVar.substr(0, 7) == ".ifnode" || currentTempVar.substr(0, 11) == ".elseifnode" || currentTempVar.substr(0, 9) == ".elsenode" || currentTempVar.substr(0, 10) == ".whilenode")
        outOfScope -= 1;
    if (currentTempVar.substr(0, 9) == ".endScope")
        outOfScope += 1;
    if (outOfScope > 0)
        return false;

    return true;
}

void coerceValue(std::string &ir, LLVMInfo &llvmInfo, std::string name, std::string newTempName, std::string oldTempName, std::string origType, std::string newType, bool isExpression)
{
    if (origType == "INTTYPE")
    {
        if (newType == "DECIMALTYPE")
            ir += "%" + newTempName + " = sitofp i32 %" + oldTempName + " to double\n";
        else if (newType == "CHARTYPE" && !isExpression)
            ir += "%" + newTempName + " = trunc i32 %" + oldTempName + " to i8\n";
        else if (newType == "BOOLTYPE" && !isExpression)
            ir += "%" + newTempName + " = icmp ne i32 %" + oldTempName + ", 0\n";
        else
            return;
    }
    else if (origType == "DECIMALTYPE" && newType == "INTTYPE")
        ir += "%" + newTempName + " = fptosi double %" + oldTempName + " to i32\n";
    else if (origType == "CHARTYPE" && newType == "INTTYPE" && !isExpression)
        ir += "%" + newTempName + " = zext i8 %" + oldTempName + " to i32\n";
    else if (origType == "BOOLTYPE" && newType == "INTTYPE" && !isExpression)
        ir += "%" + newTempName + " = zext i1 %" + oldTempName + " to i32\n";
    else
        return;

    llvmInfo.addTempVar({name, origType, newType});
}

std::string getPtrTempVariableFromName(LLVMInfo &llvmInfo, std::string name, std::string bundle, bool global)
{
    if (global)
        return "@" + name;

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

            if (tempVarMap[i][j].size() == 2 && ((tempVarMap[i][j][0] == name && tempVarMap[i][j][1] == "ptr") || (tempVarMap[i][j][0] == name && tempVarMap[i][j][1] == bundle + "ptr") || (bundle == "self" && tempVarMap[i][j][0] == name && tempVarMap[i][j][1] == "selfptr")))
                return "%" + std::to_string(j + 1);
        }

        if (!globalVar)
            break;
    }

    return "@" + name;
}

Node::Node()
{
}
int Node::getLine() const
{
    return line;
}

void Node::setLine(int line)
{
    this->line = line;
}

void Node::lookForCallExprs(SemanticsInfo &semanticsInfo, std::string bundleName)
{
}

bool Node::checkType(SemanticsInfo &semanticsInfo, const std::string &type, const std::string &typeMod, std::string bundleName)
{
    return true;
}
void Node::checkSemantics(SemanticsInfo &semanticsInfo, std::string bundleName)
{
}
std::string Node::inferType(SemanticsInfo &semanticsInfo, std::string bundleName)
{
    return "";
}
void Node::loadVariables(std::string &ir, std::string &newType, std::vector<std::string> &loadedVars, LLVMInfo &llvmInfo, bool global, std::string prefix)
{
}
void Node::storeValue(std::string &ir, std::string &newType, const std::string &assignmentName, const std::string &bundlePrefix, LLVMInfo &llvmInfo, bool global, std::string prefix, std::string bundleName)
{
}
std::string Node::getPtrTempVariable(LLVMInfo &llvmInfo, bool global)
{
    return "";
}
void Node::mapToIR(std::string &ir, LLVMInfo &llvmInfo, bool global, std::string prefix, std::string bundleName)
{
}

void Node::findReturnStmts(std::vector<Node *> &stmts)
{
}
bool Node::returnValueInPath()
{
    return false;
}

std::string RootNode::currentFile = "";
RootNode::RootNode()
{
    globalCode = nullptr;
}
RootNode::~RootNode()
{
}
std::string RootNode::getCurrentFile()
{
    return currentFile;
}
std::string RootNode::getFileName()
{
    return fileName;
}
std::string RootNode::getFileNameWDots()
{
    return fileNameWDots;
}
void RootNode::setFileName(std::string name)
{
    fileName = name;

    fileNameWDots = "";
    for (int i = 0; i < fileName.size() - 3; i++)
    {
        if (fileName[i] == '/' || fileName[i] == '\\')
            fileNameWDots += '.';
        else if (fileName[i] != ':')
            fileNameWDots += fileName[i];
    }
}
void RootNode::setCurrentFile(std::string name)
{
    currentFile = name;
}
void RootNode::addNode(std::unique_ptr<Node> node)
{
    children.push_back(std::move(node));
}
std::unique_ptr<Node> &RootNode::getGlobalCode()
{
    return globalCode;
}
void RootNode::setGlobalCode(std::unique_ptr<Node> block)
{
    globalCode = std::move(block);
}
std::vector<std::unique_ptr<Node>> &RootNode::getChildren()
{
    return children;
}
void RootNode::print(int depth) const
{
    std::cout << "RootNode: " + fileName << std::endl;
    for (const std::unique_ptr<Node> &node : children)
    {
        node->print(depth + 1);
        std::cout << std::endl;
    }
}
void RootNode::checkSemantics(SemanticsInfo &semanticsInfo, std::string bundleName)
{
    semanticsInfo.addVisibleScope();

    std::vector<AssignNode *> assignments;
    for (std::unique_ptr<Node> &child : children)
    {
        if (auto *func = dynamic_cast<FuncNode *>(child.get()))
            func->addSignatureToTable(semanticsInfo, false);

        if (auto *bundle = dynamic_cast<BundleNode *>(child.get()))
            bundle->checkSemantics(semanticsInfo, bundleName);

        if (auto *block = dynamic_cast<BlockNode *>(child.get()))
        {
            for (std::unique_ptr<Node> &stmt : block->getStatements())
            {
                if (auto *assignment = dynamic_cast<AssignNode *>(stmt.get()))
                {
                    assignment->checkSemantics(semanticsInfo, bundleName);
                    assignments.push_back(assignment);
                }
            }
        }
    }

    for (int i = semanticsInfo.getVisibleScope().size() - 1; i >= 0; i--)
    {
        auto &symbols = semanticsInfo.getScope(semanticsInfo.getVisibleScope()[i]).getSymbols();
        auto it = symbols.begin();

        while (it != symbols.end())
        {
            Symbol *raw = it->get();
            if (raw == nullptr)
            {
                ++it;
                continue;
            }

            if (dynamic_cast<FuncSymbol *>(raw) || dynamic_cast<BundleSymbol *>(raw))
                it = symbols.erase(it);
            else
                ++it;
        }
    }

    for (std::unique_ptr<Node> &child : children)
    {
        if (auto *block = dynamic_cast<BlockNode *>(child.get()))
        {
            for (std::unique_ptr<Node> &stmt : block->getStatements())
            {
                if (dynamic_cast<AssignNode *>(stmt.get()) == nullptr)
                    stmt->checkSemantics(semanticsInfo, bundleName);
            }
        }

        if (auto *bundle = dynamic_cast<BundleNode *>(child.get()))
            bundle->checkSemantics(semanticsInfo, bundleName);

        if (auto *func = dynamic_cast<FuncNode *>(child.get()))
            func->checkSemantics(semanticsInfo, bundleName);
    }

    for (AssignNode *assign : assignments)
        assign->lookForCallExprs(semanticsInfo, bundleName);
}

void RootNode::sendWarnings(std::unordered_map<std::string, Scope> &symbolTable)
{
    for (auto &[_, scope] : symbolTable)
    {
        for (std::unique_ptr<Symbol> &symbol : scope.getSymbols())
        {
            if (!symbol->isUsed())
                if (symbol->getType() == "VAR")
                    throwSemanticWarning(symbol->getLine(), "Unused variable '" + symbol->getName() + "' found.");
                else if (symbol->getType() == "FUNC")
                {
                    auto *derivedSymbol = static_cast<FuncSymbol *>(symbol.get());
                    std::string errorMsg = "Unused function " + symbol->getName() + "(";
                    for (int i = 0; i < derivedSymbol->getNumParameters(); i++)
                        if (i == derivedSymbol->getNumParameters() - 1)
                            errorMsg += getDataTypeStr(derivedSymbol->getParameters()[i]);
                        else
                            errorMsg += getDataTypeStr(derivedSymbol->getParameters()[i]) + ", ";
                    throwSemanticWarning(symbol->getLine(), errorMsg + ")");
                }
            if (symbol->getType() == "FUNC")
            {
                auto *derivedSymbol = static_cast<FuncSymbol *>(symbol.get());
                if (!derivedSymbol->hasReturn() && getDataTypeStr(derivedSymbol->getDataType()) != "void")
                    throwSemanticWarning(derivedSymbol->getLine(), "Function '" + symbol->getName() + "' returns '" + getDataTypeStr(derivedSymbol->getDataType()) + "' but return statement not found.");
            }
        }
    }
}

template <typename T>
LiteralNode<T>::LiteralNode(T value, std::string type, int line)
{
    this->value = value;
    this->type = type;
}

template <typename T>
LiteralNode<T>::~LiteralNode()
{
}

template <typename T>
void LiteralNode<T>::print(int depth) const
{
    std::string depthTabs = repeat_string("\t", depth);
    std::cout << depthTabs << "LiteralNode: " << value << std::endl;
}

template <typename T>
bool LiteralNode<T>::checkType(SemanticsInfo &semanticsInfo, const std::string &type, const std::string &typeMod, std::string bundleName)
{
    if (this->type == "CHAR" && type == "CHARTYPE")
        return true;
    if (this->type == "STRING" && type == "STRINGTYPE")
        return true;
    if (this->type == "INT" && type == "INTTYPE")
        return true;
    if (this->type == "DECIMAL" && type == "DECIMALTYPE")
        return true;
    if (this->type == "BOOL" && type == "BOOLTYPE")
        return true;

    return false;
}

template <typename T>
std::string LiteralNode<T>::inferType(SemanticsInfo &semanticsInfo, std::string bundleName)
{
    if constexpr (std::is_same_v<T, int>)
        return "INTTYPE";
    if constexpr (std::is_same_v<T, double>)
        return "DECIMALTYPE";
    if constexpr (std::is_same_v<T, char>)
        return "CHARTYPE";
    if constexpr (std::is_same_v<T, bool>)
        return "BOOLTYPE";

    return "";
}

template <typename T>
void LiteralNode<T>::storeValue(std::string &ir, std::string &newType, const std::string &assignmentName, const std::string &bundlePrefix, LLVMInfo &llvmInfo, bool global, std::string prefix, std::string bundleName)
{
    global = (bundlePrefix.size() != 0) ? false : global;
    std::string localOrGlobal;
    std::string name = assignmentName;

    if (global)
        localOrGlobal = "@";
    else
    {
        bool globalVar = true;
        auto tempVarMap = llvmInfo.getTempVars();
        for (int i = tempVarMap.size() - 1; i >= 0; i--)
        {
            for (int j = tempVarMap[i].size() - 1; j >= 0; j--)
            {
                if (tempVarMap[i][j].size() == 2 && ((bundlePrefix == "" && tempVarMap[i][j][0] == assignmentName && tempVarMap[i][j][1] == "ptr")) || (tempVarMap[i][j][0] == assignmentName && tempVarMap[i][j][1] == bundlePrefix + "ptr") || (bundlePrefix == "self" && tempVarMap[i][j][0] == assignmentName && tempVarMap[i][j][1] == "selfptr"))
                {
                    globalVar = false;
                    localOrGlobal = "%";
                    name = std::to_string(j + 1);
                    break;
                }
            }

            if (!globalVar)
                break;
        }

        if (globalVar)
            localOrGlobal = "@";
    }

    if (name.substr(0, 7) == ".return")
        localOrGlobal = "%";

    if (localOrGlobal == "@")
        name = prefix + name;

    if constexpr (std::is_same_v<T, int>)
    {
        if (newType == "DECIMALTYPE")
            ir += "store double " + std::to_string(static_cast<double>(value)) + ", ptr " + localOrGlobal + name + ", align 8\n";
        else if (newType == "CHARTYPE")
            ir += "store i8 " + std::to_string(static_cast<char>(value)) + ", ptr " + localOrGlobal + name + ", align 1\n";
        else if (newType == "BOOLTYPE")
            ir += "store i1 " + std::to_string(static_cast<bool>(value)) + ", ptr " + localOrGlobal + name + ", align 1\n";
        else
            ir += "store i32 " + std::to_string(value) + ", ptr " + localOrGlobal + name + ", align 4\n";
    }
    if constexpr (std::is_same_v<T, double>)
    {
        if (newType == "INTTYPE")
            ir += "store i32 " + std::to_string(static_cast<int>(value)) + ", ptr " + localOrGlobal + name + ", align 4\n";
        else
            ir += "store double " + std::to_string(value) + ", ptr " + localOrGlobal + name + ", align 8\n";
    }
    if constexpr (std::is_same_v<T, char>)
        if (newType == "INTTYPE")
            ir += "store i32 " + std::to_string(static_cast<int>(value)) + ", ptr " + localOrGlobal + name + ", align 4\n";
        else
            ir += "store i8 " + std::to_string(static_cast<char>(value)) + ", ptr " + localOrGlobal + name + ", align 1\n";
    if constexpr (std::is_same_v<T, bool>)
        if (newType == "INTTYPE")
            ir += "store i32 " + std::to_string(static_cast<int>(value)) + ", ptr " + localOrGlobal + name + ", align 4\n";
        else
            ir += "store i1 " + std::to_string(static_cast<bool>(value)) + ", ptr " + localOrGlobal + name + ", align 1\n";
}

template <typename T>
void LiteralNode<T>::mapToIR(std::string &ir, LLVMInfo &llvmInfo, bool global, std::string prefix, std::string bundleName)
{
    if constexpr (std::is_same_v<T, int>)
        ir += std::to_string(value);
    if constexpr (std::is_same_v<T, double>)
        ir += std::to_string(value);
    if constexpr (std::is_same_v<T, char>)
        ir += std::to_string(static_cast<int>(value));
    if constexpr (std::is_same_v<T, bool>)
        ir += std::to_string(static_cast<int>(value));
}

template class LiteralNode<bool>;
template class LiteralNode<char>;
template class LiteralNode<int>;
template class LiteralNode<float>;
template class LiteralNode<double>;
template class LiteralNode<std::string>;

ImportNode::ImportNode(std::string fileName, std::string moduleName)
{
    this->fileName = fileName;
    this->moduleName = moduleName;
}

ImportNode::~ImportNode()
{
}

void ImportNode::print(int depth) const
{
    std::string depthTabs = repeat_string("\t", depth);
    std::cout << depthTabs << "ImportNode: " << std::endl;
    std::cout << depthTabs << "\tFolder/File Name: " << fileName << std::endl;
    std::cout << depthTabs << "\tModule Name: " << moduleName << std::endl;
}

TypeNode::TypeNode()
{
}

TypeNode::TypeNode(std::string type, std::string mod)
{
    this->type = type;
    this->mod = mod;
}

TypeNode::~TypeNode()
{
}

std::string TypeNode::getType() const
{
    return this->type;
}

void TypeNode::setType(std::string type)
{
    this->type = type;
}

std::string TypeNode::getMod() const
{
    return this->mod;
}

void TypeNode::setMod(std::string mod)
{
    this->mod = mod;
}

void TypeNode::print(int depth) const
{
    std::string depthTabs = repeat_string("\t", depth);
    std::cout << depthTabs << "Type: " + type << std::endl;
}

IdentifierNode::IdentifierNode(std::string name, int line, std::string accessMod)
{
    this->name = name;
    this->line = line;
    this->accessModifier = accessMod;
    imported = false;
    this->type = std::make_unique<TypeNode>("", "");
}
IdentifierNode::IdentifierNode(std::string name, std::string type, int line, std::string accessMod)
{
    this->name = name;
    this->line = line;
    this->accessModifier = accessMod;
    imported = false;
    this->type = std::make_unique<TypeNode>("", "");

    if (type.find(" :: ") != std::string::npos)
    {
        this->type->setMod(type.substr(0, type.find(" :: ")));
        type = type.substr(type.find(" :: ") + 4);
    }

    if (type == "char")
        type = "CHARTYPE";
    else if (type == "int")
        type = "INTTYPE";
    else if (type == "decimal")
        type = "DECIMALTYPE";
    else if (type == "bool")
        type = "BOOLTYPE";
    else if (type == "infer")
        type = "INFER";

    this->type->setType(type);
}
IdentifierNode::~IdentifierNode()
{
}
std::string IdentifierNode::getName() const
{
    return name;
}
std::string IdentifierNode::getType() const
{
    return type->getType();
}
std::string IdentifierNode::getTypeMod() const
{
    return type->getMod();
}
std::string IdentifierNode::getAccessModifier() const
{
    return accessModifier;
}
void IdentifierNode::setName(std::string name)
{
    this->name = name;
}
void IdentifierNode::setType(std::string type)
{
    this->type->setType(type);
}
void IdentifierNode::setTypeMod(std::string typeMod)
{
    this->type->setMod(typeMod);
}
std::string IdentifierNode::getBundle()
{
    return bundle;
}
void IdentifierNode::setBundle(std::string bundle)
{
    this->bundle = bundle;
}
std::string IdentifierNode::getBundleType() const
{
    return bundleType;
}
void IdentifierNode::setBundleType(std::string bundleType)
{
    this->bundleType = bundleType;
}
std::string IdentifierNode::getModName() const
{
    return mod;
}
bool IdentifierNode::isImported()
{
    return imported;
}
void IdentifierNode::setImported(std::string modName)
{
    imported = true;
    this->mod = modName;
}
void IdentifierNode::print(int depth) const
{
    std::string depthTabs = repeat_string("\t", depth);
    if (imported)
    {
        std::cout << depthTabs << "Imported IdentifierNode: " << getDataTypeStr(type->getType()) << " " << name << std::endl;
        if (bundle.size() > 0)
            std::cout << depthTabs << "\tFrom Bundle: " + bundle << std::endl;
        std::cout << depthTabs << "\tFrom Module: " + mod << std::endl;
    }
    else
    {
        std::cout << depthTabs << "IdentifierNode: " << getDataTypeStr(type->getType()) << " " << name << std::endl;
        if (bundle.size() > 0)
            std::cout << depthTabs << "\tFrom Bundle: " + bundle << std::endl;
    }
}
bool IdentifierNode::checkType(SemanticsInfo &semanticsInfo, const std::string &type, const std::string &typeMod, std::string bundleName)
{
    if (imported)
    {
        if (semanticsInfo.getPrefixSymbols().count(mod) == 0)
            throwSemanticError(line, "Module '" + mod + "' was not found.");

        auto &scope = semanticsInfo.getPrefixSymbols().at(mod).at("1");
        for (std::unique_ptr<Symbol> &symbol : scope.getSymbols())
        {
            if (symbol->getType() == "VAR" && symbol->getName() == name && symbol->isExported())
            {
                if (symbol->getDataType() == type)
                {
                    this->type->setType(symbol->getDataType());
                    this->type->setMod(symbol->getDataTypeMod());
                }

                return (symbol->getDataType() == type && symbol->getDataTypeMod() == typeMod);
            }
        }

        throwSemanticError(line, "'" + name + "' was not found in Module '" + mod + "'.");
        return false;
    }

    for (int i = semanticsInfo.getVisibleScope().size() - 1; i >= 0; i--)
    {
        if (bundle.size() > 0)
        {
            auto &scope = semanticsInfo.getScope(semanticsInfo.getVisibleScope()[0]);
            if (bundle == "self")
            {
                for (std::unique_ptr<Symbol> &symbol : scope.getSymbols())
                {
                    if (symbol->getType() == "BUNDLE" && symbol->getName() == bundleName)
                    {
                        BundleSymbol *bundleSymbol = static_cast<BundleSymbol *>(symbol.get());
                        for (std::unique_ptr<VarSymbol> &varSymbol : bundleSymbol->getVariables())
                        {
                            if (varSymbol->getType() == "VAR" && varSymbol->getName() == name)
                            {
                                if (varSymbol->getDataType() == type)
                                {
                                    this->type->setType(varSymbol->getDataType());
                                    this->type->setMod(varSymbol->getDataTypeMod());
                                }

                                bundleType = bundleName;
                                return (varSymbol->getDataType() == type && varSymbol->getDataTypeMod() == typeMod);
                            }
                        }
                    }
                }
            }
            else
            {
                std::string bundleTypeMod;
                bool found = false;
                for (int i = semanticsInfo.getVisibleScope().size() - 1; i >= 0; i--)
                {
                    auto &scope = semanticsInfo.getScope(semanticsInfo.getVisibleScope()[i]);
                    for (std::unique_ptr<Symbol> &symbol : scope.getSymbols())
                    {
                        if (symbol->getType() == "VAR" && symbol->getName() == bundle)
                        {
                            symbol->setUsed(true);
                            bundleName = symbol->getDataType();
                            bundleTypeMod = symbol->getDataTypeMod();
                            bundleType = bundleName;
                            found = true;
                        }
                    }
                }

                if (!found)
                    throwSemanticError(line, "'" + bundle + "' hasn't been declared.");

                if (bundleTypeMod != "")
                {
                    if (semanticsInfo.getPrefixSymbols().count(bundleTypeMod) == 0)
                        throwSemanticError(line, "Module '" + bundleTypeMod + "' was not found.");

                    auto &scope = semanticsInfo.getPrefixSymbols().at(bundleTypeMod).at("1");

                    for (std::unique_ptr<Symbol> &symbol : scope.getSymbols())
                    {
                        if (symbol->getType() == "BUNDLE" && symbol->getName() == bundleName)
                        {
                            BundleSymbol *bundleSymbol = static_cast<BundleSymbol *>(symbol.get());
                            for (std::unique_ptr<VarSymbol> &varSymbol : bundleSymbol->getVariables())
                            {
                                if (varSymbol->getType() == "VAR" && varSymbol->getName() == name)
                                {
                                    if (varSymbol->getAccessModifier() != "public")
                                        throwSemanticError(line, "'" + name + "' isn't a public variable in " + bundleName + ".");

                                    if (varSymbol->getDataType() == type)
                                    {
                                        this->type->setType(varSymbol->getDataType());
                                        this->type->setMod(varSymbol->getDataTypeMod());
                                    }

                                    return (varSymbol->getDataType() == type && varSymbol->getDataTypeMod() == typeMod);
                                }
                            }
                        }
                    }

                    throwSemanticError(line, "'" + name + "' isn't a variable in " + bundleName + ".");
                }

                auto &scope = semanticsInfo.getPrefixSymbols().at(mod).at("1");

                for (std::unique_ptr<Symbol> &symbol : semanticsInfo.getScope(semanticsInfo.getVisibleScope()[0]).getSymbols())
                {
                    if (symbol->getType() == "BUNDLE" && symbol->getName() == bundleName)
                    {
                        BundleSymbol *bundleSymbol = static_cast<BundleSymbol *>(symbol.get());
                        for (std::unique_ptr<VarSymbol> &varSymbol : bundleSymbol->getVariables())
                        {
                            if (varSymbol->getType() == "VAR" && varSymbol->getName() == name)
                            {
                                if (varSymbol->getAccessModifier() != "public")
                                    throwSemanticError(line, "'" + name + "' isn't a public variable in " + bundleName + ".");

                                if (varSymbol->getDataType() == type)
                                {
                                    this->type->setType(varSymbol->getDataType());
                                    this->type->setMod(varSymbol->getDataTypeMod());
                                }

                                return (varSymbol->getDataType() == type && varSymbol->getDataTypeMod() == typeMod);
                            }
                        }
                    }
                }

                throwSemanticError(line, "'" + name + "' isn't a variable in " + bundleName + ".");
            }

            return false;
        }

        auto &scope = semanticsInfo.getScope(semanticsInfo.getVisibleScope()[i]);
        for (std::unique_ptr<Symbol> &symbol : scope.getSymbols())
        {
            if (symbol->getType() == "VAR" && symbol->getName() == name)
            {
                symbol->setUsed(true);
                if (symbol->getDataType() == type)
                {
                    this->type->setType(symbol->getDataType());
                    this->type->setMod(symbol->getDataTypeMod());
                }

                return (symbol->getDataType() == type && symbol->getDataTypeMod() == typeMod);
            }
        }
    }

    throwSemanticError(line, "'" + name + "' hasn't been declared.");
    return false;
}
std::string IdentifierNode::inferType(SemanticsInfo &semanticsInfo, std::string bundleName)
{
    if (imported)
    {
        if (semanticsInfo.getPrefixSymbols().count(mod) == 0)
            throwSemanticError(line, "Module '" + mod + "' was not found.");

        auto &scope = semanticsInfo.getPrefixSymbols().at(mod).at("1");
        for (std::unique_ptr<Symbol> &symbol : scope.getSymbols())
        {
            if (symbol->getType() == "VAR" && symbol->getName() == name && symbol->isExported())
            {
                this->type->setMod(symbol->getDataType());
                this->type->setType(symbol->getDataType());

                std::string inferredType = ((symbol->getDataTypeMod() == "") ? "" : (symbol->getDataTypeMod() + " :: ")) + symbol->getDataType();
                return inferredType;
            }
        }

        throwSemanticError(line, "'" + name + "' was not found in Module '" + mod + "'.");
        return "";
    }

    for (int i = semanticsInfo.getVisibleScope().size() - 1; i >= 0; i--)
    {
        if (bundle.size() > 0)
        {
            auto &scope = semanticsInfo.getScope(semanticsInfo.getVisibleScope()[0]);
            if (bundle == "self")
            {
                for (std::unique_ptr<Symbol> &symbol : scope.getSymbols())
                {
                    if (symbol->getType() == "BUNDLE" && symbol->getName() == bundleName)
                    {
                        BundleSymbol *bundleSymbol = static_cast<BundleSymbol *>(symbol.get());
                        for (std::unique_ptr<VarSymbol> &varSymbol : bundleSymbol->getVariables())
                        {
                            if (varSymbol->getType() == "VAR" && varSymbol->getName() == name)
                            {
                                this->type->setMod(varSymbol->getDataType());
                                this->type->setType(varSymbol->getDataType());
                                bundleType = bundleName;

                                std::string inferredType = ((varSymbol->getDataTypeMod() == "") ? "" : (symbol->getDataTypeMod() + " :: ")) + varSymbol->getDataType();
                                return inferredType;
                            }
                        }
                    }
                }

                return "";
            }
            else
            {
                std::string bundleTypeMod;
                bool found = false;
                for (int i = semanticsInfo.getVisibleScope().size() - 1; i >= 0; i--)
                {
                    auto &scope = semanticsInfo.getScope(semanticsInfo.getVisibleScope()[i]);
                    for (std::unique_ptr<Symbol> &symbol : scope.getSymbols())
                    {
                        if (symbol->getType() == "VAR" && symbol->getName() == bundle)
                        {
                            symbol->setUsed(true);
                            bundleName = symbol->getDataType();
                            bundleTypeMod = symbol->getDataTypeMod();
                            bundleType = bundleName;
                            found = true;
                        }
                    }
                }

                if (!found)
                    throwSemanticError(line, "'" + bundle + "' hasn't been declared.");

                if (bundleTypeMod != "")
                {
                    if (semanticsInfo.getPrefixSymbols().count(bundleTypeMod) == 0)
                        throwSemanticError(line, "Module '" + bundleTypeMod + "' was not found.");

                    auto &scope = semanticsInfo.getPrefixSymbols().at(bundleTypeMod).at("1");

                    for (std::unique_ptr<Symbol> &symbol : scope.getSymbols())
                    {
                        if (symbol->getType() == "BUNDLE" && symbol->getName() == bundleName)
                        {
                            BundleSymbol *bundleSymbol = static_cast<BundleSymbol *>(symbol.get());
                            for (std::unique_ptr<VarSymbol> &varSymbol : bundleSymbol->getVariables())
                            {
                                if (varSymbol->getType() == "VAR" && varSymbol->getName() == name)
                                {
                                    if (varSymbol->getAccessModifier() != "public")
                                        throwSemanticError(line, "'" + name + "' isn't a public variable in " + bundleName + ".");

                                    bundleType = bundleName;
                                    if (varSymbol->getDataType() == type->getType())
                                    {
                                        this->type->setMod(varSymbol->getDataTypeMod());
                                        this->type->setType(varSymbol->getDataType());
                                    }

                                    std::string inferredType = ((varSymbol->getDataTypeMod() == "") ? "" : (symbol->getDataTypeMod() + " :: ")) + varSymbol->getDataType();
                                    return inferredType;
                                }
                            }
                        }
                    }

                    throwSemanticError(line, "'" + name + "' isn't a variable in " + bundleName + ".");
                }

                for (std::unique_ptr<Symbol> &symbol : semanticsInfo.getScope(semanticsInfo.getVisibleScope()[0]).getSymbols())
                {
                    if (symbol->getType() == "BUNDLE" && symbol->getName() == bundleName)
                    {
                        BundleSymbol *bundleSymbol = static_cast<BundleSymbol *>(symbol.get());
                        for (std::unique_ptr<VarSymbol> &varSymbol : bundleSymbol->getVariables())
                        {
                            if (varSymbol->getType() == "VAR" && varSymbol->getName() == name)
                            {
                                if (varSymbol->getAccessModifier() != "public")
                                    throwSemanticError(line, "'" + name + "' isn't a public variable in " + bundleName + ".");

                                bundleType = bundleName;
                                if (varSymbol->getDataType() == type->getType())
                                {
                                    this->type->setMod(varSymbol->getDataTypeMod());
                                    this->type->setType(varSymbol->getDataType());
                                }

                                std::string inferredType = ((varSymbol->getDataTypeMod() == "") ? "" : (symbol->getDataTypeMod() + " :: ")) + varSymbol->getDataType();
                                return inferredType;
                            }
                        }
                    }
                }

                throwSemanticError(line, "'" + name + "' isn't a variable in " + bundleName + ".");
            }
        }

        auto &scope = semanticsInfo.getScope(semanticsInfo.getVisibleScope()[i]);
        for (std::unique_ptr<Symbol> &symbol : scope.getSymbols())
        {
            if (symbol->getType() == "VAR" && symbol->getName() == name)
            {
                symbol->setUsed(true);
                this->type->setType(symbol->getDataType());
                this->type->setMod(symbol->getDataTypeMod());

                std::string inferredType = ((symbol->getDataTypeMod() == "") ? "" : (symbol->getDataTypeMod() + " :: ")) + symbol->getDataType();
                return inferredType;
            }
        }
    }

    throwSemanticError(line, "'" + name + "' hasn't been declared.");
    return "";
}
void IdentifierNode::loadVariables(std::string &ir, std::string &newType, std::vector<std::string> &loadedVars, LLVMInfo &llvmInfo, bool global, std::string prefix)
{
    if ((std::find(loadedVars.begin(), loadedVars.end(), name) != loadedVars.end()) || !isDataType(type->getType()))
        return;

    if (imported)
        prefix = "." + llvmInfo.getImportName(mod) + ".";

    std::string tempVarName = std::to_string(llvmInfo.getNextTempVar());
    if (global)
    {
        if (bundle.size() == 0)
        {
            llvmInfo.addTempVar({name, bundle + "val"});
            ir += "%" + tempVarName + " = load " + mapTypeIR(type->getType()) + ", ptr @" + prefix + name + ", align " + mapNumBytesIR(type->getType()) + "\n";
        }
        else
        {
            ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = getelementptr inbounds %" + bundleType + ", ptr @" + prefix + bundle + ", i32 0, i32 " + std::to_string(llvmInfo.getBundleIndex(prefix + bundleType, name)) + "\n";
            llvmInfo.addTempVar({name, bundle + "ptr"});

            ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = load " + mapTypeIR(type->getType()) + ", ptr %" + std::to_string(llvmInfo.getCurrentTempVar()) + ", align " + mapNumBytesIR(type->getType()) + "\n";
            llvmInfo.addTempVar({name, bundle + "val"});
        }

        if (type->getType() != newType)
            coerceValue(ir, llvmInfo, name, std::to_string(llvmInfo.getNextTempVar()), tempVarName, type->getType(), newType);

        loadedVars.push_back(name);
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

            if (tempVarMap[i][j].size() == 2 && ((bundle == "" && tempVarMap[i][j][0] == name && tempVarMap[i][j][1] == "ptr") || (tempVarMap[i][j][0] == bundle && tempVarMap[i][j][1] == "ptr") || (bundle == "self" && tempVarMap[i][j][0] == name && tempVarMap[i][j][1] == "selfptr")))
            {
                globalVar = false;
                if (bundle == "" || bundle == "self")
                {
                    llvmInfo.addTempVar({name, bundle + "val"});
                    ir += "%" + tempVarName + " = load " + mapTypeIR(type->getType()) + ", ptr %" + std::to_string(j + 1) + ", align " + mapNumBytesIR(type->getType()) + "\n";
                }
                else
                {
                    ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = getelementptr inbounds %" + bundleType + ", ptr %" + std::to_string(j + 1) + ", i32 0, i32 " + std::to_string(llvmInfo.getBundleIndex(prefix + bundleType, name)) + "\n";
                    llvmInfo.addTempVar({name, bundle + "ptr"});

                    ir += "%" + std::to_string(llvmInfo.getNextTempVar()) + " = load " + mapTypeIR(type->getType()) + ", ptr %" + std::to_string(llvmInfo.getCurrentTempVar()) + ", align " + mapNumBytesIR(type->getType()) + "\n";
                    llvmInfo.addTempVar({name, bundle + "val"});
                }

                if (type->getType() != newType)
                    coerceValue(ir, llvmInfo, name, std::to_string(llvmInfo.getNextTempVar()), tempVarName, type->getType(), newType);

                break;
            }
        }

        if (!globalVar)
            break;
    }

    if (globalVar)
    {
        llvmInfo.addTempVar({name, bundle + "val"});
        ir += "%" + tempVarName + " = load " + mapTypeIR(type->getType()) + ", ptr @" + prefix + name + ", align " + mapNumBytesIR(type->getType()) + "\n";
        if (type->getType() != newType)
            coerceValue(ir, llvmInfo, name, std::to_string(llvmInfo.getNextTempVar()), tempVarName, type->getType(), newType);
    }

    loadedVars.push_back(name);
}
void IdentifierNode::storeValue(std::string &ir, std::string &newType, const std::string &assignmentName, const std::string &bundlePrefix, LLVMInfo &llvmInfo, bool global, std::string prefix, std::string bundleName)
{
    global = (bundlePrefix.size() != 0) ? false : global;
    std::string tempVarName = std::to_string(llvmInfo.getCurrentTempVar());
    std::string llvmType = (type->getType() != newType) ? newType : type->getType();

    if (global)
    {
        if (!isDataType(type->getType()))
            ir += "call void @" + type->getType() + ".copy(ptr " + getPtrTempVariable(llvmInfo, global) + ", ptr @" + prefix + assignmentName + ")\n";
        else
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
                if (!isDataType(type->getType()))
                    ir += "call void @" + type->getType() + ".copy(ptr " + getPtrTempVariable(llvmInfo, global) + ", ptr %" + std::to_string(j + 1) + ")\n";
                else
                    ir += "store " + mapTypeIR(llvmType) + " %" + tempVarName + ", ptr %" + std::to_string(j + 1) + ", align " + mapNumBytesIR(llvmType) + "\n";
                break;
            }
        }

        if (!globalVar)
            break;
    }

    if (globalVar)
    {
        if (!isDataType(type->getType()))
            ir += "call void @" + type->getType() + ".copy(ptr " + getPtrTempVariable(llvmInfo, global) + ", ptr @" + prefix + assignmentName + ")\n";
        else
            ir += "store " + mapTypeIR(llvmType) + " %" + tempVarName + ", ptr @" + prefix + assignmentName + ", align " + mapNumBytesIR(llvmType) + "\n";
    }
}
std::string IdentifierNode::getPtrTempVariable(LLVMInfo &llvmInfo, bool global)
{
    if (global)
        return "@" + name;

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

            if (tempVarMap[i][j].size() == 2 && ((tempVarMap[i][j][0] == name && tempVarMap[i][j][1] == "ptr") || (tempVarMap[i][j][0] == name && tempVarMap[i][j][1] == bundle + "ptr") || (bundle == "self" && tempVarMap[i][j][0] == name && tempVarMap[i][j][1] == "selfptr")))
                return "%" + std::to_string(j + 1);
        }

        if (!globalVar)
            break;
    }

    return "@" + name;
}
void IdentifierNode::mapToIR(std::string &ir, LLVMInfo &llvmInfo, bool global, std::string prefix, std::string bundleName)
{
    if (imported)
        prefix = "." + llvmInfo.getImportName(mod) + ".";

    ir += prefix + name;
}
