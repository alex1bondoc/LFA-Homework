class Automat:
    def __init__(self, nr_stari=0, start=0, finale=None):
        self.n = nr_stari
        self.start = start
        self.finale = set(finale) if finale else set()
        self.tranzitii = defaultdict(lambda: defaultdict(set))

    def adauga_muchie(self, u, simbol, v):
        self.tranzitii[u][simbol].add(v)

    def decaleaza_stari(self, k):
        nou = Automat(self.n, self.start + k, [x + k for x in self.finale])
        for u, cai in self.tranzitii.items():
            for simbol, noduri in cai.items():
                nou.tranzitii[u + k][simbol] = {x + k for x in noduri}
        return nou

if __name__ == "__main__"
    print("ok")