bundle Vector:
    int x, y
    Vector():
        self.x = 324
        self.y = 234

bundle Player:
    Vector coords
    int age

    Player(Vector coords, int num)

    getX() -> int:
        return self.age

// func getPlayer() -> Player:
//     return Player(234)

Player(Vector(), 243)
