---
titre: Noge : changer de scène depuis un script
resume: nk.LoadScene, nk.ReloadScene et nk.GetSceneName dans les cinq langages de Noge (Lua, Python, AngelScript, Blueprint, C#), le chargement différé entre deux images, le lien LierScenes et ce qui se passe quand il manque.
ordre: 41
cles: noge scène scenes loadscene reloadscene getscenename niveau level open level chargement différé lierscenes nkscenemanager script lua python angelscript blueprint csharp
---

# Changer de scène depuis un script

Un script de Noge peut charger une autre scène, recharger la scène courante et lire son nom. C'est le
`SceneManager.LoadScene` d'Unity et l'`Open Level` d'Unreal. Les trois fonctions ont le même nom dans les cinq
langages.

| Fonction | Ce qu'elle rend |
| --- | --- |
| `nk.LoadScene(nom, fondu)` | vrai si la demande est retenue ; `fondu` en secondes, facultatif (0 : instantané) |
| `nk.ReloadScene()` | vrai si une scène courante existe, et son rechargement est retenu |
| `nk.GetSceneName()` | le nom de la scène courante, ou une chaîne vide |

![Un script de scène crée le joueur, pose le sol et règle la caméra : la scène « Niveau 1 » en sort.](images/noge-scenes-en-script-arbre.svg)

## Le chargement est différé

`nk.LoadScene` ne détruit pas la scène tout de suite. La demande est **retenue**, et la scène change **entre deux
images**, après tous les systèmes (`NkSceneManager::Update`, appelé par `NkEngineLayer::OnUpdate`). Ton script
n'est donc jamais détruit au milieu de son propre rappel.

Conséquence à connaître : juste après `nk.LoadScene("Niveau2")`, `nk.GetSceneName()` rend encore l'ancien nom.
Le nouveau nom se lit à l'image suivante. Si tu demandes deux chargements dans la même image, le dernier l'emporte.

## Exemples

En Lua :

```lua
local Porte = nk.Comportement("Porte")
function Porte:OnTriggerEnter(autre)
    if nk.GetSceneName() == "Niveau1" then
        nk.LoadScene("Niveau2", 0.5)
    end
end
```

En Python :

```python
class Sortie(nk.Comportement):
    def OnStart(self):
        if not nk.LoadScene("Niveau2"):
            nk.Log("scène refusée")
```

En AngelScript :

```cpp fragment
class Recommencer : nk::Comportement {
    void OnStart() {
        nk::Log("je recharge " + nk::GetSceneName());
        nk::ReloadScene();
    }
}
```

En Blueprint, les nœuds s'appellent **Open Level (by Name)** (`nk.LoadScene`, entrées `nom` et `fondu`),
**Reload Current Level** (`nk.ReloadScene`) et **Get Current Level Name** (`nk.GetSceneName`), dans la catégorie
Scenes.

En C#, ce sont des appels internes de `NkECS.Internal` :

```csharp
int retenu = Internal.NkCS_LoadScene("Niveau2", 0.5f); // 1 : retenu, 0 : refusé
string nom = Internal.NkCS_GetSceneName();
```

## Le lien : LierScenes

Côté C++, le jeu relie chaque hôte de langage au gestionnaire de scènes de sa couche :

```cpp fragment
scripts::NkScenesGestionnaire scenes(couche.GetSceneManager()); // vit aussi longtemps que le lien
hoteLua.LierScenes(&scenes);
hotePython.LierScenes(&scenes);
ecs::CSharpInternals::NkCS_LierScenes(&scenes);
```

`NkScenesGestionnaire` (`Noge/ECS/Scripting/NkScenesGestionnaire.h`) traduit les demandes vers
`NkSceneManager::RequestLoad` et `RequestReload`. Les scènes doivent avoir été enregistrées avec `RegisterScene`.

## Quand c'est refusé, c'est dit

Un refus rend faux (ou 0, ou une chaîne vide), et l'hôte dit pourquoi dans `DerniereErreur()` :

- **aucun lien** : « nk.LoadScene : aucun gestionnaire de scènes lié (LierScenes) » ;
- **scène inconnue** : « nk.LoadScene : scène inconnue : » suivi du nom ;
- **rien à recharger** : « nk.ReloadScene : aucune scène courante ».

En C#, le message se lit dans `CSharpInternals::NkCS_ErreurScenes()`.

## Les systèmes de la scène suivent le changement

Depuis le 03/12/2026, `NkEngineLayer::LoadScene` inscrit **une seule fois** les trois systèmes du cycle de vie
(FixedTick, Tick, LateTick), et ils suivent la scène courante du gestionnaire. Avant, chaque chargement en inscrivait
trois de plus, qui gardaient la scène du moment : après un changement de scène, ils appelaient une scène détruite, et
la nouvelle n'était jamais appelée.

## La preuve

Le banc `Engine/Noge/tests/test_scenes_script.cpp` (cas `NogeScenes`) joue le même script dans les quatre langages
de classe, puis les appels internes de C# :

- lié, le journal exact est « nom Niveau1, charge 1, encore Niveau1, nom Niveau2, inconnue 0, recharge 1,
  nom Niveau2 », et la couche appelle bien la nouvelle scène ;
- non lié, tout est refusé, et l'erreur nomme LierScenes.

Ses contre-épreuves (`NK_WS_MUTATION`) : `sc14_refus_muet`, `sc14_inconnue_acceptee`, `sc14_chargement_ignore`
et `sc14_cycle_fige` le font échouer.
