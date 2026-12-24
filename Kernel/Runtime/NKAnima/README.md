# NKAnima

AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

## En bref (24/12/2026)

**Rôle.** Animer sans rendu : NKAnima calcule des poses, le consommateur les applique. Il ne connaît ni carte
graphique, ni périphérique, ni format de fichier tiers ; c'est ce qui permet au jeu, au séquenceur, au simulateur et
aux applications 2D d'animer sans tirer le rendu. Un domaine par dossier de `src/NKAnima/` :

- **Skeleton/** : la structure de squelette (topologie, repos, passage local vers monde) et le squelette 2D, le même
  squelette contraint au plan.
- **Clip/** : les clés et les pistes, le clip (`NkAnimationClip`), le lecteur (`NkAnimationPlayer`), les arbres de
  mélange 1D et 2D, la machine à états hiérarchique (`NkAnimStateMachine`, fichier `.nkanimctl`), les événements et
  le registre qui rend un identifiant de clip résoluble.
- **Blend/** : le mélange de poses, les masques, l'additif, les pistes de clips, le miroir et les couches de poses.
- **Retarget/** : rejouer un clip d'un squelette sur un autre.
- **Motion/** : les trajectoires (spline et suivi), le mouvement racine et l'analyse d'un cycle de marche.
- **Physics/** : la physique de pose (masse, équilibre, appuis, auto-pose), toujours cinématique.
- **Edit/** : le modèle d'édition de poses-clés, avec annuler et refaire ; aucune interface.
- **Rig/** et **Skin/** : l'armature éditable, le rig automatique, le document du rig et la peau (poids automatiques,
  peinture, vérification).
- **Morph/** et **Face/** : les formes (cibles relatives, combinaisons) et le contrôleur du visage.
- **Realtime/** : la physique d'animation par image (ressorts secondaires, IK des pieds, équilibre, bascule ragdoll),
  sans moteur physique.

**Mémoire et fils.** Un lecteur, un arbre de mélange ou une machine à états ne possède pas les clips qu'il lit : ils
doivent vivre plus longtemps que lui. Les fabriques `NkAnimationClip::Make*` rendent un clip alloué par
`memory::NkGetDefaultAllocator()`, à libérer par `Delete` du même allocateur. Aucun objet n'est synchronisé : un
lecteur, un arbre ou une machine par fil ; un clip se lit de plusieurs fils tant que personne ne le modifie.

**À savoir.** `NkAnimationTrack::Evaluate` trace un segment `Cubic` en droite ; seule `NkPropertyTrack::Evaluate`
en fait une courbe. `NkAnimStateMachine` compte le temps dans un état depuis le début de son clip, fondu d'entrée
compris (depuis le 10/12/2026). `MakeSpinClip` ne lit que la composante y de son axe.

**Dépendances.** `NKPlatform`, `NKCore`, `NKMemory`, `NKMath`, `NKContainers`, `NKLogger`, `NKFileSystem` (la
sauvegarde `.nkanim` d'un clip et `.nkanimctl` d'une machine à états), et par eux `NKThreading`.

**Pour aller plus loin.** Les explications : `Docs/reference/fr/NKAnima/` (`NkAnimationClip.md`,
`NkAnimStateMachine.md`). L'exemple compilé, dont la sortie est comparée à un fichier `.attendu` :
`Docs/exemples/Runtime/NKAnima/marche.cpp`. Les tests : `tests/`. La physique en temps réel :
`PHYSIQUE_TEMPS_REEL.md`.

**Exemple** (les extraits `clip`, `lecteur` et `liberation` de `Docs/exemples/Runtime/NKAnima/marche.cpp`, tels
quels ; le programme est compilé, lié et exécuté, et sa sortie est comparée à `marche.attendu`) :

```cpp
// Un clip de démonstration : 4 os qui oscillent sur un cycle d'une seconde. Le clip est alloué par
// l'allocateur par défaut : c'est à nous de le libérer.
NkAnimationClip *marche = NkAnimationClip::MakeProceduralWalk(4, 1.f);
NkPrintln("clip « {} » : {} os, durée {:.2f} s, {} clés sur l'os 0", marche->name.CStr(), marche->boneCount,
		  marche->duration, marche->boneTracks[0].KeyCount());

// Le lecteur ne possède pas le clip : il le lit. Un marqueur « pas » est posé à mi-cycle.
NkAnimationPlayer lecteur;
lecteur.SetClip(marche);
lecteur.AddMarker(0.5f, "pas");
lecteur.SetMarkerCallback([](const NkString &nom) {
	++gMarqueurs;
	NkPrintln("  marqueur « {} » atteint", nom.CStr());
});
lecteur.Play(NkPlayMode::NK_PlayMode_Loop);
for (int32 pas = 0; pas < 3; ++pas) {
	lecteur.Update(0.25f);
	// L'os 1 tourne autour de Y (son lacet) et reste à sa hauteur : 1 x 0,15.
	const NkMat4f &os1 = lecteur.GetState().boneMatrices[1];
	const float32 lacet = math::NkDegreesFromRadians(math::NkAtan2(os1[0][2], os1[0][0]));
	NkPrintln("temps {:.2f} s, image {}, cycle {:.2f} : os 1 à la hauteur {:.2f}, lacet {:.2f} degrés",
			  lecteur.GetTime(), lecteur.GetFrame(), lecteur.GetNormTime(), os1[3][1], lacet);
}
NkPrintln("marqueurs atteints : {}", gMarqueurs);
lecteur.Stop();
NkPrintln("après Stop : en lecture {}, temps {:.2f} s", lecteur.IsPlaying() ? "oui" : "non", lecteur.GetTime());

// Le clip vit plus longtemps que le lecteur qui le lit ; on le libère par le même allocateur.
lecteur.SetClip(nullptr);
memory::NkGetDefaultAllocator().Delete(marche);
NkPrintln("clip libéré");
```

Ce qu'il écrit (la construction Debug du 24/12/2026, sous Windows) :

```text
clip « ProceduralWalk » : 4 os, durée 1.00 s, 17 clés sur l'os 0
temps 0.25 s, image 7, cycle 0.25 : os 1 à la hauteur 0.15, lacet 8.59 degrés
  marqueur « pas » atteint
temps 0.50 s, image 15, cycle 0.50 : os 1 à la hauteur 0.15, lacet -14.89 degrés
temps 0.75 s, image 22, cycle 0.75 : os 1 à la hauteur 0.15, lacet -8.59 degrés
marqueurs atteints : 1
après Stop : en lecture non, temps 0.00 s
clip libéré
```

Le lacet suit 0,3 x sin(2 pi t + pi/3) radians : l'os 1 est en avance d'un sixième de cycle sur l'os 0. Le programme
commence par une piste de nombres seule (extrait `piste`) : trois clés, une entrée et sortie douces, un palier.
