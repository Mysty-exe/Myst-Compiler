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
    
    addY(int y):
        self.y += y

    sum() -> int:
        return self.x + self.y

    scaled(int factor) -> Vector:
        return Vector(self.x * factor, self.y * factor)

    scaleInPlace(int factor):
        self.x = self.x * factor
        self.y = self.y * factor

bundle Player:
    Vector coords
    public int age

    Player():
        return Player(Vector(1, 2), 18)

    Player(Vector coords, int age):
        self.coords = coords
        self.age = age

    getAge() -> int:
        return self.age

    getCoords() -> Vector:
        return self.coords

    withAge(int newAge) -> Player:
        return Player(self.coords, newAge)

    birthday():
        self.age += 1

func copyAndMutatePlayer(Player p) -> Player:
    p.age = 999
    return p

func borrowAndMutatePlayer(borrow Player p):
    p.age += 10

// 1. Default & overloaded constructors + nested bundle fields
Vector v1 = Vector()
Vector v2 = Vector(3, 4)
print(v1.sum())                 // Expected: 30
print(v2.sum())                 // Expected: 7

// 2. Method returning same bundle type (leaves original untouched)
Vector v3 = v2.scaled(10)
print(v2.x)                     // Expected: 3
print(v3.x)                     // Expected: 30

// 3. In-place method mutation on self
v2.scaleInPlace(2)
print(v2.x)                     // Expected: 6
print(v2.y)                     // Expected: 8

// 4. Constructor with explicit return + nested field reads/writes
Player p1 = Player()
print(p1.getAge())              // Expected: 18

p1.birthday()
print(p1.age)                   // Expected: 19

// 5. Method returning a different bundle (getCoords -> Vector) and same bundle (withAge -> Player)
Vector extracted = p1.getCoords()
print(extracted.sum())          // Expected: 15

Player p2 = p1.withAge(50)
print(p1.age)                   // Expected: 19 (unchanged)
print(p2.age)                   // Expected: 50

// 6. Value-copy parameter (original p1 must remain unaffected)
Player p3 = copyAndMutatePlayer(p1)
print(p1.age)                   // Expected: 19
print(p3.age)                   // Expected: 999

// 7. Borrow parameter (original p1 must be mutated in place)
borrowAndMutatePlayer(p1)
print(p1.age)                   // Expected: 29
