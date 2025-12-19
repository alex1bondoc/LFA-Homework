import sys
from collections import deque

# Clasa pentru Automat (folosită pentru construcția AFN)
class Automat:
    def __init__(self, nr_stari=0, start=0, finale=None):
        self.n = nr_stari
        self.start = start
        self.finale = set(finale) if finale else set()
        # dictionar pentru tranzitii
        # de forma tranzitii reprezinta starile si fiecare stare are tranzitii
        self.tranzitii = {}

    def adauga_muchie(self, u, simbol, v):
        # daca starea u nu exista in dictionar, o cream
        if u not in self.tranzitii:
            self.tranzitii[u] = {}
        
        # daca simbolul nu exista pentru starea u, cream un set gol
        if simbol not in self.tranzitii[u]:
            self.tranzitii[u][simbol] = set()
            
        # adaugam starea destinatie v in setul corespunzator
        self.tranzitii[u][simbol].add(v)

    def decaleaza_stari(self, k):
        # mutăm indexul stărilor cu k pentru a concatena automatele
        nou = Automat(self.n, self.start + k, [x + k for x in self.finale])
        for u, cai in self.tranzitii.items():
            for simbol, noduri in cai.items():
                # copiem setul de noduri decalate in noul automat
                for v in noduri:
                    nou.adauga_muchie(u + k, simbol, v + k)
        return nou


def obtine_inchidere_e(afn, stari):
    # pentru trecerea din afn in afd
    # gaseste starile accesibile prin tranzitii vida (None)
    stiva = list(stari)
    inchidere = set(stari)
    while stiva:
        u = stiva.pop()
        # verificam daca starea u are tranzitii si daca are tranzitii e
        if u in afn.tranzitii and None in afn.tranzitii[u]:
            for v in afn.tranzitii[u][None]:
                if v not in inchidere:
                    inchidere.add(v)
                    stiva.append(v)
    return frozenset(inchidere)

def afn_la_afd(afn, alfabet):
    # transformam AFN in AFD prin gruparea starilor (subset construction)
    start_inchidere = obtine_inchidere_e(afn, {afn.start})
    mapare_stari = {start_inchidere: 0}
    lista_stari = [start_inchidere]
    tranzitii_afd = {}
    
    idx = 0
    while idx < len(lista_stari):
        set_curent = lista_stari[idx]
        tranzitii_afd[idx] = {}
        
        for simbol in alfabet:
            set_urmator = set()
            for u in set_curent:
                # verificam daca starea afn u are tranzitii pentru acest simbol
                if u in afn.tranzitii and simbol in afn.tranzitii[u]:
                    set_urmator.update(afn.tranzitii[u][simbol])
            
            inchidere = obtine_inchidere_e(afn, set_urmator)
            if inchidere not in mapare_stari:
                mapare_stari[inchidere] = len(lista_stari)
                lista_stari.append(inchidere)
            
            # setam tranzitia determinista
            tranzitii_afd[idx][simbol] = mapare_stari[inchidere]
        idx += 1

    finale = {i for i, s in enumerate(lista_stari) if s & afn.finale}
    return {'tranzitii': tranzitii_afd, 'finale': finale, 'start': 0}

def adauga_stare_gunoi(afd, alfabet):
    # starea gunoi tine tot ceea ce este inutil (tranzitii lipsa)
    tranz = afd['tranzitii']
    n = len(tranz)
    stare_gunoi = n
    nevoie_de_gunoi = False
    
    for i in range(n):
        for simbol in alfabet:
            # daca un simbol nu are tranzitie definita, il trimitem in gunoi
            if simbol not in tranz[i]:
                tranz[i][simbol] = stare_gunoi
                nevoie_de_gunoi = True
                
    if nevoie_de_gunoi:
        # starea de gunoi merge in ea insasi pe orice simbol
        tranz[stare_gunoi] = {simbol: stare_gunoi for simbol in alfabet}
    return afd

def construieste_afn(ast, alfabet):
    operatie = ast[0]
    
    if operatie == 'LIT':
        # cream un lant de stari pentru cuvantul literal
        cuvant = ast[1]
        afn = Automat(len(cuvant) + 1, 0, [len(cuvant)])
        for i, caracter in enumerate(cuvant):
            afn.adauga_muchie(i, caracter, i + 1)
        return afn
    
    if operatie == 'COMP':
        # complementul limbajului: AFD complet + inversare stari finale
        afn_interior = construieste_afn(ast[1], alfabet)
        afd = afn_la_afd(afn_interior, alfabet)
        afd = adauga_stare_gunoi(afd, alfabet)
        
        toate_stari = set(afd['tranzitii'].keys())
        afn_nou = Automat(len(toate_stari), afd['start'], toate_stari - afd['finale'])
        for u, pasi in afd['tranzitii'].items():
            for simbol, v in pasi.items():
                afn_nou.adauga_muchie(u, simbol, v)
        return afn_nou

    if operatie == 'UNION':
        # legam startul nou de toate ramurile prin e
        copii = [construieste_afn(c, alfabet) for c in ast[1]]
        rezultat = Automat(1, 0)
        decalaj_curent = 1
        for copil in copii:
            decalat = copil.decaleaza_stari(decalaj_curent)
            rezultat.adauga_muchie(rezultat.start, None, decalat.start)
            # actualizam dictionarul de tranzitii manual
            for u_stare, cai in decalat.tranzitii.items():
                if u_stare not in rezultat.tranzitii:
                    rezultat.tranzitii[u_stare] = cai
                else:
                    for simb, noduri in cai.items():
                        if simb not in rezultat.tranzitii[u_stare]:
                            rezultat.tranzitii[u_stare][simb] = noduri
                        else:
                            rezultat.tranzitii[u_stare][simb].update(noduri)
            rezultat.finale.update(decalat.finale)
            decalaj_curent += decalat.n
        rezultat.n = decalaj_curent
        return rezultat

    if operatie == 'CAT':
        # legam finalele unei parti de startul urmatoarei parti
        copii = [construieste_afn(c, alfabet) for c in ast[1]]
        if not copii:
            return Automat(1, 0, [0]) 
        rezultat = copii[0]
        for i in range(1, len(copii)):
            partea_urm = copii[i].decaleaza_stari(rezultat.n)
            for f in rezultat.finale:
                rezultat.adauga_muchie(f, None, partea_urm.start)
            # combinam tranzitiile
            for u_stare, cai in partea_urm.tranzitii.items():
                if u_stare not in rezultat.tranzitii:
                    rezultat.tranzitii[u_stare] = cai
                else:
                    for simb, noduri in cai.items():
                        if simb not in rezultat.tranzitii[u_stare]:
                            rezultat.tranzitii[u_stare][simb] = noduri
                        else:
                            rezultat.tranzitii[u_stare][simb].update(noduri)
            rezultat.finale = partea_urm.finale
            rezultat.n += partea_urm.n
        return rezultat
    
    return Automat(1, 0) 


def verifica_apartenenta(afd, cuvant):
    # simulam AFD-ul pe cuvant
    curent = afd['start']
    for simbol in cuvant:
        # daca simbolul nu e in alfabetul local al starii, reject
        if simbol not in afd['tranzitii'][curent]:
            return False
        curent = afd['tranzitii'][curent][simbol]
    return curent in afd['finale']

def gaseste_martor_diferentiere(afd1, afd2, alfabet):
    # BFS pentru gasirea celui mai scurt cuvant acceptat diferit
    afd1 = adauga_stare_gunoi(afd1, alfabet)
    afd2 = adauga_stare_gunoi(afd2, alfabet)
    
    coada = deque([(afd1['start'], afd2['start'], "")])
    vizitate = {(afd1['start'], afd2['start'])}
    
    while coada:
        u1, u2, cuvant = coada.popleft()
        if (u1 in afd1['finale']) != (u2 in afd2['finale']):
            return cuvant
        
        for simbol in alfabet:
            v1, v2 = afd1['tranzitii'][u1][simbol], afd2['tranzitii'][u2][simbol]
            if (v1, v2) not in vizitate:
                vizitate.add((v1, v2))
                coada.append((v1, v2, cuvant + simbol))
    return None


def tokenizeaza_si_parseaza(linie):
    # pentru a putea separa mai bine parantezele
    tokeni = linie.replace('(', ' ( ').replace(')', ' ) ').split()
    stiva = []
    # luam fiecare token
    for t in tokeni:
        # element nou
        if t == '(':
            stiva.append([])
        elif t == ')':
            # s a terminat un element
            continut = stiva.pop()
            operator = continut[0]
            # complement, concatenare sau reuniune
            if operator == 'COMP':
                nod = ('COMP', continut[1])
            elif operator in ('UNION', 'CAT'):
                nod = (operator, continut[1:])
            if not stiva:
                return nod
            stiva[-1].append(nod)
        elif t in ('COMP', 'UNION', 'CAT', 'NIL'):
            # operatori
            if t == 'NIL':
                nod_nil = ('NIL',)
                if not stiva: return nod_nil
                stiva[-1].append(nod_nil)
            else:
                stiva[-1].append(t)
        else:
            # cuvant simplu
            nod_lit = ('LIT', t)
            if not stiva: return nod_lit
            stiva[-1].append(nod_lit)
    return None 

def main():
    # citim
    date_intrare = sys.stdin.read().splitlines()
    # luam tipul de exercitiu
    mod = date_intrare[0].strip()
    #luam alfabetul 
    alfabet = list(date_intrare[1].strip())
    # cazul membership
    if mod == 'MEMBERSHIP':
        # construim afd
        ast = tokenizeaza_si_parseaza(date_intrare[2])
        afd = afn_la_afd(construieste_afn(ast, alfabet), alfabet)
        # facem parcurgerea grafului pentru a vedea daca se termina pe stare
        # finala deci ar apartine limbajului
        for i in range(4, 4 + int(date_intrare[3])):
            if verifica_apartenenta(afd, date_intrare[i].strip()):
                print("YES")
            else :
                print("NO")

    elif mod == 'EQUIVALENCE':
        #cazul eq
        # construim cele 2 afd uri si cautam in ele daca comput acelas limbaj prin 
        # parcurgerea tuturor drumurilor pana gasim ceva diferit cu bfs
        afd1 = afn_la_afd(construieste_afn(tokenizeaza_si_parseaza(date_intrare[2]), alfabet), alfabet)
        afd2 = afn_la_afd(construieste_afn(tokenizeaza_si_parseaza(date_intrare[3]), alfabet), alfabet)
        cuv= gaseste_martor_diferentiere(afd1, afd2, alfabet)
        if cuv is None:
            print("YES")
        else:
            print(f"NO\n{martor}")
            res1 = "YES" if verifica_apartenenta(afd1, cuv) else "NO"
            res2 = "YES" if verifica_apartenenta(afd2, cuv) else "NO"
            print(f"{res1} {res2}")

if __name__ == "__main__":
    main()