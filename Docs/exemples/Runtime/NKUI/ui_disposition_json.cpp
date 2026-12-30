/**
 * @file ui_disposition_json.cpp
 * @brief Exemple compilé de la page a_compiler/NkUILayout2.md : la sauvegarde et le rechargement de la disposition des
 *        fenêtres et de l'arrimage (NkUILayoutSerializer::SaveToMemory / LoadFromMemory). Le programme écrit le JSON que
 *        produit VRAIMENT le code (la page montrait un format inexact) et le recharge dans de nouveaux gestionnaires.
 * @details NKUI est déprécié (remplacé par NKEditorKit et NKGui) : l'exemple le documente tel qu'il est.
 *          Sortie comparée à ui_disposition_json.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKUI/NkUILayout2.h"
#include "NKUI/NkUIWindow.h"
#include "NKUI/NkUIDock.h"
#include "NKContainers/String/NkPrint.h"
#include "NKMemory/NkAllocator.h"

using namespace nkentseu;
using namespace nkentseu::nkui;

int main() {
	// Les gestionnaires sont gros (tables de taille fixe) : sur le tas.
	NkUIWindowManager *wm = new NkUIWindowManager();
	NkUIDockManager *dock = new NkUIDockManager();
	wm->Init();
	dock->Init(NkRect{0.f, 25.f, 1280.f, 695.f});

	NkUIWindowState *proprietes = wm->FindOrCreate("Proprietes", NkVec2{100.f, 100.f}, NkVec2{400.f, 300.f});
	NkUIWindowState *console = wm->FindOrCreate("Console", NkVec2{20.f, 400.f}, NkVec2{600.f, 200.f});
	NkUIWindowState *vue = wm->FindOrCreate("Viewport", NkVec2{300.f, 50.f}, NkVec2{800.f, 500.f});
	NkPrintln("fenêtres créées : {} {} {}", proprietes != nullptr ? "oui" : "non", console != nullptr ? "oui" : "non",
			  vue != nullptr ? "oui" : "non");

	// Arrimage : la vue au centre, les propriétés à sa droite, la console en bas.
	const int32 racine = dock->rootIdx;
	dock->DockWindow(*wm, vue->id, racine, NkUIDockDrop::NK_UIDockDrop_Center);
	dock->DockWindow(*wm, proprietes->id, racine, NkUIDockDrop::NK_UIDockDrop_Right);
	dock->DockWindow(*wm, console->id, racine, NkUIDockDrop::NK_UIDockDrop_Bottom);
	NkPrintln("nœuds de l'arbre d'arrimage : {}", dock->numNodes);

	// Sauvegarde en mémoire : le tampon est libéré par free().
	char *json = nullptr;
	usize longueur = 0;
	const bool sauve = NkUILayoutSerializer::SaveToMemory(*wm, *dock, json, longueur);
	NkPrintln("SaveToMemory : {}, {} octets", sauve ? "réussi" : "échec", static_cast<uint64>(longueur));
	if (sauve) {
		NkPrintln("{}", json);
	}

	// Rechargement dans des gestionnaires neufs.
	NkUIWindowManager *wm2 = new NkUIWindowManager();
	NkUIDockManager *dock2 = new NkUIDockManager();
	wm2->Init();
	dock2->Init(NkRect{0.f, 25.f, 1280.f, 695.f});
	const bool recharge = sauve && NkUILayoutSerializer::LoadFromMemory(*wm2, *dock2, json, longueur);
	NkPrintln("LoadFromMemory : {}", recharge ? "réussi" : "échec");
	const NkUIWindowState *c2 = wm2->Find("Console");
	NkPrintln("la console rechargée existe : {}", c2 != nullptr ? "oui" : "non");
	if (c2 != nullptr) {
		NkPrintln("sa position : ({}, {}), sa taille : ({}, {})", c2->pos.x, c2->pos.y, c2->size.x, c2->size.y);
	}
	NkPrintln("nœuds après rechargement : {} (la racine seule : LoadFromMemory ne relit PAS l'arrimage)", dock2->numNodes);

	// Contre-épreuve : un texte qui n'est pas du JSON. Le chargeur cherche des clés connues sans valider le texte,
	// ignore la longueur et rend toujours vrai (défaut du module déprécié, noté dans la page, non corrigé).
	const char *faux = "ceci n'est pas du json";
	NkUIWindowManager *wm3 = new NkUIWindowManager();
	NkUIDockManager *dock3 = new NkUIDockManager();
	wm3->Init();
	dock3->Init(NkRect{0.f, 25.f, 1280.f, 695.f});
	NkPrintln("LoadFromMemory d'un texte sans fenêtre ni clé : {}",
			  NkUILayoutSerializer::LoadFromMemory(*wm3, *dock3, faux, 22) ? "accepté" : "refusé");

	memory::NkFree(json); // le tampon est alloué par memory::NkAlloc : free() de la bibliothèque C serait faux
	delete dock3;
	delete wm3;
	delete dock2;
	delete wm2;
	delete dock;
	delete wm;
	return 0;
}
