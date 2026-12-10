---
titre: Unkeny : les événements du jeu en détail (référence)
resume: Référence des événements du jeu et de la fenêtre dans les scripts : dégâts, minuteries, possession, les six langages, le jeu exporté, le hasard, les scènes et caméras, l'interface, l'orientation, le lissage, l'héritage de scripts, le pointeur et les champs de composant.
ordre: 52
menu: Événements : référence
rubrique: scripts
cles: unkeny événement event dégâts damage applydamage minuterie timer settimer possession possess pawn controller pointeur souris clic onclicked onmouseenter visible onbecamevisible geste pinch dépôt drop focus pause quit fenêtre dpi zone sûre champ composant component field getfield setfield python pocketpy csharp c# mono
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Page de référence créée le 07/12/2026 : reprend sans rien perdre l'ancien texte complet de unkeny-evenements-du-jeu (raccourci sur le modèle du guide d'essai). Source : archive unkeny-evenements-du-jeu_fr_avant.md. La figure d'animation de tête est retirée de l'affichage (son fichier reste dans images/).
-->

# Les événements du jeu en détail

Cette page est la référence des événements et de tout ce qui les entoure dans les scripts : les six langages, le jeu exporté, le hasard, les scènes, l'interface, les messages, l'orientation, le lissage, l'héritage, la fenêtre, le pointeur et les champs des composants. Lis d'abord la page courte « Les événements du jeu », puis reviens ici quand tu cherches un détail.

## À quoi il sert

Un script de Noge reçoit les événements du jeu (des dégâts, une minuterie qui sonne, un pion possédé) et ceux de la
fenêtre (le focus, la pause, la fermeture). Ceux d'Unkeny les reçoivent aussi, sous les mêmes noms dans les trois
langages : la méthode C++ de `Unkeny::Script`, le nœud d'événement du Blueprint, la fonction du script Lua. Les noms
suivent la grammaire du vocabulaire d'Unkeny (When, While, Every, Before, After).

## Le jeu

| Événement | Ce que tu reçois | Ce qui le provoque |
| --- | --- | --- |
| `WhenDamaged(source, amount, type)` | qui frappe (peut être nul ou mort), le montant, le type (« feu ») | `ApplyDamage(cible, montant, type)` |
| `WhenTimerFires(name)` | le nom de la minuterie | `SetTimer(nom, délai, répéter)`, `ClearTimer(nom)` |
| `WhenBecameVisible()`, `WhenBecameInvisible()` | rien | le sprite de l'entité entre dans la vue de la caméra, ou en sort |
| `WhenPossessing(pawn)`, `WhenUnpossessing(pawn)` | le pion (chez le contrôleur) | `Possess(pion)`, `Unpossess()`, un autre contrôleur, le pion détruit |
| `WhenPossessed(controller)`, `WhenUnpossessed(controller)` | le contrôleur (chez le pion) | les mêmes |

`GetPawn()` et `GetController()` disent l'état neuf tout de suite, avant même que les événements arrivent. En
Blueprint, les nœuds s'appellent Apply Damage, Set Timer By Name, Clear Timer By Name, Possess, Unpossess, Get
Controlled Pawn et Get Controller.

En Lua :

```lua
local Tourelle = Unkeny.Script("Tourelle")
function Tourelle:BeforeFirstFrame()
  Unkeny.SetTimer("tir", 0.5, true)
end
function Tourelle:WhenTimerFires(name)
  Unkeny.ApplyDamage(Unkeny.FindByName("Joueur"), 10, "laser")
end
```

En Python (PocketPy 2.2, un fichier `.py` ou un nom `py:Tourelle`) : la classe dérive de `Unkeny.Script`, et `self`
garde son état. Une méthode ne déclare que les valeurs qu'elle lit : les suivantes de l'événement sont laissées de
côté, comme en Lua. Un nombre est un `int` ou un `float`, une entité un `int`, un vecteur le `vec2` de PocketPy
(`p.x`, `p.y`), « rien » vaut `None`.

```python
class Tourelle(Unkeny.Script):
    def BeforeFirstFrame(self):
        self.tirs = 0
        Unkeny.SetTimer("tir", 0.5, True)
    def WhenTimerFires(self, name):
        self.tirs += 1
        Unkeny.ApplyDamage(Unkeny.FindByName("Joueur"), 10, "laser")
```

En C# (un fichier `.cs` ou un nom `cs:Tourelle`) : Unkeny ouvre Mono À L'EXÉCUTION (rien n'est lié au jeu) et
compile le script au chargement. Mono se cherche dans `NK_MONO_DOSSIER`, puis `%LOCALAPPDATA%\Programs\Mono\Mono`,
puis `C:\Program Files\Mono` ; sans lui, le C# est refusé en le disant, et le reste du jeu tourne. Windows seulement
pour l'instant. Une méthode publique reçoit les valeurs converties au type de ses paramètres (`long` pour une
entité, `bool`, `float` ou `double`, `string`) ; une fonction d'Unkeny rend une valeur qui se convertit seule.

Le rechargement à chaud d'un `.cs` reprend la place du script du même nom : tu peux le réécrire et le recharger
autant de fois que tu veux (le banc en fait 1 000), il n'use rien. Une version qui ne compile pas est refusée, l'erreur
nomme le fichier, et l'ancienne version continue de jouer. Une instance déjà née garde sa version ; une instance
neuve prend la nouvelle. Une limite connue : Mono ne décharge jamais une version compilée, chacune reste en mémoire
(quelques kilo-octets) jusqu'à la fin de la partie.

```csharp
public class Tourelle : Unkeny.Script {
    int tirs = 0;
    public void BeforeFirstFrame() { Unkeny.SetTimer("tir", 0.5, true); }
    public void WhenTimerFires(string name) {
        tirs += 1;
        Unkeny.ApplyDamage(Unkeny.FindByName("Joueur"), 10, "laser");
    }
}
```

En AngelScript (2.39, un fichier `.as` ou un nom `as:Tourelle`) : la classe implémente `Unkeny::Script`, et ses
champs gardent son état. Une fonction d'Unkeny reçoit ce que tu lui donnes (bool, entier, réel, `string`, valeur) et
rend une `Unkeny::Valeur` : `p.x` et `p.y` pour un vecteur, et elle se convertit seule en `double`, `float`, `int64`
(une entité), `int`, `bool` ou `string`. Une méthode reçoit les valeurs converties au type de ses paramètres, au plus
autant qu'elle en déclare. Une fonction d'Unkeny qui refuse lève une exception, que `try { } catch { }` rattrape. Une
récursion sans fin s'arrête sur « Stack overflow », et le jeu continue.

```angelscript
class Tourelle : Unkeny::Script {
    int tirs = 0;
    void BeforeFirstFrame() { Unkeny::SetTimer("tir", 0.5, true); }
    void WhenTimerFires(string name) {
        tirs += 1;
        Unkeny::ApplyDamage(Unkeny::FindByName("Joueur"), 10, "laser");
    }
}
```

## Les scripts dans le jeu exporté

La construction emporte les scripts texte que tes scènes nomment (`.lua`, `.py`, `.cs`, `.as`) tels quels, dans le
dossier `scripts/` du jeu, et le joueur les charge au démarrage, comme l'éditeur : la même porte monte de 2 m dans
l'éditeur et dans le jeu exporté, quel que soit le langage. Un nom sans fichier (`lua:Porte`) est refusé en le disant.

Un processus (l'éditeur, ou le jeu) tient autant de classes de scripts texte que sa mémoire le permet, tous langages
ensemble : il n'y a plus de plafond (depuis le 02/12/2026, ABI mineure 17 ; avant, c'était 64, puis 4 096). Le banc
en charge 10 000, et chacune répond. Si la mémoire venait à manquer, la classe suivante serait refusée, et le Journal
le dirait en nommant le script : `lua:Porte refusé : la mémoire ne donne plus de place pour une classe texte`.
Recharger un script reprend sa place ; fermer un projet rend les siennes.

Comment c'est possible : depuis la mineure 17, l'hôte crée une instance par `CreerAvecContexte(contexte)`, une entrée
neuve en fin de `NkUnkClasseV1`, et le contexte désigne la classe. Avant, `Creer()` n'avait pas de contexte, et il
fallait une fonction par classe, donc un nombre fixé d'avance. Un module C++ compilé avant la 17 (en 15, en 16) n'a
pas ces membres : l'hôte regarde la mineure du module et l'appelle par `Creer()`, comme avant. Il tourne sans être
recompilé.

Mono suit une règle simple (décidée le 02/12/2026) : un jeu exporté n'emporte Mono QUE s'il a au moins un script C#,
et la construction le dit au Journal (« Mono livre » ou « Mono non livre »). La raison est le poids : Mono installé
pèse 612 Mo, et le jeu n'en emporte que ce qu'il faut pour compiler et jouer ses scripts C# (19 Mo, dans `mono/` :
la machine, mscorlib, System, System.Core, System.Xml, le compilateur mcs et la configuration). Le joueur prend ce
Mono avant celui de la machine. Si tu retires ton dernier script C#, la construction suivante retire `mono/`. Ce Mono
demande le redistribuable de Visual C++ (VCRUNTIME140.dll), présent sur la plupart des Windows.

Notre C# tourne sous Windows et, depuis le 03/12/2026, sous ANDROID. Un téléphone n'a pas de compilateur C# : la
construction pour Android compile donc chaque script C# À L'AVANCE, sur ton ordinateur, avec le Mono de Windows, et
le téléphone ne fait que les charger. Le jeu emporte, dans `assets/mono/` :

- `android/<abi>/` : la machine Mono pour Android (`libmonosgen-2.0.so`, `libSystem.Native.so`) et sa bibliothèque de
  base (`System.Private.CoreLib.dll`, `mscorlib.dll`, `System.Runtime.dll`), environ 8 Mo par ABI, 3 Mo une fois
  compressés dans l'APK. Mono n'existe que pour `arm64-v8a` (les téléphones) et `x86_64` (l'émulateur) ; les ABI de
  l'APK suivent `NK_UNKENY_ABIS`, sinon les deux ;
- `scripts/` : une bibliothèque par script C#, nommée `<script>_<empreinte>.dll`. L'empreinte (FNV-1a 64) se calcule
  sur le texte du script et sur le nom des bibliothèques qu'il utilise : le joueur Android recalcule le même nom à
  partir du texte qu'il charge, et ne prend jamais une bibliothèque compilée pour un autre texte.

La construction le dit au Journal : « Mono livre pour Android (interpreteur seul, le jeu a 12 script(s) C#) :
mono/android, 1 ABI, 8.1 Mo ; 13 bibliotheque(s) precompilee(s) dans mono/scripts ». Un script qui ne se compile pas
est une ERREUR de la construction, nommée. Au premier lancement, le joueur copie ces fichiers dans le dossier
interne de l'application (`/data/data/<paquet>/files/nkmono`), puis Mono les ouvre. Mono y tourne en INTERPRÉTEUR
SEUL : aucun code des scripts n'est fabriqué sur le téléphone (Mono y prépare seulement quelques petits relais
internes). Si une bibliothèque manque, le joueur refuse ce script en le disant dans son journal, que tu lis par
`adb logcat` (« [jeu] manque : script « Contenu/Scripts/G10_Capacites.cs » (cs) : ... script C# non precompile :
G10_Capacites (mono/scripts/G10_Capacites_e2aa280efde4aa94.dll absent ; l'export pour Android le compile) »), et le
reste du jeu tourne. Cela n'arrive que si le dossier du jeu a été modifié à la main après la construction :
reconstruis le jeu.

Ce que nous avons mesuré dans l'émulateur (x86_64, Android 14) : les chapitres G01 à G09 du guide écrivent les mêmes
lignes en C# qu'en Lua, et le C# ajoute environ 3,1 Mo à l'APK par ABI (Mono et 13 bibliothèques). Deux limites
connues : Android accepte aujourd'hui d'ouvrir une bibliothèque depuis le dossier interne, mais il TRACE cet usage
(une version future pourrait l'interdire : la voie durable est de ranger les `.so` dans `lib/<abi>/` de l'APK) ;
et pour l'iPhone, ce sera la compilation complète à l'avance (« full AOT »), pas encore faite.

### Mono pour Android arrive avec l'éditeur

Tu n'as rien à installer ni à régler (décidé le 03/12/2026). Mono pour Android (la version 10.0.15 de .NET,
licence MIT) est rangé dans le dossier de données de l'éditeur : `Applications/UnkenyEditor/data/mono-android/10.0.15/`,
un dossier par ABI, avec sa licence (`LICENSE.TXT`), la liste de ses composants tiers (`THIRD-PARTY-NOTICES.TXT`) et une
notice (`NOTICE.md`) qui dit d'où il vient : les paquets officiels de Microsoft sur NuGet, leur empreinte SHA-512, et
la taille et l'empreinte de chaque fichier. L'export Android le trouve seul, sans variable d'environnement. L'ordre de
recherche : `NK_MONO_ANDROID_DOSSIER` si tu la poses (elle est alors la SEULE lue), sinon le dossier de l'éditeur,
sinon `%LOCALAPPDATA%\Nkentseu\mono-android\10.0.15`.

À chaque export, l'éditeur relit chaque fichier de Mono et compare sa taille et son empreinte à celles de la version
livrée. Un fichier abîmé ou d'une autre version est refusé, et le Journal le nomme (« ... System.Runtime.dll n'est
pas le Mono 10.0.15 livre avec l'editeur (empreinte ...) : refuse »). Sans Mono pour Android, l'export d'un jeu C#
s'arrête et le dit (« Mono pour Android non livre ... »), en nommant le dossier cherché. La licence MIT part avec
chaque jeu qui emporte Mono (`assets/mono/android/LICENSE.TXT`).

Sur le téléphone, le joueur ne recopie un fichier dans son dossier interne que si son EMPREINTE a changé (avant, il
ne comparait que la taille : un Mono neuf de même taille n'aurait pas été recopié). Il garde à côté de chaque copie un
petit carnet (`<fichier>.fnv`) : aux lancements suivants, rien n'est relu.

Les binaires de Mono ne vont jamais dans git : le dossier les ignore, seuls la notice et les licences sont suivis.

### Le C# dans le navigateur : le premier pas

Le 03/12/2026, un script C# a écrit sa ligne dans la console d'un navigateur. Le Mono de .NET 10.0.15 pour le
navigateur (des bibliothèques WebAssembly à lier), sans le reste de .NET pour le web, est lié par l'Emscripten de
la machine, celui qui construit déjà notre joueur web ; il démarre en interpréteur seul, lit sa bibliothèque de base
dans le système de fichiers virtuel de la page, puis charge le script compilé à l'avance, comme pour Android. Le
script a calculé, attrapé une exception C#, puis écrit sa ligne par un appel interne, comme le font nos natives :
« [C#] bonjour du navigateur : somme des carres 1..10 = 385 ; exception attrapee : exception voulue ». Le poids
mesuré : 1,6 Mo de WebAssembly pour Mono et 4,8 Mo de bibliothèques C#, avant compression.

Un détail technique a décidé de la voie. .NET livre Mono pour le web en deux variantes d'exceptions C++. La variante
« exceptions WebAssembly » a été compilée par l'Emscripten 3.1.56 : son compilateur appelle une fonction de
bibliothèque (`_Unwind_CallPersonality`) que les Emscripten récents ne fournissent plus, parce que leur compilateur
fait cet appel lui-même. La variante « exceptions JavaScript » n'en a pas besoin : c'est elle que nous lions. Nous
n'avons donc besoin ni d'un second Emscripten ni d'une pièce de remplacement. Ce qui reste : brancher ce Mono dans le
vrai joueur web (la machine C# de Nkentseu, ses natives, l'export « web » qui range Mono et les scripts dans la page).

Les autres plateformes (Linux, Web, macOS, iOS, HarmonyOS) ne font pas encore tourner notre C#. Un jeu construit
pour elles n'emporte donc PAS Mono, même s'il a des scripts C# : il n'y servirait à rien. La construction le dit au
Journal (« Mono non livre : les scripts C# ne tournent pas encore sur cette plateforme (Linux) ; 1 script(s) C# ne
seront pas joues, le reste du jeu tourne sans eux »), sans erreur, et le jeu tourne sans ces scripts : le joueur
les refuse en le disant, sans planter. Si le dossier de sortie contenait un `mono/` d'une construction pour une
autre plateforme, il est retiré. Le jour où notre C# tournera ailleurs, une fonction changera
(`NkPlateformeJeuCSharp`, dans `Applications/UnkenyEditor/src/Livraison/NkEditeurConstruire.cpp`).

## Le hasard et le balayage dans les scripts

Les fonctions de l'ABI mineure 13 (voir [les scènes](@/manuel/engine/unkeny-scenes), « Le hasard et le balayage ») sont aussi
celles des scripts texte et du Blueprint. Le générateur est celui de l'hôte : le C++, le Blueprint et les quatre
langages tirent dans la MÊME suite, et la même graine la rejoue.

| Ce que tu veux | Lua, Python, C#, AngelScript | Blueprint (clic droit, puis le mot) |
| --- | --- | --- |
| un réel dans [0 ; 1[ | `Random()` | Random Float (« aléatoire », « hasard », « random ») |
| un entier entre deux bornes comprises | `RandomRange(min, max)` | Random Integer In Range (« range ») |
| rejouer la même suite | `SetRandomSeed(graine)` | Set Random Seed (« graine », « seed ») |
| se déplacer sans traverser un mur | `SweepBy(Vec2)` ou `SweepBy(entité, Vec2)` : rend l'entité touchée (0 : aucune) | Move By (Sweep), entrée « balayage » cochée ; sorties « touché » et « arrêté » (« balayage », « sweep ») |

En Lua (les autres langages s'écrivent de la même façon : `Unkeny.Random()` en Python et en C#, `Unkeny::Random()`
en AngelScript) :

```lua
local Hasard = Unkeny.Script("Hasard")
function Hasard:BeforeFirstFrame()
  Unkeny.SetRandomSeed(42)
  local de = Unkeny.RandomRange(1, 6)        -- toujours le même avec la graine 42
  local mur = Unkeny.SweepBy(Unkeny.Vec2(100, 0))
  if Unkeny.NameIs(mur, "Mur") then Unkeny.Print("arrêté au mur") end
end
```

Ce qui reste solide : `RandomRange` refuse une borne non finie ou hors des entiers 32 bits en le disant (une erreur
que `pcall` attrape) ; des bornes inversées sont échangées ; `SetRandomSeed` refuse une graine négative (il rend
faux) ; `SweepBy` sur une entité détruite ne touche rien et ne casse rien. L'ancien nœud Move By garde sa
signature : Move By (Sweep) est un nœud NEUF, et les Blueprints déjà écrits restent lus. Sur un corps rigide,
`SetRotation` est refusé (le solveur le mène) : pour dire qu'un mur est touché, écris au Journal ou pose un champ.
Le banc qui le prouve : `UnkenyPlayer --selftest`, (h1) à (h3), avec ses contre-épreuves `sc9_graine_ignoree` et
`sc9_sweep_traverse` (NK_WS_MUTATION).

### Un générateur à toi, rejouable : Lcg32Next et Lcg32Below

`Random()` tire dans la suite de l'hôte, que tout le monde partage. Quand un objet doit garder SA suite (le dé d'une
partie, qui doit se rejouer à l'identique depuis sa graine, dans n'importe quel langage), tu gardes toi-même l'ÉTAT
du générateur, un entier de 0 à 4294967295, et le moteur fait le calcul : c'est `math::NkLcg32` de NKMath, le même
que celui du C++. Une seule définition du générateur, donc la même partie en C++, en Lua, en Python, en C# et en
AngelScript.

| Ce que tu veux | Lua, Python, C#, AngelScript | Ce que ça vaut en C++ |
| --- | --- | --- |
| l'état suivant (aussi la valeur tirée sur 32 bits) | `Lcg32Next(etat)` | `NkLcg32 g(etat); g.NextUInt32()` |
| un entier de [0 ; borne[ tiré depuis l'état | `Lcg32Below(etat, borne)` | `NkLcg32 g(etat); g.NextUInt32(borne)` |

`Lcg32Below` ne change pas l'état : tu avances toi-même avec `Lcg32Next`. Le dé de NKORA en Lua
(`Labo/NKORA_Unkeny/Contenu/Scripts/Lua/De.lua`) :

```lua
local De = Unkeny.Script("De")
function De.Generateur(graine) return { etat = graine & 0xFFFFFFFF } end
function De.Lancer(g)
  local face = Unkeny.Lcg32Below(g.etat, 6)   -- de 0 à 5, comme NkLcg32::NextUInt32(6)
  g.etat = Unkeny.Lcg32Next(g.etat)
  return face + 1
end
```

Ce qui reste solide : un état qui n'est pas un entier de 0 à 4294967295 (un texte, un nombre négatif, trop grand ou à
virgule) et une borne nulle sont REFUSÉS en le disant (une erreur que `pcall` attrape) : la troncature les aurait
perdus en silence, et le C++ rendrait 0 pour une borne nulle. Ces deux fonctions ne demandent pas l'hôte : elles
marchent aussi hors d'un événement. Les bancs qui le prouvent : `UnkenyEditor --selftest`, (lcg1) (les valeurs de
NkLcg32 et quatre refus), contre-épreuve `nat_lcg32_decale` (NK_WS_MUTATION) ; et
`Labo/NKORA_Unkeny/outils/lua/banc_equivalence.sh`, qui joue la même partie en Lua et en C++ et compare les deux
journaux ligne à ligne.

## Les scènes et les caméras dans les scripts

Les scripts texte parlent aux scènes et aux caméras avec les noms du C++ (voir [les scènes](@/manuel/engine/unkeny-scenes)). En
Lua, Python et C# : `Unkeny.LoadScene(...)` ; en AngelScript : `Unkeny::LoadScene(...)`.

| Ce que tu veux | L'appel | Ce qu'il rend |
| --- | --- | --- |
| changer de scène après l'image | `LoadScene("Niveau2")` | vrai si la demande est prise |
| changer de scène à travers une transition | `LoadScene("Niveau2", "cpp:Unkeny.FadeToBlack", 0.3)` | vrai, ou faux (refus dit au Journal) |
| le script de la scène | `GetSceneScript()` | son entité (0 : aucune) |
| dessiner à l'écran (dans une transition ou EveryDraw) | `DrawScreenRectangle(Vec2(0, 0), Vec2(1, 1), 0x000000FF, true)`, `DrawScreenLabel(Vec2(0.1, 0.1), "texte")`, `DrawDepartureImage(min, max, couleur)` | vrai si dessiné |
| rendre une caméra principale | `SetMainCamera(cam)`, ou `SetMainCamera(cam, 2, 0.5)` (0 coupure, 1 fondu, 2 glissement) | vrai, ou faux (refus nommé) |
| la caméra principale | `GetMainCamera()` | son entité (0 : aucune) |
| les autres gestes | `SwapCameras(a, b)`, `CameraFollow(cam, cible, amortissement)`, `ShakeCamera(cam, amplitude, durée, fréquence)`, `ZoomCamera(cam, zoom, Vec2 pivot)`, `SetCameraViewport(cam, min, max)`, `SetCameraRotation(cam, radians)`, `SetCameraTilt(cam, degrés)`, `SetCameraCanBeMain(cam, oui)`, `SetCameraActive(cam, oui)` | vrai, ou faux |
| passer de l'écran au monde, et retour | `ScreenToWorld(Vec2(x, y))`, `WorldToScreen(Vec2(x, y))` (une caméra en second argument, sinon la principale) | un Vec2, ou nil (refus) |

Une TRANSITION peut s'écrire dans un script texte : une classe qui a `WhileTransitionRuns(progress, phase,
phaseProgress, duration)` et y dessine, nommée comme transition par son fichier :

```lua
local MonVoile = Unkeny.Script("MonVoile")
function MonVoile:WhileTransitionRuns(progress, phase, phaseProgress, duration)
  Unkeny.DrawScreenRectangle(Unkeny.Vec2(0, 0), Unkeny.Vec2(1, 1), 0x000000FF, true)
end
-- ailleurs : Unkeny.LoadScene("Niveau2", "Contenu/Scripts/MonVoile.lua", 0.3)
```

L'événement `WhenMainCameraChanges(oldCamera, newCamera)` part à la fin de l'image où la principale a changé
(l'ancienne peut être nulle ou morte). En Blueprint, le nœud « When Main Camera Changes » a deux sorties : « autre2 »
(l'ancienne) et « autre » (la nouvelle). Une principale changée DANS le BeforeFirstFrame de la première image n'est
pas un changement : c'est la principale de départ, et l'événement ne part pas.

Dans l'éditeur, en Jouer, les scripts texte du Contenu (`.lua`, `.py`, `.cs`, `.as`) sont chargés comme les
Blueprints : une scène qui en nomme un le joue tout de suite, un fichier modifié est relu à chaud (le Journal dit
« [Script] … relu »), et une erreur de chargement va au Journal de l'éditeur. Les champs vecteurs d'un composant se
lisent et s'écrivent aussi en texte : `GetFieldVec2(entité, "NkVitesse2D", "lineaire")`, `SetFieldVec2(...,
Vec2(3, 4))`.

Ce qui reste solide : un nom de scène ou une transition qui n'est pas un texte, une durée ou une valeur de caméra non
finie, une couleur hors de 0 à 0xFFFFFFFF, un argument du mauvais genre : refusés en le disant (une erreur que
`pcall` attrape en Lua), jamais un plantage. Une caméra nulle, morte ou qui n'est pas une caméra : faux, et le refus
est nommé au Journal. Les bancs : `UnkenyEditor --banc-scenes`, (s30) à (s30d) pour les scènes, (s31) et (s31b)
pour les caméras, dans les quatre langages.

## L'interface du jeu dans les scripts

Un élément d'interface (un bouton, un texte, une glissière, un champ de saisie...) est une entité d'Unkeny, rangée sous
un écran. Ses propriétés se lisent et s'écrivent par les champs du composant `NkUiElement` (GetField / SetField :
texte, valeur, couleur, visible, ancres, taille). Pour en créer, et pour savoir ce que le joueur en fait :

| Ce que tu veux | Lua, Python, C#, AngelScript | Blueprint |
| --- | --- | --- |
| créer un écran | `UiCreateScreen(nom)` | UI Create Screen |
| créer un élément sous un écran ou un élément | `UiCreate(parent, genre, nom)` (genre : 0 panneau, 1 texte, 2 image, 3 bouton, 4 case, 5 glissière, 6 barre, 7 saisie, 8 liste) | UI Create |
| un clic | `WhenUiClicked(element)` | When Ui Clicked |
| une valeur change (case, glissière) | `WhenUiValueChanged(element, value)` | When Ui Value Changed |
| le pointeur entre (1) ou sort (0) | `WhenUiHovered(element, entering)` | When Ui Hovered |
| le focus est pris (1) ou perdu (0) | `WhenUiFocusChanged(element, gained)` | When Ui Focus Changed |
| un champ de saisie est validé | `WhenUiTextSubmitted(element, text)` | When Ui Text Submitted |

Un événement arrive à l'élément, PUIS à chacun de ses ancêtres jusqu'à l'écran : un seul script posé sur l'écran sert
tous ses boutons, et `element` dit lequel a été touché. Il arrive en fin de trame, jamais pendant l'appel qui l'a
causé. Un élément détruit avant la livraison ne reçoit rien. `UiCreate` refuse un parent nul, mort ou qui n'est pas de
l'interface, et un genre inconnu : il rend 0 et le Journal dit pourquoi.

```lua
local Menu = Unkeny.Script("Menu")
function Menu:BeforeFirstFrame()
  Unkeny.UiCreate(Unkeny.Self(), 3, "Jouer")
end
function Menu:WhenUiClicked(element)
  if Unkeny.NameIs(element, "Jouer") then Unkeny.LoadScene("Niveau1") end
end
```

Ce qui reste solide (le banc `ui3` le prouve dans les cinq langages) :

- un script peut DÉTRUIRE l'élément pendant son clic (`Destroy(element)`) : un autre événement de cet élément, déjà en
  file pour la même trame, arrive encore à l'écran, avec un élément MORT (`IsAlive` et `NameIs` rendent faux) ;
- un écran peut se fermer deux fois (le champ `NkUiEcran.ouvert` écrit deux fois à faux) puis se détruire
  (`Destroy(Self())` : oui, puis non la seconde fois) ; un clic encore en file pour lui n'arrive plus, et ses enfants
  lui survivent (ils deviennent des racines) ;
- un identifiant faux (un nombre jamais donné, l'élément d'une autre génération, une entité du jeu sans interface)
  est refusé par `UiCreate`, et un événement forgé sur une entité qui n'est pas de l'interface n'est livré à personne ;
- un élément dont l'ancêtre est détruit ne remonte plus à l'écran ;
- une avalanche (100 000 clics dans une trame) : 65 536 attendent au plus, la perte est dite en UNE ligne du Journal,
  avec le compte ;
- un rechargement à chaud entre le clic et la livraison : c'est la nouvelle version du script qui reçoit le clic.

## Messages, prefabs et répartiteurs dans les scripts texte

Comme en C++ et en Blueprint : `Send(cible, nom, valeur)` envoie un message à une entité (son `WhenMessageReceived`),
`SendToAll(nom, valeur)` à toutes les entités scriptées, `Spawn(prefab, Vec2(x, y))` fait naître un prefab (une entité
nulle si le prefab est inconnu), `BindEvent(source, repartiteur, evenement)` abonne ce script au répartiteur d'une
autre entité (un Blueprint qui l'appelle livre alors `evenement`), `UnbindEvent(source, repartiteur)` le désabonne.
Une source nulle ou morte est refusée (faux).

**Send vers une cible introuvable est refusé** (depuis le 02/12/2026, ABI mineure 16 ; avant, il partait à tout le
monde). `Send` vers une cible nulle (un `FindByName` qui n'a rien trouvé) rend faux, rien n'est envoyé, et le Journal
le dit en nommant le script, et la ligne en Lua et en AngelScript :
`[script] Contenu/Scripts/Porte.lua, ligne 3 : Send(« Ouvre ») vers une cible introuvable (entite 0) : refuse, rien
n'est envoye ; pour envoyer a toutes les entites : SendToAll`. C'est vrai en C++, dans les quatre langages texte et
en Blueprint (le nœud Send). Pour envoyer à tous, écris `SendToAll` : c'est explicite. Un module C++ compilé avant la
mineure 16 garde l'ancien sens (son `SendToAll` d'alors passait par la cible 0) : recompile-le pour le nouveau.

**Les minuteries se lisent** (mineure 16) : `IsTimerActive(nom)` (vrai si elle court : posée, ni sonnée, ni annulée,
ni en pause), `GetTimerRemaining(nom)` (les secondes qui restent ; -1 si elle n'existe pas), `PauseTimer(nom)` (son
temps s'arrête) et `PauseTimer(nom, false)` (il repart). En Blueprint : Is Timer Active By Name, Get Timer Remaining By
Name, Pause Timer By Name.

**Jouer ou Simuler** (mineure 16) : `IsPlaying()` est vrai en Jouer, `IsSimulating()` en Simuler (le monde avance,
aucun pion n'est possédé) ; en C++, `GetGameMode()` rend 0 en édition, 1 en Jouer, 2 en Simuler. Le jeu exporté est
toujours en Jouer. En Blueprint : Is Playing, Is Simulating. Pour essayer, en Lua :
`if Unkeny.IsSimulating() then Unkeny.Print("je simule") end`.

**Appeler un répartiteur depuis un script** (mineure 17) : `CallEvent(repartiteur, valeur)` fait ce que fait le nœud
`Call <répartiteur>` d'un Blueprint. Chaque script abonné par `BindEvent(source, repartiteur, evenement)` reçoit
SON `evenement` en fin d'image, avec la valeur (un réel) et l'appelant pour source ; un script texte le reçoit dans
`WhenMessageReceived(nom, source, valeur)`. Le répartiteur est celui de ton entité ; pour celui d'une autre :
`CallEvent(repartiteur, valeur, proprietaire)` (en C++ : `CallEventOn(proprietaire, repartiteur, valeur)`). Le
propriétaire reçoit aussi le nom du répartiteur, comme un appel du Blueprint. Faux : nom vide, propriétaire mort, ou
plus de 256 appels en attente. Pour essayer, deux entités : « Porte » porte
`function Porte:BeforeFirstFrame() Unkeny.CallEvent("Ouverte", 1) end`, et « Lampe »
`function Lampe:WhenCreated() Unkeny.BindEvent(Unkeny.FindByName("Porte"), "Ouverte", "Allumer") end` puis
`function Lampe:WhenMessageReceived(nom, source, valeur) Unkeny.Print(nom) end` : le Journal dit `Allumer`.

## L'orientation de l'écran pendant le jeu

Le réglage Orientation du projet (paysage, portrait, capteur, libre) choisit l'orientation de départ. Depuis le
02/12/2026 (ABI mineure 17), un script peut la CHANGER pendant le jeu : un menu en portrait, puis une partie en
paysage, ou rendre la main au capteur. Trois mots, les mêmes dans les six façons :

- `SetOrientation(o)` demande l'orientation `o` : 0 paysage, 1 portrait, 2 capteur (les quatre sens, le capteur
  décide), 3 libre (le système décide, et le verrou de rotation du téléphone est respecté). En texte, `o` peut aussi
  être un nom : `"Landscape"`, `"Portrait"`, `"Sensor"`, `"Free"` (ou `"paysage"`, `"portrait"`, `"capteur"`,
  `"libre"`, sans la casse). En C++ : `SetOrientation(Orientation::Portrait)`. Vrai : la demande est prise ; le
  téléphone tourne quand il le peut ; un ordinateur la retient sans rien tourner. Faux : une valeur hors de 0..3, et
  le Journal le dit en nommant le script (et la ligne en Lua et en AngelScript) :
  `[script] Contenu/Scripts/Menu.lua, ligne 6 : SetOrientation(9) refuse : 0 paysage, 1 portrait, 2 capteur, 3 libre`.
  Redemander la même orientation ne fait rien : mille appels dans une image ne tournent l'écran qu'une fois.
- `GetOrientation()` dit ce qu'on VOIT : 0 paysage (la largeur l'emporte) ou 1 portrait (la hauteur l'emporte),
  jamais 2 ni 3, qui sont des demandes. Sur un ordinateur, la fenêtre 1280 x 720 est en paysage. Avant que la
  fenêtre ait dit sa forme, c'est la demande qui compte : après `SetOrientation(1)`, `GetOrientation()` rend 1.
- `WhenOrientationChanges(degrees)` arrive quand l'écran tourne : 0, 90, 180 ou 270 degrés. Dedans,
  `GetOrientation()` voit déjà la nouvelle forme.

En Blueprint : les nœuds Set Orientation (une entrée « orientation », 0 à 3 ; une sortie « fait ») et Get Orientation
(dans Game, Screen), et l'événement When Orientation Changes (sa broche « degrees »). Pour essayer, en Lua :

```lua
local Menu = Unkeny.Script("Menu")
function Menu:BeforeFirstFrame()
  Unkeny.SetOrientation("Portrait")
end
function Menu:WhenOrientationChanges(degrees)
  if Unkeny.GetOrientation() == 1 then Unkeny.Print("menu en portrait") end
end
```

Le même en Python (`Unkeny.SetOrientation("Portrait")`, `def WhenOrientationChanges(self, degrees):`), en C#
(`public void WhenOrientationChanges(long degrees)`), en AngelScript (`void WhenOrientationChanges(int64 degrees)`) et
en C++ (`void WhenOrientationChanges(int degrees) override`). Le joueur branche sa fenêtre sur l'hôte des scripts par
une porte (`NkPorteOrientationBp`, dans `Unkeny/Script/NkUnkenyScripts.h`) ; sur Android, la demande devient
`setRequestedOrientation`. La mise en page de l'interface par orientation (une disposition en portrait, une autre en
paysage) a son propre chapitre.

## Le lissage pendant le jeu

Le lissage (l'anticrénelage) adoucit les bords en biais des formes, des images tournées et des traits. Un jeu en pixel
art le coupe ; un menu peut le remettre. Il se change en cours de jeu, depuis un script ou un Blueprint (ABI 18) :

- `SetAntialiasing(n)` demande le lissage `n` : 0 le coupe (les bords en escalier, comme le pixel art), 2, 4 ou 8
  échantillons le règlent, -1 redonne celui du projet. Vrai : la demande est prise ; redemander le même ne fait rien.
  Une autre valeur est refusée, et le Journal nomme le script (et sa ligne en Lua et en AngelScript) :
  `[script] Contenu/Scripts/Menu.lua, ligne 6 : SetAntialiasing(3) refuse : 0 coupe, 2, 4 ou 8 echantillons, -1 celui du projet`.
- `GetAntialiasing()` rend le lissage en vigueur : 0 coupé, sinon 2, 4 ou 8 ; -1 quand rien ne le dit (dans l'éditeur,
  c'est la dernière demande).

Dans le jeu exporté, la demande agit tout de suite sous DirectX 11 et OpenGL de bureau ; ailleurs, les bords des traits
suivent tout de suite et les échantillons au démarrage suivant (le journal le dit). Le texte garde son lissage ; pour
le couper aussi (les lettres en escalier), le joueur se lance avec `--texte-coupe`. En Blueprint : les nœuds Set Antialiasing (une entrée « echantillons » ; une sortie
« fait ») et Get Antialiasing (dans Game, Screen). En Lua :

```lua
local Niveau = Unkeny.Script("Niveau")
function Niveau:BeforeFirstFrame()
  Unkeny.SetAntialiasing(0) -- le pixel art : aucun lissage
  if Unkeny.GetAntialiasing() == 0 then Unkeny.Print("bords en escalier") end
end
```

Le même en Python (`Unkeny.SetAntialiasing(0)`), en C# (`bool fait = Unkeny.SetAntialiasing(0);`), en AngelScript
(`Unkeny::SetAntialiasing(0)`) et en C++ (`SetAntialiasing(0)` dans le script). Le joueur branche sa fenêtre sur l'hôte
des scripts par une porte (`NkPorteLissageBp`, dans `Unkeny/Script/NkUnkenyScripts.h`), qui appelle
`NkCanvasApp::ChangerLissage`.

### Le lissage du projet

Le lissage de départ d'un jeu se règle pour tout le projet : menu Fenêtre, « Réglages du projet : rendu ». Lissage :
Défaut (celui de la fenêtre, -1), Coupé (0, le pixel art), x2, x4 ou x8 ; Texte coupé : Non ou Oui (les lettres en
escalier). Le choix est retenu dans le fichier du projet (`.nkprojet`, clés `jeu.lissage` et `jeu.texte_coupe`) :

```text
jeu.lissage=0
jeu.texte_coupe=1
```

Construire le lit au moment de construire et l'écrit dans le workspace du jeu (`"lissage": 0,` et `"texte_coupe": 1,`),
d'où le joueur le prend à sa création : le jeu exporté naît avec ce lissage (son journal le dit :
`[nkcanvasapp] lissage 0 : MSAA x1 ...`). En ligne de commande, `--lissage-jeu=0` (ou 2, 4, 8, -1) et
`--texte-coupe-jeu` (ou `--texte-coupe-jeu=0`) l'emportent sur le projet. Jouer et Simuler, dans l'éditeur, partent aussi
du lissage du projet : `GetAntialiasing()` le rend dès la première image.

### Le lissage d'une caméra

Chaque caméra porte un champ « Lissage », dans les Détails : Projet (-1, celui du projet), Coupé (0), x2, x4 ou x8. C'est
la caméra PRINCIPALE qui décide : quand la principale change, ou que son champ change, le jeu demande son lissage. Une
principale à « Projet » laisse le lissage du projet (et un `SetAntialiasing` de `BeforeFirstFrame` n'est pas défait).
Entre deux changements de caméra, un script garde la main : il peut rechanger le lissage, la caméra ne le reprend qu'à
son prochain changement. Le champ est sauvé avec la scène ; une scène d'avant (sans ce champ) se relit à « Projet ».

### Une limite d'OpenGL

Sous OpenGL, le lissage se coupe et revient en cours de jeu tant que la fenêtre est NÉE avec des échantillons (le
défaut, ou x2, x4, x8 dans le projet). Une fenêtre OpenGL née coupée (`jeu.lissage=0`) n'a pas d'échantillons à
rallumer : une demande de 2, 4 ou 8 en cours de jeu adoucit les bords des traits tout de suite, mais le journal dit que
les échantillons ne viendront qu'au prochain démarrage (`le MSAA de ce dorsal ne change qu'au prochain demarrage ; la
frange suit`). Pour un jeu qui coupe le lissage puis le rend, laissez le projet à Défaut et coupez-le par un script ou
par la caméra. Sous OpenGL ES (téléphones), les échantillons ne changent qu'au démarrage suivant, quel que soit le
lissage de départ.

## Hériter d'un script, d'un fichier à l'autre

Un script peut HÉRITER d'un autre script, écrit dans un autre fichier : il reçoit ses méthodes et ses fonctions, en
remplace certaines, et peut appeler celle du parent (le « Call Parent Event » du Blueprint). Chaque langage le fait à
sa manière :

| Langage | Le lien au parent | Appeler la méthode du parent |
| --- | --- | --- |
| Lua | `local Base = Unkeny.Class("NiveauBase")` puis `setmetatable(Niveau, {__index = Base})` | `Base.BeforeFirstFrame(self)` |
| Python | `class Niveau(NiveauBase):` | `super().BeforeFirstFrame()` |
| C# | `public class Niveau : NiveauBase` (la base : `public virtual`, l'héritier : `public override`) | `base.BeforeFirstFrame();` |
| AngelScript | `class Niveau : NiveauBase` (l'héritier : `override`) | `NiveauBase::BeforeFirstFrame();` |
| C++ | `class Niveau : public NiveauBase` | `NiveauBase::BeforeFirstFrame();` |
| Blueprint | Réglages de classe > Classe parente | Call Parent Event |

La base vit dans le fichier qui porte son nom, à côté de l'héritier et dans le même langage
(`Contenu/Scripts/NiveauBase.py` pour `Contenu/Scripts/Niveau.py`). L'ordre des fichiers ne compte pas : en Lua,
`Unkeny.Class` lit la classe à chaque accès ; en Python, C# et AngelScript, Unkeny charge la base d'abord (l'éditeur la
lit dans le projet), sinon l'héritier attend sa base et se charge avec elle. Recharger la base recharge ses héritiers :
la modification se voit aussitôt. Une chaîne de trois niveaux (une base, un fils, un petit-fils) marche dans les quatre
langages ; une boucle (A hérite de B qui hérite de A) est refusée, et le Journal le dit.

**Le jeu exporté emporte toute la chaîne.** Quand tu construis le jeu (pour Windows comme pour Android), il suffit que la
scène nomme l'héritier : la construction suit ses parents jusqu'à l'aïeul (la classe déclarée en Python, C# et
AngelScript ; chaque `Unkeny.Class("X")` en Lua, hors des commentaires) et emporte chaque fichier. Le jeu les charge
dans le bon ordre, quel que soit l'ordre de sa liste. Si un parent n'est pas dans le projet, le Journal de la
construction le dit, en nommant le script, la classe et le fichier cherché :
`script « Contenu/Scripts/Niveau.py » : sa classe parente « NiveauBase » n'est pas dans le projet (fichier
Contenu/Scripts/NiveauBase.py cherché)`. Pour l'essayer : un script `Petit` qui hérite de `Fils`, qui hérite de
`Base`, sur une entité ; construis le jeu, puis lance `UnkenyPlayer --essai-scripts --jeu=<le dossier assets du jeu>` :
les trois niveaux parlent.

```lua
-- Contenu/Scripts/NiveauBase.lua
local NiveauBase = Unkeny.Script("NiveauBase")
function NiveauBase:BeforeFirstFrame()
  self:Annoncer("le niveau commence")
end
function NiveauBase:Annoncer(texte)
  Unkeny.Print(texte)
end
```

```lua
-- Contenu/Scripts/Niveau.lua
local NiveauBase = Unkeny.Class("NiveauBase")
local Niveau = Unkeny.Script("Niveau")
setmetatable(Niveau, {__index = NiveauBase})
function Niveau:BeforeFirstFrame()
  NiveauBase.BeforeFirstFrame(self) -- la méthode du parent
  self:Annoncer("le niveau 1 commence") -- une méthode héritée
end
```

```python
# Contenu/Scripts/Niveau.py (la base : class NiveauBase(Unkeny.Script), dans NiveauBase.py)
import Unkeny
class Niveau(NiveauBase):
    def BeforeFirstFrame(self):
        super().BeforeFirstFrame()
        self.Annoncer("le niveau 1 commence")
```

## La fenêtre et les entrées neuves

`WhenMouseDoubleClicked`, `WhenTouchCancelled` (suivi de `WhenTouchEnds`), `WhenGamepadConnected`,
`WhenGamepadDisconnected`, `WhenGesture` (pincer, tourner, glisser, balayer, taper, appui_long), `WhenTextComposed`
(la saisie des langues à composition), `WhenDropped` (un fichier, un texte ou une image déposés sur la fenêtre, un
événement par fichier), `WhenWindowFocused`, `WhenWindowUnfocused`, `WhenPaused`, `WhenResumed`, `WhenQuitting`,
`WhenWindowResized`, `WhenDPIChanges`, `WhenOrientationChanges`, `WhenSafeAreaChanges`.

## Le pointeur sur l'objet

`WhenPointerEnters`, `WhilePointerOver`, `WhenPointerLeaves`, `WhilePointerDrags` et `WhenClicked` vont à la SEULE
entité sous le pointeur, trouvée par sa forme de collision (cercle, boîte, capsule, polygone). Si plusieurs formes se
recouvrent, celle dont le sprite est dessiné devant l'emporte. Un clic, c'est enfoncer ET relâcher sur la même entité ;
tirer l'objet continue même quand le pointeur l'a quitté, comme `OnMouseDrag` d'Unity. Le premier doigt clique comme
la souris.

## Lire et écrire le champ d'un composant

Un script peut lire et écrire un champ de n'importe quel composant décrit de la scène, par son NOM : le composant
(`NkVitesse2D`, ou `Vitesse2D` sans le préfixe) et le champ (`angulaire`). Cinq genres : réel, entier, booléen, texte,
vecteur 2D.

| Langage | Lire | Écrire |
| --- | --- | --- |
| C++ (`Unkeny::Script`) | `GetFieldFloat(entité, "NkVitesse2D", "angulaire", valeur)` rend vrai ou faux | `SetFieldFloat(entité, "NkVitesse2D", "angulaire", 2.5f)` |
| Lua | `Unkeny.GetFieldFloat(e, "NkVitesse2D", "angulaire")` rend la valeur, ou `nil` | `Unkeny.SetFieldVec2(e, "NkVitesse2D", "lineaire", Unkeny.Vec2(3, 4))` rend vrai ou faux |
| Python | les mêmes noms ; `None` quand la lecture est refusée | les mêmes ; `True` ou `False` |
| AngelScript | `Unkeny::GetFieldFloat(e, "NkVitesse2D", "angulaire")` rend une `Unkeny::Valeur` (vide quand la lecture est refusée) | les mêmes ; la valeur se lit comme un `bool` |
| Blueprint | `Get Component Field (Float)` : sorties valeur et trouvé | `Set Component Field (Float)` : sortie écrit |

Les autres genres suivent le même modèle : `Int` (Integer), `Bool` (Boolean), `Text` (String), `Vec2` (Vector 2D). En
Lua, un vecteur s'écrit avec `Unkeny.Vec2(x, y)` ou avec deux nombres.

Un champ qu'on ne peut pas lire rend `nil` en Lua et « trouvé » faux en Blueprint ; une écriture refusée rend faux.
C'est le cas d'une entité morte (même détruite plus tôt dans la même image), d'un composant ou d'un champ inconnu, d'un
champ d'un autre genre (un vecteur lu comme un réel), d'un entier hors des bornes du champ (300 dans un octet) ou d'une
valeur qui n'est pas un nombre fini. Aucun refus n'arrête le script ; l'hôte nomme chacun au Journal. Écrire ne crée
jamais le composant.

## Quand ils arrivent

Les événements du jeu passent par la file des messages (celle de `Send`) : ils arrivent en fin de pas fixe ou de
trame, jamais pendant l'appel qui les provoque. Une minuterie sonne une fois par trame au plus. La visibilité se
décide après `EveryDraw`. Les entrées arrivent avec les autres entrées brutes, après les actions et avant `EveryFrame`.

## Ce qui reste solide

- Deux entités qui se rendent les coups sans fin ne s'appellent jamais l'une dans l'autre : la file est coupée après
  64 vagues et le Journal le dit.
- Une entité détruite perd ses minuteries ; son contrôleur reçoit `WhenUnpossessing`.
- Frapper une entité morte rend faux, sans erreur ; un montant ou un délai qui n'est pas un nombre fini est refusé et
  nommé au Journal.
- Les minuteries et la possession appartiennent à l'entité : elles survivent au rechargement à chaud de la classe, et
  un changement de scène les vide.
- Mille dégâts dans la même image arrivent tous, dans l'ordre.

Le banc qui le prouve : `Engine/Unkeny/src/Unkeny/Banc/NkUnkenyBancJeuScripts.cpp`, lancé par `UnkenyEditor --selftest`.
