/**
 * @file flux_fichier.cpp
 * @brief Exemple de la documentation (NKStream) : NkFileStream, un flux sur un fichier (écrire, relire, ajouter, se déplacer).
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à flux_fichier.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKStream/NkFileStream.h"
#include "NKFileSystem/NkFile.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkPath.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

int main() {
	NkPath dossier = NkPath::GetTempDirectory() / "nk_doc_exemple_flux";
	NkDirectory::Delete(dossier, true);
	NkDirectory::CreateRecursive(dossier);
	NkString chemin = (dossier / "scores.bin").ToString();

	// [extrait:ecrire]
	// Open prend le chemin et un mode. NK_OpenMode_Write crée le fichier, ou le vide s'il existe.
	NkFileStream sortie;
	NkPrintln("ouvert en écriture : {}",
			  sortie.Open(chemin.CStr(), NkStream::NK_OpenMode_Write | NkStream::NK_OpenMode_Binary));
	NkPrintln("flux ouvert : {}", sortie.IsOpen());

	const int32 scores[4] = {120, 340, 90, 560};
	NkPrintln("éléments écrits : {}", sortie.Write(scores, 4));
	sortie.Close();
	NkPrintln("flux ouvert après Close : {}", sortie.IsOpen());
	// [/extrait]

	// [extrait:lire]
	// NK_OpenMode_Read ouvre un fichier existant. Size() donne sa taille en octets.
	NkFileStream entree;
	NkPrintln("ouvert en lecture : {}",
			  entree.Open(chemin.CStr(), NkStream::NK_OpenMode_Read | NkStream::NK_OpenMode_Binary));
	NkPrintln("taille du fichier : {} octets", entree.Size());

	int32 lus[4] = {0, 0, 0, 0};
	NkPrintln("éléments lus : {}", entree.Read(lus, 4));
	NkPrintln("scores : {} {} {} {}", lus[0], lus[1], lus[2], lus[3]);
	NkPrintln("fin du fichier : {}", entree.IsEOF());

	// Seek se place à un octet précis : ici le troisième nombre (2 * 4 octets).
	entree.Seek(8);
	int32 un = 0;
	entree.Read(&un, 1);
	NkPrintln("troisième score : {}, position : {}", un, entree.Tell());
	entree.Close();
	// [/extrait]

	// [extrait:ajouter]
	// NK_OpenMode_Append écrit à la fin du fichier, sans effacer ce qui existe.
	NkFileStream ajout;
	ajout.Open(chemin.CStr(),
			   NkStream::NK_OpenMode_Write | NkStream::NK_OpenMode_Append | NkStream::NK_OpenMode_Binary);
	const int32 dernier = 777;
	ajout.Write(&dernier, 1);
	ajout.Close();

	NkFileStream relu;
	relu.Open(chemin.CStr(), NkStream::NK_OpenMode_Read | NkStream::NK_OpenMode_Binary);
	NkPrintln("taille après l'ajout : {} octets", relu.Size());
	relu.Seek(16);
	int32 cinquieme = 0;
	relu.Read(&cinquieme, 1);
	NkPrintln("cinquième score : {}", cinquieme);
	relu.Close();
	// [/extrait]

	// [extrait:echec]
	// Un fichier qui n'existe pas ne s'ouvre pas en lecture : Open rend false.
	NkFileStream absent;
	NkPrintln("ouvrir un fichier absent : {}",
			  absent.Open((dossier / "absent.bin").ToString().CStr(), NkStream::NK_OpenMode_Read));
	// [/extrait]

	NkDirectory::Delete(dossier, true);
	return 0;
}
