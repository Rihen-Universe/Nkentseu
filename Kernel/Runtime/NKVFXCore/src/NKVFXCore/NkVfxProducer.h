// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// NkVfxProducer.h : le producteur de particules sans hôte ; il lit un effet .nkvfx et avance par pas fixe.

/**
 * @file NkVfxProducer.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le producteur sans hôte : une description .nkvfx, une mémoire fournie, des pas fixes de 1/60 s, des
 * particules.
 * @defgroup VfxProducer Producteur de particules
 * @ingroup NKVFXCore
 *
 * Ni ECS, ni scène, ni GPU. Il porte les courbes sur la vie (NkVfxCurve.h), les images animées (NkVfxFlipbook.h) et
 * les sous-émetteurs. Déterministe au bit : même description, mêmes octets, quel que soit le découpage du temps.
 * Plafonné et compté : chaque naissance refusée a son compteur. Sans allocation. Repère : celui de NkVfxPreview.h.
 *
 * @note Le détail (le tirage par indice de naissance, les chaînes de sous-émetteurs, les plafonds) :
 *       Docs/reference/fr/NKVFXCore/NkVfxProducer.md. Banc : tests/test_producer.cpp (critères P1 à P6).
 */

#pragma once

#ifndef __NKENTSEU_NKVFXCORE_NKVFXPRODUCER_H__
#define __NKENTSEU_NKVFXCORE_NKVFXPRODUCER_H__

#include "NKCore/NkTypes.h"
#include "NKVFXCore/NkVfxFormat.h"

namespace nkentseu {
	namespace vfx {

		// ---------------------------------------------------------------------
		// Les constantes du pas
		// ---------------------------------------------------------------------

		/**
		 * @brief Le pas fixe, en secondes.
		 * @ingroup VfxProducer
		 */
		constexpr float32 NK_VFX_STEP = 1.f / 60.f;

		/**
		 * @brief Le plus de sous-naissances en attente dans un pas.
		 * @note Au-delà, elles sont perdues et comptées dans NkVfxProducerStats::lostEvents.
		 * @ingroup VfxProducer
		 */
		constexpr uint32 NK_VFX_EVENTS_MAX = 512u;

		/**
		 * @brief Le plus de pas faits par un appel à NkVfxProducer::Advance.
		 * @note Au-delà, le retard est jeté et compté dans NkVfxProducerStats::droppedSteps, comme celui de la
		 * physique.
		 * @ingroup VfxProducer
		 */
		constexpr uint32 NK_VFX_STEPS_PER_CALL_MAX = 8u;

		// ---------------------------------------------------------------------
		// Les particules et le bilan
		// ---------------------------------------------------------------------

		/**
		 * @struct NkVfxParticle
		 * @brief Une particule vivante, dans le repère de l'effet (y vers le haut).
		 * @ingroup VfxProducer
		 */
		struct NkVfxParticle {
				float32 x = 0.f;	   ///< la position horizontale
				float32 y = 0.f;	   ///< la position verticale (vers le haut)
				float32 vx = 0.f;	   ///< la vitesse propre en x (la courbe de vitesse la multiplie au déplacement)
				float32 vy = 0.f;	   ///< la vitesse propre en y
				float32 age = 0.f;	   ///< l'âge, en secondes
				float32 life = 1.f;	   ///< la durée de vie, en secondes
				float32 size = 0.f;	   ///< diamètre à son âge, courbe de taille comprise
				float32 angle = 0.f;   ///< radians (courbe de rotation ; 0 sans)
				uint32 color = 0u;	   ///< RGBA à son âge
				uint32 frame = 0u;	   ///< sa case de planche (0 sans module d'images)
				uint32 draw = 0u;	   ///< son tirage entier (le hasard de la planche)
				uint32 index = 0u;	   ///< son indice de naissance
				uint8 emitter = 0u;	   ///< l'indice de son émetteur
				uint8 generation = 0u; ///< 0 : née du débit ou de la rafale ; n : d'un sous-émetteur, au rang n
		};

		/**
		 * @struct NkVfxProducerStats
		 * @brief Le bilan d'un producteur depuis NkVfxProducer::Start : ce qui est né, mort, refusé ou perdu.
		 * @ingroup VfxProducer
		 */
		struct NkVfxProducerStats {
				uint32 steps = 0u;			   ///< les pas faits
				uint32 births = 0u;			   ///< toutes, enfants compris
				uint32 subBirths = 0u;		   ///< nées d'un sous-émetteur
				uint32 deaths = 0u;			   ///< les particules mortes
				uint32 rejectedByEmitter = 0u; ///< refusées par maxParticles de leur émetteur
				uint32 rejectedByCap = 0u;	   ///< refusées par le plafond du système (ou la mémoire)
				uint32 lostEvents = 0u;		   ///< sous-naissances au-delà de NK_VFX_EVENTS_MAX
				uint32 droppedSteps = 0u;	   ///< les pas jetés par Advance
		};

		// ---------------------------------------------------------------------
		// Le producteur
		// ---------------------------------------------------------------------

		/**
		 * @class NkVfxProducer
		 * @brief Fait naître, vivre et mourir les particules d'un effet, par pas fixe, dans une mémoire fournie.
		 * @note Exemple compilé : Docs/exemples/Runtime/NKVFXCore/producteur_etincelles.cpp.
		 * @ingroup VfxProducer
		 */
		class NkVfxProducer {
			public:
				/**
				 * @fn Start
				 * @brief Repart de zéro sur un effet et une mémoire de particules.
				 * @param s L'effet, gardé par adresse : il doit vivre tant que le producteur avance.
				 * @param pool La mémoire des particules, fournie par l'appelant.
				 * @param capacity Le nombre de particules que `pool` peut tenir (compté 0 si `pool` est nul).
				 * @note Le plafond du système devient min(s.cap, capacity).
				 */
				void Start(const NkVfxSystem &s, NkVfxParticle *pool, uint32 capacity) noexcept;

				/**
				 * @fn Step
				 * @brief Fait un pas fixe de NK_VFX_STEP : naissances, mouvement, morts et sous-naissances.
				 */
				void Step() noexcept;

				/**
				 * @fn Advance
				 * @brief Avance de `dt` secondes par pas fixes ; le reste attend l'appel suivant.
				 * @param dt Le temps écoulé, en secondes (rien n'est fait s'il n'est pas positif).
				 * @return Le nombre de pas faits, NK_VFX_STEPS_PER_CALL_MAX au plus.
				 */
				uint32 Advance(float32 dt) noexcept;

				/**
				 * @fn Count
				 * @brief Le nombre de particules vivantes.
				 * @return Le nombre de particules au début de Particles().
				 */
				uint32 Count() const noexcept {
					return mCount;
				}

				/**
				 * @fn Particles
				 * @brief Les particules vivantes, au nombre de Count().
				 * @return La mémoire donnée à Start (nulle avant Start).
				 */
				const NkVfxParticle *Particles() const noexcept {
					return mPool;
				}

				/**
				 * @fn Stats
				 * @brief Le bilan depuis Start.
				 * @return Les compteurs de naissances, morts, refus et pertes.
				 */
				const NkVfxProducerStats &Stats() const noexcept {
					return mStats;
				}

			private:
				// L'état de chaque émetteur : son âge, son reste de débit, ses naissances et ses vivantes.
				struct EmitterState {
						float32 age = 0.f;
						float32 accumulator = 0.f;
						uint32 births = 0u;
						uint32 alive = 0u;
						uint32 key = 0u;
						bool burstDone = false;
				};

				// Une sous-naissance en attente : où et avec quelle vitesse naissent les enfants d'une particule.
				struct Event {
						float32 x = 0.f;
						float32 y = 0.f;
						float32 vx = 0.f;
						float32 vy = 0.f;
						uint32 key = 0u; ///< le hachage du parent et de l'événement
						uint32 index = 0u;
						uint8 target = 0u;
						uint8 generation = 0u;
						bool onDeath = false;
						uint8 parent = 0u;
				};

				// Les trois gestes d'un pas : faire naître, annoncer une sous-naissance, mettre à jour l'apparence.
				bool Spawn(uint32 e, uint32 key, uint32 index, float32 x0, float32 y0, float32 hvx, float32 hvy,
						   uint8 generation) noexcept;
				void QueueEvent(uint32 e, const NkVfxParticle &p, bool onDeath) noexcept;
				void UpdateAppearance(NkVfxParticle &p) const noexcept;

				// L'effet, la mémoire et ses plafonds.
				const NkVfxSystem *mSystem = nullptr;
				NkVfxParticle *mPool = nullptr;
				uint32 mCapacity = 0u;
				uint32 mCap = 0u;
				uint32 mCount = 0u;
				float64 mRemainder = 0.0;

				// L'état des émetteurs, leurs cibles de sous-émetteurs (-1 : aucune) et la file des sous-naissances.
				EmitterState mStates[NK_VFX_EMITTERS_MAX];
				int32 mBirthTarget[NK_VFX_EMITTERS_MAX] = {};
				int32 mDeathTarget[NK_VFX_EMITTERS_MAX] = {};
				Event mEvents[NK_VFX_EVENTS_MAX];
				uint32 mEventCount = 0u;
				NkVfxProducerStats mStats;
		};

	} // namespace vfx
} // namespace nkentseu

#endif // __NKENTSEU_NKVFXCORE_NKVFXPRODUCER_H__
