// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// @File    TestLoadFolderPile.cpp
// @Brief   NkUIContentBrowser::LoadFolder ne pose plus son tableau de 2048 entrées (1,6 Mo) sur la pile.
// @License Proprietary - All Rights Reserved (see LICENSE)
// =============================================================================
//  LE DÉFAUT (relevé le 24/12/2026 pendant la doc) : LoadFolder déclare NkUIFileEntry entries[MAX_ASSETS], soit
//  2048 x 800 octets, environ 1,6 Mo sur la pile : avec la pile de 1 Mo de Windows, l'appel déborde (le programme
//  meurt sur un dépassement de pile, code 0xC00000FD).
//
//  CE QUE CE BANC MESURE : un fournisseur de fichiers factice note, dans son rappel list, l'adresse d'une variable
//  locale ; l'écart avec une variable locale du banc donne la pile consommée par LoadFolder. Elle doit rester sous
//  64 Kio. Avant la correction, le programme meurt avant même le rappel (ou l'écart dépasse 1,5 Mo) : rouge.
//  Le banc vérifie aussi que les trois entrées factices sont bien copiées (nom, chemin, taille, dossier).
// =============================================================================

#include "NkUIBanc.h"

#include "NKUI/Tools/FileSystem/NkUIFileBrowser.h"

#include <cstring>

using namespace nkentseu::nkui;

namespace {

	const char *sPileDuRappel = nullptr;

	nkentseu::int32 ListeFactice(const char *chemin, NkUIFileEntry *sortie, nkentseu::int32 max, void *) {
		char repere = 0;
		sPileDuRappel = &repere;
		const char *noms[3] = {"Textures", "herbe.png", "son.wav"};
		const nkentseu::int32 n = max < 3 ? max : 3;
		for (nkentseu::int32 i = 0; i < n; ++i) {
			::strncpy(sortie[i].name, noms[i], 255);
			::snprintf(sortie[i].path, sizeof(sortie[i].path), "%s/%s", chemin, noms[i]);
			sortie[i].size = static_cast<nkentseu::uint64>(100 * (i + 1));
			sortie[i].type = (i == 0) ? NkUIFileType::NK_UIFileType_Directory : NkUIFileType::NK_UIFileType_File;
		}
		return n;
	}

} // namespace

NKUI_BANC(LoadFolderPile) {
	int fautes = 0;
	static NkUIContentBrowserState etat; // gros objet (2048 actifs) : hors de la pile
	NkUIFSProvider fournisseur;
	fournisseur.list = &ListeFactice;
	char repere = 0;
	sPileDuRappel = nullptr;
	NkUIContentBrowser::LoadFolder(etat, "Contenu", fournisseur);
	const long long pile = sPileDuRappel ? static_cast<long long>(&repere - sPileDuRappel) : -1;
	::printf("    pile consommée jusqu'au rappel : %lld octets\n", pile);
	NKUI_VERIFIE(fautes, sPileDuRappel != nullptr, "le rappel list a été appelé");
	NKUI_VERIFIE(fautes, pile >= 0 && pile < 64 * 1024, "LoadFolder consomme moins de 64 Kio de pile");
	NKUI_VERIFIE(fautes, etat.numAssets == 3, "trois entrées copiées");
	NKUI_VERIFIE(fautes, ::strcmp(etat.assets[0].name, "Textures") == 0 && etat.assets[0].isFolder,
				 "la première est le dossier Textures");
	NKUI_VERIFIE(fautes, ::strcmp(etat.assets[2].path, "Contenu/son.wav") == 0 && etat.assets[2].size == 300u,
				 "la troisième garde son chemin et sa taille");
	NKUI_VERIFIE(fautes, ::strcmp(etat.currentPath, "Contenu") == 0, "le dossier courant est retenu");
	return fautes;
}
