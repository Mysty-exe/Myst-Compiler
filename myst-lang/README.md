# Myst Language Support

`myst-lang` is the official Visual Studio Code extension for the **Myst Programming Language**. It provides rich syntax highlighting and language configuration support for `.ms` and `.myst` source files.

## Features

### Syntax Highlighting

The extension provides clean, theme-aware syntax highlighting for all core constructs of the Myst language:

- **Definitions & Modifiers:** `bundle`, `func`, `borrow`, `infer`, `self`
- **Control Flow:** `if`, `elseif`, `else`, `while`, `for`, `stop`, `skip`, `return`, `and`, `or`, `not`
- **Modules:** `expose`, `bring`, `as`, `::`
- **Primitive Types:** `char`, `int`, `decimal`, `bool`
- **Literals & Constants:**
  - Booleans (`true`, `false`)
  - Integers and decimal numbers
  - Single-quoted character literals (e.g., `'a'`, `'\n'`) and strings
- **Comments:** Single-line comments starting with `//`
- **Operators:** Arithmetic (`+`, `-`, `*`, `/`, `%`, `^`), assignment and compound assignment (`=`, `+=`, `-=`, `*=`, `/=`), comparison (`==`, `!=`, `<`, `>`, `<=`, `>=`), and logical (`&&`, `||`).

---

## Example Code

```ms
bundle Vector:
    int x, y

    Vector(int x, int y):
        self.x = x
        self.y = y

    sum() -> int:
        return self.x + self.y

func scaleX(borrow Vector v, int factor):
    // Mutates the caller's Vector in place
    v.x *= factor

infer v = Vector(3, 4)
scaleX(v, 10)
print(v.sum())
```
