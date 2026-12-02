bundle Vector:
    int x, y
    Vector()

bundle Player:
    Vector coords
    int age

    Player(int a):
        int sum = self.getX()
        return self

    getX() -> int:
        return self.age
