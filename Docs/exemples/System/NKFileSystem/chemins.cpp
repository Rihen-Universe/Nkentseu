/**
 * @file chemins.cpp
 * @brief Exemple de la documentation (NKFileSystem) : lire et construire des chemins avec NkPath, sans toucher au disque.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à chemins.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKFileSystem/NkPath.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

int main() {
	// [extrait:decouper]
	// Un NkPath découpe un chemin en morceaux. Il n'a pas besoin que le fichier existe.
	NkPath chemin("D:/Jeux/MonJeu/assets/hero.texture.png");
	NkPrintln("chemin : {}", chemin.CStr());
	NkPrintln("dossier : {}", chemin.GetDirectory().CStr());
	NkPrintln("nom : {}", chemin.GetFileName().CStr());
	NkPrintln("nom sans extension : {}", chemin.GetFileNameWithoutExtension().CStr());
	NkPrintln("extension : {}", chemin.GetExtension().CStr());
	NkPrintln("racine : {}", chemin.GetRoot().CStr());
	// [/extrait]

	// [extrait:questions]
	// Des questions simples sur la forme du chemin.
	NkPrintln("absolu : {}", chemin.IsAbsolute());
	NkPrintln("relatif : {}", chemin.IsRelative());
	NkPrintln("a une extension : {}", chemin.HasExtension());
	NkPath relatif("assets/hero.png");
	NkPrintln("assets/hero.png est relatif : {}", relatif.IsRelative());
	// [/extrait]

	// [extrait:assembler]
	// Le signe / ajoute un morceau. Tu n'as pas à te soucier du séparateur.
	NkPath base("D:/Jeux/MonJeu");
	NkPath config = base / "config" / "reglages.ini";
	NkPrintln("assemblé : {}", config.CStr());
	// Combine fait la même chose avec deux textes.
	NkPath combine = NkPath::Combine("D:/Jeux", "MonJeu/lisezmoi.txt");
	NkPrintln("combiné : {}", combine.CStr());
	// [/extrait]

	// [extrait:modifier]
	// Append, ReplaceExtension, ReplaceFileName et RemoveFileName modifient le chemin lui-même.
	NkPath image("D:/Jeux/MonJeu/assets/hero.png");
	image.ReplaceExtension(".jpg");
	NkPrintln("autre extension : {}", image.CStr());
	image.ReplaceFileName("villain.jpg");
	NkPrintln("autre nom : {}", image.CStr());
	// GetParent donne le chemin du dossier au-dessus.
	NkPrintln("parent : {}", image.GetParent().CStr());
	// [/extrait]

	// [extrait:normaliser]
	// Un chemin Windows avec des barres obliques inversées est normalisé avec des barres obliques.
	NkPath windows("D:\\Jeux\\MonJeu\\assets");
	NkPrintln("normalisé : {}", windows.ToString().CStr());
	// [/extrait]
	return 0;
}
