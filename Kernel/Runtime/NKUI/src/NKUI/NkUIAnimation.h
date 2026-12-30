/**
 * @file NkUIAnimation.h
 * @brief Système d'animations : easing, transitions, keyframes.
 * @details @Design
 *          NkUIAnimator gère un pool de NkUITween : chaque tween interpole
 *          une valeur float32 de start vers end sur une durée donnée avec
 *          une fonction d'easing choisie.
 *
 *          Usage :
 *            // One-shot : démarre une animation, retourne la valeur courante
 *            float32 v = animator.Play("btn_hover", 0.f, 1.f, 0.15f, NkEase::NK_Ease_Out_Quad);
 *
 *            // Valeur courante d'une animation existante
 *            float32 v = animator.Get("btn_hover");
 *
 *            // Arrêt immédiat
 *            animator.Stop("btn_hover");
 *
 *          Effets prêts à l'emploi :
 *            Shake : oscillation rapide (erreur, alerte)
 *            Pulse : battement (attirer l'attention)
 *            Bounce : rebond à l'atterrissage
 *            FadeIn/Out : fondu entrée/sortie
 *            SlideIn : glissement depuis un bord
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKUI_NKUIANIMATION_H__
#define __NKENTSEU_NKUI_NKUIANIMATION_H__

/*
 * NKUI_MAINTENANCE_GUIDE
 * Responsibility: Animation helper declarations and value smoothing interfaces.
 * Main data: Animation utility API used by widgets/window effects.
 * Change this file when: You introduce a new animation primitive or API.
 */

#include "NKUI/NkUIExport.h"

namespace nkentseu {
	namespace nkui {
		// ============================================================
		// Fonctions d'easing
		// ============================================================

		/**
		 * @enum NkEase
		 * @brief Les courbes d'animation (« easing ») : linéaire, puis quadratique, cubique, quartique, sinus,
		 *        exponentielle, élastique, rebond et recul, chacune en entrée (IN), en sortie (OUT) ou les deux
		 *        (IN_OUT).
		 */
		enum class NkEase : uint8 {
			NK_Ease_Linear = 0, ///< linéaire : vitesse constante
			NK_Ease_In_Quad, ///< courbe quadratique, départ lent
			NK_Ease_Out_Quad, ///< courbe quadratique, arrivée lente
			NK_Ease_In_Out_Quad, ///< courbe quadratique, départ et arrivée lents
			NK_Ease_In_Cubic, ///< courbe cubique, départ lent
			NK_Ease_Out_Cubic, ///< courbe cubique, arrivée lente
			NK_Ease_In_Out_Cubic, ///< courbe cubique, départ et arrivée lents
			NK_Ease_In_Quart, ///< courbe quartique, départ lent
			NK_Ease_Out_Quart, ///< courbe quartique, arrivée lente
			NK_Ease_In_Out_Quart, ///< courbe quartique, départ et arrivée lents
			NK_Ease_In_Sine, ///< courbe sinusoïdale, départ lent
			NK_Ease_Out_Sine, ///< courbe sinusoïdale, arrivée lente
			NK_Ease_In_Out_Sine, ///< courbe sinusoïdale, départ et arrivée lents
			NK_Ease_In_Expo, ///< courbe exponentielle, départ lent
			NK_Ease_Out_Expo, ///< courbe exponentielle, arrivée lente
			NK_Ease_In_Out_Expo, ///< courbe exponentielle, départ et arrivée lents
			NK_Ease_In_Elastic, ///< courbe élastique, à l'entrée
			NK_Ease_Out_Elastic, ///< courbe élastique, à la sortie
			NK_Ease_In_Out_Elastic, ///< courbe élastique, à l'entrée et à la sortie
			NK_Ease_In_Bounce, ///< rebonds à l'entrée
			NK_Ease_Out_Bounce, ///< rebonds à la sortie
			NK_Ease_In_Out_Bounce, ///< rebonds à l'entrée et à la sortie
			NK_Ease_In_Back, ///< léger dépassement à l'entrée
			NK_Ease_Out_Back, ///< léger dépassement à la sortie
			NK_Ease_In_Out_Back, ///< léger dépassement à l'entrée et à la sortie
			NK_Ease_Count ///< nombre de courbes (pas une courbe)
		};

		// Classe d'aide pour les fonctions d'easing
		/**
		 * @struct NkUIEasing
		 * @brief Les fonctions des courbes d'animation : elles transforment un avancement t de 0 à 1 en une progression
		 *        (0 en t = 0, 1 en t = 1).
		 */
		struct NKUI_API NkUIEasing {
				/**
				 * @fn Apply
				 * @brief Applique une courbe d'animation à t (de 0 à 1) et rend la valeur transformée.
				 * @param ease La courbe.
				 * @param t L'avancement, ramené entre 0 et 1 avant le calcul.
				 * @return La progression ; elle peut sortir de [0, 1] pour les courbes élastique et de recul.
				 */
				static float32 Apply(NkEase ease, float32 t) noexcept;

				// Fonctions individuelles (accessibles directement)
				/**
				 * @fn Linear
				 * @brief Courbe linéaire.
				 * @param t L'avancement, de 0 à 1.
				 * @return t, inchangé.
				 */
				static float32 Linear(float32 t) noexcept {
					return t;
				}

				/**
				 * @fn InQuad
				 * @brief Courbe quadratique en entrée : départ lent.
				 * @param t L'avancement, de 0 à 1.
				 * @return t au carré.
				 */
				static float32 InQuad(float32 t) noexcept {
					return t * t;
				}

				/**
				 * @fn OutQuad
				 * @brief Courbe quadratique en sortie : arrivée lente.
				 * @param t L'avancement, de 0 à 1.
				 * @return t (2 - t).
				 */
				static float32 OutQuad(float32 t) noexcept {
					return t * (2 - t);
				}

				/**
				 * @fn InOutQuad
				 * @brief Courbe quadratique en entrée et en sortie.
				 * @param t L'avancement, de 0 à 1.
				 * @return 2 t² avant la moitié, -2 t² + 4 t - 1 après.
				 */
				static float32 InOutQuad(float32 t) noexcept {
					return t < 0.5f ? 2 * t * t : (-2 * t * t + 4 * t - 1);
				}

				/**
				 * @fn InCubic
				 * @brief Courbe cubique en entrée : départ très lent.
				 * @param t L'avancement, de 0 à 1.
				 * @return t au cube.
				 */
				static float32 InCubic(float32 t) noexcept {
					return t * t * t;
				}

				/**
				 * @fn OutCubic
				 * @brief Courbe cubique en sortie : arrivée très lente.
				 * @param t L'avancement, de 0 à 1.
				 * @return (t - 1)³ + 1.
				 */
				static float32 OutCubic(float32 t) noexcept {
					const float32 s = t - 1;
					return s * s * s + 1;
				}

				/**
				 * @fn InOutCubic
				 * @brief Courbe cubique en entrée et en sortie.
				 * @param t L'avancement, de 0 à 1.
				 * @return 4 t³ avant la moitié, (t - 1)(2 t - 2)² + 1 après.
				 */
				static float32 InOutCubic(float32 t) noexcept {
					return t < 0.5f ? 4 * t * t * t : (t - 1) * (2 * t - 2) * (2 * t - 2) + 1;
				}

				/**
				 * @fn OutElastic
				 * @brief Courbe élastique en sortie : dépasse la cible puis oscille autour avant de s'y poser.
				 * @param t L'avancement, de 0 à 1.
				 * @return 0 en t <= 0, 1 en t >= 1, une oscillation amortie entre les deux (peut dépasser 1).
				 */
				static float32 OutElastic(float32 t) noexcept {
					if (t <= 0)
						return 0;
					if (t >= 1)
						return 1;
					return ::powf(2, -10 * t) * ::sinf((t * 10 - 0.75f) * 2 * NKUI_PI / 3) + 1;
				}

				/**
				 * @fn OutBounce
				 * @brief Courbe de rebond en sortie : la valeur rebondit sur la cible comme une balle.
				 * @param t L'avancement, de 0 à 1.
				 * @return La progression, entre 0 et 1.
				 */
				static float32 OutBounce(float32 t) noexcept {
					const float32 n = 7.5625f;
					const float32 d = 2.75f;
					if (t < 1 / d)
						return n * t * t;
					if (t < 2 / d) {
						const float32 t2 = t - 1.5f / d;
						return n * t2 * t2 + 0.75f;
					}
					if (t < 2.5f / d) {
						const float32 t2 = t - 2.25f / d;
						return n * t2 * t2 + 0.9375f;
					}
					const float32 t2 = t - 2.625f / d;
					return n * t2 * t2 + 0.984375f;
				}

				/**
				 * @fn OutBack
				 * @brief Courbe de recul en sortie : dépasse légèrement la cible puis revient.
				 * @param t L'avancement, de 0 à 1.
				 * @return La progression ; elle dépasse 1 un moment avant de finir à 1.
				 */
				static float32 OutBack(float32 t) noexcept {
					const float32 c = 1.70158f;
					const float32 c2 = c + 1;
					return 1 + c2 * (t - 1) * (t - 1) * (t - 1) + c * (t - 1) * (t - 1);
				}
		};

		// ============================================================
		// NkUITween : une animation en cours
		// ============================================================

		/**
		 * @struct NkUITween
		 * @brief Une animation d'une valeur (« tween ») : de start à end en duration secondes, selon une courbe, une
		 *        fois, en boucle ou en va-et-vient ; value porte la valeur courante.
		 */
		struct NkUITween {
				NkUIID id = 0;							///< Identifiant de l'animation
				float32 start = 0.f;					///< Valeur initiale
				float32 end = 1.f;						///< Valeur cible
				float32 duration = 0.2f;				///< Durée totale (secondes)
				float32 elapsed = 0.f;					///< Temps écoulé
				NkEase ease = NkEase::NK_Ease_Out_Quad; ///< Fonction d'interpolation
				bool looping = false;					///< Boucle infinie ?
				bool pingPong = false;					///< Va-et-vient ?
				bool active = false;					///< Animation active ?
				float32 value = 0.f;					///< Valeur courante calculée

				// Met à jour l'animation avec le temps delta
				/**
				 * @fn Step
				 * @brief Avance l'animation et recalcule value ; sans effet si elle n'est pas active.
				 * @param dt Durée écoulée depuis l'appel précédent, en secondes.
				 */
				void Step(float32 dt) noexcept {
					if (!active)
						return;
					elapsed += dt;
					float32 t = duration > 0 ? elapsed / duration : 1.f;
					if (t > 1.f) {
						if (looping) {
							elapsed = ::fmodf(elapsed, duration);
							t = elapsed / duration;
						} else if (pingPong && (static_cast<int32>(elapsed / duration) % 2 == 1)) {
							t = 1.f - (t - 1.f);
							elapsed = ::fmodf(elapsed, duration);
						} else {
							t = 1.f;
							active = !looping && !pingPong;
						}
					}
					value = start + (end - start) * NkUIEasing::Apply(ease, t);
				}

				// Indique si l'animation est terminée (non active et non cyclique)
				/**
				 * @fn IsDone
				 * @brief Dit si l'animation est finie.
				 * @return Vrai si elle n'est plus active et n'est ni en boucle ni en va-et-vient.
				 */
				bool IsDone() const noexcept {
					return !active && !looping && !pingPong;
				}
		};

		// ============================================================
		// NkUIAnimator : pool de tweens
		// ============================================================

		/**
		 * @struct NkUIAnimator
		 * @brief Un ensemble d'animations repérées par un identifiant (MAX_TWEENS, 256, au plus), avec des effets prêts
		 *        à l'emploi. L'application en tient un et appelle Update une fois par image.
		 */
		struct NKUI_API NkUIAnimator {
				/** @brief Nombre maximal d'animations (tweens) actives en même temps. */
				static constexpr int32 MAX_TWEENS = 256; // Nombre maximum de tweens simultanés
				NkUITween tweens[MAX_TWEENS] = {}; ///< les interpolations gérées par l'animateur
				int32 numTweens = 0; ///< Nombre de tweens actuellement dans le pool

				/**
				 * @fn Update
				 * @brief Avance toutes les animations actives.
				 * @param dt Durée écoulée depuis l'appel précédent, en secondes.
				 */
				void Update(float32 dt) noexcept {
					for (int32 i = 0; i < numTweens; ++i) {
						if (tweens[i].active)
							tweens[i].Step(dt);
					}
				}

				/**
				 * @fn Play
				 * @brief Démarre ou redémarre une animation et rend sa valeur courante (from).
				 * @param id Identifiant de l'animation (un NkUIID, par exemple celui du widget).
				 * @param from Valeur de départ.
				 * @param to Valeur d'arrivée.
				 * @param duration Durée en secondes.
				 * @param ease La courbe.
				 * @param loop Vrai pour recommencer sans fin.
				 * @param pingPong Vrai pour un aller-retour.
				 * @return from ; si les MAX_TWEENS animations sont prises, to (rien n'est lancé).
				 */
				float32 Play(NkUIID id, float32 from, float32 to, float32 duration,
							 NkEase ease = NkEase::NK_Ease_Out_Quad, bool loop = false,
							 bool pingPong = false) noexcept {
					NkUITween *t = Find(id);
					if (!t) {
						if (numTweens >= MAX_TWEENS)
							return to;
						t = &tweens[numTweens++];
					}
					t->id = id;
					t->start = from;
					t->end = to;
					t->duration = duration;
					t->elapsed = 0;
					t->ease = ease;
					t->active = true;
					t->looping = loop;
					t->pingPong = pingPong;
					t->value = from;
					return from;
				}

				/**
				 * @fn Toward
				 * @brief Repart vers une nouvelle cible depuis la valeur courante.
				 * @param id Identifiant de l'animation.
				 * @param target La nouvelle valeur d'arrivée.
				 * @param duration Durée en secondes.
				 * @param ease La courbe.
				 * @return La valeur de départ : la valeur courante de l'animation, ou target si elle n'existe pas.
				 */
				float32 Toward(NkUIID id, float32 target, float32 duration,
							   NkEase ease = NkEase::NK_Ease_Out_Quad) noexcept {
					NkUITween *t = Find(id);
					const float32 cur = t ? t->value : target;
					return Play(id, cur, target, duration, ease);
				}

				/**
				 * @fn Get
				 * @brief Valeur courante (0 si non trouvé)
				 * @param id Identifiant de l'animation.
				 * @return Sa valeur courante, ou 0 si elle n'existe pas.
				 */
				float32 Get(NkUIID id) const noexcept {
					for (int32 i = 0; i < numTweens; ++i) {
						if (tweens[i].id == id)
							return tweens[i].value;
					}
					return 0.f;
				}

				/**
				 * @fn Get
				 * @brief Valeur courante avec une valeur par défaut
				 * @param id Identifiant de l'animation.
				 * @param def Valeur rendue si l'animation n'existe pas.
				 * @return Sa valeur courante, ou def.
				 */
				float32 Get(NkUIID id, float32 def) const noexcept {
					for (int32 i = 0; i < numTweens; ++i) {
						if (tweens[i].id == id)
							return tweens[i].value;
					}
					return def;
				}

				/**
				 * @fn Stop
				 * @brief Arrête une animation spécifique
				 * @param id Identifiant de l'animation ; sa valeur courante est gardée.
				 */
				void Stop(NkUIID id) noexcept {
					NkUITween *t = Find(id);
					if (t)
						t->active = false;
				}

				/**
				 * @fn StopAll
				 * @brief Arrête toutes les animations
				 */
				void StopAll() noexcept {
					for (int32 i = 0; i < numTweens; ++i)
						tweens[i].active = false;
				}

				/**
				 * @fn IsPlaying
				 * @brief Vérifie si une animation est en cours
				 * @param id Identifiant de l'animation.
				 * @return Vrai si l'animation existe et est active.
				 */
				bool IsPlaying(NkUIID id) const noexcept {
					for (int32 i = 0; i < numTweens; ++i) {
						if (tweens[i].id == id)
							return tweens[i].active;
					}
					return false;
				}

				// ── Effets prêts à l'emploi ───────────────────────────────────────

				/**
				 * @fn Shake
				 * @brief Secousse horizontale (erreur, alerte).
				 * @param id Identifiant de l'effet.
				 * @param intensity Amplitude du tremblement en pixels.
				 * @param duration Durée en secondes ; l'effet se relance dès qu'il est fini.
				 * @return Le décalage à ajouter à la position (x principal, y à 30 %), qui s'amortit jusqu'à zéro.
				 */
				NkVec2 Shake(NkUIID id, float32 intensity = 5.f, float32 duration = 0.4f) noexcept {
					if (!IsPlaying(id))
						Play(id, 0.f, 1.f, duration, NkEase::NK_Ease_Out_Quad);
					const float32 t = Get(id);
					if (t <= 0)
						return {};
					const float32 decay = 1.f - Get(id);
					const float32 freq = 20.f;
					return {intensity * decay * ::sinf(t * freq * NKUI_PI),
							intensity * 0.3f * decay * ::sinf(t * freq * 1.3f * NKUI_PI)};
				}

				/**
				 * @fn Pulse
				 * @brief Pulsation qui attire l'œil : rend un facteur d'échelle qui oscille autour de 1, en boucle.
				 * @param id Identifiant de l'effet.
				 * @param amplitude Écart maximal autour de 1 (0,05 donne de 0,95 à 1,05).
				 * @param period Durée d'une pulsation en secondes ; l'effet boucle.
				 * @return Le facteur d'échelle, 1 + amplitude x sin(2 pi t).
				 */
				float32 Pulse(NkUIID id, float32 amplitude = 0.05f, float32 period = 0.8f) noexcept {
					if (!IsPlaying(id))
						Play(id, 0.f, 1.f, period, NkEase::NK_Ease_Linear, true);
					const float32 t = Get(id);
					return 1.f + amplitude * ::sinf(t * 2 * NKUI_PI);
				}

				/**
				 * @fn FadeIn
				 * @brief Apparition en fondu : rend une opacité qui monte de 0 à 1.
				 * @param id Identifiant de l'effet.
				 * @param duration Durée en secondes ; l'effet se relance dès qu'il est fini (appelé à chaque image, il
				 *                 recommence).
				 * @return L'opacité, de 0 à 1 (courbe NK_Ease_Out_Quad).
				 */
				float32 FadeIn(NkUIID id, float32 duration = 0.2f) noexcept {
					if (!IsPlaying(id))
						Play(id, 0.f, 1.f, duration, NkEase::NK_Ease_Out_Quad);
					return Get(id);
				}

				/**
				 * @fn FadeOut
				 * @brief Disparition en fondu : rend une opacité qui descend de 1 à 0.
				 * @param id Identifiant de l'effet.
				 * @param duration Durée en secondes ; l'effet se relance dès qu'il est fini.
				 * @return L'opacité, de 1 à 0 (courbe NK_Ease_In_Quad) ; 1 si l'effet n'existe pas encore.
				 */
				float32 FadeOut(NkUIID id, float32 duration = 0.2f) noexcept {
					if (!IsPlaying(id))
						Play(id, 1.f, 0.f, duration, NkEase::NK_Ease_In_Quad);
					return Get(id, 1.f);
				}

				/**
				 * @fn SlideInFromTop
				 * @brief Glissement depuis le haut : rend un décalage vertical qui va de -h à 0.
				 * @param id Identifiant de l'effet.
				 * @param h Hauteur de départ au-dessus de la place finale, en pixels.
				 * @param duration Durée en secondes ; l'effet se relance dès qu'il est fini.
				 * @return Le décalage vertical, de -h à 0 (courbe NK_Ease_Out_Back).
				 */
				float32 SlideInFromTop(NkUIID id, float32 h, float32 duration = 0.25f) noexcept {
					if (!IsPlaying(id))
						Play(id, -h, 0.f, duration, NkEase::NK_Ease_Out_Back);
					return Get(id);
				}

				/**
				 * @fn Bounce
				 * @brief Chute avec rebonds à l'arrivée : rend un décalage vertical qui va de -h à 0.
				 * @param id Identifiant de l'effet.
				 * @param h Hauteur de chute en pixels.
				 * @param duration Durée en secondes ; l'effet se relance dès qu'il est fini.
				 * @return Le décalage vertical, de -h à 0 avec rebonds (courbe NK_Ease_Out_Bounce).
				 */
				float32 Bounce(NkUIID id, float32 h = 20.f, float32 duration = 0.4f) noexcept {
					if (!IsPlaying(id))
						Play(id, -h, 0.f, duration, NkEase::NK_Ease_Out_Bounce);
					return Get(id);
				}

			private:
				// Trouve un tween par son ID (retourne nullptr si non trouvé)
				NkUITween *Find(NkUIID id) noexcept {
					for (int32 i = 0; i < numTweens; ++i) {
						if (tweens[i].id == id)
							return &tweens[i];
					}
					return nullptr;
				}
		};

	} // namespace nkui
} // namespace nkentseu

#endif // __NKENTSEU_NKUI_NKUIANIMATION_H__
