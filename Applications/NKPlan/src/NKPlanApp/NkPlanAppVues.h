// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NKPlanApp/NkPlanAppVues.h — LES DEUX VUES DE LA FENÊTRE NKPLAN, peintes dans la liste de dessin de NKGui :
//   - le PLAN en 2D : un niveau (pièces et salles teintées, murs, portes et fenêtres coupés à 1,20 m au-dessus du
//     sol, marches, deux chaînes de cotes, noms et surfaces nettes, emprise et CES au pied), ou le PLAN DE MASSE
//     (terrain, rue du côté réglé, emprises au nu extérieur, CES) ; molette : zoom, glisser : déplacer ;
//   - le VOLUME en 3D : toutes les boîtes et tous les solides de la maquette de NKPlan (acrotères, garde-corps,
//     toits, coupoles compris), en facettes ombrées triées du fond vers l'avant ; glisser : tourner, molette :
//     rapprocher.
// Chaque vue tient une EMPREINTE de ce qu'elle a peint (FNV-1a sur les coordonnées arrondies, les couleurs et les
// textes) : la sonde compare les empreintes avant et après un réglage. Elle ne voit QUE le dessin, pas le document.
// =============================================================================
#pragma once

#include "NKPlanApp/NkPlanAppEtat.h"
#include "NKGui/NKGui.h"

namespace nkentseu {
	namespace planapp {

		/// L'empreinte d'un dessin : ce qui a été peint, et combien de primitives.
		struct NkPlanAppEmpreinte {
				nk_uint64 h = 1469598103934665603ULL;
				nk_int32 primitives = 0;
				void Remettre() {
					h = 1469598103934665603ULL;
					primitives = 0;
				}
				void Octet(nk_uint8 o) {
					h ^= o;
					h *= 1099511628211ULL;
				}
				void Entier(nk_int64 v) {
					for (int i = 0; i < 8; ++i)
						Octet(static_cast<nk_uint8>((static_cast<nk_uint64>(v) >> (8 * i)) & 0xFFu));
				}
				void Reel(float32 v) { // au quart de pixel
					Entier(static_cast<nk_int64>(v * 4.f + (v < 0.f ? -0.5f : 0.5f)));
				}
				void Texte(const char *s) {
					for (const char *p = s; p && *p; ++p)
						Octet(static_cast<nk_uint8>(*p));
				}
		};

		/// Les teintes de l'interface, prises au thème du kit (fond, textes, accent).
		struct NkPlanAppTeintes {
				nkgui::NkColor fond{20, 20, 20, 255};
				nkgui::NkColor panneau{33, 33, 33, 255};
				nkgui::NkColor texte{230, 230, 230, 255};
				nkgui::NkColor texteDoux{150, 150, 150, 255};
				nkgui::NkColor accent{17, 119, 209, 255};
				// (25/12, dispositions) le style de la feuille choisi par la disposition (NkPlanAppDispositions.h) ; par
				// défaut, le dessin d'avant à l'identique (mêmes empreintes pour les bancs d'avant)
				bool sansTete = false; ///< ni le titre ni la ligne du niveau en haut de la feuille (la disposition les dit)
				bool sansPied = false; ///< ni l'emprise ni les règles au pied de la feuille
				bool grille = false;   ///< une grille d'un mètre, plus marquée tous les 5 m, sous le niveau
				// la bande que les cartes flottantes de la disposition couvrent en haut et en bas de la feuille : le
				// cadrage y loge le niveau entier dans ce qui reste visible (0 = le cadrage d'avant)
				float32 retraitHaut = 0.f;
				float32 retraitBas = 0.f;
				float32 retraitGauche = 0.f;
				/// la part de la zone libre que le niveau occupe au cadrage (1 = toute, le cadrage d'avant ; moins = de la
				/// place autour du niveau pour y poser des pièces sans d'abord dézoomer)
				float32 ampleur = 1.f;
		};

		/// Le plan 2D dans « zone » (un niveau, ou le plan de masse si e.masse).
		void NkPlanAppDessinerPlan(nkgui::NkGuiContext &ui, const nkgui::NkRect &zone, NkPlanAppEtat &e, const NkPlanAppTeintes &t,
								   NkPlanAppEmpreinte &emp);
		/// Le volume 3D dans « zone ».
		void NkPlanAppDessinerVolume(nkgui::NkGuiContext &ui, const nkgui::NkRect &zone, NkPlanAppEtat &e, const NkPlanAppTeintes &t,
									 NkPlanAppEmpreinte &emp);

		/// (24/12) Le mur du niveau montré sous le point (x, y) de l'écran, à 6 px près (le cadrage de la dernière
		/// image) ; faux hors d'un bord de pièce ou en vue de masse.
		bool NkPlanAppMurSousPoint(const NkPlanAppEtat &e, float32 x, float32 y, NkPlanAppMur &m);
		/// (24/12) Un point du plan VISÉ PAR SON NOM, pour la sonde des bancs (« @<nom> » de NK_EVENEMENTS) :
		/// « <pièce>.<est|ouest|nord|sud> » = le milieu de ce bord de son premier rectangle ; suivi de « +<m> » ou « -<m> »,
		/// le même point décalé de tant de mètres le long de l'axe (x pour est et ouest, y pour nord et sud). Le décalage est
		/// rendu en pixels ENTIERS depuis le point de départ arrondi (le script tronque les positions), si bien que le
		/// glisser vaut ce décalage à un demi-pixel près, bien moins que le pas de 5 cm.
		/// (24/12, lot 2) « <pièce>.centre » = le centre de son premier rectangle, suivi de « /x<±m> » et « /y<±m> »
		/// (« loc.centre/x-0.5/y+1 ») pour le même point décalé, en pixels entiers, le long de chaque axe du plan.
		bool NkPlanAppPointNomme(const NkPlanAppEtat &e, const char *nom, float32 &x, float32 &y);
		/// (24/12) L'indice de la pièce du niveau montré qui contient le point (x, y) de l'écran ; -1 : aucune.
		nk_int32 NkPlanAppPieceSousPoint(const NkPlanAppEtat &e, float32 x, float32 y);
		/// (24/12) La porte ou la fenêtre du niveau montré sous le point (x, y) de l'écran, à 6 px près de son
		/// segment (l'axe du mur, sur sa largeur) ; faux sinon.
		bool NkPlanAppOuvertureSousPoint(const NkPlanAppEtat &e, float32 x, float32 y, NkPlanAppOuverture &o);
		/// (26/12, lot 8) Un point (mètres) projeté par la caméra du volume de la dernière image (e.camera) ; faux sans caméra
		/// ou derrière l'œil. Le dessin du volume projette par la même fonction.
		bool NkPlanAppProjeter(const NkPlanAppCamera3D &c, float32 x, float32 y, float32 z, float32 &sx, float32 &sy);
		/// (26/12, lot 8) Le point d'un MUR du niveau montré sur le volume, pour la sonde (« @volume.mur.<v|h>.<pos>/u<m>/z<m> ») :
		/// sur la ligne (sens, pos) (unités), à « u » mètres le long du plan (y pour un mur vertical, x sinon) et « z » mètres
		/// au-dessus du sol du niveau, sur la face du mur tournée vers la caméra (celle de sa boîte dans la maquette ; à 0,10 m
		/// de l'axe si aucune boîte n'est là). À l'écran, en pixels ; faux hors caméra.
		bool NkPlanAppPointMurVolume(const NkPlanAppEtat &e, plan::NkPlanOrientation sens, nk_int64 pos, double u, double z, float32 &sx, float32 &sy);

		/// (27/12, lot 10) Un point de l'ÉLÉVATION ouverte, pour la sonde (« @elevation.u<m>/z<m> ») : à « u » mètres le long du plan
		/// (y pour un mur vertical, x sinon) et « z » mètres au-dessus du sol du niveau, à l'écran (cadrage de la dernière image).
		/// Faux sans élévation dessinée.
		bool NkPlanAppPointElevation(const NkPlanAppEtat &e, double u, double z, float32 &sx, float32 &sy);
		/// (27/12, lot 10) L'empreinte du dernier dessin de l'élévation (la sonde la compare d'une image à l'autre).
		const NkPlanAppEmpreinte &NkPlanAppEmpreinteElevation();

		/// « 12,40 » : une longueur en unités de 0,1 mm, en mètres à deux décimales.
		NkString NkPlanAppMetres(nk_int64 unites);

	} // namespace planapp
} // namespace nkentseu
