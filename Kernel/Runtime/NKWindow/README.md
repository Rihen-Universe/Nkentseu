# NKWindow

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## En bref (24/12/2026)

**Rôle.** La fenêtre native et son contexte, pour toutes les plateformes de Nkentseu : création et fermeture de la
fenêtre (`NkWindow`), sa configuration (`NkWindowConfig`), sa surface graphique (`NkSurfaceDesc`, `NkContext`), le
presse-papiers, la souris et le curseur, le clavier logiciel et l'IME, les boîtes de dialogue natives (`NkDialogs`), la
vue web (`NkWebView`), le lanceur du navigateur (`NkLauncher`), l'identité de l'application auprès de l'OS
(`NkWindowIdentity`), la place retenue d'une fenêtre (`NkWindowPlace`), le compagnon de plantages (`NkCrash`), la
réouverture après redémarrage (`NkSession`), et le point d'entrée de chaque plateforme (`EntryPoints/` : Windows,
XLib, XCB, Wayland, Cocoa, UIKit, WatchOS, Android, HarmonyOS, Emscripten, UWP, Xbox, générique).

**Dépendances.** `NKPlatform`, `NKCore`, `NKLogger`, `NKMath`, `NKTime`, `NKContainers`, `NKMemory`, `NKThreading`,
`NKEvent`, `NKFileSystem` (déclarées dans `NKWindow.jenga` par `nkentseudependson`). NKWindow dépend de NKEvent, jamais
l'inverse : c'est ce qui place `NkInput` côté NKEvent et les setters de souris côté NKWindow. NKRenderer n'est
volontairement pas inclus par `NKWindow.h`.

**Organisation.** `src/NKWindow/Core/` (l'interface publique, commune à toutes les plateformes),
`src/NKWindow/Platform/<dorsal>/` (un dorsal par plateforme), `src/NKWindow/EntryPoints/` (les points d'entrée),
`tests/` (les bancs). Les noms du code sont en anglais ; les commentaires de documentation sont en français.

**Noms.** La table du renommage du module est `Tools/EnglishNaming/tables/rename_NKWindow.tsv` (rejouable avec
`nk_rename.py apply --module NKWindow`), celle des valeurs d'énumération `rename_NKWindow_enum.tsv`, celle des
fichiers `Tools/EnglishNaming/file_table.tsv` (`nk_rename_files.py`). Les valeurs d'énumération suivent
`NK_<Type sans Nk>_<Mots_En_Majuscules_Soulignées>`.

**Documentation.** Chaque symbole public porte un bloc `/** @brief ... */`. Les explications longues sont dans
`Docs/reference/fr/NKWindow/`, les exemples compilés dans `Docs/exemples/Runtime/NKWindow/`, la traduction anglaise
des `@brief` dans `Docs/traductions/en/NKWindow.json`.

**Exemple** (`Docs/exemples/Runtime/NKWindow/place.cpp`, sans ouvrir de fenêtre : la garde de la place retenue est une
fonction pure à laquelle on donne des écrans simulés ; compilé avec les drapeaux du module, lié aux bibliothèques de
`Build/Lib/Debug-Windows`, exécuté : code 0 et sortie conforme à `place.attendu`).

```cpp
#include "NKWindow/Core/NkWindowPlace.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

int main() {
	NkPlaceScreen a;
	a.name[0] = 'A';
	a.width = 1920;
	a.height = 1080;
	a.main = true;

	NkPlaceWindow retenue;           // la fenêtre se fermait sur un écran B qui n'est plus branché
	retenue.valid = true;
	retenue.screen[0] = 'B';
	retenue.x = retenue.ex = 2000;
	retenue.y = retenue.ey = 100;
	retenue.width = retenue.ewidth = 800;
	retenue.height = retenue.eheight = 600;

	NkPlaceWindow rendue;
	NkPlaceVerdict v = NkPlaceRestore(retenue, &a, 1, rendue);
	NkPrintln("{}, x = {}", NkPlaceVerdictName(v), rendue.x);   // ecran-disparu, x = 0
	return 0;
}
```

Les autres exemples : `identite.cpp` (l'identifiant d'application calculé pour deux exécutables) et
`surface_et_reglages.cpp` (les hints de surface et les masques de réglages auditables).

## Ce qui ne se vérifie pas sur Windows

La base de compilation (`Build/compile_commands.json`) ne couvre que Windows. Les dorsaux Cocoa, UIKit, Android,
HarmonyOS, XLib, XCB et Wayland, ainsi que les points d'entrée de ces plateformes, n'ont pas pu être compilés ici :
leurs renommages et leur documentation sont relus, pas prouvés par le compilateur. Les analyses d'en-têtes qui échouent
sous Windows (`NkAndroid.h`, `NkHarmonyOS.h`, `NkUikit.h`, `NkEmscripten.h`, `NkNoob.h`) relèvent de la même cause.
