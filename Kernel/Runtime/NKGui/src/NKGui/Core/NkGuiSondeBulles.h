// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
#pragma once
// -----------------------------------------------------------------------------
// @File    NkGuiSondeBulles.h
// @Brief   LA SONDE DES BULLES : combien d'elements reagissent au survol, et
//          combien n'ont PAS d'infobulle. Une seule sonde, dans le contexte
//          NKGui : TOUTES nos applications l'ont, quelle que soit leur boucle
//          (la coquille NkEditorShell -- NKCode, NkUIDesign, Nogee,
//          NkAnimaEditor -- comme NkCanvasGuiApp -- l'editeur Unkeny).
// @License Proprietary - All Rights Reserved (see LICENSE)
//
// POURQUOI DANS LE CONTEXTE, ET PAS DANS LES WIDGETS (03/12, « infobulles
//    partout »). Le kit et les applications testent leurs clics A LA MAIN
//    (`in.mouseClicked` et un rectangle) : plus de 900 sites, mesure du 03/12
//    (kit 258, Unkeny 249, NKCode 465). Aucun widget commun ne sait qu'un
//    rectangle est cliquable. Ce que tous partagent, c'est le contexte : il
//    ouvre et ferme l'image et tient la liste de dessin finale. La sonde y
//    promene une souris VIRTUELLE (jamais la vraie : elle ecrit
//    `input.mousePos`, comme un banc) sur une grille, et juge chaque point par
//    ce qu'il CHANGE a l'image. Une premiere version vivait dans la coquille
//    du kit : l'editeur Unkeny ne la traverse plus depuis le 29/09
//    (NkCanvasGuiApp), elle y restait muette.
//
// LE CRITERE, ECRIT AVANT LA MESURE.
//    - Un point est REACTIF si la liste de dessin, souris posee sur lui, differe
//      de la reference (souris hors de la fenetre) dans une zone qui CONTIENT le
//      point. La zone (boite des sommets qui different) est l'identite de
//      l'element : tous les points d'un meme bouton changent la meme boite.
//    - Un element A UNE BULLE si une infobulle (`SetTooltip`, donc aussi
//      `NkTooltip` du kit) est posee sur au moins la moitie de ses points.
//    - La bulle n'est PAS peinte pendant la sonde : elle changerait l'image
//      comparee. Elle est lue (`tooltipPose`, `tooltipTexte`) puis retiree.
//
// CE QU'ELLE NE VOIT PAS, ET C'EST ECRIT : un element cliquable qui ne change
//    RIEN au survol (ni couleur, ni cadre) et n'a pas de bulle ; il se compte a
//    l'oeil, sur la photo. Une reaction qui ne contient pas le point (un texte
//    d'etat qui suit la souris) se compte « a distance » ; une boite d'un seul
//    point centree sur lui (un curseur dessine, une brosse) « suit la souris ».
//    Ni l'une ni l'autre n'est un element.
//
// VARIABLES (aucune par defaut : sans elles, chaque appel est un test de booleen).
//    NK_SONDE_BULLES=<releve.txt>      la sonde, et ou ecrire son releve ; a la fin,
//                                      les boites restent dessinees (rouge = sans
//                                      bulle, numerotee ; vert = avec) ;
//    NK_SONDE_BULLES_ATTENTE=<images>  images avant la sonde (defaut 120) ;
//    NK_SONDE_BULLES_PAS=<px>          pas de la grille (defaut 8) ;
//    NK_SONDE_BULLES_ZONE=x,y,w,h      ne promener la souris que la ;
//    NK_SONDE_BULLES_DESSINER=<releve> pas de sonde : dessine les boites d'un releve
//                                      (pour la photo d'une application qui n'a que
//                                      `--capture=`).
// -----------------------------------------------------------------------------

#include "NKGui/NkGuiExport.h"
#include "NKGui/Core/NkGuiTypes.h"

namespace nkentseu {
	namespace nkgui {

		struct NkGuiContext;

		/// 0 = eteinte ; 1 = en cours ; 2 = releve ecrit (les boites sont dessinees).
		NKENTSEU_NKGUI_API int32 NkGuiSondeBullesEtat() noexcept;

		// Les quatre points d'appel, tenus par NkGuiContext (BeginFrame, EndFrame).
		void NkGuiSondeBullesDebutImage(NkGuiContext &ctx, float32 &dt) noexcept;
		void NkGuiSondeBullesSouris(NkGuiContext &ctx) noexcept;
		void NkGuiSondeBullesAvantFin(NkGuiContext &ctx) noexcept;
		void NkGuiSondeBullesApresFin(NkGuiContext &ctx) noexcept;

	} // namespace nkgui
} // namespace nkentseu
