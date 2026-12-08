---
titre: Noge: changing scenes from a script
resume: nk.LoadScene, nk.ReloadScene and nk.GetSceneName in the five Noge languages (Lua, Python, AngelScript, Blueprint, C#), the deferred load between two frames, the LierScenes link and what happens when it is missing.
ordre: 41
cles: noge scene scenes loadscene reloadscene getscenename level open level deferred load lierscenes nkscenemanager script lua python angelscript blueprint csharp
---

# Changing scenes from a script

A Noge script can load another scene, reload the current scene and read its name. This is Unity's
`SceneManager.LoadScene` and Unreal's `Open Level`. The three functions have the same name in all five languages.

| Function | What it returns |
| --- | --- |
| `nk.LoadScene(name, fade)` | true if the request is accepted; `fade` in seconds, optional (0: instant) |
| `nk.ReloadScene()` | true if there is a current scene, and its reload is accepted |
| `nk.GetSceneName()` | the name of the current scene, or an empty string |

![A scene script creates the player, lays the ground and sets the camera: the "Level 1" scene comes out of it.](images/noge-scenes-en-script-arbre.svg)

## The load is deferred

`nk.LoadScene` does not destroy the scene right away. The request is **kept**, and the scene changes **between two
frames**, after every system (`NkSceneManager::Update`, called by `NkEngineLayer::OnUpdate`). Your script is never
destroyed in the middle of its own callback.

Worth knowing: right after `nk.LoadScene("Niveau2")`, `nk.GetSceneName()` still returns the old name. The new name
is read on the next frame. If you request two loads in the same frame, the last one wins.

## Examples

In Lua:

```lua
local Porte = nk.Comportement("Porte")
function Porte:OnTriggerEnter(autre)
    if nk.GetSceneName() == "Niveau1" then
        nk.LoadScene("Niveau2", 0.5)
    end
end
```

In Python:

```python
class Sortie(nk.Comportement):
    def OnStart(self):
        if not nk.LoadScene("Niveau2"):
            nk.Log("scene refused")
```

In AngelScript:

```cpp fragment
class Recommencer : nk::Comportement {
    void OnStart() {
        nk::Log("reloading " + nk::GetSceneName());
        nk::ReloadScene();
    }
}
```

In Blueprint, the nodes are **Open Level (by Name)** (`nk.LoadScene`, inputs `nom` and `fondu`),
**Reload Current Level** (`nk.ReloadScene`) and **Get Current Level Name** (`nk.GetSceneName`), in the Scenes
category.

In C#, they are internal calls of `NkECS.Internal`:

```csharp
int kept = Internal.NkCS_LoadScene("Niveau2", 0.5f); // 1: kept, 0: refused
string name = Internal.NkCS_GetSceneName();
```

## The link: LierScenes

On the C++ side, the game links each language host to the scene manager of its layer:

```cpp fragment
scripts::NkScenesGestionnaire scenes(layer.GetSceneManager()); // lives as long as the link
luaHost.LierScenes(&scenes);
pythonHost.LierScenes(&scenes);
ecs::CSharpInternals::NkCS_LierScenes(&scenes);
```

`NkScenesGestionnaire` (`Noge/ECS/Scripting/NkScenesGestionnaire.h`) turns the requests into
`NkSceneManager::RequestLoad` and `RequestReload`. The scenes must have been registered with `RegisterScene`.

## A refusal is always explained

A refusal returns false (or 0, or an empty string), and the host says why in `DerniereErreur()`:

- **no link**: "nk.LoadScene : aucun gestionnaire de scènes lié (LierScenes)";
- **unknown scene**: "nk.LoadScene : scène inconnue : " followed by the name;
- **nothing to reload**: "nk.ReloadScene : aucune scène courante".

In C#, the message is read in `CSharpInternals::NkCS_ErreurScenes()`.

## The scene systems follow the change

Since 03/12/2026, `NkEngineLayer::LoadScene` registers the three lifecycle systems (FixedTick, Tick, LateTick)
**only once**, and they follow the manager's current scene. Before, every load registered three more, which kept the
scene of that moment: after a scene change, they called a destroyed scene, and the new one was never called.

## The proof

The test `Engine/Noge/tests/test_scenes_script.cpp` (case `NogeScenes`) plays the same script in the four class
languages, then the C# internal calls:

- linked, the exact log is "nom Niveau1, charge 1, encore Niveau1, nom Niveau2, inconnue 0, recharge 1,
  nom Niveau2", and the layer does call the new scene;
- not linked, everything is refused, and the error names LierScenes.

Its counter-tests (`NK_WS_MUTATION`): `sc14_refus_muet`, `sc14_inconnue_acceptee`, `sc14_chargement_ignore` and
`sc14_cycle_fige` make it fail.
