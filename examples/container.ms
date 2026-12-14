bundle Vector:
    int x, y

    Vector(int x, int y):
        self.x = x
        self.y = y

    sum() -> int:
        return self.x + self.y

func scaleInPlace(borrow Vector v, int factor):
    v.x *= factor
    v.y *= factor

func factorial(int n) -> int:
    if n <= 1:
        return 1

    return n * factorial(n - 1)

Vector v = Vector(3, 4)
scaleInPlace(v, 10)
print(v.sum())

infer ans = factorial(5)
print(ans)

// Expected output:
// 70
// 120