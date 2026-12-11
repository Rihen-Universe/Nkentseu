// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkVfxFormat.h
// =============================================================================
// Description :
//   LE FORMAT .nkvfx, VERSION 1 (11/12/2026, vfx-5, lot 2 de Tests/agents_14-10/PLAN_vfx.md, section 3). UNE
//   description d'effet, partagée par tous les hôtes (Unkeny, Noge, NkAnimaEditor, NKScena, NKCraft) : un SYSTÈME
//   (graine, plafond, espace, dimension) qui contient des ÉMETTEURS ; chaque émetteur porte l'apparition, la vie, le
//   mouvement, la taille, la couleur, la forme, et trois modules FACULTATIFS (traînée, lumière émise, distorsion), les
//   champs du lot 1 (Effets/NkUnkenyVfxComposants2D.h, Scene/NkUnkenyComposants.h::NkEmetteur2D) sous leur forme
//   commune. Courbes, images animées, sous-émetteurs et collisions viendront en version 2 du texte.
//
//   Le texte, une ligne par module, des paires clé=valeur ; « # » commente jusqu'à la fin de la ligne :
//       nkvfx 1
//       systeme graine=1 plafond=1024 espace=monde dimension=2d
//       emetteur nom=braises
//       apparition debit=20 duree=1 rafale=0 boucle=oui zone=point rayon=0 largeur=0
//       vie min=0.6 max=1
//       ...
//       lumiere intensite=0.06 portee=1.4 ...      (présente : le module est actif)
//       fin
//
// Caractéristiques :
//   - À L'OCTET : l'écriture est CANONIQUE (ordre fixe, tous les champs des modules présents), donc
//     écrire(lire(écrire(s))) rend les mêmes octets que écrire(s). Et AU BIT : lire(écrire(s)) rend les mêmes valeurs,
//     flottants compris. Un flottant s'écrit en décimal le plus court (6 à 9 chiffres) que la lecture rend au bit
//     (vérifié à l'écriture : 9 chiffres suffisent toujours, voir NkVfxFormat.cpp) ; à défaut, ses bits (« b3E99999A »).
//   - STRICTE : une clé inconnue, un nombre mal formé, une valeur hors domaine, un module hors d'un émetteur, une
//     version autre que 1 : la lecture échoue, dit la ligne et la raison, et rend un système par défaut (rien de
//     partiel). Une erreur de frappe ne devient jamais un réglage silencieusement ignoré.
//   - SANS HÔTE ni allocation : le texte entre et sort par un tampon fourni par l'appelant (le fichier, c'est l'hôte).
//     NKCore seulement (NkSnprintf, exact et sans libc, pour les décimaux).
//
// Banc : tests/test_format.cpp (NKVFXCore_Tests, critères F1 à F6).
// =============================================================================

#pragma once

#ifndef __NKENTSEU_NKVFXCORE_NKVFXFORMAT_H__
#define __NKENTSEU_NKVFXCORE_NKVFXFORMAT_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace vfx {

		constexpr uint32 NK_VFX_FORMAT_VERSION = 1u;
		/// Les émetteurs d'un système (un feu : flammes, braises, fumée, étincelles, lueur... ; huit suffisent au lot 2).
		constexpr uint32 NK_VFX_EMETTEURS_MAX = 8u;
		/// Le nom d'un émetteur, zéro final compris (octets ; l'UTF-8 passe, ni espace, ni « = », ni « # »).
		constexpr uint32 NK_VFX_NOM_MAX = 32u;

		enum class NkVfxEspace : uint8 { NK_MONDE = 0, NK_LOCAL = 1 };
		enum class NkVfxDimension : uint8 { NK_2D = 0, NK_25D = 1, NK_3D = 2 };
		/// La zone d'apparition (le maillage, en 3D, viendra avec la version 2).
		enum class NkVfxZone : uint8 { NK_POINT = 0, NK_DISQUE = 1, NK_LIGNE = 2, NK_BOITE = 3 };
		enum class NkVfxForme : uint8 { NK_DOUCE = 0, NK_TRAIT = 1, NK_PLEINE = 2, NK_RUBAN = 3 };

		/// La traînée par particule (NkTraineeParticules2D du lot 1).
		struct NkVfxModuleTrainee {
				bool present = false;
				uint32 points = 6u;			///< 2 à 16 points gardés
				float32 intervalle = 0.03f; ///< s entre deux points
				float32 largeur = 0.8f;		///< en diamètres de la particule, au pied
				float32 opacite = 0.8f;		///< [0, 1] au pied
		};

		/// La lumière émise par les particules (NkLumiereParticules2D du lot 1).
		struct NkVfxModuleLumiere {
				bool present = false;
				float32 intensite = 0.06f;
				float32 portee = 1.4f;
				float32 attenuation = 2.f;
				float32 cellule = 0.6f;
				uint32 groupesMax = 6u;
				uint32 couleur = 0u; ///< RGBA ; 0 : la couleur de chaque particule
				float32 chaleur = 0.5f;
				float32 halo = 0.f;
		};

		/// La distorsion de chaleur attachée à l'émetteur (NkDistorsion2D du lot 1).
		struct NkVfxModuleDistorsion {
				bool present = false;
				float32 force = 0.04f;
				float32 longueur = 0.3f;
				float32 vitesse = 0.9f;
				float32 bord = 0.6f;
				float32 pas = 0.06f;
				uint32 graine = 1u;
				bool suitEmetteur = true;
		};

		struct NkVfxEmetteur {
				char nom[NK_VFX_NOM_MAX] = {};
				// apparition
				float32 debit = 20.f;
				float32 duree = 1.f;
				uint32 rafale = 0u;
				bool boucle = true;
				NkVfxZone zone = NkVfxZone::NK_POINT;
				float32 rayonZone = 0.f;
				float32 largeurZone = 0.f;
				// vie
				float32 vieMin = 0.6f;
				float32 vieMax = 1.f;
				// mouvement
				float32 vitesseMin = 0.5f;
				float32 vitesseMax = 1.5f;
				float32 direction = 1.5707963f;
				float32 dispersion = 0.3f;
				float32 gravite = 0.f;
				float32 frein = 0.f;
				// taille et couleur sur la vie
				float32 tailleDebut = 0.2f;
				float32 tailleFin = 0.05f;
				uint32 couleurDebut = 0xFFFFFFFFu;
				uint32 couleurMilieu = 0xFFFFFF80u;
				uint32 couleurFin = 0xFFFFFF00u;
				// forme
				NkVfxForme forme = NkVfxForme::NK_DOUCE;
				bool additif = false;
				// tirage et plafond de CET émetteur
				uint32 graine = 1u;
				uint32 maxParticules = 256u;
				// modules facultatifs
				NkVfxModuleTrainee trainee;
				NkVfxModuleLumiere lumiere;
				NkVfxModuleDistorsion distorsion;
		};

		struct NkVfxSysteme {
				uint32 graine = 1u;
				uint32 plafond = 1024u; ///< particules vivantes, tous émetteurs confondus
				NkVfxEspace espace = NkVfxEspace::NK_MONDE;
				NkVfxDimension dimension = NkVfxDimension::NK_2D;
				uint32 nbEmetteurs = 0u;
				NkVfxEmetteur emetteurs[NK_VFX_EMETTEURS_MAX];
		};

		/// Pourquoi une lecture a échoué : la ligne (1 = la première) et une raison en clair (chaîne statique).
		struct NkVfxErreurFormat {
				uint32 ligne = 0u;
				const char *raison = nullptr;
		};

		/// Écrit `s` en texte canonique dans `tampon` (zéro final compris dans `capacite`). Rend le nombre d'octets
		/// écrits, zéro final NON compté ; 0 si le texte ne tient pas, si un nom est vide ou contient un caractère
		/// interdit, ou si nbEmetteurs dépasse NK_VFX_EMETTEURS_MAX (le tampon reçoit alors une chaîne vide, jamais
		/// un texte tronqué ; aucun octet au-delà de `capacite`).
		uint32 NkVfxEcrireTexte(const NkVfxSysteme &s, char *tampon, uint32 capacite) noexcept;

		/// Lit `taille` octets de `texte` (le zéro final n'est pas exigé). Vrai si tout le texte est compris ; faux
		/// sinon, avec `sortie` remis au système par défaut et `erreur` rempli (s'il est fourni).
		bool NkVfxLireTexte(const char *texte, uint32 taille, NkVfxSysteme &sortie,
							NkVfxErreurFormat *erreur = nullptr) noexcept;

	} // namespace vfx
} // namespace nkentseu

#endif // __NKENTSEU_NKVFXCORE_NKVFXFORMAT_H__
