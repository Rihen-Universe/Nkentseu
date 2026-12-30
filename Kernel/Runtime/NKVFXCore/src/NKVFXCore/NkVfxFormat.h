// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// NkVfxFormat.h : le format .nkvfx, la description d'un effet partagée par tous les hôtes, et son texte.

/**
 * @file NkVfxFormat.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Un système d'effet (graine, plafond, espace, dimension) et ses émetteurs, lus et écrits en texte .nkvfx.
 * @defgroup VfxFormat Format .nkvfx
 * @ingroup NKVFXCore
 *
 * Une seule description d'effet pour Unkeny, Noge, NkAnimaEditor, NKScena et NKCraft. Le texte a une ligne par
 * section, des paires clé=valeur, « # » pour commenter. L'écriture est canonique (mêmes octets à chaque
 * aller-retour), la lecture stricte (une erreur de frappe n'est jamais ignorée). L'écriture rend « nkvfx 2 » ; la
 * lecture prend aussi la version 1. Sans hôte ni allocation : le texte passe par un tampon de l'appelant.
 *
 * @note Le détail (les sections et leurs clés, les versions, les flottants au bit, les sous-émetteurs et leurs
 *       cycles) : Docs/reference/fr/NKVFXCore/NkVfxSystem.md. Banc : tests/test_format.cpp (critères F1 à F7).
 */

#pragma once

#ifndef __NKENTSEU_NKVFXCORE_NKVFXFORMAT_H__
#define __NKENTSEU_NKVFXCORE_NKVFXFORMAT_H__

#include "NKCore/NkTypes.h"
#include "NKVFXCore/NkVfxCurve.h"
#include "NKVFXCore/NkVfxFlipbook.h"

namespace nkentseu {
	namespace vfx {

		// ---------------------------------------------------------------------
		// Les bornes du format
		// ---------------------------------------------------------------------

		/**
		 * @brief La version écrite du texte.
		 * @note La lecture prend la version 1 et la version 2.
		 * @ingroup VfxFormat
		 */
		constexpr uint32 NK_VFX_FORMAT_VERSION = 2u;

		/**
		 * @brief Le plus d'émetteurs d'un système.
		 * @note Un feu en compte cinq : flammes, braises, fumée, étincelles, lueur.
		 * @ingroup VfxFormat
		 */
		constexpr uint32 NK_VFX_EMITTERS_MAX = 8u;

		/**
		 * @brief La taille du nom d'un émetteur, en octets, zéro final compris.
		 * @note L'UTF-8 passe ; ni espace, ni « = », ni « # ».
		 * @ingroup VfxFormat
		 */
		constexpr uint32 NK_VFX_NAME_MAX = 32u;

		// ---------------------------------------------------------------------
		// Les choix du système et de l'émetteur
		// ---------------------------------------------------------------------

		/**
		 * @enum NkVfxSpace
		 * @brief Le repère des particules d'un système.
		 * @ingroup VfxFormat
		 */
		enum class NkVfxSpace : uint8 {
			NK_VfxSpace_World = 0, ///< le repère du monde (« monde » dans le texte)
			NK_VfxSpace_Local = 1  ///< le repère de l'effet (« local » dans le texte)
		};

		/**
		 * @enum NkVfxDimension
		 * @brief La dimension d'un système.
		 * @ingroup VfxFormat
		 */
		enum class NkVfxDimension : uint8 {
			NK_VfxDimension_2D = 0,	 ///< en deux dimensions
			NK_VfxDimension_25D = 1, ///< en deux dimensions et demie
			NK_VfxDimension_3D = 2	 ///< en trois dimensions
		};

		/**
		 * @enum NkVfxZone
		 * @brief La zone d'apparition des particules d'un émetteur.
		 * @ingroup VfxFormat
		 */
		enum class NkVfxZone : uint8 {
			NK_VfxZone_Point = 0, ///< un point
			NK_VfxZone_Disc = 1,  ///< un disque de rayon `zoneRadius`
			NK_VfxZone_Line = 2,  ///< un segment horizontal de longueur `zoneWidth`
			NK_VfxZone_Box = 3	  ///< une boîte de largeur `zoneWidth` et de demi-hauteur `zoneRadius`
		};

		/**
		 * @enum NkVfxShape
		 * @brief La forme peinte de chaque particule.
		 * @ingroup VfxFormat
		 */
		enum class NkVfxShape : uint8 {
			NK_VfxShape_Soft = 0,	///< une tache aux bords doux (« douce » dans le texte)
			NK_VfxShape_Streak = 1, ///< un trait (« trait »)
			NK_VfxShape_Solid = 2,	///< une forme pleine (« pleine »)
			NK_VfxShape_Ribbon = 3	///< un ruban (« ruban », bordé par NkVfxBuildRibbon)
		};

		// ---------------------------------------------------------------------
		// Les modules facultatifs (version 1)
		// ---------------------------------------------------------------------

		/**
		 * @struct NkVfxModuleTrail
		 * @brief La traînée laissée par chaque particule.
		 * @ingroup VfxFormat
		 */
		struct NkVfxModuleTrail {
				bool present = false;	  ///< le module est actif (une ligne « trainee » dans le texte)
				uint32 points = 6u;		  ///< 2 à 16 points gardés
				float32 interval = 0.03f; ///< s entre deux points
				float32 width = 0.8f;	  ///< en diamètres de la particule, au pied
				float32 opacity = 0.8f;	  ///< [0, 1] au pied
		};

		/**
		 * @struct NkVfxModuleLight
		 * @brief La lumière émise par les particules, regroupées en quelques lumières (NkVfxGroupEmissions).
		 * @ingroup VfxFormat
		 */
		struct NkVfxModuleLight {
				bool present = false;	   ///< le module est actif (une ligne « lumiere » dans le texte)
				float32 intensity = 0.06f; ///< l'intensité apportée par chaque particule
				float32 range = 1.4f;	   ///< la portée de chaque lumière
				float32 attenuation = 2.f; ///< l'atténuation avec la distance, lue par l'hôte
				float32 cell = 0.6f;	   ///< le côté de la cellule qui regroupe les particules
				uint32 maxGroups = 6u;	   ///< le plus de lumières rendues
				uint32 color = 0u;		   ///< RGBA ; 0 : la couleur de chaque particule
				float32 heat = 0.5f;	   ///< la part de chaleur des particules, lue par l'hôte
				float32 halo = 0.f;		   ///< le halo autour de chaque lumière, lu par l'hôte
		};

		/**
		 * @struct NkVfxModuleDistortion
		 * @brief La distorsion de chaleur attachée à l'émetteur (NkVfxDistortionOffset).
		 * @ingroup VfxFormat
		 */
		struct NkVfxModuleDistortion {
				bool present = false;		///< le module est actif (une ligne « distorsion » dans le texte)
				float32 strength = 0.04f;	///< l'amplitude maximale du déplacement
				float32 length = 0.3f;		///< la longueur d'onde des ondulations
				float32 speed = 0.9f;		///< la vitesse de montée des ondulations
				float32 edge = 0.6f;		///< la part du bord où le champ s'estompe
				float32 step = 0.06f;		///< le pas (« pas » dans le texte), lu par l'hôte
				uint32 seed = 1u;			///< la graine de la phase (NkVfxSeedPhase)
				bool followsEmitter = true; ///< la zone suit l'émetteur
		};

		// ---------------------------------------------------------------------
		// Les modules facultatifs (version 2)
		// ---------------------------------------------------------------------

		/**
		 * @brief Le plus de particules lâchées par un événement d'un sous-émetteur.
		 * @ingroup VfxFormat
		 */
		constexpr uint32 NK_VFX_SUB_COUNT_MAX = 64u;

		/**
		 * @struct NkVfxModuleSubEmitter
		 * @brief Un sous-émetteur : à chaque événement d'une particule, des particules d'un autre émetteur naissent là.
		 * @note L'événement est la naissance ou la mort d'une particule de l'émetteur qui le porte. Une cible inconnue,
		 *       soi-même ou un cycle (a vers b vers a) sont refusés à la lecture et à l'écriture.
		 * @ingroup VfxFormat
		 */
		struct NkVfxModuleSubEmitter {
				bool present = false;			   ///< le module est actif
				char target[NK_VFX_NAME_MAX] = {}; ///< le nom d'un AUTRE émetteur du même système
				uint32 count = 1u;				   ///< 1 à NK_VFX_SUB_COUNT_MAX particules par événement
				float32 chance = 1.f;			   ///< [0, 1] la chance qu'un événement lâche ses particules
				float32 inheritVelocity = 0.f;	   ///< la part de la vitesse du parent ajoutée à celle de chaque enfant
		};

		/**
		 * @struct NkVfxModuleWind
		 * @brief Le vent de l'hôte ; absent, les particules l'ignorent.
		 * @ingroup VfxFormat
		 */
		struct NkVfxModuleWind {
				bool present = false;	 ///< le module est actif (une ligne « vent » dans le texte)
				float32 influence = 1.f; ///< [0, 2] la part de la vitesse de l'air que prennent les particules
				float32 gust = 0.f;		 ///< m/s : la bouffée soufflée à la rafale de l'effet (0 : aucune)
		};

		/**
		 * @struct NkVfxModuleLighting
		 * @brief La lumière liée à l'émetteur : une lumière de l'hôte qui suit l'activité de l'effet (un feu éclaire).
		 * @note À ne pas confondre avec NkVfxModuleLight, la lumière émise PAR les particules.
		 * @ingroup VfxFormat
		 */
		struct NkVfxModuleLighting {
				bool present = false;		///< le module est actif (une ligne « eclairage » dans le texte)
				uint32 color = 0xFF9A48FFu; ///< RGBA
				float32 intensity = 1.f;	///< l'intensité de la lumière
				float32 range = 4.f;		///< la portée de la lumière
				float32 flicker = 0.f;		///< [0, 1] l'amplitude du vacillement
				bool shadows = true;		///< la lumière projette des ombres
		};

		// ---------------------------------------------------------------------
		// L'émetteur et le système
		// ---------------------------------------------------------------------

		/**
		 * @struct NkVfxEmitter
		 * @brief Un émetteur : l'apparition, la vie, le mouvement, la taille, la couleur et la forme de ses particules.
		 * @note Les champs de la version 2 sont ajoutés à la fin ; absents, l'émetteur est celui de la version 1, au
		 * bit près. Repère : y vers le haut.
		 * @ingroup VfxFormat
		 */
		struct NkVfxEmitter {
				char name[NK_VFX_NAME_MAX] = {}; ///< le nom, unique dans le système (cible des sous-émetteurs)

				// L'apparition.
				float32 spawnRate = 20.f;					  ///< les particules nées par seconde
				float32 duration = 1.f;						  ///< la durée d'émission, en secondes
				uint32 burst = 0u;							  ///< les particules nées d'un coup au départ
				bool loop = true;							  ///< l'émission continue après `duration`
				NkVfxZone zone = NkVfxZone::NK_VfxZone_Point; ///< la zone d'apparition
				float32 zoneRadius = 0.f;					  ///< le rayon du disque, ou la demi-hauteur de la boîte
				float32 zoneWidth = 0.f;					  ///< la longueur du segment, ou la largeur de la boîte

				// La vie.
				float32 minLife = 0.6f; ///< la vie la plus courte, en secondes
				float32 maxLife = 1.f;	///< la vie la plus longue, en secondes

				// Le mouvement.
				float32 minSpeed = 0.5f;		///< la vitesse de départ la plus faible
				float32 maxSpeed = 1.5f;		///< la vitesse de départ la plus forte
				float32 direction = 1.5707963f; ///< l'angle de départ, en radians (pi/2 : vers le haut)
				float32 spread = 0.3f;			///< la dispersion autour de `direction`, en radians
				float32 gravity = 0.f;			///< > 0 tire vers le bas, < 0 fait monter (la fumée)
				float32 drag = 0.f;				///< le frein, en 1/s (la vitesse décroît en exp(-drag t))

				// La taille et la couleur sur la vie.
				float32 startSize = 0.2f;		 ///< le diamètre à la naissance
				float32 endSize = 0.05f;		 ///< le diamètre à la mort
				uint32 startColor = 0xFFFFFFFFu; ///< RGBA à la naissance
				uint32 midColor = 0xFFFFFF80u;	 ///< RGBA à mi-vie
				uint32 endColor = 0xFFFFFF00u;	 ///< RGBA à la mort

				// La forme.
				NkVfxShape shape = NkVfxShape::NK_VfxShape_Soft; ///< la forme peinte
				bool additive = false;							 ///< mélange additif (une lueur), sinon alpha

				// Le tirage et le plafond de CET émetteur.
				uint32 seed = 1u;			///< la graine propre de l'émetteur
				uint32 maxParticles = 256u; ///< le plus de particules vivantes de cet émetteur

				// Les modules facultatifs de la version 1.
				NkVfxModuleTrail trail;			  ///< la traînée
				NkVfxModuleLight light;			  ///< la lumière émise par les particules
				NkVfxModuleDistortion distortion; ///< la distorsion de chaleur

				// La version 2, ajoutée à la fin : les courbes sur la vie, les images animées, les sous-émetteurs.
				NkVfxCurve speedCurve;		  ///< multiplie la vitesse (1 : inchangée)
				NkVfxCurve rotationCurve;	  ///< l'angle de la particule, en radians (sens trigonométrique)
				NkVfxCurve sizeCurve;		  ///< multiplie la taille interpolée de startSize à endSize
				NkVfxGradient gradient;		  ///< la couleur RGBA ; présent, il remplace startColor, midColor, endColor
				NkVfxModuleFlipbook flipbook; ///< la planche d'images animées (NkVfxFlipbook.h)
				NkVfxModuleSubEmitter subOnBirth; ///< à la naissance de chacune de ses particules
				NkVfxModuleSubEmitter subOnDeath; ///< à la mort de chacune (à sa dernière position)

				// Ce que les préréglages d'Unkeny règlent en plus, sans perte.
				float32 gravityX = 0.f;		  ///< la composante HORIZONTALE de la gravité propre, > 0 vers +x
				float32 offsetX = 0.f;		  ///< le point d'émission en x, depuis l'origine de l'effet
				float32 offsetY = 0.f;		  ///< le point d'émission en y, depuis l'origine de l'effet
				NkVfxModuleWind wind;		  ///< le vent de l'hôte
				NkVfxModuleLighting lighting; ///< la lumière liée à l'émetteur
		};

		/**
		 * @struct NkVfxSystem
		 * @brief Un système d'effet : ses réglages communs et ses émetteurs.
		 * @note Exemple compilé : Docs/exemples/Runtime/NKVFXCore/producteur_etincelles.cpp.
		 * @ingroup VfxFormat
		 */
		struct NkVfxSystem {
				uint32 seed = 1u;	///< la graine du système, mêlée à celle de chaque émetteur
				uint32 cap = 1024u; ///< particules vivantes, tous émetteurs confondus
				NkVfxSpace space = NkVfxSpace::NK_VfxSpace_World;			   ///< le repère des particules
				NkVfxDimension dimension = NkVfxDimension::NK_VfxDimension_2D; ///< la dimension
				uint32 emitterCount = 0u;					///< les émetteurs utilisés dans `emitters`
				NkVfxEmitter emitters[NK_VFX_EMITTERS_MAX]; ///< les émetteurs, dans l'ordre du texte
		};

		// ---------------------------------------------------------------------
		// Le texte .nkvfx
		// ---------------------------------------------------------------------

		/**
		 * @struct NkVfxFormatError
		 * @brief Pourquoi une lecture a échoué.
		 * @ingroup VfxFormat
		 */
		struct NkVfxFormatError {
				uint32 line = 0u;			  ///< la ligne fautive (1 : la première)
				const char *reason = nullptr; ///< la raison en clair (chaîne statique)
		};

		/**
		 * @fn NkVfxWriteText
		 * @brief Écrit un système en texte canonique.
		 * @param s Le système à écrire.
		 * @param buffer Reçoit le texte, terminé par un zéro.
		 * @param capacity La taille de `buffer`, zéro final compris ; aucun octet n'est écrit au-delà.
		 * @return Le nombre d'octets écrits, zéro final non compté ; 0 si le texte ne tient pas, si un nom est vide ou
		 *         contient un caractère interdit, ou si emitterCount dépasse NK_VFX_EMITTERS_MAX (le tampon reçoit
		 *         alors une chaîne vide, jamais un texte tronqué).
		 * @note Exemple compilé : Docs/exemples/Runtime/NKVFXCore/producteur_etincelles.cpp.
		 * @ingroup VfxFormat
		 */
		uint32 NkVfxWriteText(const NkVfxSystem &s, char *buffer, uint32 capacity) noexcept;

		/**
		 * @fn NkVfxReadText
		 * @brief Lit un texte .nkvfx (version 1 ou 2).
		 * @param text Le texte ; le zéro final n'est pas exigé.
		 * @param size Le nombre d'octets de `text`.
		 * @param output Reçoit le système lu ; en cas d'échec, le système par défaut (rien de partiel).
		 * @param error Facultative : reçoit la ligne et la raison de l'échec.
		 * @return Vrai si tout le texte est compris, faux sinon.
		 * @note Exemple compilé : Docs/exemples/Runtime/NKVFXCore/producteur_etincelles.cpp.
		 * @ingroup VfxFormat
		 */
		bool NkVfxReadText(const char *text, uint32 size, NkVfxSystem &output,
						   NkVfxFormatError *error = nullptr) noexcept;

	} // namespace vfx
} // namespace nkentseu

#endif // __NKENTSEU_NKVFXCORE_NKVFXFORMAT_H__
