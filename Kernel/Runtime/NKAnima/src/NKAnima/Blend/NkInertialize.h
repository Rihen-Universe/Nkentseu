/**
 * @file NkInertialize.h
 * @brief La transition par inertie : ne joue que le nouvel état, et efface l'écart avec l'ancien par un polynôme de
 *        degré 5 qui part de sa vitesse.
 * @details LA TRANSITION PAR INERTIE (« inertialization »)
 *          (14/10/2026).
 *
 *          D'OU VIENT CE FICHIER. Changer d'animation par un FONDU demande d'evaluer les
 *          deux poses pendant tout le fondu, et le fondu lineaire casse la vitesse : un
 *          bras lance vers l'avant s'arrete net au premier instant du fondu, puis repart.
 *          La transition par inertie ne joue QUE le nouvel etat ; elle garde l'ecart entre
 *          la derniere pose sortie et la premiere pose du nouvel etat, et le fait decroitre
 *          jusqu'a zero, en partant de la VITESSE qu'avait l'ancien mouvement (D. Bollo,
 *          « Inertialization », GDC 2018 ; le noeud du meme nom d'UE5). Pour un jeu de Nogee
 *          (un coup qui interrompt une course), pour le patient de PV3DE (un geste qui en
 *          interrompt un autre), pour la machine a etats de Noge.
 *
 *          LA LOI. Par os, l'ecart de position (sa norme x0, sa direction) et l'ecart de
 *          rotation (son angle x0, son axe) decroissent par le polynome de degre 5 qui part
 *          de x0 a la vitesse v0 et arrive a 0 en T, vitesse et acceleration nulles :
 *          aucun saut de position ni de vitesse au depart, aucun a l'arrivee. v0 vient des
 *          deux dernieres poses sorties. Un ecart qui GRANDIT (v0 > 0) est pris a vitesse
 *          nulle, et T est raccourci si la vitesse ferait depasser zero (pas de rebond) :
 *          les deux regles de l'article. L'echelle et les poids des formes decroissent par
 *          la meme loi, sans vitesse.
 *
 *          CE QUI EST SUPPOSE, et dit : la vitesse de la NOUVELLE animation a l'instant du
 *          changement n'entre pas dans v0 (l'ecart est mesure contre sa premiere pose).
 * @ingroup NKAnima
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKANIMA_NKINERTIALIZE_H__
#define __NKENTSEU_NKANIMA_NKINERTIALIZE_H__

#include "NKAnima/Blend/NkAnimMix.h"

namespace nkentseu {
	namespace anim {

		// ── Les MUTATIONS des bancs (le negatif dans le meme binaire) ─────────────
		/**
		 * @brief Les mutations des bancs : un défaut volontaire, allumé dans le même binaire, que le banc doit voir (le
		 *        négatif).
		 * Hors des bancs, la valeur reste NK_InertializeMutation_None.
		 * @ingroup NKAnima
		 */
		enum NkInertializeMutation : uint32 {
			NK_InertializeMutation_None = 0u, ///< Aucune contre-épreuve : le produit.
			NK_InertializeMutation_Linear = 1u << 0, ///< l'ecart decroit en ligne droite (la vitesse saute au depart)
			NK_InertializeMutation_No_Offset = 1u << 1, ///< aucun ecart garde (la pose saute au depart)
			NK_InertializeMutation_No_Shorten =
				1u << 2, ///< T n'est pas raccourci pour une vitesse forte (l'ecart passe sous zero : rebond)
		};

		/**
		 * @brief Allume des mutations (bancs seulement) pour toutes les transitions du processus.
		 * @param bits Une combinaison de NkInertializeMutation ; 0 les éteint toutes.
		 * @note État global, sans verrou : à poser avant de lancer les fils qui jouent des transitions.
		 * @ingroup NKAnima
		 */
		void NkInertializeSetMutations(uint32 bits) noexcept;
		/**
		 * @brief Les mutations allumées.
		 * @return La combinaison de NkInertializeMutation en vigueur (0 hors des bancs).
		 * @ingroup NKAnima
		 */
		[[nodiscard]] uint32 NkInertializeMutations() noexcept;

		/**
		 * @brief La decroissance d'UN ecart : x(t) depuis x0 a la vitesse v0, nul en T (et apres).
		 */
		struct NkInertialCurve {
				/// @brief Écart de départ, vitesse de départ, et durée au bout de laquelle l'écart est nul.
				float32 x0 = 0.f, v0 = 0.f, T = 0.f;
				float32 a = 0.f, b = 0.f, c = 0.f,
						a0 = 0.f; ///< les coefficients (t^5, t^4, t^3, et l'acceleration de depart)
				/**
				 * @brief Arme la courbe et calcule ses coefficients.
				 * Un écart qui grandit (v0 > 0) est pris à vitesse nulle ; si la vitesse ferait passer l'écart sous
				 * zéro avant la durée, T est raccourci à -5 x0 / v0 (aucun rebond). Un écart nul ou négatif donne une
				 * courbe nulle.
				 * @param x0 L'écart de départ (positif : une norme ou un angle).
				 * @param v0 La vitesse de l'écart au départ, par seconde.
				 * @param duration La durée voulue, en secondes (au moins 1e-6).
				 */
				void Set(float32 x0, float32 v0, float32 duration) noexcept;
				/**
				 * @brief L'écart au temps `t`.
				 * @param t Le temps depuis le départ, en secondes.
				 * @return x(t) ; 0 à partir de T.
				 */
				[[nodiscard]] float32 Eval(float32 t) const noexcept;
		};

		/**
		 * @brief La transition par inertie d'une pose entière : garde l'écart entre la dernière pose sortie et la
		 * première du nouvel état, et le fait décroître jusqu'à zéro. Par os, l'écart de position et l'écart de
		 * rotation suivent chacun une NkInertialCurve ; l'échelle et les poids des formes décroissent par la même loi,
		 * sans vitesse. La vitesse de la nouvelle animation à l'instant du changement n'entre pas dans v0.
		 * @ingroup NKAnima
		 */
		class NkInertialBlend {
			public:
				/**
				 * @brief Arme la transition.
				 * Les os en trop d'un côté sont ignorés.
				 * @param prev La dernière pose sortie (l'ancien état).
				 * @param prevPrev L'avant-dernière pose sortie.
				 * @param dt Le temps entre `prevPrev` et `prev`, en secondes.
				 * @param target La première pose du nouvel état.
				 * @param duration Le temps voulu pour effacer l'écart, en secondes (raccourci par os si sa vitesse le
				 * demande).
				 */
				void Start(const NkAnimPose &prev, const NkAnimPose &prevPrev, float32 dt, const NkAnimPose &target,
						   float32 duration);
				/**
				 * @brief Ajoute à `pose` l'écart restant au temps `elapsed` depuis Start.
				 * @param pose La pose du nouvel état, jouée normalement ; modifiée en place, et laissée telle quelle
				 * au-delà de la durée.
				 * @param elapsed Le temps écoulé depuis Start, en secondes.
				 */
				void Apply(NkAnimPose &pose, float32 elapsed) const;

				/**
				 * @brief La transition agit-elle encore ?
				 * @param elapsed Le temps écoulé depuis Start, en secondes.
				 * @return true si elle est armée et que la durée n'est pas écoulée.
				 */
				[[nodiscard]] bool Active(float32 elapsed) const noexcept {
					return mArmed && elapsed < mDuration;
				}

				/**
				 * @brief Désarme la transition.
				 */
				void Stop() noexcept {
					mArmed = false;
				}

			private:
				struct Bone {
						NkVec3f dir = {0.f, 0.f, 0.f}; ///< direction de l'ecart de position
						NkInertialCurve pos;
						NkVec3f axis = {0.f, 1.f, 0.f}; ///< axe de l'ecart de rotation
						NkInertialCurve rot;
						NkVec3f ds = {0.f, 0.f, 0.f}; ///< ecart d'echelle
				};

				NkVector<Bone> mBones;
				NkVector<float32> mMorphs; ///< ecarts des poids des formes
				NkInertialCurve mUnit;	   ///< 1 -> 0 sans vitesse (echelle, formes)
				float32 mDuration = 0.f;
				bool mArmed = false;
		};

	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKINERTIALIZE_H__
