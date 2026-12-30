/**
 * @file fichiers.cpp
 * @brief Exemple de la documentation (NKFileSystem) : lire et écrire des fichiers avec NkFile.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à fichiers.attendu.
 *        L'exemple travaille dans un dossier temporaire à lui, qu'il efface à la fin.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKFileSystem/NkFile.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkPath.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

int main() {
	NkPath dossier = NkPath::GetTempDirectory() / "nk_doc_exemple_fichiers";
	NkDirectory::Delete(dossier, true);
	NkDirectory::CreateRecursive(dossier);
	NkPath fichier = dossier / "notes.txt";

	// [extrait:tout_d_un_coup]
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
	// [/extrait]

	// [extrait:ligne_par_ligne]
	// Pour lire ligne par ligne, ouvre le fichier. Le destructeur le ferme tout seul.
	NkFile lecture(fichier, NkFileMode::NK_FileMode_Read);
	NkPrintln("ouvert : {}", lecture.IsOpen());
	NkVector<NkString> lignes = lecture.ReadLines();
	NkPrintln("{} lignes", lignes.Size());
	for (usize i = 0; i < lignes.Size(); ++i) {
		NkPrintln("  {} : {}", i + 1, lignes[i].CStr());
	}
	lecture.Close();
	// [/extrait]

	// [extrait:ecrire]
	// Pour écrire par morceaux, ouvre en écriture. WriteLine ajoute la fin de ligne.
	NkFile ecriture(dossier / "journal.txt", NkFileMode::NK_FileMode_Write);
	ecriture.WriteLine("alpha");
	ecriture.WriteLine("beta");
	ecriture.Flush();
	NkPrintln("position : {}", ecriture.Tell());
	ecriture.Close();
	NkPrintln("contenu : {}", NkFile::ReadAllText(dossier / "journal.txt").CStr());
	// [/extrait]

	// [extrait:octets]
	// Les fonctions « Bytes » lisent et écrivent des octets bruts.
	NkVector<nk_uint8> octets;
	octets.PushBack(10);
	octets.PushBack(20);
	octets.PushBack(30);
	NkFile::WriteAllBytes(dossier / "donnees.bin", octets);
	NkVector<nk_uint8> relus = NkFile::ReadAllBytes(dossier / "donnees.bin");
	NkPrintln("{} octets : {} {} {}", relus.Size(), static_cast<int>(relus[0]), static_cast<int>(relus[1]), static_cast<int>(relus[2]));
	// [/extrait]

	// [extrait:position]
	// Seek déplace la position de lecture, Read lit des octets bruts. Ici : on saute 1 octet, puis on en lit 2.
	NkFile binaire(dossier / "donnees.bin", NkFileMode::NK_FileMode_Read_Binary);
	binaire.Seek(1, NkSeekOrigin::NK_SeekOrigin_Begin);
	nk_uint8 lus[2] = {0, 0};
	usize nombre = binaire.Read(lus, 2);
	NkPrintln("{} octets lus : {} {}", nombre, static_cast<int>(lus[0]), static_cast<int>(lus[1]));
	NkPrintln("position : {}, taille : {}", binaire.Tell(), binaire.GetSize());
	binaire.SeekToEnd();
	NkPrintln("à la fin : position = taille : {}", binaire.Tell() == binaire.GetSize());
	binaire.Close();
	// [/extrait]

	// [extrait:copier]
	// Copier, puis effacer. Copy refuse d'écraser un fichier qui existe, sauf si tu le demandes.
	NkFile::Copy(fichier, dossier / "copie.txt");
	NkPrintln("copie faite : {}", NkFile::Exists(dossier / "copie.txt"));
	NkPrintln("deuxième copie sans écraser : {}", NkFile::Copy(fichier, dossier / "copie.txt"));
	NkPrintln("deuxième copie en écrasant : {}", NkFile::Copy(fichier, dossier / "copie.txt", true));
	NkFile::Delete(dossier / "copie.txt");
	NkPrintln("copie existe encore : {}", NkFile::Exists(dossier / "copie.txt"));
	// [/extrait]

	NkDirectory::Delete(dossier, true);
	return 0;
}
