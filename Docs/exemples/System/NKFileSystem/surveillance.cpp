/**
 * @file surveillance.cpp
 * @brief Exemple de la documentation (NKFileSystem) : être prévenu quand un fichier change, avec NkFileWatcher.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à surveillance.attendu.
 *        Le système prévient dans un fil à lui : l'exemple attend un peu (NkEvent), puis affiche si l'événement est arrivé.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKFileSystem/NkFileWatcher.h"
#include "NKFileSystem/NkFile.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkPath.h"
#include "NKContainers/String/NkString.h"
#include "NKThreading/Synchronization/NkEvent.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

// [extrait:ecouteur]
// Pour recevoir les changements, tu écris une classe qui hérite de NkFileWatcherCallback.
// OnFileChanged est appelée depuis un autre fil : ne touche pas à tes données sans précaution.
class MonEcouteur : public NkFileWatcherCallback {
	public:
		threading::NkEvent recu;   // un drapeau qu'on peut attendre, sûr entre deux fils
		void OnFileChanged(const NkFileChangeEvent &evenement) override {
			(void)evenement;
			recu.Set();
		}
};
// [/extrait]

int main() {
	NkPath dossier = NkPath::GetTempDirectory() / "nk_doc_exemple_surveillance";
	NkDirectory::Delete(dossier, true);
	NkDirectory::CreateRecursive(dossier);

	// [extrait:surveiller]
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
	// [/extrait]

	NkDirectory::Delete(dossier, true);
	return 0;
}
