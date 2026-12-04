bundle Vector:
    int x, y
    Vector()

bundle Player:
    Vector coords
    int age

    Player(int a):
        int sum = self.getX()
        self.age += 34

        Player p = Player(3)
        return self

    getX() -> int:
        return self.age

Player player = Player(4)
