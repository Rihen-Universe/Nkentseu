---
titre: Unkeny: choose a picture (the player's photo)
resume: The "Choose a picture" component lets the player put their photo, a file from their device or a picture from your game on a sprite, a mesh or a page. Placed on its own, it works with no page and no code. Corrections, cropping, the kept picture, the camera permission and the export on each platform.
ordre: 59
menu: Choose a picture
rubrique: scene
cles: unkeny choose a picture image photo portrait avatar camera gallery file permission reason crop round square zoom sprite mesh interface button script lua blueprint export android windows linux harmonyos ios web gps google play
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Choose a picture

This page shows you how to let your player put their photo in your game: a portrait on their card, an avatar, their team's emblem.

![The example game: a player card, its portrait in the middle and its emblem at the bottom.](images/unkeny-choisir-une-image-1-jeu.webp)

## Place it in three steps

1. Click the sprite that must show the picture.
2. In **Détails** (Details), click **Ajouter un composant** (Add a component), then **Choisir une image** (Choose a picture).
3. Click **Jouer** (Play) and touch the sprite.

A ready-made page opens. The player picks a photo, sees it, and closes. You wrote no code and drew no page.

![The ready-made page: the picture on the left, the buttons on the right, and the game's pictures as thumbnails.](images/unkeny-choisir-une-image-2-page.webp)

The page follows your game's language (French, or English for every other language) and the size of the screen. It also closes with Escape, or with Back on a phone.

## Where the picture comes from

The **Source** setting says what the player can use.

| Source | What the player does | Permission |
| --- | --- | --- |
| Galerie ou fichier (gallery or file) | picks a photo in their device's own window | none |
| Appareil photo (camera) | takes a picture of themselves | the camera |
| Les deux (both) | their choice | the camera |
| Images du jeu seulement (pictures from the game only) | takes one of your pictures | none |

The **pictures from the game** (**Image 1** to **Image 8**) are added to every source. They help a child, or a player who does not want to show their face.

## Say why

If you offer the camera, write one sentence in **Pourquoi la caméra** (why the camera), and the same one in English in **Pourquoi, en anglais**: "To put your face on your player card." Your player reads it in the page, before their device asks for the permission.

If they refuse, the game goes on: the page says so, and they can still choose a photo or a picture from the game.

## What Unkeny fixes for you

A phone photo often arrives on its side, too heavy, and with the place where it was taken. By default:

- it is **turned upright**;
- the **place (GPS)** and the device model are erased;
- it is reduced to 1,024 pixels;
- an **incomplete** photo is refused, and the player is told.

Each fix has its own setting in **Corrections de la photo** (photo corrections). **Découpe** (cropping) gives the shape: whole, square, round, or a ratio you set.

The picture is kept in the game's private folder: the player finds it again at the next start. The engine never sends it anywhere.

## Export your game

Open **Fichier** (File), then **Construire…** (Build): the **Application** tab has an **Appareil photo** (camera) section. It tells which scenes ask for a picture, whether the permission will be written, and with which sentence.

A game without this component has neither the permission nor the camera module: its file does not change.

| Platform | Photo and gallery |
| --- | --- |
| Windows, Linux | yes |
| Android | yes. The camera is not mandatory: Google Play also offers your game to devices without one |
| HarmonyOS | yes |
| iOS, Web | not yet: the game's pictures work, the rest is reported as "unavailable" to the player |

To build your game, follow the page [Export your game](@/manuel/engine/unkeny-exporter).

## Going further

### Your own page

Draw your page in **Interface**, then write the names of your buttons in **Boutons de ta page (sans code)** (buttons of your page, no code): choose, camera, front / back, cancel, remove. The ready-made page steps aside as soon as you name one button.

To bring the photo into your page, set **Destination** to "Image d'interface" (interface picture) and write the picture's name in **Élément d'interface** (interface element).

### In a script

Set a field of the `NkChoixImage2D` component to true; it goes back to false as soon as the action starts.

| Field | What it does |
| --- | --- |
| `demander` | opens the gallery, or the camera if it is the only source |
| `demanderCamera`, `photographier`, `changerCamera`, `annuler` | the camera: open, take, switch, cancel |
| `choisirImage` | takes the game's picture of that rank (1 to 8) |
| `ouvrirPage` | opens the ready-made page |
| `retirer` | erases the player's picture |

The answer comes as a message to the entity.

| Message | Value |
| --- | --- |
| `ImageRecue` (received) | 0, or 1 if the photo is damaged and you asked to keep it |
| `ImageRefusee` (refused) | the number of the reason; the sentence is in `message` |
| `ImageAnnulee` (cancelled), `ImageRetiree` (removed), `ImageIndisponible` (unavailable) | 0 |
| `CameraOuverte` (camera open), `PageOuverte` (page open), `PageFermee` (page closed) | 0 |

The page does not stop your game. If you want a pause, set it on `PageOuverte` and lift it on `PageFermee`.

In Lua, with the component on the "Portrait" entity and this script on the same entity:

```lua
local Photo = Unkeny.Script("Photo")

function Photo:BeforeFirstFrame()
  -- opens the choice from the start
  Unkeny.SetFieldBool(Unkeny.FindByName("Portrait"), "NkChoixImage2D", "demander", true)
end

function Photo:WhenMessageReceived(name, sender, value)
  local e = Unkeny.FindByName("Portrait")
  if name == "ImageRecue" then
    Unkeny.Print("Nice picture!")
  elseif name == "ImageRefusee" then
    Unkeny.Print(Unkeny.GetFieldText(e, "NkChoixImage2D", "message"))
  end
end
```

### Why a picture is refused

| Number | Reason |
| --- | --- |
| 1 to 6 | the file: unreadable, not a picture, format not read, incomplete, damaged, too large |
| 7 | the picture could not be kept |
| 9 | another picture is already being chosen |
| 10, 11 | the permission is refused; 11: only the device settings give it back |
| 12 to 17 | the camera: missing, in use, turned off, interrupted, no image, no answer |
| 18 | your game does not offer this source, or this picture does not exist |
