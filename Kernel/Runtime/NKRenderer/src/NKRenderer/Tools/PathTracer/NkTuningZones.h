/**
 * @file NkTuningZones.h
 * @brief Les rayons par paquets, arrêtés pixel par pixel sous un seuil de grain, et les zones de réglage du
 *        traceur posées dans la scène.
 * @details Rodolf (17/12, 09:29 et 09:31, « oui ») : le traceur lance les rayons par PAQUETS, mesure le grain de chaque pixel
 *          et ARRETE chaque pixel sous un seuil, avec un plafond par image ; des ZONES DE REGLAGE posees dans la scene (une
 *          boite dans une piece : grain tolere, plafond de rayons, exposition, debruitage), enregistrees dans le .nkscene et
 *          lues par le rendu d'image et de film sans script.
 *
 *          A. LE GRAIN PAR PAQUETS (moyennes de lots). Par pixel : n echantillons, S1 = somme des luminances, Q = somme de
 *             b_j x Y_j^2 (Y_j : luminance moyenne du paquet j de b_j echantillons), k paquets. La variance d'UN echantillon
 *             s'estime par (Q - S1^2 / n) / (k - 1) -- sans biais meme si les paquets n'ont pas tous la meme taille --, et le
 *             GRAIN est l'erreur type de la moyenne : racine(variance / n).
 *          B. LE CRITERE D'ARRET : au plafond, le pixel s'arrete ; avant `minimum` echantillons et 2 paquets, on ne juge
 *             pas ; ensuite il a converge si grain <= seuil x max(moyenne, plancher) (seuil RELATIF ; le plancher, une
 *             fraction de la luminance moyenne de l'image, empeche le noir de reclamer des echantillons sans fin).
 *          C. LA ZONE : une boite orientee (centre, demi-tailles, rotation rx ry rz en degres, R = Rz Ry Rx comme les
 *             parties), un fondu (m), une priorite ; ses reglages peuvent HERITER. Elle regle l'IMAGE selon la position de
 *             l'OEIL de la camera ; les zones s'empilent par priorite croissante (a egalite, la plus petite au-dessus, puis
 *             l'ordre du fichier). Sans zone, ou hors de toute zone : les reglages ne sont pas touches (l'image d'avant).
 *          D. LE FORMAT : une ligne `zone` dans l'assemblage texte (le film), un objet `zonesReglage` dans le bloc « rendu »
 *             du document JSON de NKCraft (ecrit seulement s'il y a des zones).
 *
 *          CONTRE-EPREUVES (dans le produit, NK_ADAPTATIF_MUTATION) : `seuil` (le seuil est ignore : tout pixel va au
 *          plafond), `zone` (aucune zone ne s'applique), `format` (le fondu n'est plus ecrit). Le banc doit rougir.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKTUNINGZONES_H__
#define __NKENTSEU_NKRENDERER_NKTUNINGZONES_H__

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	class NkArchive;

	namespace renderer {
		struct NkTcSettings;

		// ── A. LE GRAIN PAR PAQUETS ────────────────────────────────────────────────
		/// @brief L'etat d'un pixel : 16 octets, a zero au debut d'une image.
		struct NkAdPixel {
				float32 n = 0.f;  ///< echantillons
				float32 s1 = 0.f; ///< somme des luminances
				float32 q = 0.f;  ///< somme de b x (moyenne du paquet)^2
				float32 k = 0.f;  ///< paquets
		};

		/// @brief Ajoute un paquet de `b` echantillons dont la somme des luminances vaut `luminanceSum`.
		void NkAdAddPacket(NkAdPixel &p, float32 luminanceSum, int32 b);
		/// @brief La variance d'UN echantillon estimee par les paquets ; < 0 tant qu'il y a moins de 2 paquets.
		float32 NkAdSampleVariance(const NkAdPixel &p);
		/// @brief Le grain : l'erreur type de la moyenne (luminance) ; < 0 tant qu'il y a moins de 2 paquets.
		float32 NkAdStandardError(const NkAdPixel &p);

		/// @brief B. Le critere d'arret d'un pixel.
		struct NkAdCriterion {
				float32 threshold = 0.02f; ///< grain tolere, relatif a la luminance du pixel (0,02 = 2 %)
				int32 minimum = 32;		   ///< echantillons avant de juger (et 2 paquets au moins)
				int32 plafond = 256;	   ///< echantillons au plus
				float32 floorValue = 0.f;  ///< luminance absolue sous laquelle le seuil se mesure au plancher
		};

		/// @brief États d'un pixel de l'échantillonnage adaptatif.
		enum : int32 { kNkAdActive = 0, kNkAdConverge = 1, kNkAdPlafond = 2 };

		/// @brief actif, converge ou au plafond
		int32 NkAdState(const NkAdPixel &p, const NkAdCriterion &c);
		/// @brief LE MASQUE des pixels encore actifs d'une image (1 actif, 0 arrete), calcule ENTRE deux paquets
		///        (jamais
		/// pendant : le meme resultat quel que soit l'ordre des fils) : l'etat de chaque pixel, puis un pixel reste
		/// actif si l'un de ses 8 voisins l'est -- un pixel qui n'a encore rien vu d'un evenement rare, entoure de
		/// pixels bruites, ne s'arrete pas seul ; un pixel au plafond ne l'est jamais. Rend le nombre de pixels actifs.
		int32 NkAdMask(const NkAdPixel *px, int32 L, int32 H, const NkAdCriterion &c, uint8 *active);

		// ── C. LA ZONE DE REGLAGE ──────────────────────────────────────────────────
		/// @brief Les noms du debruitage (-1 herite, 0 aucun, 1 ancien, 2 svgf, 3 oidn), comme NkTcSettings.debruiteur.
		const char *NkZrDenoiseName(int32 d);

		/// @brief Une zone de réglage de la scène.
		struct NkZrZone {
				char name[64] = {0}; ///< Nom de la zone.
				float32 center[3] = {0.f, 0.f, 0.f}; ///< Centre.
				float32 half[3] = {1.f, 1.f, 1.f};	   ///< demi-tailles (m)
				float32 rotation[3] = {0.f, 0.f, 0.f}; ///< degres, R = Rz Ry Rx (NkScRotationEuler)
				float32 fade = 0.f;					   ///< largeur de la transition autour des faces (m) ; 0 : bord net
				int32 priorite = 0; ///< Priorité en cas de recouvrement.
				float32 quality = -1.f; ///< grain tolere (relatif) ; < 0 herite ; 0 : aucun arret anticipe
				int32 plafond = 0;		///< echantillons par pixel au plus ; 0 herite
				float32 ev = -1000.f;	///< exposition (EV100) ; < -100 herite
				int32 debruitage = -1;	///< -1 herite, 0 aucun, 1 ancien, 2 svgf, 3 oidn
		};

		/// @brief Vrai si deux zones sont identiques champ par champ (au bit pour les reels).
		bool NkZrEqual(const NkZrZone &a, const NkZrZone &b);
		/// @brief La distance signee du point `p` a la boite, POSITIVE DEDANS (m).
		float32 NkZrDistanceInterieure(const NkZrZone &z, const float32 p[3]);
		/// @brief (18/12/2026) Les 8 coins de la boite en repere MONDE (x, y, z a la suite), pour son volume
		/// dans la vue : le coin k a +demi sur l'axe a si le bit a de k est pose (la meme rotation que le rendu).
		void NkZrCorners(const NkZrZone &z, float32 corners[24]);
		/// @brief Le poids de la zone au point `p` : 1 dedans, 0 dehors ; avec un fondu, lisse de -fondu/2 a +fondu/2.
		float32 NkZrWeights(const NkZrZone &z, const float32 p[3]);

		/// @brief Les reglages d'une image apres les zones. `...Pose` : une zone (poids > 0) a touche ce reglage.
		struct NkZrEffect {
				int32 plafond = 0; ///< Plafond d'échantillons.
				float32 quality = 0.f; ///< Qualité demandée.
				float32 ev = -1000.f; ///< Exposition imposée.
				int32 debruitage = 0; ///< Débruitage demandé.
				/// @brief Valeurs fournies par la zone.
				bool plafondPose = false, setQuality = false, evPose = false, debruitagePose = false;
				int32 dominante = -1; ///< l'indice de la zone du dessus (la derniere empilee, poids > 0) ; -1 : aucune
		};

		/// @brief Empile les zones au point `p` sur les valeurs de base. `evBase` < -100 : inconnue (l'ev d'une zone
		///        est
		/// alors prise si son poids >= 0,5, sans melange).
		NkZrEffect NkZrSolve(const NkZrZone *zones, int32 n, const float32 p[3], int32 plafondBase, float32 baseQuality,
							 float32 evBase, int32 debruitageBase);
		/// @brief Applique les zones a l'oeil `oeil` sur `r` (spp = plafond, adaptSeuil = qualite, evManuel et
		///        expoAuto,
		/// debruiter et debruiteur ; une qualite imposee se juge par paquets de 4). `evScene` : l'EV de la scene quand
		/// r.evManuel ne la donne pas (< -100 : inconnue). Rend l'indice de la zone du dessus, -1 si aucune zone ne
		/// touche l'image ; alors `r` n'est PAS ecrit.
		int32 NkZrApply(const NkZrZone *zones, int32 n, const float32 eye[3], NkTcSettings &r, float32 evScene);

		// ── D. LE FORMAT ───────────────────────────────────────────────────────────
		/// @brief La ligne `zone ...` de l'assemblage texte (sans fin de ligne) ; rend sa longueur, -1 si `cap` ne
		///        suffit pas.
		int32 NkZrWriteLine(const NkZrZone &z, char *buf, int32 cap);
		/// @brief Lit une ligne `zone <nom> centre x y z demi x y z [rotation rx ry rz] [fondu f] [priorite p] [qualite
		///        q]
		/// [plafond n] [ev e] [debruitage aucun|ancien|svgf|oidn]`. Faux (et `erreur` dit pourquoi) si elle est fausse.
		bool NkZrReadLine(const char *line, NkZrZone &z, const char **error);
		/// @brief Toutes les lignes `zone` d'un texte d'assemblage (les autres lignes sont ignorees) ; `zones` est vide
		/// d'abord. Rend le nombre de zones lues ; une ligne `zone` fausse est ecrite au journal et sautee.
		int32 NkZrReadText(const char *text, NkVector<NkZrZone> &zones);
		/// @brief Le document JSON : l'objet `zonesReglage` dans `rendu`, SEULEMENT si n > 0.
		void NkZrCapture(const NkZrZone *zones, int32 n, NkArchive &rendered);
		/// @brief Relit l'objet `zonesReglage` de `rendu` ; absent : aucune zone. Rend le nombre de zones.
		int32 NkZrRestore(const NkArchive &rendered, NkVector<NkZrZone> &zones);

		/// @brief Le banc (processeur, sans fenetre ni carte) : donnees synthetiques a variance connue, zones, formats,
		///        et le
		/// traceur du processeur sur une petite scene programmee (images ecrites dans `dossier`). Rend le nombre
		/// d'echecs. NK_ADAPTATIF_MUTATION=seuil|zone|format : la contre-epreuve (ROUGE attendu).
		int32 NkZrBench(const char *folder);

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKTUNINGZONES_H__
