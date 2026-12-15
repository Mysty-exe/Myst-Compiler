bundle Vector:
    public int x, y

    Vector():
        self.x = 10
        self.y = 20

    Vector(int x, int y):
        self.x = x
        self.y = y

    addX(int x):
        self.x += x

    scaled(int factor) -> Vector:
        return Vector(self.x * factor, self.y * factor)

bundle Player:
    Vector coords
    public int age

    Player(Vector coords, int age):
        self.coords = coords
        self.age = age

bundle Counter:
    public int val

    Counter(int val):
        if val < 0:
            self.val = 0
            return self
        self.val = val

    clampMax(int maxVal) -> Counter:
        if self.val > maxVal:
            return Counter(maxVal)
        return self

func borrowAndMutatePlayer(borrow Player p):
    p.age += 10

func innerBump(borrow Player p):
    p.age += 5

func outerBump(borrow Player p):
    innerBump(p)

func localScopeTest() -> int:
    Vector a = Vector(2, 3)
    Vector b = a
    b.addX(10)
    Player p = Player(a, 25)
    borrowAndMutatePlayer(p)
    return a.x + b.x + p.age

// 1. Local stack bundles, copy-init isolation, and borrow mutation on local stack
print(localScopeTest())             // Expected: 49

// 2. Self-reassignment and value-copy reassignment on existing bundle variables
Vector v = Vector(3, 4)
v = v.scaled(10)
print(v.x)                          // Expected: 30
print(v.y)                          // Expected: 40

Vector other = Vector(1, 2)
v = other
other.x = 99
print(v.x)                          // Expected: 1

// 3. Early returns inside if/else branches in constructors and methods
Counter cNeg = Counter(-5)
Counter cPos = Counter(12)
print(cNeg.val)                     // Expected: 0
print(cPos.val)                     // Expected: 12

Counter cClamped = cPos.clampMax(8)
Counter cUnchanged = cPos.clampMax(20)
print(cClamped.val)                 // Expected: 8
print(cUnchanged.val)               // Expected: 12

// 4. Loops + multi-layer borrow forwarding
Player p = Player(Vector(1, 1), 10)
int i = 0
while i < 3:
    outerBump(p)
    i += 1
print(p.age)                        // Expected: 25