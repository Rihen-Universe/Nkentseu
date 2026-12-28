// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
//
// main.cpp (Sandbox/System/NKFileSystem, projet SandboxNKFileSystem)
// =============================================================================
// Description :
//   Essai de fumée du module NKFileSystem : il prouve que le module se compile,
//   se lie et fait un aller-retour complet sur le disque.
//
// Caractéristiques :
//   - Travaille dans Build/SandboxNKFileSystem, relatif au dossier courant :
//     le programme se lance depuis la racine du dépôt.
//   - Chaque étape qui échoue rend son propre code de sortie (1, 2 ou 3), pour
//     que le banc sache laquelle a cassé sans lire la sortie.
//   - Nettoie le fichier et le dossier à la fin d'un passage réussi.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis — Rihen Universe.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

#include "NKFileSystem/NkPath.h"
#include "NKFileSystem/NkFile.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFileSystem.h"

#include <cstdio>

using namespace nkentseu;

/**
 * @brief Enchaîne création de dossier, écriture, relecture, métadonnées et nettoyage.
 * @return 0 si tout passe ; 1 si le dossier de travail ne peut pas être créé ;
 *         2 si l'écriture échoue ; 3 si le texte relu diffère du texte écrit.
 * @note Les sorties en erreur ne nettoient pas : le fichier reste sur le disque
 *       pour être examiné.
 */
int main() {
	// -- Dossier de travail local ---------------------------------------------
	// Un dossier resté d'un passage précédent n'est pas une erreur : on n'échoue
	// que si la création échoue ET que le dossier n'existe pas.
	NkPath root = NkPath("Build") / "SandboxNKFileSystem";

	if (!NkDirectory::CreateRecursive(root.CStr()) && !NkDirectory::Exists(root.CStr())) {
		std::printf("[SandboxNKFileSystem] echec CreateRecursive: %s\n", root.CStr());
		return 1;
	}

	// -- Écriture puis relecture d'un fichier ---------------------------------
	// La relecture compare le contenu exact : un fichier créé mais vide ou
	// tronqué doit faire échouer l'essai.
	NkPath filePath = root / "smoke.txt";

	if (!NkFile::WriteAllText(filePath.CStr(), "nkfilesystem-ok")) {
		std::printf("[SandboxNKFileSystem] echec WriteAllText\n");
		return 2;
	}

	NkString readBack = NkFile::ReadAllText(filePath.CStr());
	if (readBack != "nkfilesystem-ok") {
		std::printf("[SandboxNKFileSystem] contenu inattendu: %s\n", readBack.CStr());
		return 3;
	}

	// -- Métadonnées -----------------------------------------------------------
	// Aucune valeur n'est jugée ici : les appels sont seulement exercés, et leur
	// résultat est affiché pour une lecture humaine.
	NkFileAttributes attrs = NkFileSystem::GetFileAttributes(filePath.CStr());
	NkVector<NkDriveInfo> drives = NkFileSystem::GetDrives();

	std::printf("[SandboxNKFileSystem] file=%s size=%lld readonly=%d drives=%zu\n", filePath.CStr(),
				static_cast<long long>(NkFile::GetFileSize(filePath.CStr())), attrs.IsReadOnly ? 1 : 0,
				static_cast<size_t>(drives.Size()));

	// -- Nettoyage -------------------------------------------------------------
	// Le résultat des suppressions n'est pas vérifié : l'essai rend 0 même s'il
	// reste un fichier.
	NkFile::Delete(filePath.CStr());
	NkDirectory::Delete(root.CStr(), true);

	return 0;
}
