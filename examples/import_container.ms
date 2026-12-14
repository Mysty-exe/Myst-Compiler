expose { Vector }

bundle Vector:
    int x, y

    Vector()
    Vector(int x, int y):
        self.x = x
        self.y = y

    getX() -> int:
        return self.x
    
    getY() -> int:
        return self.y
