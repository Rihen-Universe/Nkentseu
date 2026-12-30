/**
 * @file TestLoadFolderStack.cpp
 * @brief NkUIContentBrowser::LoadFolder ne pose plus son tableau de 2048 entrées (1,6 Mo) sur la pile.
 * @details LE DÉFAUT (relevé le 24/12/2026 pendant la doc) : LoadFolder déclare NkUIFileEntry entries[MAX_ASSETS], soit
 *          2048 x 800 octets, environ 1,6 Mo sur la pile : avec la pile de 1 Mo de Windows, l'appel déborde (le programme
 *          meurt sur un dépassement de pile, code 0xC00000FD).
 *
 *          CE QUE CE BANC MESURE : un fournisseur de fichiers factice note, dans son rappel list, l'adresse d'une variable
 *          locale ; l'écart avec une variable locale du banc donne la pile consommée par LoadFolder. Elle doit rester sous
 *          64 Kio. Avant la correction, le programme meurt avant même le rappel (ou l'écart dépasse 1,5 Mo) : rouge.
 *          Le banc vérifie aussi que les trois entrées factices sont bien copiées (nom, chemin, taille, dossier).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NkUIBench.h"

#include "NKUI/Tools/FileSystem/NkUIFileBrowser.h"

#include <cstring>

using namespace nkentseu::nkui;

namespace {

	const char *sCallbackStack = nullptr;

	nkentseu::int32 FakeList(const char *path, NkUIFileEntry *output, nkentseu::int32 max, void *) {
		char marker = 0;
		sCallbackStack = &marker;
		const char *names[3] = {"Textures", "herbe.png", "son.wav"};
		const nkentseu::int32 n = max < 3 ? max : 3;
		for (nkentseu::int32 i = 0; i < n; ++i) {
			::strncpy(output[i].name, names[i], 255);
			::snprintf(output[i].path, sizeof(output[i].path), "%s/%s", path, names[i]);
			output[i].size = static_cast<nkentseu::uint64>(100 * (i + 1));
			output[i].type = (i == 0) ? NkUIFileType::NK_UIFileType_Directory : NkUIFileType::NK_UIFileType_File;
		}
		return n;
	}

} // namespace

NKUI_BENCH(LoadFolderStack) {
	int failures = 0;
	static NkUIContentBrowserState state; // gros objet (2048 actifs) : hors de la pile
	NkUIFSProvider provider;
	provider.list = &FakeList;
	char marker = 0;
	sCallbackStack = nullptr;
	NkUIContentBrowser::LoadFolder(state, "Contenu", provider);
	const long long stack = sCallbackStack ? static_cast<long long>(&marker - sCallbackStack) : -1;
	::printf("    pile consommée jusqu'au rappel : %lld octets\n", stack);
	NKUI_CHECK(failures, sCallbackStack != nullptr, "le rappel list a été appelé");
	NKUI_CHECK(failures, stack >= 0 && stack < 64 * 1024, "LoadFolder consomme moins de 64 Kio de pile");
	NKUI_CHECK(failures, state.numAssets == 3, "trois entrées copiées");
	NKUI_CHECK(failures, ::strcmp(state.assets[0].name, "Textures") == 0 && state.assets[0].isFolder,
			   "la première est le dossier Textures");
	NKUI_CHECK(failures, ::strcmp(state.assets[2].path, "Contenu/son.wav") == 0 && state.assets[2].size == 300u,
			   "la troisième garde son chemin et sa taille");
	NKUI_CHECK(failures, ::strcmp(state.currentPath, "Contenu") == 0, "le dossier courant est retenu");
	return failures;
}
