# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
# =============================================================================
# jenga_du_lisezmoi.py — Le .jenga d'un projet DEPUIS ZÉRO, recopié du LISEZMOI du kit, comme le ferait un
# apprenant : le PREMIER bloc ```python du LISEZMOI, tel quel. Le workflow build-kits-mac éprouve donc la
# consigne écrite, pas un .jenga tenu à part : si le LISEZMOI se trompe, le projet ne se construit pas.
#
#   python3 jenga_du_lisezmoi.py <LISEZMOI.md> <MonProjet.jenga>
# Code 0 : écrit ; 1 : aucun bloc python, ou un bloc sans loadkit(...) ni workspace(...).
# =============================================================================
import sys


def BlocPython(texte):
    lignes, dedans, bloc = texte.splitlines(), False, []
    for ligne in lignes:
        if not dedans and ligne.strip() == "```python":
            dedans = True
            continue
        if dedans and ligne.strip() == "```":
            return "\n".join(bloc) + "\n"
        if dedans:
            bloc.append(ligne)
    return None


def main():
    if len(sys.argv) != 3:
        print("usage : jenga_du_lisezmoi.py <LISEZMOI.md> <MonProjet.jenga>")
        return 1
    with open(sys.argv[1], encoding="utf-8") as f:
        bloc = BlocPython(f.read())
    if bloc is None:
        print("ECHEC : aucun bloc ```python dans %s" % sys.argv[1])
        return 1
    if "loadkit(" not in bloc or "workspace(" not in bloc:
        print("ECHEC : le premier bloc python de %s n'a pas loadkit(...) et workspace(...)" % sys.argv[1])
        return 1
    with open(sys.argv[2], "w", encoding="utf-8", newline="\n") as f:
        f.write(bloc)
    print("MonProjet.jenga recopie du LISEZMOI (%d lignes)" % bloc.count("\n"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
