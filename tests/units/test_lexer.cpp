#include <catch2/catch_test_macros.hpp>
#include "compiler/lexer.h"

Lexer lexer = Lexer();

TEST_CASE("Lexer tokenizes basic primitives and declarations", "[lexer]")
{
    std::string source = "int x = 42";
    lexer.tokenizeFile(source);
    auto tokens = lexer.getTokens();

    REQUIRE(tokens.size() >= 1);
    REQUIRE(tokens[0].size() >= 4);
    REQUIRE(tokens[0][0].getToken() == "INTTYPE");
    REQUIRE(tokens[0][1].getToken() == "IDENTIFIER");
    REQUIRE(tokens[0][1].getValue() == "x");
    REQUIRE(tokens[0][2].getToken() == "ASSIGN");
    REQUIRE(tokens[0][3].getToken() == "INT");
    REQUIRE(tokens[0][3].getValue() == "42");
}

TEST_CASE("Lexer handles decimal types and floating-point literals", "[lexer]")
{
    std::string source = "decimal y = 342.3";
    lexer.tokenizeFile(source);
    auto tokens = lexer.getTokens();

    REQUIRE(tokens.size() >= 1);
    REQUIRE(tokens[0].size() >= 4);
    REQUIRE(tokens[0][0].getToken() == "DECIMALTYPE");
    REQUIRE(tokens[0][1].getToken() == "IDENTIFIER");
    REQUIRE(tokens[0][1].getValue() == "y");
    REQUIRE(tokens[0][2].getToken() == "ASSIGN");
    REQUIRE(tokens[0][3].getToken() == "DECIMAL");
    REQUIRE(tokens[0][3].getValue() == "342.3");
}

TEST_CASE("Lexer handles character declarations and literals", "[lexer]")
{
    std::string source = "char c = 'c'";
    lexer.tokenizeFile(source);
    auto tokens = lexer.getTokens();

    REQUIRE(tokens.size() >= 1);
    REQUIRE(tokens[0].size() >= 4);
    REQUIRE(tokens[0][0].getToken() == "CHARTYPE");
    REQUIRE(tokens[0][1].getToken() == "IDENTIFIER");
    REQUIRE(tokens[0][1].getValue() == "c");
    REQUIRE(tokens[0][2].getToken() == "ASSIGN");
    REQUIRE(tokens[0][3].getToken() == "CHAR");
    REQUIRE(tokens[0][3].getValue() == "'c'");
}

TEST_CASE("Lexer distinguishes binary and unary operators in expressions", "[lexer]")
{
    std::string source = "int result = a + -b";
    lexer.tokenizeFile(source);
    auto tokens = lexer.getTokens();

    REQUIRE(tokens.size() >= 1);
    REQUIRE(tokens[0].size() >= 7);
    REQUIRE(tokens[0][0].getToken() == "INTTYPE");
    REQUIRE(tokens[0][1].getToken() == "IDENTIFIER");
    REQUIRE(tokens[0][1].getValue() == "result");
    REQUIRE(tokens[0][2].getToken() == "ASSIGN");
    REQUIRE(tokens[0][3].getToken() == "IDENTIFIER");
    REQUIRE(tokens[0][3].getValue() == "a");
    REQUIRE(tokens[0][4].getToken() == "PLUS");
    REQUIRE(tokens[0][5].getToken() == "MINUS"); // Unary or binary minus representation
    REQUIRE(tokens[0][6].getToken() == "IDENTIFIER");
    REQUIRE(tokens[0][6].getValue() == "b");
}

TEST_CASE("Lexer correctly handles multi-line blocks, functions, and indentation", "[lexer]")
{
    std::string source =
        "func add(int a, int b) -> int:\n"
        "    return a + b";

    lexer.tokenizeFile(source);
    auto tokens = lexer.getTokens();

    // Line 0: func add(int a, int b) -> int:
    REQUIRE(tokens.size() >= 2);
    REQUIRE(tokens[0][0].getToken() == "FUNC");
    REQUIRE(tokens[0][1].getToken() == "IDENTIFIER");
    REQUIRE(tokens[0][1].getValue() == "add");
    REQUIRE(tokens[0][2].getToken() == "LPAREN");
    REQUIRE(tokens[0][3].getToken() == "INTTYPE");
    REQUIRE(tokens[0][4].getToken() == "IDENTIFIER");
    REQUIRE(tokens[0][4].getValue() == "a");
    REQUIRE(tokens[0][5].getToken() == "COMMA");
    REQUIRE(tokens[0][6].getToken() == "INTTYPE");
    REQUIRE(tokens[0][7].getToken() == "IDENTIFIER");
    REQUIRE(tokens[0][7].getValue() == "b");
    REQUIRE(tokens[0][8].getToken() == "RPAREN");
    REQUIRE(tokens[0][9].getToken() == "ARROW");
    REQUIRE(tokens[0][10].getToken() == "INTTYPE");
    REQUIRE(tokens[0][11].getToken() == "COLON");

    // Line 1: return a + b (checking indentation and body tokens)
    REQUIRE(tokens[1][0].getToken() == "INDENT");
    REQUIRE(tokens[1][1].getToken() == "RETURN");
    REQUIRE(tokens[1][2].getToken() == "IDENTIFIER");
    REQUIRE(tokens[1][2].getValue() == "a");
    REQUIRE(tokens[1][3].getToken() == "PLUS");
    REQUIRE(tokens[1][4].getToken() == "IDENTIFIER");
    REQUIRE(tokens[1][4].getValue() == "b");
}

TEST_CASE("Lexer handles reference parameters in function signatures", "[lexer]")
{
    std::string source =
        "func increment(borrow int val):\n"
        "    val = val + 1";

    lexer.tokenizeFile(source);
    auto tokens = lexer.getTokens();

    REQUIRE(tokens.size() >= 2);
    // Line 0: func increment(ref int val):
    REQUIRE(tokens[0][0].getToken() == "FUNC");
    REQUIRE(tokens[0][1].getToken() == "IDENTIFIER");
    REQUIRE(tokens[0][1].getValue() == "increment");
    REQUIRE(tokens[0][2].getToken() == "LPAREN");
    REQUIRE(tokens[0][3].getToken() == "BORROW");
    REQUIRE(tokens[0][4].getToken() == "INTTYPE");
    REQUIRE(tokens[0][5].getToken() == "IDENTIFIER");
    REQUIRE(tokens[0][5].getValue() == "val");
    REQUIRE(tokens[0][6].getToken() == "RPAREN");
    REQUIRE(tokens[0][7].getToken() == "COLON");
}

TEST_CASE("Lexer tokenizes explicit type cast function calls", "[lexer]")
{
    std::string source = "int converted = toInt(45.8) + toInt(12.3)";

    lexer.tokenizeFile(source);
    auto tokens = lexer.getTokens();

    REQUIRE(tokens.size() >= 1);
    REQUIRE(tokens[0][0].getToken() == "INTTYPE");
    REQUIRE(tokens[0][1].getToken() == "IDENTIFIER");
    REQUIRE(tokens[0][1].getValue() == "converted");
    REQUIRE(tokens[0][2].getToken() == "ASSIGN");

    // First cast: toInt(45.8)
    REQUIRE(tokens[0][3].getToken() == "IDENTIFIER");
    REQUIRE(tokens[0][4].getToken() == "LPAREN");
    REQUIRE(tokens[0][5].getToken() == "DECIMAL");
    REQUIRE(tokens[0][5].getValue() == "45.8");
    REQUIRE(tokens[0][6].getToken() == "RPAREN");

    REQUIRE(tokens[0][7].getToken() == "PLUS");

    // Second cast: toInt(12.3)
    REQUIRE(tokens[0][8].getToken() == "IDENTIFIER");
    REQUIRE(tokens[0][9].getToken() == "LPAREN");
    REQUIRE(tokens[0][10].getToken() == "DECIMAL");
    REQUIRE(tokens[0][10].getValue() == "12.3");
    REQUIRE(tokens[0][11].getToken() == "RPAREN");
}

TEST_CASE("Lexer tokenizes nested module scoping with double colon operator", "[lexer]")
{
    std::string source = "M::Vector v = M::Vector(10, 20)";

    lexer.tokenizeFile(source);
    auto tokens = lexer.getTokens();

    REQUIRE(tokens.size() >= 1);
    REQUIRE(tokens[0][0].getToken() == "IDENTIFIER");
    REQUIRE(tokens[0][0].getValue() == "M");
    REQUIRE(tokens[0][1].getToken() == "DOUBLECOLON");
    REQUIRE(tokens[0][2].getToken() == "IDENTIFIER");
    REQUIRE(tokens[0][2].getValue() == "Vector");
    REQUIRE(tokens[0][3].getToken() == "IDENTIFIER");
    REQUIRE(tokens[0][3].getValue() == "v");
    REQUIRE(tokens[0][4].getToken() == "ASSIGN");
    REQUIRE(tokens[0][5].getToken() == "IDENTIFIER");
    REQUIRE(tokens[0][5].getValue() == "M");
    REQUIRE(tokens[0][6].getToken() == "DOUBLECOLON");
    REQUIRE(tokens[0][7].getToken() == "IDENTIFIER");
    REQUIRE(tokens[0][7].getValue() == "Vector");
}

TEST_CASE("Lexer tokenizes module exposes and bring statements with aliases", "[lexer]")
{
    std::string source =
        "expose { Vector, scale }\n"
        "bring math.geometry as Geo";

    lexer.tokenizeFile(source);
    auto tokens = lexer.getTokens();

    REQUIRE(tokens.size() >= 2);
    // Line 0: expose { Vector, scale }
    REQUIRE(tokens[0][0].getToken() == "EXPOSE");
    REQUIRE(tokens[0][1].getToken() == "LCURLYBRACKET");
    REQUIRE(tokens[0][2].getToken() == "IDENTIFIER");
    REQUIRE(tokens[0][2].getValue() == "Vector");
    REQUIRE(tokens[0][3].getToken() == "COMMA");
    REQUIRE(tokens[0][4].getToken() == "IDENTIFIER");
    REQUIRE(tokens[0][4].getValue() == "scale");
    REQUIRE(tokens[0][5].getToken() == "RCURLYBRACKET");

    // Line 1: bring math.geometry as Geo
    REQUIRE(tokens[1][0].getToken() == "BRING");
    REQUIRE(tokens[1][1].getToken() == "MODULE");
    REQUIRE(tokens[1][1].getValue() == "math.geometry");
    REQUIRE(tokens[1][2].getToken() == "AS");
    REQUIRE(tokens[1][3].getToken() == "IDENTIFIER");
    REQUIRE(tokens[1][3].getValue() == "Geo");
}

TEST_CASE("Lexer tokenizes while loops with comparison operators", "[lexer]")
{
    std::string source =
        "while i <= n:\n"
        "    result = result * i";

    lexer.tokenizeFile(source);
    auto tokens = lexer.getTokens();

    REQUIRE(tokens.size() >= 2);
    // Line 0: while i <= n:
    REQUIRE(tokens[0][0].getToken() == "WHILE");
    REQUIRE(tokens[0][1].getToken() == "IDENTIFIER");
    REQUIRE(tokens[0][1].getValue() == "i");
    REQUIRE(tokens[0][2].getToken() == "LESSTHANEQ"); // Less-than-equal (<=)
    REQUIRE(tokens[0][3].getToken() == "IDENTIFIER");
    REQUIRE(tokens[0][3].getValue() == "n");
    REQUIRE(tokens[0][4].getToken() == "COLON");

    // Line 1: result = result * i
    REQUIRE(tokens[1][0].getToken() == "INDENT");
    REQUIRE(tokens[1][1].getToken() == "IDENTIFIER");
    REQUIRE(tokens[1][1].getValue() == "result");
    REQUIRE(tokens[1][2].getToken() == "ASSIGN");
    REQUIRE(tokens[1][3].getToken() == "IDENTIFIER");
    REQUIRE(tokens[1][3].getValue() == "result");
    REQUIRE(tokens[1][4].getToken() == "STAR");
    REQUIRE(tokens[1][5].getToken() == "IDENTIFIER");
    REQUIRE(tokens[1][5].getValue() == "i");
}

TEST_CASE("Lexer tokenizes complex boolean logic with unary negation and comparison", "[lexer]")
{
    std::string source = "bool condition = !toBool(0) == (x >= 10)";

    lexer.tokenizeFile(source);
    auto tokens = lexer.getTokens();

    REQUIRE(tokens.size() >= 1);
    REQUIRE(tokens[0][0].getToken() == "BOOLTYPE");
    REQUIRE(tokens[0][1].getToken() == "IDENTIFIER");
    REQUIRE(tokens[0][1].getValue() == "condition");
    REQUIRE(tokens[0][2].getToken() == "ASSIGN");
    REQUIRE(tokens[0][3].getToken() == "NOT"); // Unary prefix !
    REQUIRE(tokens[0][4].getToken() == "IDENTIFIER");
    REQUIRE(tokens[0][5].getToken() == "LPAREN");
    REQUIRE(tokens[0][6].getToken() == "INT");
    REQUIRE(tokens[0][6].getValue() == "0");
    REQUIRE(tokens[0][7].getToken() == "RPAREN");
    REQUIRE(tokens[0][8].getToken() == "EQUALS"); // Equality (==)
    REQUIRE(tokens[0][9].getToken() == "LPAREN");
    REQUIRE(tokens[0][10].getToken() == "IDENTIFIER");
    REQUIRE(tokens[0][10].getValue() == "x");
    REQUIRE(tokens[0][11].getToken() == "GREATERTHANEQ"); // Greater-than-equal (>=)
    REQUIRE(tokens[0][12].getToken() == "INT");
    REQUIRE(tokens[0][12].getValue() == "10");
    REQUIRE(tokens[0][13].getToken() == "RPAREN");
}

TEST_CASE("Lexer handles type inference via 'infer' keyword", "[lexer]")
{
    std::string source = "infer inferredVal = -99.9";

    lexer.tokenizeFile(source);
    auto tokens = lexer.getTokens();

    REQUIRE(tokens.size() >= 1);
    REQUIRE(tokens[0][0].getToken() == "INFER");
    REQUIRE(tokens[0][1].getToken() == "IDENTIFIER");
    REQUIRE(tokens[0][1].getValue() == "inferredVal");
    REQUIRE(tokens[0][2].getToken() == "ASSIGN");
    REQUIRE(tokens[0][3].getToken() == "DECIMAL");
    REQUIRE(tokens[0][3].getValue() == "-99.9");
}

TEST_CASE("Lexer tokenizes bundle field accesses and mutations", "[lexer]")
{
    std::string source =
        "Person p = Person(1, 30)\n"
        "p.age = p.age + 1";

    lexer.tokenizeFile(source);
    auto tokens = lexer.getTokens();

    REQUIRE(tokens.size() >= 2);
    // Line 0: Person p = Person(1, 30)
    REQUIRE(tokens[0][0].getToken() == "IDENTIFIER");
    REQUIRE(tokens[0][0].getValue() == "Person");
    REQUIRE(tokens[0][1].getToken() == "IDENTIFIER");
    REQUIRE(tokens[0][1].getValue() == "p");
    REQUIRE(tokens[0][2].getToken() == "ASSIGN");
    REQUIRE(tokens[0][3].getToken() == "IDENTIFIER");
    REQUIRE(tokens[0][3].getValue() == "Person");

    // Line 1: p.age = p.age + 1
    REQUIRE(tokens[1][0].getToken() == "IDENTIFIER");
    REQUIRE(tokens[1][0].getValue() == "p");
    REQUIRE(tokens[1][1].getToken() == "DOT");
    REQUIRE(tokens[1][2].getToken() == "IDENTIFIER");
    REQUIRE(tokens[1][2].getValue() == "age");
    REQUIRE(tokens[1][3].getToken() == "ASSIGN");
    REQUIRE(tokens[1][4].getToken() == "IDENTIFIER");
    REQUIRE(tokens[1][4].getValue() == "p");
    REQUIRE(tokens[1][5].getToken() == "DOT");
    REQUIRE(tokens[1][6].getToken() == "IDENTIFIER");
    REQUIRE(tokens[1][6].getValue() == "age");
    REQUIRE(tokens[1][7].getToken() == "PLUS");
    REQUIRE(tokens[1][8].getToken() == "INT");
    REQUIRE(tokens[1][8].getValue() == "1");
}

TEST_CASE("Lexer handles multi-line top-level execution scripts cleanly", "[lexer]")
{
    std::string source =
        "int val = 5\n"
        "decimal res = toDecimal(val) * 2.5\n"
        "print(res)";

    lexer.tokenizeFile(source);
    auto tokens = lexer.getTokens();

    REQUIRE(tokens.size() >= 3);

    // Line 0: int val = 5
    REQUIRE(tokens[0][0].getToken() == "INTTYPE");
    REQUIRE(tokens[0][1].getToken() == "IDENTIFIER");
    REQUIRE(tokens[0][1].getValue() == "val");
    REQUIRE(tokens[0][2].getToken() == "ASSIGN");
    REQUIRE(tokens[0][3].getToken() == "INT");
    REQUIRE(tokens[0][3].getValue() == "5");

    // Line 1: decimal res = toDecimal(val) * 2.5
    REQUIRE(tokens[1][0].getToken() == "DECIMALTYPE");
    REQUIRE(tokens[1][1].getToken() == "IDENTIFIER");
    REQUIRE(tokens[1][1].getValue() == "res");
    REQUIRE(tokens[1][2].getToken() == "ASSIGN");
    REQUIRE(tokens[1][3].getToken() == "IDENTIFIER");
    REQUIRE(tokens[1][4].getToken() == "LPAREN");
    REQUIRE(tokens[1][5].getToken() == "IDENTIFIER");
    REQUIRE(tokens[1][5].getValue() == "val");
    REQUIRE(tokens[1][6].getToken() == "RPAREN");
    REQUIRE(tokens[1][7].getToken() == "STAR");
    REQUIRE(tokens[1][8].getToken() == "DECIMAL");
    REQUIRE(tokens[1][8].getValue() == "2.5");

    // Line 2: print(res)
    REQUIRE(tokens[2][0].getToken() == "IDENTIFIER");
    REQUIRE(tokens[2][1].getToken() == "LPAREN");
    REQUIRE(tokens[2][2].getToken() == "IDENTIFIER");
    REQUIRE(tokens[2][2].getValue() == "res");
    REQUIRE(tokens[2][3].getToken() == "RPAREN");
}

TEST_CASE("Lexer tokenizes bundles and custom types", "[lexer]")
{
    std::string source =
        "bundle Person:\n"
        "    int id\n"
        "    int age";

    lexer.tokenizeFile(source);
    auto tokens = lexer.getTokens();

    // Line 0: bundle Person:
    REQUIRE(tokens.size() >= 3);
    REQUIRE(tokens[0][0].getToken() == "BUNDLE");
    REQUIRE(tokens[0][1].getToken() == "IDENTIFIER");
    REQUIRE(tokens[0][1].getValue() == "Person");
    REQUIRE(tokens[0][2].getToken() == "COLON");

    // Line 1: int id
    REQUIRE(tokens[1][0].getToken() == "INDENT");
    REQUIRE(tokens[1][1].getToken() == "INTTYPE");
    REQUIRE(tokens[1][2].getToken() == "IDENTIFIER");
    REQUIRE(tokens[1][2].getValue() == "id");

    // Line 2: int age
    REQUIRE(tokens[2][0].getToken() == "INDENT");
    REQUIRE(tokens[2][1].getToken() == "INTTYPE");
    REQUIRE(tokens[2][2].getToken() == "IDENTIFIER");
    REQUIRE(tokens[2][2].getValue() == "age");
}

TEST_CASE("Lexer tokenizes bundle definitions, fields, and constructors", "[lexer]")
{
    std::string source =
        "bundle Person:\n"
        "    int id, age\n"
        "    Person(int id, int age):\n"
        "        self.id = id";

    lexer.tokenizeFile(source);
    auto tokens = lexer.getTokens();

    REQUIRE(tokens.size() >= 4);

    // Line 0: bundle Person:
    REQUIRE(tokens[0][0].getToken() == "BUNDLE");
    REQUIRE(tokens[0][1].getToken() == "IDENTIFIER");
    REQUIRE(tokens[0][1].getValue() == "Person");
    REQUIRE(tokens[0][2].getToken() == "COLON");

    // Line 1: int id, age
    REQUIRE(tokens[1][0].getToken() == "INDENT");
    REQUIRE(tokens[1][1].getToken() == "INTTYPE");
    REQUIRE(tokens[1][2].getToken() == "IDENTIFIER");
    REQUIRE(tokens[1][2].getValue() == "id");
    REQUIRE(tokens[1][3].getToken() == "COMMA");
    REQUIRE(tokens[1][4].getToken() == "IDENTIFIER");
    REQUIRE(tokens[1][4].getValue() == "age");

    // Line 2: Person(int id, int age):
    REQUIRE(tokens[2][0].getToken() == "INDENT");
    REQUIRE(tokens[2][1].getToken() == "IDENTIFIER");
    REQUIRE(tokens[2][1].getValue() == "Person");
    REQUIRE(tokens[2][2].getToken() == "LPAREN");
    REQUIRE(tokens[2][3].getToken() == "INTTYPE");
    REQUIRE(tokens[2][4].getToken() == "IDENTIFIER");
    REQUIRE(tokens[2][4].getValue() == "id");
    REQUIRE(tokens[2][5].getToken() == "COMMA");
    REQUIRE(tokens[2][6].getToken() == "INTTYPE");
    REQUIRE(tokens[2][7].getToken() == "IDENTIFIER");
    REQUIRE(tokens[2][7].getValue() == "age");
    REQUIRE(tokens[2][8].getToken() == "RPAREN");
    REQUIRE(tokens[2][9].getToken() == "COLON");

    // Line 3: self.id = id
    REQUIRE(tokens[3][0].getToken() == "INDENT");
    REQUIRE(tokens[3][1].getToken() == "INDENT");
    REQUIRE(tokens[3][2].getToken() == "IDENTIFIER");
    REQUIRE(tokens[3][2].getValue() == "self");
    REQUIRE(tokens[3][3].getToken() == "DOT");
    REQUIRE(tokens[3][4].getToken() == "IDENTIFIER");
    REQUIRE(tokens[3][4].getValue() == "id");
    REQUIRE(tokens[3][5].getToken() == "ASSIGN");
    REQUIRE(tokens[3][6].getToken() == "IDENTIFIER");
    REQUIRE(tokens[3][6].getValue() == "id");
}

TEST_CASE("Lexer tokenizes bundle methods with custom return types and borrow parameters", "[lexer]")
{
    std::string source =
        "bundle Player:\n"
        "    Vector coords\n"
        "    move(borrow Vector delta) -> Player:\n"
        "        return self";

    lexer.tokenizeFile(source);
    auto tokens = lexer.getTokens();

    REQUIRE(tokens.size() >= 4);

    // Line 1: Vector coords
    REQUIRE(tokens[1][0].getToken() == "INDENT");
    REQUIRE(tokens[1][1].getToken() == "IDENTIFIER");
    REQUIRE(tokens[1][1].getValue() == "Vector");
    REQUIRE(tokens[1][2].getToken() == "IDENTIFIER");
    REQUIRE(tokens[1][2].getValue() == "coords");

    // Line 2: move(borrow Vector delta) -> Player:
    REQUIRE(tokens[2][0].getToken() == "INDENT");
    REQUIRE(tokens[2][1].getToken() == "IDENTIFIER");
    REQUIRE(tokens[2][1].getValue() == "move");
    REQUIRE(tokens[2][2].getToken() == "LPAREN");
    REQUIRE(tokens[2][3].getToken() == "BORROW");
    REQUIRE(tokens[2][4].getToken() == "IDENTIFIER");
    REQUIRE(tokens[2][4].getValue() == "Vector");
    REQUIRE(tokens[2][5].getToken() == "IDENTIFIER");
    REQUIRE(tokens[2][5].getValue() == "delta");
    REQUIRE(tokens[2][6].getToken() == "RPAREN");
    REQUIRE(tokens[2][7].getToken() == "ARROW");
    REQUIRE(tokens[2][8].getToken() == "IDENTIFIER");
    REQUIRE(tokens[2][8].getValue() == "Player");
    REQUIRE(tokens[2][9].getToken() == "COLON");

    // Line 3: return self
    REQUIRE(tokens[3][0].getToken() == "INDENT");
    REQUIRE(tokens[3][1].getToken() == "INDENT");
    REQUIRE(tokens[3][2].getToken() == "RETURN");
    REQUIRE(tokens[3][3].getToken() == "IDENTIFIER");
    REQUIRE(tokens[3][3].getValue() == "self");
}

TEST_CASE("Lexer tokenizes chained bundle field access and method calls", "[lexer]")
{
    std::string source =
        "p.coords.x += 5\n"
        "int total = p.getCoords().sum()";

    lexer.tokenizeFile(source);
    auto tokens = lexer.getTokens();

    REQUIRE(tokens.size() >= 2);

    // Line 0: p.coords.x += 5
    REQUIRE(tokens[0][0].getToken() == "IDENTIFIER");
    REQUIRE(tokens[0][0].getValue() == "p");
    REQUIRE(tokens[0][1].getToken() == "DOT");
    REQUIRE(tokens[0][2].getToken() == "IDENTIFIER");
    REQUIRE(tokens[0][2].getValue() == "coords");
    REQUIRE(tokens[0][3].getToken() == "DOT");
    REQUIRE(tokens[0][4].getToken() == "IDENTIFIER");
    REQUIRE(tokens[0][4].getValue() == "x");
    REQUIRE(tokens[0][5].getToken() == "PLUSASSIGN");
    REQUIRE(tokens[0][6].getToken() == "INT");
    REQUIRE(tokens[0][6].getValue() == "5");

    // Line 1: int total = p.getCoords().sum()
    REQUIRE(tokens[1][0].getToken() == "INTTYPE");
    REQUIRE(tokens[1][1].getToken() == "IDENTIFIER");
    REQUIRE(tokens[1][1].getValue() == "total");
    REQUIRE(tokens[1][2].getToken() == "ASSIGN");
    REQUIRE(tokens[1][3].getToken() == "IDENTIFIER");
    REQUIRE(tokens[1][3].getValue() == "p");
    REQUIRE(tokens[1][4].getToken() == "DOT");
    REQUIRE(tokens[1][5].getToken() == "IDENTIFIER");
    REQUIRE(tokens[1][5].getValue() == "getCoords");
    REQUIRE(tokens[1][6].getToken() == "LPAREN");
    REQUIRE(tokens[1][7].getToken() == "RPAREN");
    REQUIRE(tokens[1][8].getToken() == "DOT");
    REQUIRE(tokens[1][9].getToken() == "IDENTIFIER");
    REQUIRE(tokens[1][9].getValue() == "sum");
    REQUIRE(tokens[1][10].getToken() == "LPAREN");
    REQUIRE(tokens[1][11].getToken() == "RPAREN");
}
