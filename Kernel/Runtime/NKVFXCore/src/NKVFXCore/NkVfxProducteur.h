// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkVfxProducteur.h
// =============================================================================
// Description :
//   LE PRODUCTEUR SANS HÔTE (11/12/2026, vfx-7, lot 2 de Tests/agents_14-10/PLAN_vfx.md, sections 1 et 3) : il reçoit
//   la description (.nkvfx), de la mémoire, et avance par PAS FIXE (1/60 s) ; il rend des particules. Ni ECS, ni
//   scène, ni GPU. Il porte ce que la description dit au-delà du lot 1 :
//   - les COURBES sur la vie (taille, vitesse, rotation, dégradé : NkVfxCourbe.h) ;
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
//   - PLAFONNÉ ET COMPTÉ : plafond de l'émetteur (maxParticules), plafond du système (min(plafond, capacité de la
//     mémoire)), file des sous-naissances d'un pas (NK_VFX_EVENEMENTS_MAX) : chaque refus a son compteur.
//   - SANS ALLOCATION : la mémoire des particules est fournie par l'appelant.
//   - Repère : celui de NkVfxApercu.h (y vers le haut ; `gravite` > 0 tire vers le BAS, -y ; `frein` en 1/s).
//
// Banc : tests/test_producteur.cpp (NKVFXCore_Tests, critères P1 à P6).
// =============================================================================

#pragma once

#ifndef __NKENTSEU_NKVFXCORE_NKVFXPRODUCTEUR_H__
#define __NKENTSEU_NKVFXCORE_NKVFXPRODUCTEUR_H__

#include "NKCore/NkTypes.h"
#include "NKVFXCore/NkVfxFormat.h"

namespace nkentseu {
	namespace vfx {

		/// Le pas fixe (s).
		constexpr float32 NK_VFX_PAS = 1.f / 60.f;
		/// Les sous-naissances en attente dans un pas (au-delà : perdues, comptées).
		constexpr uint32 NK_VFX_EVENEMENTS_MAX = 512u;
		/// Les pas faits au plus par Avancer (au-delà, le retard est jeté et compté, comme celui de la physique).
		constexpr uint32 NK_VFX_PAS_PAR_APPEL_MAX = 8u;

		struct NkVfxParticule {
				float32 x = 0.f; ///< position, repère de l'effet (y vers le haut)
				float32 y = 0.f;
				float32 vx = 0.f; ///< vitesse propre (la courbe de vitesse la multiplie au déplacement)
				float32 vy = 0.f;
				float32 age = 0.f; ///< s
				float32 vie = 1.f; ///< s
				float32 taille = 0.f; ///< diamètre à son âge, courbe de taille comprise
				float32 angle = 0.f;  ///< radians (courbe de rotation ; 0 sans)
				uint32 couleur = 0u;  ///< RGBA à son âge
				uint32 image = 0u;	  ///< sa case de planche (0 sans module d'images)
				uint32 tirage = 0u;	  ///< son tirage entier (le hasard de la planche)
				uint32 indice = 0u;	  ///< son indice de naissance
				uint8 emetteur = 0u;
				uint8 generation = 0u; ///< 0 : née du débit ou de la rafale ; n : d'un sous-émetteur, au rang n
		};

		struct NkVfxBilanProducteur {
				uint32 pas = 0u;
				uint32 naissances = 0u;		  ///< toutes, enfants compris
				uint32 sousNees = 0u;		  ///< nées d'un sous-émetteur
				uint32 morts = 0u;
				uint32 refuseesEmetteur = 0u; ///< refusées par maxParticules de leur émetteur
				uint32 refuseesPlafond = 0u;  ///< refusées par le plafond du système (ou la mémoire)
				uint32 evenementsPerdus = 0u; ///< sous-naissances au-delà de NK_VFX_EVENEMENTS_MAX
				uint32 pasJetes = 0u;		  ///< retard jeté par Avancer
		};

		class NkVfxProducteur {
			public:
				/// Repart de zéro sur `s` (gardé par adresse : il doit vivre tant que le producteur avance) et la mémoire
				/// `reservoir` de `capacite` particules.
				void Commencer(const NkVfxSysteme &s, NkVfxParticule *reservoir, uint32 capacite) noexcept;

				/// Un pas fixe.
				void Pas() noexcept;

				/// Avance de `dt` secondes par pas fixes (le reste attend l'appel suivant). Rend les pas faits.
				uint32 Avancer(float32 dt) noexcept;

				uint32 Nb() const noexcept {
					return mNb;
				}
				const NkVfxParticule *Particules() const noexcept {
					return mReservoir;
				}
				const NkVfxBilanProducteur &Bilan() const noexcept {
					return mBilan;
				}

			private:
				struct EtatEmetteur {
						float32 age = 0.f;
						float32 accumulateur = 0.f;
						uint32 naissances = 0u;
						uint32 vivantes = 0u;
						uint32 cle = 0u;
						bool rafaleFaite = false;
				};
				struct Evenement {
						float32 x = 0.f;
						float32 y = 0.f;
						float32 vx = 0.f;
						float32 vy = 0.f;
						uint32 cle = 0u; ///< le hachage du parent et de l'événement
						uint32 indice = 0u;
						uint8 cible = 0u;
						uint8 generation = 0u;
						bool mort = false;
						uint8 parent = 0u;
				};

				bool Naitre(uint32 e, uint32 cle, uint32 indice, float32 x0, float32 y0, float32 hvx, float32 hvy,
							uint8 generation) noexcept;
				void Annoncer(uint32 e, const NkVfxParticule &p, bool mort) noexcept;
				void Habiller(NkVfxParticule &p) const noexcept;

				const NkVfxSysteme *mSysteme = nullptr;
				NkVfxParticule *mReservoir = nullptr;
				uint32 mCapacite = 0u;
				uint32 mPlafond = 0u;
				uint32 mNb = 0u;
				float64 mReste = 0.0;
				EtatEmetteur mEtats[NK_VFX_EMETTEURS_MAX];
				int32 mCibleNaissance[NK_VFX_EMETTEURS_MAX] = {};
				int32 mCibleMort[NK_VFX_EMETTEURS_MAX] = {};
				Evenement mEvenements[NK_VFX_EVENEMENTS_MAX];
				uint32 mNbEvenements = 0u;
				NkVfxBilanProducteur mBilan;
		};

	} // namespace vfx
} // namespace nkentseu

#endif // __NKENTSEU_NKVFXCORE_NKVFXPRODUCTEUR_H__
