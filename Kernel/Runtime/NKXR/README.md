# NKXR

AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

## En bref (24/12/2026)

**Rôle.** Le runtime de réalité virtuelle et augmentée de Nkentseu, écrit sans bibliothèque standard. Côté VR,
l'application ouvre une session (`NkXrSession`) et vit sa boucle de frame : `WaitFrame`, `BeginFrame`, `LocateViews`
(les deux yeux, prédits pour l'instant d'affichage), rendu, `EndFrame`. Elle déclare ses entrées comme des intentions
(`NkXrActionSet`), que le backend lie au matériel. Deux backends tiennent ce contrat (`NkIXrBackend`) : le casque
SIMULÉ sur ordinateur (souris, clavier, aucun matériel ; tous les tests tournent dessus) et OpenXR pour les vrais
casques (Quest, Pico, runtimes PC), chargé à l'exécution. Côté AR, par marqueurs imprimés : détection et pose
(`NkArMarker.h`), suivi et lissage (`NkArSession`), un monde persistant fondé par le premier marqueur vu
(`NkArWorld`), la rotation entretenue par l'image (`NkArImageFlow`) ou par les capteurs (`NkArImu`, Android), et la
calibration de la caméra (`NkArCalibration`).

**Dépendances.** `NKPlatform`, `NKCore`, `NKMemory`, `NKContainers`, `NKLogger`, `NKMath`, `NKTime`, `NKEvent`,
`NKWindow`. Aucune bibliothèque standard dans l'API ; OpenXR n'est jamais lié statiquement.

**À lire.** Le guide pas à pas : [USAGE.md](USAGE.md) ; la feuille de route : [ROADMAP.md](ROADMAP.md) ; le détail
de chaque classe : `Docs/reference/fr/NKXR/`.

**Exemple** (le code ci-dessous, tel quel, compilé avec les drapeaux du module, lié aux bibliothèques et exécuté
depuis la racine : code 0, il écrit « yeux a -0.0315 et 0.0315 m ». Sa version complète, qui affiche chaque étape,
est `Docs/exemples/Runtime/NKXR/session_simulee.cpp` : sortie identique à `session_simulee.attendu` ; sa
contre-épreuve, qui oublie `Begin()`, rend 1) :

```cpp
#include "NKXR/NKXR.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::xr;

int main() {
    NkXrSessionDesc desc;   // le backend par défaut est le simulateur
    desc.window = nullptr;  // sans fenêtre : pas d'entrées, pose de départ
    NkXrSession *session = NkXrSession::Create(desc);
    if (session == nullptr) {
        return 1;
    }
    // READY dès la création ; Begin mène à FOCUSED, état par état, par PollEvent.
    const bool begun = session->Begin();
    NkXrEvent event;
    while (session->PollEvent(event)) {
    }
    // Une frame : les poses se demandent pour l'instant d'affichage PRÉDIT.
    NkXrFrameState frame;
    const bool waited = session->WaitFrame(frame);
    const bool opened = session->BeginFrame();
    NkXrView views[NK_XR_EYE_COUNT];
    const NkXrSpace stage(NkXrSpaceType::NK_XrSpaceType_Stage);
    const bool located = session->LocateViews(stage, frame.predictedDisplayTime, views);
    NkXrFrameEndInfo end;
    end.displayTime = frame.predictedDisplayTime;
    const bool submitted = session->EndFrame(end);
    NkPrintln("yeux a {} et {} m", views[0].position.x, views[1].position.x);
    // La sortie : RequestExit mène à STOPPING, où End est permis.
    session->RequestExit();
    const bool ended = session->End();
    NkXrSession::Destroy(session);
    return (begun && waited && opened && located && submitted && ended) ? 0 : 1;
}
```

## Fichiers

| En-tête | Contenu |
| --- | --- |
| `NKXR.h` | L'en-tête unique : tout le côté VR. |
| `NkXrTypes.h` | Temps, yeux, espaces, états de session, champ de vision, vues, projection asymétrique. |
| `NkXrPose.h` | Poses, vitesses, prédiction dans le temps. |
| `NkXrSpace.h` | Les espaces de référence VIEW, LOCAL, STAGE. |
| `NkXrSwapchain.h` | La file d'images d'un œil (Acquire, Release). |
| `NkXrLayer.h` | Les couches soumises à `EndFrame`. |
| `NkXrInput.h` | Les actions, leurs états, les mains suivies. |
| `NkIXrBackend.h` | Le contrat des backends, la description de session, la liaison Vulkan, la fabrique. |
| `NkXrSession.h` | La session. |
| `Backend/NkXrSimulatorBackend.h`, `Backend/NkXrOpenXRBackend.h` | Les deux backends. |
| `AR/NkArMarker.h`, `AR/NkArSession.h`, `AR/NkArWorld.h` | Les marqueurs, leur suivi, le monde. |
| `AR/NkArFlow.h`, `AR/NkArImu.h`, `AR/NkArCalibration.h` | La rotation par l'image, par les capteurs ; la calibration. |

## Tests

`tests/test_xr.cpp` (la session et le simulateur) et `tests/test_ar.cpp` (la chaîne AR sur images de synthèse), plus
le banc `tests/bench_ar_flow.cpp` ; `tests/build_tests.sh` les construit depuis la racine `Nkentseu\`.
