<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
# NKWindow / Platform : les dorsaux par plateforme

## En bref (24/12/2026)

**Rôle.** Chaque sous-dossier est le dorsal (backend) de NKWindow pour UNE plateforme : la fenêtre native
(`Nk<Plateforme>Window`), le système d'événements (`Nk<Plateforme>EventSystem`) et, quand la plateforme en a un, le
gamepad et la cible de glisser-déposer. Le code commun à toutes les plateformes est dans `../Core/`, les points
d'entrée dans `../EntryPoints/`. Le `NKWindow.jenga` du module choisit les dossiers compilés selon la plateforme de
construction.

| Dossier | Plateforme | Ce qu'on y trouve |
|---|---|---|
| `Win32/` | Windows (Win32) | fenêtre, `WndProc`, glisser-déposer OLE, gamepads XInput et DirectInput, IME (saisie composée), agrandissement sans cadre, fichiers, WebView |
| `UWP/` | Windows (UWP) | fenêtre, événements, gamepad `Windows.Gaming.Input` (`NkWinRTGamepad.h`) |
| `Xbox/` | Xbox | fenêtre, événements, gamepad |
| `XLib/`, `XCB/` | Linux (X11) | fenêtre et événements par Xlib ou par XCB ; presse-papiers et saisie (touches mortes, Compose) pour Xlib |
| `Wayland/` | Linux (Wayland) | fenêtre, événements, glisser-déposer, protocoles `xdg-shell` et `xdg-decoration` |
| `Linux/` | Linux | gamepads par les joysticks `/dev/input/jsN` (`NkLinuxGamepadBackend.h`) |
| `Cocoa/` | macOS | fenêtre, événements, gamepad, barre de titre, clavier |
| `UIKit/` | iOS | fenêtre, scène, événements, gamepad, boîtes de dialogue |
| `Android/` | Android | fenêtre, événements, saisie de texte par JNI, gamepad, glisser-déposer ; le côté Java est dans `java/` |
| `Emscripten/` | Web | fenêtre et canevas, événements, gamepad, glisser-déposer |
| `HarmonyOS/` | HarmonyOS | fenêtre, événements, gamepad, passerelles TypeScript |
| `Noop/` | aucune | fenêtre, événements et gamepad sans effet, pour construire et tester sans plateforme |
| `Common/` | plusieurs | ce que deux dorsaux partagent : la mémoire système, l'emballage des icônes X11 (`NkX11Icon.h`) |

**Documentation.** Les en-têtes de ce dossier suivent le format Javadoc de Rodolf (24/12/2026) : au-dessus de chaque
symbole public, `@brief`, `@param <nom exact>`, `@return`, vérifiés contre le code. Les fichiers générés par
`wayland-scanner` (`xdg-shell-client-protocol.h`, `xdg-decoration-client-protocol.h`) ne sont pas à nous et ne sont
pas documentés. La preuve : `nk_doc_format.py check <racine> Kernel/Runtime/NKWindow/src/NKWindow/Platform`.

**Noms.** Les noms de fichiers sont en anglais (`NkWin32Files.cpp`, `NkXLibClipboard.h`, `NkXLibInput.h`... ; table
`Tools/EnglishNaming/file_table.tsv`). Des paramètres et variables locales restent en français dans les fichiers qui ne
se construisent pas sous Windows (Cocoa, UIKit, Android, XLib, XCB) : l'outil de renommage ne les atteint pas
(compilateur absent) et un paramètre est resté en français dans un en-tête Windows (`propose`, dans
`NkWin32Maximized.h`) ; il n'a pas été cherché ailleurs.
