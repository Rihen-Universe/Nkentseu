// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkVfxProducer.h
// =============================================================================
// Description :
//   LE PRODUCTEUR SANS HÔTE (11/12/2026, vfx-7, lot 2 de Tests/agents_14-10/PLAN_vfx.md, sections 1 et 3) : il reçoit
//   la description (.nkvfx), de la mémoire, et avance par PAS FIXE (1/60 s) ; il rend des particules. Ni ECS, ni
//   scène, ni GPU. Il porte ce que la description dit au-delà du lot 1 :
//   - les COURBES sur la vie (taille, vitesse, rotation, dégradé : NkVfxCurve.h) ;
//   - les IMAGES ANIMÉES (la case de planche de chaque particule : NkVfxPlanche.h) ;
//   - les SOUS-ÉMETTEURS : à la naissance ou à la mort d'une particule d'un émetteur, `nombre` particules de
//     l'émetteur cible naissent LÀ (à la position du parent ; à sa mort, sa dernière position), avec `heritage` fois
//     sa vitesse en plus de la leur, si le tirage de `chance` le veut. Les chaînes (une étincelle qui meurt en éclats
//     qui meurent en fumée) se déroulent dans le même pas ; les cycles sont refusés par le format.
//
// Caractéristiques :
//   - DÉTERMINISTE AU BIT : même description, mêmes octets ; un découpage du temps différent (Avancer par 1, 2 ou 3
//     pas) rend les mêmes octets au même nombre de pas.
//   - TIRAGE PAR INDICE DE NAISSANCE : chaque particule tire tout (vie, zone, angle, vitesse, image) d'un hachage de
//     (graine du système, graine de l'émetteur, son indice de naissance) ; un plafond qui mord COMPTE la naissance
//     refusée et ne décale pas les particules suivantes. Un enfant tire de l'indice de son parent : les enfants d'un
//     parent ne dépendent pas des autres événements.
//   - PLAFONNÉ ET COMPTÉ : plafond de l'émetteur (maxParticles), plafond du système (min(plafond, capacité de la
//     mémoire)), file des sous-naissances d'un pas (NK_VFX_EVENTS_MAX) : chaque refus a son compteur.
//   - SANS ALLOCATION : la mémoire des particules est fournie par l'appelant.
//   - Repère : celui de NkVfxApercu.h (y vers le haut ; `gravite` > 0 tire vers le BAS, -y ; `frein` en 1/s).
//
// Banc : tests/test_producteur.cpp (NKVFXCore_Tests, critères P1 à P6).
// =============================================================================

#pragma once

#ifndef __NKENTSEU_NKVFXCORE_NKVFXPRODUCER_H__
#define __NKENTSEU_NKVFXCORE_NKVFXPRODUCER_H__

#include "NKCore/NkTypes.h"
#include "NKVFXCore/NkVfxFormat.h"

namespace nkentseu {
	namespace vfx {

		/// Le pas fixe (s).
		constexpr float32 NK_VFX_STEP = 1.f / 60.f;
		/// Les sous-naissances en attente dans un pas (au-delà : perdues, comptées).
		constexpr uint32 NK_VFX_EVENTS_MAX = 512u;
		/// Les pas faits au plus par Avancer (au-delà, le retard est jeté et compté, comme celui de la physique).
		constexpr uint32 NK_VFX_STEPS_PER_CALL_MAX = 8u;

		struct NkVfxParticle {
				float32 x = 0.f; ///< position, repère de l'effet (y vers le haut)
				float32 y = 0.f;
				float32 vx = 0.f; ///< vitesse propre (la courbe de vitesse la multiplie au déplacement)
				float32 vy = 0.f;
				float32 age = 0.f; ///< s
				float32 life = 1.f; ///< s
				float32 size = 0.f; ///< diamètre à son âge, courbe de taille comprise
				float32 angle = 0.f;  ///< radians (courbe de rotation ; 0 sans)
				uint32 color = 0u;  ///< RGBA à son âge
				uint32 frame = 0u;	  ///< sa case de planche (0 sans module d'images)
				uint32 draw = 0u;	  ///< son tirage entier (le hasard de la planche)
				uint32 index = 0u;	  ///< son indice de naissance
				uint8 emitter = 0u;
				uint8 generation = 0u; ///< 0 : née du débit ou de la rafale ; n : d'un sous-émetteur, au rang n
		};

		struct NkVfxProducerStats {
				uint32 steps = 0u;
				uint32 births = 0u;		  ///< toutes, enfants compris
				uint32 subBirths = 0u;		  ///< nées d'un sous-émetteur
				uint32 deaths = 0u;
				uint32 rejectedByEmitter = 0u; ///< refusées par maxParticles de leur émetteur
				uint32 rejectedByCap = 0u;  ///< refusées par le plafond du système (ou la mémoire)
				uint32 lostEvents = 0u; ///< sous-naissances au-delà de NK_VFX_EVENTS_MAX
				uint32 droppedSteps = 0u;		  ///< retard jeté par Avancer
		};

		class NkVfxProducer {
			public:
				/// Repart de zéro sur `s` (gardé par adresse : il doit vivre tant que le producteur avance) et la mémoire
				/// `reservoir` de `capacite` particules.
				void Start(const NkVfxSystem &s, NkVfxParticle *pool, uint32 capacity) noexcept;

				/// Un pas fixe.
				void Step() noexcept;

				/// Avance de `dt` secondes par pas fixes (le reste attend l'appel suivant). Rend les pas faits.
				uint32 Advance(float32 dt) noexcept;

				uint32 Count() const noexcept {
					return mCount;
				}
				const NkVfxParticle *Particles() const noexcept {
					return mPool;
				}
				const NkVfxProducerStats &Stats() const noexcept {
					return mStats;
				}

			private:
				struct EmitterState {
						float32 age = 0.f;
						float32 accumulator = 0.f;
						uint32 births = 0u;
						uint32 alive = 0u;
						uint32 key = 0u;
						bool burstDone = false;
				};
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

				bool Spawn(uint32 e, uint32 key, uint32 index, float32 x0, float32 y0, float32 hvx, float32 hvy,
							uint8 generation) noexcept;
				void QueueEvent(uint32 e, const NkVfxParticle &p, bool onDeath) noexcept;
				void UpdateAppearance(NkVfxParticle &p) const noexcept;

				const NkVfxSystem *mSystem = nullptr;
				NkVfxParticle *mPool = nullptr;
				uint32 mCapacity = 0u;
				uint32 mCap = 0u;
				uint32 mCount = 0u;
				float64 mRemainder = 0.0;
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
