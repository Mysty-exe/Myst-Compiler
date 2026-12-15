expose { Vector }

bundle Vector:
    public int x, y, z
    public decimal magnitude

    Vector()
    Vector(int x, int y, int z):
        self.x = x
        self.y = y
        self.z = z

    getX() -> int:
        return self.x
    
    getY() -> int:
        return self.y
    
    getZ() -> int:
        return self.z