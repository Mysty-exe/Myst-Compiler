bundle Vector:
    int x, y
    Vector():
        self.x = 324
        self.y = 234

bundle Player:
    Vector coords
    int age

    Player(int num)

    getX() -> int:
        return self.age

func getPlayer(Player p) -> Player:
    return p

Player player = Player(324)
Player p = getPlayer(player)
