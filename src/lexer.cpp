#include "compiler/lexer.h"

bool validModule(const std::string &module)
{
    for (int i = 0; i < module.size(); i++)
    {
        if (!std::isalpha(module[i]) && module[i] != '.' && module[i] != '_' && !std::isdigit(module[i]))
            return false;
    }
    return true;
}

bool validIdentifier(const std::string &identifier)
{
    for (int i = 0; i < identifier.size(); i++)
    {
        if (!std::isalpha(identifier[i]) && identifier[i] != '_' && !(std::isdigit(identifier[i]) && i > 0))
            return false;
    }
    return true;
}

bool validNumber(const std::string &number)
{
    bool decimal = false;
    for (int i = 0; i < number.size(); i++)
    {
        if (i == 0 && number[i] == '-' && number.size() > 1)
            continue;

        if (number[i] == '.')
        {
            if (decimal)
                return false;
            decimal = true;
            continue;
        }

        if (!(number[i] >= '0' && number[i] <= '9'))
            return false;
    }

    if (decimal && number.size() <= 1)
        return false;

    return true;
}

// Constants
const std::vector<std::string> Token::reservedFunctions = {"__main__"};
const std::vector<std::vector<std::string>> Token::builtInFunctions = {{"print", "infer"}, {"print", "infer", "CHARTYPE"}, {"input"}, {"exit", "INTTYPE"}};
const std::vector<std::string> Token::keywords = {"private", "public", "INTTYPE", "DECIMALTYPE", "CHARTYPE", "BOOLTYPE", "bundle", "void", "bring", "expose", "as", "borrow", "func", "borrow", "infer", "if", "elseif", "while", "stop", "skip", "return", "and", "or", "not"};
const std::vector<std::string> Token::dataTypes = {"string", "char", "int", "decimal", "bool"};
const std::vector<std::string> Token::operators = {"+", "-", "*", "/", "%", "^", "<", ">", "!", "==", "!=", "<=", ">=", "->", "&&", "||", "and", "or", "not"};
const std::vector<std::string> Token::oneCharOperators = {"=", "+", "-", "*", "/", "%", "^", ":", "<", ">", "(", ")", "{", "}", ",", ".", "!"};
const std::vector<std::string> Token::twoCharOperators = {"+=", "-=", "*=", "/=", "^=", "::", "==", "!=", "<=", ">=", "&&", "||", "->"};
const std::vector<char> Token::escapeSequences = {'a', 'b', 'f', 'n', 'r', 't', 'v', '\\', '\'', '"', '?', '0'};

Token::Token()
{
}

Token::Token(std::string value, int line, int col)
{
    this->value = value;
    this->lineNumber = line;
    this->columnNumber = col;

    // Get Comments
    if (value.size() > 1 && value.substr(0, 2) == "//")
        type = TokenType::COMMENT;

    // Get Characters
    else if (value[0] == '\'' && value[value.size() - 1] == '\'')
    {
        if (value[1] == '\\')
        {
            if (value.size() == 4 && std::find(escapeSequences.begin(), escapeSequences.end(), value[2]) != escapeSequences.end())
            {
                value = value.substr(1, 2);
                type = TokenType::CHAR;
            }
        }
        else if (value.size() == 3)
        {
            value = value[1];
            type = TokenType::CHAR;
        }
    }

    // Get Strings
    else if ((value[0] == '\"' && value[value.size() - 1] == '\"'))
    {
        value = value.substr(1, value.size() - 1);
        type = TokenType::STRING;
    }

    // Get Numbers
    else if (validNumber(value))
    {
        if (std::count(value.begin(), value.end(), '.') == 1)
            type = TokenType::DECIMAL;
        else if (std::count(value.begin(), value.end(), '.') == 0)
            type = TokenType::INT;
    }

    else if (value == "true" || value == "false")
        type = TokenType::BOOL;
    else if (value == "char")
        type = TokenType::CHARTYPE;
    else if (value == "string")
        type = TokenType::STRINGTYPE;
    else if (value == "int")
        type = TokenType::INTTYPE;
    else if (value == "decimal")
        type = TokenType::DECIMALTYPE;
    else if (value == "bool")
        type = TokenType::BOOLTYPE;
    else if (value == "bundle")
        type = TokenType::BUNDLE;
    else if (value == "private")
        type = TokenType::PRIVATE;
    else if (value == "public")
        type = TokenType::PUBLIC;
    else if (value == "bring")
        type = TokenType::BRING;
    else if (value == "as")
        type = TokenType::AS;
    else if (value == "expose")
        type = TokenType::EXPOSE;
    else if (value == "module")
        type = TokenType::MODULE;
    else if (value == "func")
        type = TokenType::FUNC;
    else if (value == "borrow")
        type = TokenType::BORROW;
    else if (value == "infer")
        type = TokenType::INFER;
    else if (value == "if")
        type = TokenType::IF;
    else if (value == "elseif")
        type = TokenType::ELSEIF;
    else if (value == "else")
        type = TokenType::ELSE;
    else if (value == "while")
        type = TokenType::WHILE;
    else if (value == "for")
        type = TokenType::FOR;
    else if (value == "stop")
        type = TokenType::STOP;
    else if (value == "skip")
        type = TokenType::SKIP;
    else if (value == "return")
        type = TokenType::RETURN;
    else if (value == "=")
        type = TokenType::ASSIGN;
    else if (value == "+=")
        type = TokenType::PLUSASSIGN;
    else if (value == "-=")
        type = TokenType::MINUSASSIGN;
    else if (value == "*=")
        type = TokenType::STARASSIGN;
    else if (value == "/=")
        type = TokenType::SLASHASSIGN;
    else if (value == "^=")
        type = TokenType::EXPASSIGN;
    else if (value == "+")
        type = TokenType::PLUS;
    else if (value == "-")
        type = TokenType::MINUS;
    else if (value == "*")
        type = TokenType::STAR;
    else if (value == "/")
        type = TokenType::SLASH;
    else if (value == "%")
        type = TokenType::MODULUS;
    else if (value == "!=")
        type = TokenType::NEQUALS;
    else if (value == "^")
        type = TokenType::EXPONENT;
    else if (value == "==")
        type = TokenType::EQUALS;
    else if (value == "<")
        type = TokenType::LESSTHAN;
    else if (value == ">")
        type = TokenType::GREATERTHAN;
    else if (value == "<=")
        type = TokenType::LESSTHANEQ;
    else if (value == ">=")
        type = TokenType::GREATERTHANEQ;
    else if (value == "and" || value == "&&")
        type = TokenType::AND;
    else if (value == "or" || value == "||")
        type = TokenType::OR;
    else if (value == "not" || value == "!")
        type = TokenType::NOT;
    else if (value == "->")
        type = TokenType::ARROW;
    else if (value == ":")
        type = TokenType::COLON;
    else if (value == "::")
        type = TokenType::DOUBLECOLON;
    else if (value == "(")
        type = TokenType::LPAREN;
    else if (value == ")")
        type = TokenType::RPAREN;
    else if (value == "{")
        type = TokenType::LCURLYBRACKET;
    else if (value == "}")
        type = TokenType::RCURLYBRACKET;
    else if (value == ",")
        type = TokenType::COMMA;
    else if (value == ".")
        type = TokenType::DOT;
    else if (value == "\n")
        type = TokenType::NEWLINE;
    else if (value == "\t")
        type = TokenType::INDENT;
    else if (validIdentifier(value))
        type = TokenType::IDENTIFIER;
    else if (validModule(value))
        type = TokenType::MODULE;
    else
        type = TokenType::UNKNOWN;
}

TokenType Token::getTokenDataType(std::string type)
{
    if (type == "CHARTYPE")
        return TokenType::CHARTYPE;
    if (type == "STRINGTYPE")
        return TokenType::STRINGTYPE;
    if (type == "INTTYPE")
        return TokenType::INTTYPE;
    if (type == "DECIMALTYPE")
        return TokenType::DECIMALTYPE;
    if (type == "BOOLTYPE")
        return TokenType::BOOLTYPE;

    return TokenType::UNKNOWN;
}

std::string Token::getType(TokenType type)
{
    switch (type)
    {
    case TokenType::COMMENT:
        return "COMMENT";
    case TokenType::CHAR:
        return "CHAR";
    case TokenType::STRING:
        return "STRING";
    case TokenType::INT:
        return "INT";
    case TokenType::DECIMAL:
        return "DECIMAL";
    case TokenType::BOOL:
        return "BOOL";
    case TokenType::CHARTYPE:
        return "CHARTYPE";
    case TokenType::STRINGTYPE:
        return "STRINGTYPE";
    case TokenType::INTTYPE:
        return "INTTYPE";
    case TokenType::DECIMALTYPE:
        return "DECIMALTYPE";
    case TokenType::BOOLTYPE:
        return "BOOLTYPE";
    case TokenType::PUBLIC:
        return "PUBLIC";
    case TokenType::PRIVATE:
        return "PRIVATE";
    case TokenType::BUNDLE:
        return "BUNDLE";
    case TokenType::BRING:
        return "BRING";
    case TokenType::EXPOSE:
        return "EXPOSE";
    case TokenType::AS:
        return "AS";
    case TokenType::MODULE:
        return "MODULE";
    case TokenType::FUNC:
        return "FUNC";
    case TokenType::BORROW:
        return "BORROW";
    case TokenType::INFER:
        return "INFER";
    case TokenType::IF:
        return "IF";
    case TokenType::ELSEIF:
        return "ELSEIF";
    case TokenType::ELSE:
        return "ELSE";
    case TokenType::WHILE:
        return "WHILE";
    case TokenType::FOR:
        return "FOR";
    case TokenType::STOP:
        return "STOP";
    case TokenType::SKIP:
        return "SKIP";
    case TokenType::RETURN:
        return "RETURN";
    case TokenType::ASSIGN:
        return "ASSIGN";
    case TokenType::PLUSASSIGN:
        return "PLUSASSIGN";
    case TokenType::MINUSASSIGN:
        return "MINUSASSIGN";
    case TokenType::STARASSIGN:
        return "STARASSIGN";
    case TokenType::SLASHASSIGN:
        return "SLASHASSIGN";
    case TokenType::EXPASSIGN:
        return "EXPASSIGN";
    case TokenType::PLUS:
        return "PLUS";
    case TokenType::MINUS:
        return "MINUS";
    case TokenType::STAR:
        return "STAR";
    case TokenType::SLASH:
        return "SLASH";
    case TokenType::MODULUS:
        return "MODULUS";
    case TokenType::EXPONENT:
        return "EXPONENT";
    case TokenType::EQUALS:
        return "EQUALS";
    case TokenType::NEQUALS:
        return "NEQUALS";
    case TokenType::LESSTHAN:
        return "LESSTHAN";
    case TokenType::GREATERTHAN:
        return "GREATERTHAN";
    case TokenType::LESSTHANEQ:
        return "LESSTHANEQ";
    case TokenType::GREATERTHANEQ:
        return "GREATERTHANEQ";
    case TokenType::AND:
        return "AND";
    case TokenType::OR:
        return "OR";
    case TokenType::NOT:
        return "NOT";
    case TokenType::ARROW:
        return "ARROW";
    case TokenType::COLON:
        return "COLON";
    case TokenType::DOUBLECOLON:
        return "DOUBLECOLON";
    case TokenType::LPAREN:
        return "LPAREN";
    case TokenType::RPAREN:
        return "RPAREN";
    case TokenType::LCURLYBRACKET:
        return "LCURLYBRACKET";
    case TokenType::RCURLYBRACKET:
        return "RCURLYBRACKET";
    case TokenType::COMMA:
        return "COMMA";
    case TokenType::DOT:
        return "DOT";
    case TokenType::NEWLINE:
        return "NEWLINE";
    case TokenType::INDENT:
        return "INDENT";
    case TokenType::IDENTIFIER:
        return "IDENTIFIER";
    default:
        return "UNKNOWN";
    }
}

std::string Token::getToken() const
{
    return Token::getType(type);
}

std::string Token::getValue() const
{
    return value;
}

int Token::getLineNumber() const
{
    return lineNumber;
}

Lexer::Lexer()
{
}

void Lexer::addTabsInLine(const std::string &line, int lineNum, int &col)
{
    // Get both tabs and spaces
    for (int i = 0; i < line.size(); i++)
    {
        if (line[i] == '\t')
        {
            tokens[tokens.size() - 1].push_back(Token("\t", lineNum, col + 1));
            col++;
        }
        else if (line.substr(i, 4) == "    ")
        {
            tokens[tokens.size() - 1].push_back(Token("\t", lineNum, col + 1));
            col += 4;
            i += 3;
        }
        else
            break;
    }
}

bool Lexer::validNumber(const std::string &str) const
{
    if (str.empty())
        return false;

    try
    {
        size_t pos;
        double x = std::stod(str, &pos);
        return pos == str.size();
    }
    catch (const std::out_of_range &)
    {
        return false;
    }
    catch (const std::invalid_argument &)
    {
        return false;
    }
}

int Lexer::countSubstrings(const std::string &str, const std::string &substr) const
{
    if (substr.empty())
        return 0;
    int count = 0;
    size_t pos = 0;
    while ((pos = str.find(substr, pos)) != std::string::npos)
    {
        ++count;
        pos += substr.length();
    }
    return count;
}

bool Lexer::isNegativeNumber(const std::string &line, int col) const
{
    return (line.size() - col > 1 && (line[col] == '-' || line[col] == '.') && std::isdigit(line[col + 1]));
}

bool Lexer::startedNewString(const std::string &line, int col) const
{
    return line[col] == '\"' || line[col] == '\'';
}

bool Lexer::stringHasntEnded(bool inString, const std::string &line, int col) const
{
    return inString && !startedNewString(line, col);
}

bool Lexer::commentStarted(const std::string &line, int col) const
{
    return line.size() - col > 1 && line.substr(col, 2) == "//";
}

bool Lexer::isAOneCharOperator(const std::string &line, int col) const
{
    return std::find(Token::oneCharOperators.begin(), Token::oneCharOperators.end(), std::string() + line[col]) != Token::oneCharOperators.end();
}

bool Lexer::isATwoCharOperator(const std::string &line, int col) const
{
    return line.size() - col > 1 && std::find(Token::twoCharOperators.begin(), Token::twoCharOperators.end(), line.substr(col, 2)) != Token::twoCharOperators.end();
}

void Lexer::addCurrentToken(std::string &token, int lineNum, int col)
{
    if (token.size() > 0)
    {
        Token t = Token(token, lineNum, col);
        tokens[tokens.size() - 1].push_back(t);
        token = "";
    }
}

void Lexer::tokenizeLine(const std::string &line)
{
    tokens.push_back({});
    int col = 0;
    addTabsInLine(line, lineNum + 1, col);

    if (line.substr(0, 5) == "bring")
        inImport = true;

    for (col; col < line.size(); col++)
    {
        if (stringHasntEnded(inString, line, col))
        {
            currentToken += line[col];
            continue;
        }

        if (commentStarted(line, col))
        {
            addCurrentToken(currentToken, lineNum + 1, col + 1);
            break;
        }

        if (line[col] == ' ')
        {
            addCurrentToken(currentToken, lineNum + 1, col + 1);
            continue;
        }

        if (startedNewString(line, col))
        {
            if (!inString)
                addCurrentToken(currentToken, lineNum + 1, col + 1);

            currentToken += line[col];
            inString = !inString;
            if (!inString)
                addCurrentToken(currentToken, lineNum + 1, col + 1);
            continue;
        }

        // Check if bring was in the line
        if (inImport)
        {
            if (tokens[tokens.size() - 1].size() > 0)
            {
                Token lastPushedToken = tokens[tokens.size() - 1][tokens[tokens.size() - 1].size() - 1];
                if (lastPushedToken.getToken() == "BRING")
                {
                    currentToken += line[col];
                    continue;
                }
            }
        }

        if (isATwoCharOperator(line, col))
        {
            addCurrentToken(currentToken, lineNum + 1, col + 1);

            tokens[tokens.size() - 1].push_back(Token(line.substr(col, 2), lineNum + 1, line.size()));
            col += 1;
            continue;
        }

        if (isAOneCharOperator(line, col))
        {
            if (!isNegativeNumber(line, col))
            {
                addCurrentToken(currentToken, lineNum + 1, col + 1);
                tokens[tokens.size() - 1].push_back(Token(std::string() + line[col], lineNum + 1, line.size()));
                continue;
            }
        }

        currentToken += line[col];
    };

    addCurrentToken(currentToken, lineNum + 1, col + 1);
    inString = false;
    inImport = false;

    tokens[tokens.size() - 1].push_back(Token("\n", lineNum + 1, line.size()));
    lineNum += 1;
}

void Lexer::tokenizeFile(const std::string &file)
{
    lineNum = 0;
    inString = false;
    inImport = false;

    tokens.clear();

    std::stringstream ss(file);
    std::string line;

    while (std::getline(ss, line))
    {
        tokenizeLine(line);
    }

    tokens.push_back({Token("\n", lineNum, line.size())});
}

void Lexer::tokenizeFile(std::ifstream &file)
{
    lineNum = 0;
    inString = false;
    inImport = false;

    tokens.clear();

    std::string line;

    while (std::getline(file, line))
    {
        tokenizeLine(line);
    }

    tokens.push_back({Token("\n", lineNum, line.size())});
    file.close();
}

void Lexer::readTokens() const
{
    for (auto &line : tokens)
    {
        for (const Token &token : line)
        {
            if (token.getToken() != "NEWLINE")
                std::cout << token.getToken() << " ";
        }
        std::cout << std::endl;
    }
}

void Lexer::readFile() const
{
    for (auto &line : tokens)
    {
        for (const Token &token : line)
        {
            if (token.getToken() != "NEWLINE")
                std::cout << token.getValue() << " ";
        }
        std::cout << std::endl;
    }
}

std::vector<std::vector<Token>> Lexer::getTokens() const
{
    return tokens;
};
