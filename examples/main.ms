bring container as A

func copyAndMutatePlayer(A::Player p) -> A::Player:
    p.age = 999
    return p

func borrowAndMutatePlayer(borrow A::Player p):
    p.age += 10

// // 1. Default & overloaded constructors + nested bundle fields
// A::Vector v1 = A::Vector()
// A::Vector v2 = A::Vector(3, 4)
// print(v1.sum())                 // Expected: 30
// print(v2.sum())                 // Expected: 7

// // 2. Method returning same bundle type (leaves original untouched)
// A::Vector v3 = v2.scaled(10)
// print(v2.x)                     // Expected: 3
// print(v3.x)                     // Expected: 30

// // 3. In-place method mutation on self
// v2.scaleInPlace(2)
// print(v2.x)                     // Expected: 6
// print(v2.y)                     // Expected: 8

// // 4. Constructor with explicit return + nested field reads/writes
// A::Player p1 = A::Player()
// print(p1.getAge())              // Expected: 18

// p1.birthday()
// print(p1.age)                   // Expected: 19

// // 5. Method returning a different bundle (getCoords -> Vector) and same bundle (withAge -> Player)
// A::Vector extracted = p1.getCoords()
// print(extracted.sum())          // Expected: 15

// A::Player p2 = p1.withAge(50)
// print(p1.age)                   // Expected: 19 (unchanged)
// print(p2.age)                   // Expected: 50

// // 6. Value-copy parameter (original p1 must remain unaffected)
// A::Player p3 = copyAndMutatePlayer(p1)
// print(p1.age)                   // Expected: 19
// print(p3.age)                   // Expected: 999

// // 7. Borrow parameter (original p1 must be mutated in place)
// borrowAndMutatePlayer(p1)
// print(p1.age)                   // Expected: 29
