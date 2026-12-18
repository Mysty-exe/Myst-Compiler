bring container2 as A
expose {Vector, Player}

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

bundle Something:
    int q, w
    Something()


func testing(A::Something test) -> Something:
    print(test.a)
    return test

A::Something sum2 = A::Something()
Something sum3 = Something()
Something a = testing(sum2)
