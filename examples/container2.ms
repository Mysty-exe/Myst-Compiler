expose {Something, sum, testing}

bundle Something:
    public int a, b

    Something()
    getSomething() -> int:
        return 324
    seeSomething()

func testing(Something test):
    print(test.a)

Something sum = Something()
