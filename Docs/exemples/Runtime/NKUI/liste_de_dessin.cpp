/**
 * @file liste_de_dessin.cpp
 * @brief Exemple de la documentation (NKUI) : la liste de dessin (NkUIDrawList.h), sans fenêtre ni carte graphique. Un
 *        rectangle plein, puis un triangle dans un rectangle de découpe : on lit ce que la liste a produit (sommets, indices
 *        et commandes), ce que reçoit un dorsal de rendu. Compilé et exécuté à chaque construction de la documentation ; sa
 *        sortie est comparée à liste_de_dessin.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKUI/NkUIDrawList.h"
#include "NKContainers/String/NkPrint.h"

namespace {
	const char *NomDeCommande(nkentseu::nkui::NkUIDrawCmdType type) {
		using nkentseu::nkui::NkUIDrawCmdType;
		switch (type) {
			case NkUIDrawCmdType::NK_UIDrawCmdType_Triangles:
				return "triangles";
			case NkUIDrawCmdType::NK_UIDrawCmdType_Textured_Tris:
				return "triangles textures";
			case NkUIDrawCmdType::NK_UIDrawCmdType_Clip_Rect:
				return "decoupe";
			default:
				return "autre";
		}
	}
} // namespace

int main() {
	using namespace nkentseu;
	using namespace nkentseu::nkui;

	// [extrait:remplir]
	// Init alloue les tampons ; un rectangle plein donne 4 sommets et 2 triangles (6 indices).
	NkUIDrawList dl;
	if (!dl.Init(256, 768, 16)) {
		NkPrintln("allocation impossible");
		return 1;
	}
	dl.AddRectFilled({10.f, 10.f, 100.f, 40.f}, NkColor{40, 120, 220, 255});

	// Un rectangle de découpe ouvre une commande NK_UIDrawCmdType_Clip_Rect ; le triangle qui suit part dans une commande neuve.
	dl.PushClipRect({0.f, 0.f, 50.f, 50.f});
	dl.AddTriangleFilled({5.f, 5.f}, {45.f, 5.f}, {25.f, 40.f}, NkColor{255, 255, 255, 255});
	dl.PopClipRect();

	// AddText est un bouchon : il n'ajoute rien (le texte passe par NkUIFont::RenderText).
	dl.AddText({0.f, 0.f}, "rien", NkColor{255, 255, 255, 255});
	// [/extrait]

	// [extrait:lire]
	NkPrintln("sommets : {}, indices : {}, commandes : {}", dl.vtxCount, dl.idxCount, dl.cmdCount);
	for (uint32 i = 0; i < dl.cmdCount; ++i) {
		const NkUIDrawCmd &c = dl.cmds[i];
		NkPrintln("commande {} : {}, {} indices a partir de {}", i, NomDeCommande(c.type), c.idxCount, c.idxOffset);
	}
	// Une primitive pleine porte la sentinelle (-1, -1) en coordonnées de texture.
	NkPrintln("uv du premier sommet : {} {}", (int32)dl.vtx[0].uv.x, (int32)dl.vtx[0].uv.y);
	// [/extrait]

	// [extrait:image_suivante]
	// Reset vide la liste au début de l'image suivante, sans rien libérer ; Destroy libère.
	dl.Reset();
	NkPrintln("apres Reset : {} sommets, {} commandes", dl.vtxCount, dl.cmdCount);
	dl.Destroy();
	// [/extrait]
	return 0;
}
