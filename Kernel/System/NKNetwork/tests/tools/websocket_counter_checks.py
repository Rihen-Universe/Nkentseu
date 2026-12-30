#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
"""
websocket_counter_checks.py : une borne retirée fait-elle rougir son témoin ?
=============================================================================
Le banc (tests/test_websocket_host.cpp, témoins H1 à H20) est vert. Un banc vert ne prouve quelque chose que s'il sait
rougir : ce script retire UNE borne dans une COPIE du fichier source, recompile cette copie, la lie devant la bibliothèque
NKNetwork déjà construite, relance le banc, et exige que le témoin annoncé tombe. Aucun interrupteur de banc ne vit donc dans
le produit, et rien n'est écrit dans Build.

Avant : `jenga build --target NKNetwork_Tests --config Debug --force-tests`, depuis la racine du dépôt (le script reprend les
commandes exactes de Build/compile_commands.json, et les objets du banc). Si ce fichier manque (Linux) :
`jenga gen --compile-commands --config Debug --platform Linux --output Build`, avec les options de la construction.

    python Kernel/System/NKNetwork/tests/tools/websocket_counter_checks.py --dossier DOSSIER [--config Debug]
                                                                             [--seules NOM,NOM] [--verrou DOSSIER_VERROU]

--verrou : un dossier créé le temps de chaque compilation (plusieurs constructions sur la même machine). Une compilation à la
fois. Code rendu : 0 si la copie intacte est verte et si chaque borne retirée rougit son témoin.
"""

import argparse
import glob
import json
import os
import re
import shutil
import subprocess
import sys
import time

WINDOWS = os.name == "nt"
T = "Kernel/System/NKNetwork/src/NKNetwork/Transport/"
HOTE, CLIENT, TRAMES, PRISE = T + "NkWebSocketHost.cpp", T + "NkWebSocketClient.cpp", T + "NkWebSocketProtocol.cpp", T + "NkSocket.cpp"

# (nom, fichier, texte, texte sans la borne, le témoin qui doit tomber, systèmes)
BORNES = [
    # (29/12/2026) Textes remis sur les noms anglais du code (refonte des noms) : un texte absent ne mute rien.
    ("port-reel", HOTE, "mAddress = mListen.GetLocalAddr();", "mAddress = address;", "H1_", "WL"),
    ("clients-au-plus", HOTE, "if (mSlots >= mBounds.maxClients) {", "if (false) {", "H2_", "WL"),
    ("longueur", TRAMES, "if (size > mMaxBytes || mMessage.Length() + size > mMaxBytes) {", "if (false) {", "H5_", "WL"),
    ("masque", TRAMES, "if (masked != mMasked) {", "if (false) {", "H6_", "WL"),
    ("texte-juste", TRAMES, "if (!Binary() && !NkWebSocketTextIsValid(mMessage)) {", "if (false) {", "H7_", "WL"),
    ("file-d-envoi", HOTE, "+ size + kHeader > mBounds.maxSendQueueBytes) {", "+ size + kHeader > static_cast<usize>(-1)) {", "H9_", "WL"),
    ("ouvertures-en-cours", HOTE, "mOpenings < mBounds.maxOpening && ", "", "H11_", "WL"),
    ("delai-d-ouverture", HOTE, "if (mNow - link.since >= mBounds.openingMs) {", "if (false) {", "H11_", "WL"),
    ("client-muet", HOTE, "} else if (mNow - link.pingA >= mBounds.pongWaitMs) {", "} else if (false) {", "H12_", "WL"),
    ("messages-par-seconde", HOTE, "if (link.tokensMessages >= 1.0) {", "if (true) {", "H13_", "WL"),
    ("inondation", HOTE, "if (link.patience < 1.0) {", "if (false) {", "H13_", "WL"),
    # L'instruction tient sur deux lignes : la condition passe à faux, `wanted` reste ce qui était demandé.
    ("octets-par-seconde", HOTE, "wanted = link.tokensBytes < static_cast<float64>(wanted) ? static_cast<uint32>(link.tokensBytes)",
     "wanted = false ? static_cast<uint32>(link.tokensBytes)", "H14_", "WL"),
    ("delai-de-fermeture", HOTE, "|| mNow >= link.closeEnd) {", "|| false) {", "H15_", "WL"),
    ("origine", HOTE, "if (!allowed) {", "if (false) {", "H16_", "WL"),
    ("jeton", HOTE, "if (!mHeader.Empty() && !SameSecret(", "if (false && !SameSecret(", "H16_", "WL"),
    ("sous-protocole", HOTE, "if (!mProtocol.Empty() && askedProtocols > 0u && ", "if (false && ", "H16_", "WL"),
    ("requete-d-ouverture", HOTE, "> kOpeningMax) {", "> kOpeningMax * 1000u) {", "H17_", "WL"),
    ("lignes-du-journal", HOTE, "if (mLogLines >= kLinesPerSecond) {", "if (false) {", "H18_", "WL"),
    ("preuve-du-serveur", CLIENT, "const bool proved = NkHttpHeaderValue(response, \"Sec-WebSocket-Accept\") == NkWebSocketAcceptKey(mKey);",
     "const bool proved = true;", "H20_", "WL"),
    # Linux : écrire à un client parti envoie SIGPIPE, qui tue le programme ; un port fermé reste pris une minute.
    ("client-parti", PRISE, "static constexpr int kNkSendFlags = MSG_NOSIGNAL;", "static constexpr int kNkSendFlags = 0;", "H10_", "L"),
    ("port-rouvert", PRISE, "SetOption(mHandle, SOL_SOCKET, SO_REUSEADDR);", "(void)0;", "H1_", "L"),
]


def commande_de(base, source):
    """La commande par laquelle Jenga a compilé cette source de NKNetwork."""
    for e in base:
        if e["file"].replace("\\", "/").endswith(source):
            mots = list(e["arguments"])
            propre, saute = [], False
            for m in mots[:-1]:  # la source est le dernier mot
                if saute:
                    saute = False
                elif m in ("-o", "-MF", "-MT"):
                    saute = True
                elif m != "-MMD":
                    propre.append(m)
            return propre
    return None


def read_bench(sortie):
    """{témoin: vert ?} d'après « n/m assertions »."""
    vus = {}
    for ligne in re.sub(r"\x1b\[[0-9;]*m", "", sortie).splitlines():
        m = re.search(r"(H\d+_\w+).*?(\d+)/(\d+) assertions", ligne)
        if m:
            vus[m.group(1)] = m.group(2) == m.group(3) and int(m.group(3)) > 0
    return vus


class Lock:
    def __init__(self, dossier):
        self.dossier = dossier

    def __enter__(self):
        while self.dossier:
            try:
                os.mkdir(self.dossier)
                with open(self.dossier + "/qui", "w") as f:
                    f.write("contre-epreuves NKNetwork\n")
                with open(self.dossier + "/depuis", "w") as f:
                    f.write(time.strftime("%H:%M:%S\n"))
                return self
            except FileExistsError:
                time.sleep(3)
        return self

    def __exit__(self, *_):
        if self.dossier:
            shutil.rmtree(self.dossier, ignore_errors=True)


def main():
    sys.stdout.reconfigure(encoding="utf-8")
    ap = argparse.ArgumentParser()
    ap.add_argument("--dossier", required=True)
    ap.add_argument("--config", default="Debug")
    ap.add_argument("--seules", default="")
    ap.add_argument("--verrou", default="")
    o = ap.parse_args()
    system_name = "Windows" if WINDOWS else "Linux"
    cible = "%s-%s" % (o.config, system_name)
    with open("Build/compile_commands.json", encoding="utf-8") as f:
        base = json.load(f)
    objets = "Build/Obj/%s/NKNetwork_Tests" % cible
    banc = [os.path.join(objets, n) for n in sorted(os.listdir(objets)) if n.endswith((".obj", ".o"))]
    # Linux range ses bibliothèques par fenêtrage (Debug-Linux-headless...) ; le module des tests reste dans Debug-Linux.
    libs = [d for d in sorted(glob.glob("Build/Lib/%s*" % cible)) if "-uwp" not in d]
    ordre = ["NKNetwork", "NKFileSystem", "NKThreading", "NKTime", "NKLogger", "NKMath", "NKContainers", "NKMemory", "NKCore", "NKPlatform", "__Unitest__"]
    archives = []
    for n in ordre:
        trouvee = next((c for c in (d + p for l in libs for d in (l + "/", "%s/%s/" % (l, n)) for p in (n.strip("_") + ".lib", "lib%s.a" % n.strip("_"), n.strip("_") + ".a")) if os.path.isfile(c)), None)
        if not trouvee:
            print("bibliothèque absente : %s dans %s" % (n, ", ".join(libs) or "Build/Lib/%s" % cible))
            return 2
        archives.append(trouvee)
    systemes = ["-lws2_32", "-lsecur32", "-lcrypt32", "-lwinmm"] if WINDOWS else ["-lpthread", "-ldl"]
    dossier = os.path.abspath(o.dossier)
    os.makedirs(dossier, exist_ok=True)
    durees = {}

    def epreuve(label, source, ancien, neuf):
        """Compile la copie, la lie, lance le banc. Rend ({témoin: vert}, code) ; code None : le banc ne finit pas."""
        with open(source, encoding="utf-8", newline="") as f:
            texte = f.read()
        if ancien is not None:
            if texte.count(ancien) != 1:
                raise SystemExit("%s : %d fois « %s » dans %s" % (label, texte.count(ancien), ancien[:70], source))
            texte = texte.replace(ancien, neuf)
        copie = os.path.join(dossier, os.path.basename(source))
        objet, exe = os.path.join(dossier, "copie.obj"), os.path.join(dossier, "banc" + (".exe" if WINDOWS else ""))
        with open(copie, "w", encoding="utf-8", newline="") as f:
            f.write(texte)
        compiler = commande_de(base, source)
        if not compiler:
            raise SystemExit("%s n'est pas dans Build/compile_commands.json : construire NKNetwork_Tests d'abord" % source)
        clang = compiler[0]
        lieur = clang[:-9] + "clang++.exe" if clang.endswith("clang.exe") else (clang if clang.endswith("++") else clang + "++")
        cible_clang = [m for m in compiler if m.startswith("--target=")]
        with Lock(o.verrou):
            # La copie vit ailleurs : les en-têtes voisins (« pch/ », le dossier du fichier) restent ceux du dépôt.
            r = subprocess.run(compiler + ["-I" + os.path.abspath(os.path.dirname(source)), "-Wno-unused", "-o", objet, copie], stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
            if r.returncode == 0:
                r = subprocess.run([lieur] + cible_clang + ["-o", exe, objet] + banc + ["-Wl,--start-group"] + archives + ["-Wl,--end-group"] + systemes,
                                   stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        if r.returncode != 0:
            erreurs = [l for l in r.stdout.decode("utf-8", "replace").splitlines() if "error" in l or "undefined" in l]
            raise SystemExit("%s : la copie ne se construit pas\n%s" % (label, "\n".join(erreurs[:6])))
        debut = time.monotonic()
        try:
            r = subprocess.run([exe, "--no-colors", "--no-progress", "--filter=NKNetworkWebSocketHost"], cwd=dossier, stdout=subprocess.PIPE,
                               stderr=subprocess.STDOUT, timeout=180)
            with open(os.path.join(dossier, "banc_%s.txt" % label), "wb") as f:
                f.write(r.stdout)
            return read_bench(r.stdout.decode("utf-8", "replace")), r.returncode
        except subprocess.TimeoutExpired as e:
            return read_bench((e.stdout or b"").decode("utf-8", "replace")), None
        finally:
            durees[label] = time.monotonic() - debut

    print("CONTRE-ÉPREUVES DE NKNETWORK (%s)\n" % cible)
    sain, code = epreuve("intacte", HOTE, None, None)
    all = sorted(sain, key=lambda n: int(re.match(r"H(\d+)", n).group(1)))
    rouges = [n for n in all if not sain[n]]
    print("  [%s] la copie intacte : %d témoins, rouges : %s, code %s" % (" OK " if code == 0 and len(all) == 20 and not rouges else "ECHEC", len(all), rouges or "aucun", code) + ", %.1f s" % durees["intacte"], flush=True)
    echecs = 0 if code == 0 and len(all) == 20 and not rouges else 1
    seules = [n for n in o.seules.split(",") if n]
    for label, source, ancien, neuf, temoin, ou in BORNES:
        if system_name[0] not in ou or (seules and label not in seules):
            continue
        vus, code = epreuve(label, source, ancien, neuf)
        tombes = [n.split("_")[0] for n in all if not vus.get(n, False)]
        ok = temoin[:-1] in tombes and code != 0
        echecs += 0 if ok else 1
        suite = "" if len(vus) == len(all) else (" (banc arrêté en route, code %s)" % code)
        print("  [%s] sans « %s » : %s tombe%s ; en tout %s" % (" OK " if ok else "ECHEC", label, temoin[:-1], suite, ", ".join(tombes) or "aucun") + ", %.1f s" % durees[label], flush=True)
    print("\n%s" % ("TOUTES LES BORNES SONT PROUVÉES" if echecs == 0 else "%d ÉCHEC(S)" % echecs))
    return 0 if echecs == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
