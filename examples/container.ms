bundle Vector:
    int x, y
    Vector()

bundle Player:
    Vector coords
    int age

    Player(int a):
        age = 34
        return self

    getX() -> int:
        return self.age
