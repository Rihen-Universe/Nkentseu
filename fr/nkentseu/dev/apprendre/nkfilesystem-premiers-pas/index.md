# Ton premier programme avec NKFileSystem

En cinq étapes, tu construis un chemin, tu écris et tu lis un fichier, tu parcours un dossier et tu es prévenu d'un changement.


Tout le code de ce tutoriel est réel : ce sont des programmes de `Docs/exemples/`, compilés et exécutés à chaque construction de cette documentation. Ce que tu lis sous « Sortie » est ce qu'ils ont affiché.

Ton `.jenga` ressemble à celui du [tutoriel de NKCore](@/apprendre/nkcore-premiers-pas). Il ajoute NKFileSystem à la liste :

```jenga
with project("MonPremierProgramme"):
    consoleapp()
    language("C++")
    cppdialect("C++20")
    files(["main.cpp"])
    nkentseudependson(["NKFileSystem", "NKLogger", "NKThreading", "NKMemory", "NKCore", "NKPlatform", "NKContainers"])
```

## Étape 1 : un chemin

Un [[NkPath]] découpe un chemin sans toucher au disque.

```cpp
// Un NkPath découpe un chemin en morceaux. Il n'a pas besoin que le fichier existe.
NkPath chemin("D:/Jeux/MonJeu/assets/hero.texture.png");
NkPrintln("chemin : {}", chemin.CStr());
NkPrintln("dossier : {}", chemin.GetDirectory().CStr());
NkPrintln("nom : {}", chemin.GetFileName().CStr());
NkPrintln("nom sans extension : {}", chemin.GetFileNameWithoutExtension().CStr());
NkPrintln("extension : {}", chemin.GetExtension().CStr());
NkPrintln("racine : {}", chemin.GetRoot().CStr());
```


## Étape 2 : assembler un chemin

Le signe `/` ajoute un morceau.

```cpp
// Le signe / ajoute un morceau. Tu n'as pas à te soucier du séparateur.
NkPath base("D:/Jeux/MonJeu");
NkPath config = base / "config" / "reglages.ini";
NkPrintln("assemblé : {}", config.CStr());
// Combine fait la même chose avec deux textes.
NkPath combine = NkPath::Combine("D:/Jeux", "MonJeu/lisezmoi.txt");
NkPrintln("combiné : {}", combine.CStr());
```


## Étape 3 : écrire et lire un fichier

[[NkFile]] écrit et lit un texte en un seul appel.

```cpp
// Le plus simple : écrire tout un texte, le relire tout entier, demander la taille.
// Sous Windows, chaque \n est écrit \r\n dans un fichier texte : le fichier a 2 octets de plus que le texte.
NkFile::WriteAllText(fichier, NkString("premiere ligne\nseconde ligne\n"));
NkPrintln("existe : {}", NkFile::Exists(fichier));
NkPrintln("taille : {} octets", NkFile::GetFileSize(fichier));
NkString texte = NkFile::ReadAllText(fichier);
NkPrintln("{} caractères lus", texte.Length());
// AppendAllText ajoute à la fin sans effacer.
NkFile::AppendAllText(fichier, NkString("troisieme ligne\n"));
NkPrintln("taille après ajout : {} octets", NkFile::GetFileSize(fichier));
```


## Étape 4 : parcourir un dossier

[[NkDirectory]] crée, liste et efface des dossiers.

```cpp
// Create crée un seul niveau. CreateRecursive crée aussi les dossiers manquants au-dessus.
NkPrintln("créé : {}", NkDirectory::CreateRecursive(racine / "images" / "petites"));
NkPrintln("existe : {}", NkDirectory::Exists(racine / "images"));
NkPrintln("vide : {}", NkDirectory::Empty(racine / "images" / "petites"));
```


```cpp
// GetFiles rend les noms de fichiers. Le motif * et ? filtre. Par défaut, on ne regarde que ce dossier.
NkVector<NkString> fichiers = NkDirectory::GetFiles(racine / "images", "*.png");
NkPrintln("{} fichiers png dans images", fichiers.Size());
// Avec NK_ALL_DIRECTORIES, on descend dans les sous-dossiers.
NkVector<NkString> tous = NkDirectory::GetFiles(racine, "*", NkSearchOption::NK_ALL_DIRECTORIES);
NkPrintln("{} fichiers en tout", tous.Size());
NkVector<NkString> dossiers = NkDirectory::GetDirectories(racine, "*", NkSearchOption::NK_ALL_DIRECTORIES);
NkPrintln("{} dossiers en tout", dossiers.Size());
```


## Étape 5 : être prévenu d'un changement

Un [[NkFileWatcher]] appelle ton code quand un fichier change.

```cpp
// On donne le dossier, l'écouteur, et si on veut aussi les sous-dossiers. Start() lance la surveillance.
MonEcouteur ecouteur;
NkFileWatcher surveillant(dossier, &ecouteur, false);
NkPrintln("surveillance démarrée : {}", surveillant.Start());
NkPrintln("en cours : {}", surveillant.IsWatching());

// Le fil de surveillance a besoin d'un instant pour se mettre en place : on attend 300 ms (le drapeau n'est pas signalé, l'attente dure tout le délai).
(void)ecouteur.recu.Wait(300);

// On crée un fichier dans le dossier surveillé, puis on attend l'événement (au plus deux secondes).
NkFile::WriteAllText(dossier / "nouveau.txt", NkString("bonjour"));
NkPrintln("événement reçu : {}", ecouteur.recu.Wait(2000));

surveillant.Stop();
NkPrintln("en cours après Stop : {}", surveillant.IsWatching());
```


## Et maintenant

- Lis [NKFileSystem : chemins, fichiers et dossiers](@/manuel/system/nkfilesystem) pour les octets, la copie, les attributs et les pièges.
- Tous les exemples complets sont dans [Les exemples de NKFileSystem](@/guides/exemples-nkfilesystem).
