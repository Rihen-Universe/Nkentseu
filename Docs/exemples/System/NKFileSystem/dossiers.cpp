/**
 * @file dossiers.cpp
 * @brief Exemple de la documentation (NKFileSystem) : créer, parcourir, copier et effacer des dossiers avec NkDirectory.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à dossiers.attendu.
 *        L'exemple travaille dans un dossier temporaire à lui, qu'il efface à la fin.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFile.h"
#include "NKFileSystem/NkPath.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

int main() {
	NkPath racine = NkPath::GetTempDirectory() / "nk_doc_exemple_dossiers";
	NkDirectory::Delete(racine, true);

	// [extrait:creer]
	// Create crée un seul niveau. CreateRecursive crée aussi les dossiers manquants au-dessus.
	NkPrintln("créé : {}", NkDirectory::CreateRecursive(racine / "images" / "petites"));
	NkPrintln("existe : {}", NkDirectory::Exists(racine / "images"));
	NkPrintln("vide : {}", NkDirectory::Empty(racine / "images" / "petites"));
	// [/extrait]

	NkFile::WriteAllText(racine / "lisezmoi.txt", NkString("bonjour"));
	NkFile::WriteAllText(racine / "images" / "a.png", NkString("a"));
	NkFile::WriteAllText(racine / "images" / "b.png", NkString("bb"));
	NkFile::WriteAllText(racine / "images" / "petites" / "c.png", NkString("ccc"));

	// [extrait:lister]
	// GetFiles rend les noms de fichiers. Le motif * et ? filtre. Par défaut, on ne regarde que ce dossier.
	NkVector<NkString> fichiers = NkDirectory::GetFiles(racine / "images", "*.png");
	NkPrintln("{} fichiers png dans images", fichiers.Size());
	// Avec NK_SearchOption_All_Directories, on descend dans les sous-dossiers.
	NkVector<NkString> tous = NkDirectory::GetFiles(racine, "*", NkSearchOption::NK_SearchOption_All_Directories);
	NkPrintln("{} fichiers en tout", tous.Size());
	NkVector<NkString> dossiers = NkDirectory::GetDirectories(racine, "*", NkSearchOption::NK_SearchOption_All_Directories);
	NkPrintln("{} dossiers en tout", dossiers.Size());
	// [/extrait]

	// [extrait:entrees]
	// GetEntries rend plus : le nom, le chemin, si c'est un dossier, la taille.
	NkVector<NkDirectoryEntry> entrees = NkDirectory::GetEntries(racine / "images", "*.png");
	nk_int64 total = 0;
	for (usize i = 0; i < entrees.Size(); ++i) {
		total += entrees[i].Size;
		NkPrintln("  {} : {} octets, fichier : {}", entrees[i].Name.CStr(), entrees[i].Size, entrees[i].IsFile);
	}
	NkPrintln("total : {} octets", total);
	// [/extrait]

	// [extrait:question_rapide]
	// Probe répond vite à « ce dossier contient-il quelque chose ? » sans tout lister.
	NkDirectory::NkDirProbe plein = NkDirectory::Probe(racine.CStr(), false);
	NkDirectory::NkDirProbe vide = NkDirectory::Probe((racine / "images" / "petites").CStr(), true);
	NkDirectory::NkDirProbe absent = NkDirectory::Probe((racine / "inconnu").CStr(), false);
	NkPrintln("racine : plein = {}", plein == NkDirectory::NkDirProbe::NK_DirProbe_Not_Empty);
	NkPrintln("petites, sans sous-dossier : vide = {}", vide == NkDirectory::NkDirProbe::NK_DirProbe_Empty);
	NkPrintln("inconnu : illisible = {}", absent == NkDirectory::NkDirProbe::NK_DirProbe_Unreadable);
	// [/extrait]

	// [extrait:copier_deplacer]
	// Copy copie un dossier et son contenu. Move déplace ou renomme.
	NkPrintln("copie : {}", NkDirectory::Copy(racine / "images", racine / "sauvegarde"));
	NkPrintln("le fichier est dans la copie : {}", NkFile::Exists(racine / "sauvegarde" / "petites" / "c.png"));
	NkPrintln("déplacement : {}", NkDirectory::Move(racine / "sauvegarde", racine / "archive"));
	NkPrintln("sauvegarde existe encore : {}", NkDirectory::Exists(racine / "sauvegarde"));
	NkPrintln("archive existe : {}", NkDirectory::Exists(racine / "archive"));
	// [/extrait]

	// [extrait:effacer]
	// Delete efface un dossier. Avec true, il efface aussi son contenu. Sans, il refuse un dossier plein.
	NkPrintln("effacer sans contenu : {}", NkDirectory::Delete(racine / "archive"));
	NkPrintln("effacer avec contenu : {}", NkDirectory::Delete(racine / "archive", true));
	NkPrintln("archive existe encore : {}", NkDirectory::Exists(racine / "archive"));
	// [/extrait]

	// [extrait:usuels]
	// Des dossiers que le système connaît.
	NkPrintln("temporaire non vide : {}", NkDirectory::GetTempDirectory().ToString().Length() > 0);
	NkPrintln("dossier de l'utilisateur non vide : {}", NkDirectory::GetHomeDirectory().ToString().Length() > 0);
	NkPrintln("dossier courant non vide : {}", NkDirectory::GetCurrentDirectory().ToString().Length() > 0);
	// [/extrait]

	NkDirectory::Delete(racine, true);
	return 0;
}
