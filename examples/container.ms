bundle Vector:
    int x, y
    Vector():
        self.x = 324
        self.y = 234

bundle Player:
    Vector coords
    int age

    Player(Vector vector, int num):
        self.coords = vector
        self.age = num

    getX() -> int:
        return self.age

Vector v = Vector()
Player player = Player(v, 324)
int a = player.getX()