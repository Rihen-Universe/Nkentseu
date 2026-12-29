---
titre: Unkeny : choisir une image (la photo du joueur)
resume: Le composant « Choisir une image » laisse le joueur mettre sa photo, un fichier de son appareil ou une image de ton jeu sur un sprite, un maillage ou une page. Posé seul, il marche sans page et sans code. Les corrections, la découpe, l'image gardée, la permission de la caméra et l'export sur chaque plateforme.
ordre: 59
menu: Choisir une image
rubrique: scene
cles: unkeny choisir une image photo portrait avatar caméra appareil photo galerie fichier permission raison découpe rond carré zoom sprite maillage interface bouton script lua blueprint export android windows linux harmonyos ios web gps google play
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Choisir une image

Cette page te montre comment laisser ton joueur mettre sa photo dans ton jeu : un portrait sur sa carte, un avatar, l'emblème de son équipe.

![Le jeu d'exemple : une carte de joueur, son portrait au milieu et son emblème en bas.](images/unkeny-choisir-une-image-1-jeu.webp)

## Le poser en trois gestes

1. Clique le sprite qui doit montrer l'image.
2. Dans **Détails**, clique **Ajouter un composant**, puis **Choisir une image**.
3. Clique **Jouer** et touche le sprite.

Une page déjà faite s'ouvre. Le joueur choisit une photo, la voit, et ferme. Tu n'as écrit aucun code et dessiné aucune page.

![La page toute prête : l'image à gauche, les boutons à droite, et les images du jeu en vignettes.](images/unkeny-choisir-une-image-2-page.webp)

La page suit la langue de ton jeu (français, ou anglais pour les autres langues) et la taille de l'écran. Elle se ferme aussi avec Échap, ou avec Retour sur un téléphone.

## D'où vient l'image

Le réglage **Source** dit ce que le joueur peut utiliser.

| Source | Ce que le joueur fait | Permission |
| --- | --- | --- |
| Galerie ou fichier | il choisit une photo dans la fenêtre de son appareil | aucune |
| Appareil photo | il se prend en photo | la caméra |
| Les deux | au choix | la caméra |
| Images du jeu seulement | il prend une de tes images | aucune |

Les **images du jeu** (Image 1 à Image 8) s'ajoutent à toutes les sources. C'est utile pour un enfant, ou pour un joueur qui ne veut pas montrer son visage.

## Dire pourquoi

Si tu offres l'appareil photo, écris une phrase dans **Pourquoi la caméra** : « Pour mettre ton visage sur ta carte de joueur. » Ton joueur la lit dans la page, avant que son appareil lui demande la permission.

S'il refuse, le jeu continue : la page le dit, et il peut encore choisir une photo ou une image du jeu.

## Ce qu'Unkeny corrige pour toi

Une photo de téléphone arrive souvent couchée, trop lourde, et avec le lieu où elle a été prise. Par défaut :

- elle est **redressée** ;
- le **lieu (GPS)** et le modèle de l'appareil sont effacés ;
- elle est réduite à 1 024 pixels ;
- une photo **incomplète** est refusée, et le joueur est prévenu.

Chaque correction se règle dans **Corrections de la photo**. La **Découpe** donne la forme : entière, carré, rond, ou un rapport que tu imposes.

L'image est gardée dans le dossier privé du jeu : le joueur la retrouve au prochain lancement. Le moteur ne l'envoie nulle part.

## Exporter ton jeu

Ouvre **Fichier**, puis **Construire…** : l'onglet **Application** a une section **Appareil photo**. Elle dit quelles scènes demandent une image, si la permission sera écrite, et avec quelle phrase.

Un jeu sans ce composant n'a ni la permission, ni le module de la caméra : son fichier ne change pas.

| Plateforme | Photo et galerie |
| --- | --- |
| Windows, Linux | oui |
| Android | oui. L'appareil photo n'est pas obligatoire : Google Play propose ton jeu aussi aux appareils qui n'en ont pas |
| HarmonyOS | oui |
| iOS, Web | pas encore : les images du jeu marchent, le reste est dit « indisponible » au joueur |

Pour construire ton jeu, suis la page [Exporter un jeu](@/manuel/engine/unkeny-exporter).

## Pour aller plus loin

### Ta propre page

Dessine ta page dans **Interface**, puis écris les noms de tes boutons dans **Boutons de ta page (sans code)** : Choisir, Appareil photo, Avant / arrière, Annuler, Retirer. La page toute prête s'efface dès que tu nommes un bouton.

Pour que la photo arrive dans ta page, règle **Destination** sur « Image d'interface » et écris le nom de l'image dans **Élément d'interface**.

### Dans un script

Pose un champ du composant `NkChoixImage2D` à vrai ; il revient à faux dès que c'est lancé.

| Champ | Ce qu'il fait |
| --- | --- |
| `demander` | ouvre la galerie, ou la caméra si c'est la seule source |
| `demanderCamera`, `photographier`, `changerCamera`, `annuler` | l'appareil photo |
| `choisirImage` | prend l'image du jeu de ce rang (1 à 8) |
| `ouvrirPage` | ouvre la page toute prête |
| `retirer` | efface l'image du joueur |

La réponse arrive en message à l'entité.

| Message | Valeur |
| --- | --- |
| `ImageRecue` | 0, ou 1 si la photo est abîmée et que tu as demandé de la garder |
| `ImageRefusee` | le numéro de la raison ; la phrase est dans `message` |
| `ImageAnnulee`, `ImageRetiree`, `ImageIndisponible` | 0 |
| `CameraOuverte`, `PageOuverte`, `PageFermee` | 0 |

La page n'arrête pas ton jeu. Si tu veux une pause, mets-la sur `PageOuverte` et enlève-la sur `PageFermee`.

En Lua, avec le composant sur l'entité « Portrait » et ce script sur la même entité :

```lua
local Photo = Unkeny.Script("Photo")

function Photo:BeforeFirstFrame()
  -- ouvre le choix d'image dès le début
  Unkeny.SetFieldBool(Unkeny.FindByName("Portrait"), "NkChoixImage2D", "demander", true)
end

function Photo:WhenMessageReceived(name, sender, value)
  local e = Unkeny.FindByName("Portrait")
  if name == "ImageRecue" then
    Unkeny.Print("Belle photo !")
  elseif name == "ImageRefusee" then
    Unkeny.Print(Unkeny.GetFieldText(e, "NkChoixImage2D", "message"))
  end
end
```

### Les raisons d'un refus

| Numéro | Raison |
| --- | --- |
| 1 à 6 | le fichier : illisible, pas une image, format non lu, incomplet, abîmé, trop grand |
| 7 | l'image n'a pas pu être gardée |
| 9 | un autre choix d'image est déjà en cours |
| 10, 11 | la permission est refusée ; 11 : seuls les réglages de l'appareil la rendent |
| 12 à 17 | la caméra : absente, occupée, coupée, interrompue, sans image, sans réponse |
| 18 | ton jeu n'offre pas cette source, ou cette image n'existe pas |
