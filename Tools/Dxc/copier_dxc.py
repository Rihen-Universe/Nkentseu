# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
# (02/12/2026, temps-reel-realiste-20) COPIER LE DXC VERIFIE A COTE D'UN EXECUTABLE, a la construction (etape
# « postbuild » posee par nkentseudependson, config/modules.jenga, pour toute application Windows qui tire NKRHI).
# Decision du coordinateur (02/12, delegation de Rodolf) : dxcompiler.dll et dxil.dll sont copiees a cote des
# executables, depuis le dossier verifie HORS du depot, jamais commitees ; leur licence est ecrite a cote.
#
# LA SOURCE : NK_DXC_DOSSIER s'il est pose, sinon C:\Rihen\outils_ext\dxc_v1.9.2609\extrait (le dossier que remplit
# Tools\Dxc\recuperer_dxc.ps1 : archive officielle, empreinte publiee par GitHub, signature Microsoft verifiees).
# LA GARDE : chaque DLL doit avoir EXACTEMENT l'empreinte SHA-256 epinglee ci-dessous (celle des fichiers verifies le
# 02/12/2026) ; sinon rien n'est copie et la construction echoue (code 1) : un binaire different n'est pas le notre.
# Source absente (une autre machine) : un avis, rien n'est copie, code 0. DX12 ne charge QUE la DLL a cote de
# l'executable (02/12/2026, temps-reel-realiste-21, arbitrage du coordinateur : plus de NK_DXCOMPILER, de PATH ni de
# %VULKAN_SDK%\Bin) : sans elle, le message « DXC INTROUVABLE » dit quoi faire, puis le repli FXC (le PBR ne compile pas).
# Ancienne phrase, gardee pour memoire : « DX12 retombe alors sur NK_DXCOMPILER, le PATH ou FXC, comme avant ».
#   python copier_dxc.py <dossier de l'executable>
import hashlib
import os
import shutil
import sys

EPINGLEES = {
    "dxcompiler.dll": "0689E2FEE0A1C9DF8662A59680469F24E2A3AD7CE6BBBCC9284F7A83172BFC59",
    "dxil.dll": "64BE2368211D257A038A7D4EA6BB3E24C878EB8D588C7B8414FCCF759B69C2AC",
}
LICENCES = ["LICENSE-MS.txt", "LICENSE-LLVM.txt", "LICENCE-MIT.txt"]
DEFAUT = r"C:\Rihen\outils_ext\dxc_v1.9.2609\extrait"


def empreinte(chemin):
    h = hashlib.sha256()
    with open(chemin, "rb") as f:
        for bloc in iter(lambda: f.read(1 << 20), b""):
            h.update(bloc)
    return h.hexdigest().upper()


def main():
    if len(sys.argv) != 2:
        print("[dxc] usage : copier_dxc.py <dossier de l'executable>")
        return 2
    dest = sys.argv[1]
    racine = os.environ.get("NK_DXC_DOSSIER") or DEFAUT
    binx64 = os.path.join(racine, "bin", "x64")
    if not os.path.isdir(binx64):
        print(f"[dxc] avis : {binx64} absent ; DXC non copie (Tools\\Dxc\\recuperer_dxc.ps1 le recupere)")
        return 0
    for nom, attendue in EPINGLEES.items():
        src = os.path.join(binx64, nom)
        if not os.path.isfile(src) or empreinte(src) != attendue:
            print(f"[dxc] REFUS : {src} absent ou d'empreinte differente de la valeur epinglee ; rien n'est copie")
            return 1
    os.makedirs(dest, exist_ok=True)
    copies = 0
    for nom, attendue in EPINGLEES.items():
        cible = os.path.join(dest, nom)
        if os.path.isfile(cible) and empreinte(cible) == attendue:
            continue  # deja la, identique : pas de reecriture (un executable lance peut la tenir ouverte)
        shutil.copyfile(os.path.join(binx64, nom), cible)
        copies += 1
    for lic in LICENCES:
        src = os.path.join(racine, lic)
        if os.path.isfile(src):
            shutil.copyfile(src, os.path.join(dest, "DXC_" + lic))
    print(f"[dxc] {copies} DLL copiee(s) vers {dest} (empreintes epinglees verifiees ; licences DXC_*.txt a cote)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
