# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
"""Remplace des mots entiers (table JSON ancien -> nouveau) dans le module NKWindow, hors chaines.
Les commentaires ne changent que pour les noms composés. Usage : nk_rename_words.py <table.json> dry|apply (depuis la racine).
Sert aux fichiers que le compilateur ne voit pas (Cocoa, UIKit, Android, XLib...)."""
import re,sys,json,glob,collections,os
mp=json.load(open(sys.argv[1],encoding="utf-8"));
mode=sys.argv[2]  # dry | apply
root="Kernel/Runtime/NKWindow/"
TOK=re.compile(r'//[^\n]*|/\*.*?\*/|"(?:[^"\\\n]|\\.)*"|\'(?:[^\'\\\n]|\\.)*\'',re.S)
ID=re.compile(r"[A-Za-z_][A-Za-z0-9_]*")
def compound(w): return bool(re.search(r"[A-Z_]",w[1:])) or w[0].isupper() and len(w)>1
files=[f for f in glob.glob(root+"**/*",recursive=True) if f.endswith((".h",".cpp",".mm")) and "third_party" not in f and "archives" not in f]
files+=[f for f in glob.glob("Applications/NkWindowSonde/**/*.cpp",recursive=True)]
tot=0;coll=[]
for f in files:
    raw=open(f,"rb").read(); t=raw.decode("utf-8",errors="surrogateescape")
    out=[];pos=0;changed=0
    codeids=set()
    segs=[];last=0
    for m in TOK.finditer(t):
        segs.append((t[last:m.start()],"code")); 
        s=m.group(0); kind="comment" if s.startswith(("//","/*")) else "lit"
        segs.append((s,kind)); last=m.end()
    segs.append((t[last:],"code"))
    for s,k in segs:
        if k=="code": codeids.update(ID.findall(s))
    res=[]
    for s,k in segs:
        if k=="lit": res.append(s); continue
        def rep(m):
            global tot
            w=m.group(0); n=mp.get(w)
            if n is None: return w
            if k=="comment" and not compound(w): return w
            if k=="code" and n in codeids and not compound(w): coll.append((f.split("NKWindow/")[-1],w,n))
            return n
        r=ID.sub(rep,s); 
        if r!=s: changed+=1
        res.append(r)
    if changed and mode=="apply":
        open(f,"wb").write("".join(res).encode("utf-8",errors="surrogateescape"))
    tot+=changed
print("segments changes",tot)
c=collections.Counter((a,b,c) for a,b,c in coll)
for (a,b,c),n in sorted(c.items()): print("COLL",a,b,c)
