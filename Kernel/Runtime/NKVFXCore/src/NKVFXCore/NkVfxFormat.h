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
//   VERSION 2 (11/12/2026, vfx-7) : la table des champs s'allonge ; l'écriture rend « nkvfx 2 » ; la lecture prend
//   la version 1 ET la version 2. Chaque section et chaque clé porte la version qui l'a introduite : une section ou
//   une clé de la version 2 dans un texte « nkvfx 1 » est REFUSÉE (un texte v1 ne peut rien dire de plus qu'un v1).
//   Ajouts de la v2 (modules facultatifs : une ligne si présents) :
//     - les COURBES sur la vie (NkVfxCurve.h) : speedCurve (multiplie la vitesse), rotationCurve (l'angle de la
//       particule, en radians), sizeCurve (multiplie la taille début-fin), degrade (la couleur RGBA, remplace
//       début-milieu-fin) :  « sizeCurve mode=lisse cles=0:1,0.4:1.8,1:0 », « degrade mode=lineaire
//       cles=0:FFF0A0FF,1:6E140000 » (instant:valeur, séparés par des virgules, instants croissants dans [0, 1]) ;
//     - les IMAGES ANIMÉES (NkVfxFlipbook.h) : « images colonnes=4 lignes=4 nombre=0 cadence=0 hasard=non boucle=oui » ;
//     - les SOUS-ÉMETTEURS (joués par NkVfxProducer.h) : « subOnDeath cible=eclats nombre=8 chance=1 heritage=0.3 »,
//       « subOnBirth ... » ; la cible est le NOM d'un autre émetteur du même système ; une cible inconnue, soi-même
//       ou un CYCLE (a -> b -> a) sont refusés à la lecture et à l'écriture (une chaîne se termine toujours). Au
//       contact : avec les collisions (pas encore dans le format) ;
//     - ce que les presets d'Unkeny règlent (NkEmetteur2D <-> NkVfxEmitter sans perte) : les clés « offsetX »,
//       « offsetY » (apparition) et « gravityX » (mouvement, > 0 vers +x ; `gravite` reste > 0 vers le BAS, -y,
//       convention de NkVfxPreview.h), et deux modules : « vent prise=1 souffle=0 » (absent : le vent est ignoré),
//       « eclairage couleur= intensite= portee= scintillement= ombres= » (la lumière liée à l'émetteur). Un texte v1
//       relu se réécrit avec ces clés à 0 (aucune ligne de module en plus).
//
//   Le texte, une ligne par module, des paires clé=valeur ; « # » commente jusqu'à la fin de la ligne :
//       nkvfx 2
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
//     écrire(lire(écrire(s))) rend les mêmes octets que écrire(s) (un texte v1 relu se réécrit en v2). Et AU BIT : lire(écrire(s)) rend les mêmes valeurs,
//     flottants compris. Un flottant s'écrit en décimal le plus court (6 à 9 chiffres) que la lecture rend au bit
//     (vérifié à l'écriture : 9 chiffres suffisent toujours, voir NkVfxFormat.cpp) ; à défaut, ses bits (« b3E99999A »).
//   - STRICTE : une clé inconnue, un nombre mal formé, une valeur hors domaine, un module hors d'un émetteur, une
//     version autre que 1 ou 2, une courbe sans clé ou aux instants désordonnés : la lecture échoue, dit la ligne et la raison, et rend un système par défaut (rien de
//     partiel). Une erreur de frappe ne devient jamais un réglage silencieusement ignoré.
//   - SANS HÔTE ni allocation : le texte entre et sort par un tampon fourni par l'appelant (le fichier, c'est l'hôte).
//     NKCore seulement (NkSnprintf, exact et sans libc, pour les décimaux).
//
// Banc : tests/test_format.cpp (NKVFXCore_Tests, critères F1 à F7 ; F7 : la lecture des textes v1).
// =============================================================================

#pragma once

#ifndef __NKENTSEU_NKVFXCORE_NKVFXFORMAT_H__
#define __NKENTSEU_NKVFXCORE_NKVFXFORMAT_H__

#include "NKCore/NkTypes.h"
#include "NKVFXCore/NkVfxCurve.h"
#include "NKVFXCore/NkVfxFlipbook.h"

namespace nkentseu {
	namespace vfx {

		/// La version ÉCRITE (11/12/2026, vfx-7 : 2 ; la lecture prend aussi la 1).
		constexpr uint32 NK_VFX_FORMAT_VERSION = 2u;
		/// Les émetteurs d'un système (un feu : flammes, braises, fumée, étincelles, lueur... ; huit suffisent au lot 2).
		constexpr uint32 NK_VFX_EMITTERS_MAX = 8u;
		/// Le nom d'un émetteur, zéro final compris (octets ; l'UTF-8 passe, ni espace, ni « = », ni « # »).
		constexpr uint32 NK_VFX_NAME_MAX = 32u;

		enum class NkVfxSpace : uint8 { NK_VfxSpace_World = 0, NK_VfxSpace_Local = 1 };
		enum class NkVfxDimension : uint8 { NK_2D = 0, NK_25D = 1, NK_3D = 2 };
		/// La zone d'apparition (le maillage, en 3D, viendra avec la version 2).
		enum class NkVfxZone : uint8 { NK_VfxZone_Point = 0, NK_VfxZone_Disc = 1, NK_VfxZone_Line = 2, NK_VfxZone_Box = 3 };
		enum class NkVfxShape : uint8 { NK_VfxShape_Soft = 0, NK_VfxShape_Streak = 1, NK_VfxShape_Solid = 2, NK_VfxShape_Ribbon = 3 };

		/// La traînée par particule (NkTraineeParticules2D du lot 1).
		struct NkVfxModuleTrail {
				bool present = false;
				uint32 points = 6u;			///< 2 à 16 points gardés
				float32 interval = 0.03f; ///< s entre deux points
				float32 width = 0.8f;		///< en diamètres de la particule, au pied
				float32 opacity = 0.8f;		///< [0, 1] au pied
		};

		/// La lumière émise par les particules (NkLumiereParticules2D du lot 1).
		struct NkVfxModuleLight {
				bool present = false;
				float32 intensity = 0.06f;
				float32 range = 1.4f;
				float32 attenuation = 2.f;
				float32 cell = 0.6f;
				uint32 maxGroups = 6u;
				uint32 color = 0u; ///< RGBA ; 0 : la couleur de chaque particule
				float32 heat = 0.5f;
				float32 halo = 0.f;
		};

		/// La distorsion de chaleur attachée à l'émetteur (NkDistorsion2D du lot 1).
		struct NkVfxModuleDistortion {
				bool present = false;
				float32 strength = 0.04f;
				float32 length = 0.3f;
				float32 speed = 0.9f;
				float32 edge = 0.6f;
				float32 step = 0.06f;
				uint32 seed = 1u;
				bool followsEmitter = true;
		};

		/// (vfx-7, v2) Les particules lâchées au plus par UN événement d'un sous-émetteur.
		constexpr uint32 NK_VFX_SUB_COUNT_MAX = 64u;

		/// (vfx-7, v2) UN SOUS-ÉMETTEUR : à chaque événement (naissance, ou mort, d'une particule de l'émetteur qui le
		/// porte), `nombre` particules de l'émetteur `cible` naissent là où il a lieu, si le tirage de `chance` le veut.
		struct NkVfxModuleSubEmitter {
				bool present = false;
				char target[NK_VFX_NAME_MAX] = {}; ///< le nom d'un AUTRE émetteur du même système
				uint32 count = 1u;				 ///< 1 à NK_VFX_SUB_COUNT_MAX particules par événement
				float32 chance = 1.f;			 ///< [0, 1]
				float32 inheritVelocity = 0.f;			 ///< la part de la vitesse du parent ajoutée à celle de chaque enfant
		};

		/// (vfx-7, v2) LE VENT DE L'HÔTE. Absent, les particules l'ignorent.
		struct NkVfxModuleWind {
				bool present = false;
				float32 influence = 1.f;   ///< [0, 2] la part de la vitesse de l'air que prennent les particules
				float32 gust = 0.f; ///< m/s : la bouffée soufflée à la rafale de l'effet (0 : aucune)
		};

		/// (vfx-7, v2) LA LUMIÈRE LIÉE à l'émetteur (un feu éclaire) : UNE lumière de l'hôte, qui suit l'activité de
		/// l'effet. À ne pas confondre avec `lumiere`, la lumière émise PAR les particules (regroupées).
		struct NkVfxModuleLighting {
				bool present = false;
				uint32 color = 0xFF9A48FFu; ///< RGBA
				float32 intensity = 1.f;
				float32 range = 4.f;
				float32 flicker = 0.f; ///< [0, 1] l'amplitude du vacillement
				bool shadows = true;
		};

		struct NkVfxEmitter {
				char name[NK_VFX_NAME_MAX] = {};
				// apparition
				float32 spawnRate = 20.f;
				float32 duration = 1.f;
				uint32 burst = 0u;
				bool loop = true;
				NkVfxZone zone = NkVfxZone::NK_VfxZone_Point;
				float32 zoneRadius = 0.f;
				float32 zoneWidth = 0.f;
				// vie
				float32 minLife = 0.6f;
				float32 maxLife = 1.f;
				// mouvement
				float32 minSpeed = 0.5f;
				float32 maxSpeed = 1.5f;
				float32 direction = 1.5707963f;
				float32 spread = 0.3f;
				float32 gravity = 0.f;
				float32 drag = 0.f;
				// taille et couleur sur la vie
				float32 startSize = 0.2f;
				float32 endSize = 0.05f;
				uint32 startColor = 0xFFFFFFFFu;
				uint32 midColor = 0xFFFFFF80u;
				uint32 endColor = 0xFFFFFF00u;
				// forme
				NkVfxShape shape = NkVfxShape::NK_VfxShape_Soft;
				bool additive = false;
				// tirage et plafond de CET émetteur
				uint32 seed = 1u;
				uint32 maxParticles = 256u;
				// modules facultatifs
				NkVfxModuleTrail trail;
				NkVfxModuleLight light;
				NkVfxModuleDistortion distortion;
				// --- version 2 (11/12/2026, vfx-7), ajoutés À LA FIN ---
				// Les courbes sur la vie (NkVfxCurve.h). Absentes, l'émetteur est celui de la v1, au bit près.
				NkVfxCurve speedCurve;	///< multiplie la vitesse (1 : inchangée)
				NkVfxCurve rotationCurve; ///< l'angle de la particule, en radians (sens trigonométrique)
				NkVfxCurve sizeCurve;	///< multiplie la taille interpolée de startSize à endSize
				NkVfxGradient gradient;		///< la couleur RGBA ; présent, il remplace startColor, Milieu, Fin
				NkVfxModuleFlipbook flipbook;	///< la planche d'images animées (NkVfxFlipbook.h)
				NkVfxModuleSubEmitter subOnBirth; ///< à la naissance de chacune de ses particules
				NkVfxModuleSubEmitter subOnDeath;	   ///< à la mort de chacune (à sa dernière position)
				// Ce que les presets d'Unkeny règlent en plus : NkEmetteur2D <-> NkVfxEmitter sans perte.
				float32 gravityX = 0.f;	 ///< la composante HORIZONTALE de la gravité propre, > 0 vers +x
				float32 offsetX = 0.f; ///< le point d'émission, depuis l'origine de l'effet
				float32 offsetY = 0.f;
				NkVfxModuleWind wind;
				NkVfxModuleLighting lighting;
		};

		struct NkVfxSystem {
				uint32 seed = 1u;
				uint32 cap = 1024u; ///< particules vivantes, tous émetteurs confondus
				NkVfxSpace space = NkVfxSpace::NK_VfxSpace_World;
				NkVfxDimension dimension = NkVfxDimension::NK_2D;
				uint32 emitterCount = 0u;
				NkVfxEmitter emitters[NK_VFX_EMITTERS_MAX];
		};

		/// Pourquoi une lecture a échoué : la ligne (1 = la première) et une raison en clair (chaîne statique).
		struct NkVfxFormatError {
				uint32 line = 0u;
				const char *reason = nullptr;
		};

		/// Écrit `s` en texte canonique dans `tampon` (zéro final compris dans `capacite`). Rend le nombre d'octets
		/// écrits, zéro final NON compté ; 0 si le texte ne tient pas, si un nom est vide ou contient un caractère
		/// interdit, ou si emitterCount dépasse NK_VFX_EMITTERS_MAX (le tampon reçoit alors une chaîne vide, jamais
		/// un texte tronqué ; aucun octet au-delà de `capacite`).
		uint32 NkVfxWriteText(const NkVfxSystem &s, char *buffer, uint32 capacity) noexcept;

		/// Lit `taille` octets de `texte` (le zéro final n'est pas exigé). Vrai si tout le texte est compris ; faux
		/// sinon, avec `sortie` remis au système par défaut et `erreur` rempli (s'il est fourni).
		bool NkVfxReadText(const char *text, uint32 size, NkVfxSystem &output,
							NkVfxFormatError *error = nullptr) noexcept;

	} // namespace vfx
} // namespace nkentseu

#endif // __NKENTSEU_NKVFXCORE_NKVFXFORMAT_H__
