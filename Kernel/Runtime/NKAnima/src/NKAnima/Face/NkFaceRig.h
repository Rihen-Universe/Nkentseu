/**
 * @file NkFaceRig.h
 * @brief LE RIG FACIAL : DES MOTEURS LOCAUX SOUS LES POIGNEES (27/12/2026, lot 2 du chantier du visage)
 * @details VISAGE_RIG_ET_CAPTURE.md, etape 2 : n'importe quelle position des poignees fait une expression. Les 52 formes
 *          standard restent des RACCOURCIS (le glisser les essaie d'abord) ; le rig ajoute, sous chaque poignee, des moteurs
 *          qui vont au-dela.
 *
 *          UN MOTEUR RESTE « un deplacement lineaire connu a l'ancre + une zone » (le contrat du lot 1, NkFaceHandles.h).
 *          Les moteurs neufs sont des FORMES ENGENDREES dans le document (prefixe « face. »), construites une fois sur le
 *          personnage : le journal, les pistes de la timeline, l'export et le calcul des sommets les traitent comme les
 *          autres formes, sans format neuf.
 *
 *          CE QUI EST ENGENDRE (Generate) :
 *            - LA ZONE PONDEREE ET LA PEAU QUI GLISSE : « face.<poignee>.u / .v ». Distance GEODESIQUE d depuis l'ancre (le
 *              plus court chemin sur les aretes soudees, dans la piece de l'ancre), rayon R de la poignee (table, en metres,
 *              fois l'echelle de la tete), fondu f = (1 - (d/R)^2)^2, nul au-dela de R. Un sommet bouge de
 *              kFreeUnit x f x (I - n n^T) e : e est un axe tangent a l'ancre, n la normale du sommet ; la peau GLISSE sur la
 *              surface au lieu de la traverser.
 *            - LES CORRECTIFS DE COMBINAISON : « face.fix.smileSquint_L / _R » (0,6 x cheekSquint de ce cote) ; leur valeur
 *              est DERIVEE : mouthSmile x eyeSquint (nulle si l'un des deux est nul). La joue remonte quand le sourire et
 *              l'oeil plisse se combinent.
 *            - LES OS DU VISAGE : l'oeil (os oeil_g / oeil_d) : « face.eye_L.yaw / .pitch » (et _R), une rotation de 25 deg
 *              autour de la tete de l'os, lineairisee, sur les sommets de l'oeil HORS de la peau ; la machoire (os machoire) :
 *              « face.jaw.teeth », les dents du bas et la langue tournees d'un angle ajuste (moindres carres) sur jawOpen,
 *              valeur DERIVEE = jawOpen.
 *            - cheekPuff EN DEUX MOITIES : « face.cheekPuff.L / .R » (fondu de 8 mm au milieu ; leur somme = cheekPuff).
 *
 *          LES VALEURS DERIVEES (ApplyDerived, a chaque synchronisation) : les correctifs, eyeLookIn/Out/Up/Down depuis
 *          l'angle de chaque oeil, les dents du bas depuis jawOpen. Une forme derivee n'est pas un moteur : la clef du visage
 *          ne la pose pas, elle se recalcule.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKANIMA_NKFACERIG_H__
#define __NKENTSEU_NKANIMA_NKFACERIG_H__

#include "NKAnima/Morph/NkShapeKeys.h"

namespace nkentseu {
	namespace anim {

		class NkRigDocument;
		struct NkSkinMesh;

		/// @brief Le deplacement d'un moteur libre a 1, a l'ancre, en metres (avant l'echelle de la tete).
		constexpr float32 kNkFaceFreeUnit = 0.005f;
		/// @brief L'echelle de la tete : l'ecart des ancres des paupieres hautes divise par celui-ci (le personnage
		///        d'essai).
		constexpr float32 kNkFaceHeadRef = 0.1052f;
		/// @brief Les bornes des moteurs libres (+- 2 cm).
		constexpr float32 kNkFaceFreeRange = 4.f;
		/// @brief L'angle de l'oeil a 1 (degres).
		constexpr float32 kNkFaceEyeAngle = 25.f;

		/// @brief Les contre-epreuves (bancs seulement ; 0 = le produit).
		enum NkFaceRigMutation : uint32 {
			NK_FaceRigMutation_Step_Falloff = 1u << 0u,	///< le fondu en marche (1 dans la zone)
			NK_FaceRigMutation_Unbounded = 1u << 1u,	///< une zone sans bord (gaussienne jusqu'a 3 R)
			NK_FaceRigMutation_Additive = 1u << 2u,		///< le correctif additif : (a + b) / 2
			NK_FaceRigMutation_No_Gaze_Shapes = 1u << 3u, ///< le regard ne derive pas eyeLook*
			NK_FaceRigMutation_No_Slide = 1u << 4u,		///< sans glisse (translation pure)
		};

		/// @brief Le rig du visage : des poignées sur la peau dont le déplacement règle les formes de leur zone.
		class NkFaceRig {
			public:
				/// @brief Le personnage porte-t-il les formes standard du visage (au moins 40 noms ARKit) ?
				static bool HasStandardFace(const NkShapeKeySet &s);
				/// @brief Le rig est-il deja construit (une forme « face. » existe) ?
				static bool Built(const NkShapeKeySet &s);
				/// @brief Engendre les formes du rig dans `d` ; rend leur nombre (0 : rien a faire).
				static uint32 Generate(NkRigDocument &d, uint32 mutation = 0u);
				/// @brief Les valeurs derivees ; rend le nombre de formes changees.
				static uint32 ApplyDerived(NkShapeKeySet &s, uint32 mutation = 0u);
				/// @brief Une forme derivee (pas un moteur) ?
				static bool IsDerived(const char *name);
				/// @brief Un moteur libre du rig (« face.<id>.u / .v ») ?
				static bool IsFree(const char *name);
				/// @brief Le rayon de la zone libre d'une poignee (metres, avant l'echelle de la tete) ; 0 : aucune.
				static float32 FreeRadius(const char *handleId);
				/// @brief La piece d'un sommet : 1 pour tout sommet relie a `seed` par les triangles (soudes).
				static void Piece(const NkSkinMesh &m, uint32 seed, NkVector<uint8> &out);
				/// @brief Les distances geodesiques depuis `seed` (par les aretes soudees), jusqu'a `limit` (au-dela :
				///        -1).
				static void Geodesic(const NkSkinMesh &m, const NkVector<math::NkVec3f> &pos, uint32 seed,
									 float32 limit, NkVector<float32> &out);
				/// @brief Le fondu de la zone libre (0 au-dela de 1).
				static float32 Falloff(float32 s);
		};

	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKFACERIG_H__
