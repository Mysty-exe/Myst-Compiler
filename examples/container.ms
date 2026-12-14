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

    Player(int num):
        self.age = num
        Player p = Player()
        return p
    
    Player():
        return Player(34)

    initPlayer() -> Player:
        Player player = Player(32)
        return player

    initSelf() -> Player:
        return self

    getX() -> int:
        return self.age

func testFunc(borrow int x):
    x += 4243
    print(x)

func initFunc() -> Player:
    return Player(234)

func initFunc2(Player p) -> Player:
    print(p.age + 63345)
    return p

func initFunc3(borrow Player p) -> Player:
    return p

func initFunc4(borrow Player p) -> Player:
    print(p.age + 234)
    Player kjs = Player(Vector(), 324)
    return kjs

Player p = initFunc()
Player p2 = initFunc2(Player())
Player p3 = initFunc3(p2)
Player p4 = initFunc4(p3)
