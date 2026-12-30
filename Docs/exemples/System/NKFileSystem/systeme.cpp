/**
 * @file systeme.cpp
 * @brief Exemple de la documentation (NKFileSystem) : les disques, les attributs, les noms valides et la création exclusive.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à systeme.attendu.
 *        Les chiffres du disque changent d'une machine à l'autre : l'exemple n'affiche que des comparaisons.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKFileSystem/NkFileSystem.h"
#include "NKFileSystem/NkFileExclusive.h"
#include "NKFileSystem/NkFile.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkPath.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

int main() {
	NkPath dossier = NkPath::GetTempDirectory() / "nk_doc_exemple_systeme";
	NkDirectory::Delete(dossier, true);
	NkDirectory::CreateRecursive(dossier);
	NkPath fichier = dossier / "donnees.txt";
	NkFile::WriteAllText(fichier, NkString("12345"));

	// [extrait:disques]
	// Les disques de la machine, et la place sur le disque d'un chemin.
	NkVector<NkDriveInfo> disques = NkFileSystem::GetDrives();
	NkPrintln("au moins un disque : {}", disques.Size() > 0);
	NkPrintln("espace total positif : {}", NkFileSystem::GetTotalSpace(dossier) > 0);
	NkPrintln("espace libre positif : {}", NkFileSystem::GetFreeSpace(dossier) > 0);
	NkPrintln("libre au plus égal au total : {}", NkFileSystem::GetFreeSpace(dossier) <= NkFileSystem::GetTotalSpace(dossier));
	// [/extrait]

	// [extrait:attributs]
	// Les attributs d'un fichier : lecture seule, caché, et les dates.
	NkFileAttributes attributs = NkFileSystem::GetFileAttributes(fichier);
	NkPrintln("lecture seule : {}, caché : {}", attributs.IsReadOnly, attributs.IsHidden);
	NkFileSystem::SetReadOnly(fichier, true);
	NkPrintln("après SetReadOnly : {}", NkFileSystem::GetFileAttributes(fichier).IsReadOnly);
	NkFileSystem::SetReadOnly(fichier, false);
	NkPrintln("après SetReadOnly(false) : {}", NkFileSystem::GetFileAttributes(fichier).IsReadOnly);
	NkPrintln("dernière écriture connue : {}", NkFileSystem::GetLastWriteTime(fichier) > 0);
	// [/extrait]

	// [extrait:noms]
	// Un nom de fichier ou un chemin est-il valide pour le système ?
	NkPrintln("rapport.txt : {}", NkFileSystem::IsValidFileName("rapport.txt"));
	NkPrintln("rapport?.txt (un point d'interrogation) : {}", NkFileSystem::IsValidFileName("rapport?.txt"));
	NkPrintln("nom vide : {}", NkFileSystem::IsValidFileName(""));
	NkPrintln("chemin ordinaire : {}", NkFileSystem::IsValidPath("D:/Jeux/MonJeu"));
	// [/extrait]

	// [extrait:absolu]
	// GetAbsolutePath rend le chemin complet d'un chemin relatif.
	NkString absolu = NkFileSystem::GetAbsolutePath("donnees.txt");
	NkPrintln("un chemin absolu commence par la racine : {}", NkPath(absolu).IsAbsolute());
	// [/extrait]

	// [extrait:exclusif]
	// NkFileCreateExclusive crée un fichier SEULEMENT si le nom est libre. C'est sûr même si deux programmes essaient en même temps.
	const char contenu[] = "premier";
	NkCreateExclusiveResult premier = NkFileCreateExclusive((dossier / "verrou.txt").CStr(), contenu, 7);
	NkCreateExclusiveResult second = NkFileCreateExclusive((dossier / "verrou.txt").CStr(), contenu, 7);
	NkPrintln("premier appel : créé = {}", premier == NkCreateExclusiveResult::NK_CreateExclusiveResult_Created);
	NkPrintln("second appel : existait déjà = {}", second == NkCreateExclusiveResult::NK_CreateExclusiveResult_Already_Exists);
	NkPrintln("le contenu n'a pas changé : {}", NkFile::ReadAllText(dossier / "verrou.txt").CStr());
	// [/extrait]

	NkDirectory::Delete(dossier, true);
	return 0;
}
