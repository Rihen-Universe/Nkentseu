/**
 * @file NkLightLaw.h
 * @brief La loi d'une lampe écrite une seule fois : son intensité dans l'unité de sa loi et la part qui arrive
 *        à une distance donnée, partagées par l'image directe et le rebond.
 * @details CE QU'UNE LAMPE ENVOIE, UNE SEULE ÉCRITURE (21/12/2026)
 *          Avant : trois lois pour la même lampe. L'image directe (NkRender3D et pbr.frag) suivait la loi de la lampe ; le
 *          rebond (NkVoxelAOSystem::VersLumiere, les sondes et la grille) en suivait une autre, intensité x
 *          (1-d/portée)²/(1+d²), sans convertir les watts : en loi physique, un rebond une douzaine de fois trop fort. Le
 *          traceur : P/4π/d².
 *            NkLightIntensity    : l'intensité de la lampe dans l'unité de sa loi (celle que le tampon des lumières porte) ;
 *            NkLightAttenuation  : la part qui arrive à la distance `d` (pbr.frag, « LOI PHYSIQUE » et « LOI HERITEE ») ;
 *          L'éclairement d'une face vaut leur produit, par le cosinus à la face. Le cône d'un projecteur est à part (les deux
 *          appelants l'ont déjà) ; une directionnelle ne s'atténue pas.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKLIGHTLAW_H__
#define __NKENTSEU_NKRENDERER_NKLIGHTLAW_H__
#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKMath/NkFunctions.h"

namespace nkentseu {
	namespace renderer {

		/// NkLightDesc::attenuationMode
		constexpr int32 kNkLoiHeritee = 0; ///< (1 - d/portée)² ; l'intensité telle quelle
		constexpr int32 kNkPhysicalLaw =
			1; ///< 1/d² fenêtrée par la portée ; l'intensité est une puissance (watts, ou kilolumens
			   ///< quand le soleil est en kilolux : l'unité de la description et du traceur)
		/// @brief La lumière qu'un objet ÉMISSIF envoie dans la grille et les sondes, jamais dans l'image directe :
		/// (1-d/portée)²/(1+d²), sa force réglée à l'œil avec cette loi (les luminaires de NkRrGrid). Posée par qui les
		/// ajoute aux lumières.
		constexpr int32 kNkLoiLuminaire = 2;

		/// @brief La puissance devient une intensité radiante selon la géométrie de l'émetteur (déplacé de NkRender3D)
		///        :
		///   ponctuelle : P / 4π ; projecteur : P / (2π(1-cos θext)) ; panneau : la RADIANCE, P / (π x aire).
		inline float32 NkLightIntensity(const NkLightDesc &l) {
			if (l.attenuationMode != kNkPhysicalLaw)
				return l.intensity;
			const float32 pi = 3.14159265f;
			if (l.type == NkLightType::NK_LightType_Point)
				return l.intensity / (4.f * pi);
			if (l.type == NkLightType::NK_LightType_Spot)
				return l.intensity / (2.f * pi * (1.f - math::NkCos(l.outerAngle * pi / 180.f)) + 1e-4f);
			if (l.type == NkLightType::NK_LightType_Area) {
				const float32 area = l.areaWidth * l.areaHeight;
				return l.intensity / (pi * (area > 1e-4f ? area : 1e-4f));
			}
			return l.intensity;
		}

		/// @brief `dMin` : la distance sous laquelle 1/d² ne monte plus (1 cm au point, comme le nuanceur ; une face de
		///        la
		/// grille, qui est grande, passe la sienne : sinon une seule face touchant la lampe renverrait plus que la
		/// lampe n'émet).
		inline float32 NkLightAttenuation(const NkLightDesc &l, float32 d, float32 dMin = 0.01f) {
			const float32 range = l.range > 1e-3f ? l.range : 1e-3f;
			if (l.attenuationMode == kNkPhysicalLaw) {
				const float32 q = d / range, q2 = q * q, w = math::NkClamp(1.f - q2 * q2, 0.f, 1.f),
							  dm = d > dMin ? d : dMin;
				return (w * w) / (dm * dm);
			}
			const float32 t = math::NkClamp(1.f - (d / range), 0.f, 1.f);
			return l.attenuationMode == kNkLoiLuminaire ? (t * t) / (1.f + d * d) : t * t;
		}

		/// @brief Le panneau, vu de loin : le nuanceur intègre le rectangle ; une face de la grille prend son centre.
		///        L'aire
		/// et le cosinus au panneau (un seul côté : rien derrière lui). `cosPanel` : entre son avant et la face.
		inline float32 NkLightPanel(const NkLightDesc &l, float32 cosPanel) {
			return cosPanel > 0.f ? cosPanel * l.areaWidth * l.areaHeight : 0.f;
		}

		/// @brief Les luminaires d'une grille, ajoutés aux lumières de la scène avec LEUR loi : le seul endroit qui la
		///        pose.
		inline void NkLightsAddLuminaires(const NkVector<NkLightDesc> &luminaires, NkVector<NkLightDesc> &lumieres) {
			for (usize k = 0; k < luminaires.Size(); ++k) {
				NkLightDesc l = luminaires[k];
				l.attenuationMode = kNkLoiLuminaire;
				lumieres.PushBack(l);
			}
		}

		// (22/12/2026) UN LUMINAIRE ALLUMÉ ÉCLAIRE AUSSI EN DIRECT ET PORTE SON OMBRE (Rodolf, 22/12 : « le cube a
		// l'ombre meme si il devrai en avoir plusieurs en fonction de si il ya des lumieres ou pas dans la piece » ;
		// arbitrage du coordinateur : son émissif reste pour l'aspect, il reçoit EN PLUS une vraie lumière). Avant, il
		// n'allait que dans la grille et les sondes (kNkLoiLuminaire) : son rebond seul, ni direct ni ombre ; le
		// traceur, lui, en reçoit les deux.
		/// @brief Au-delà de ce rayon (m), la source est trop grande pour une ombre nette (un ruban, un plafond
		///        lumineux) :
		/// pas de carte.
		constexpr float32 kNkLuminaireMaxShadowRadius = 0.5f;

		/// @brief La vraie lumière d'un luminaire, de SA forme (ponctuelle, projecteur, panneau : le type que son
		///        créateur a
		/// posé) : la loi physique, d'une puissance dont l'intensité (NkLightIntensity) vaut celle du luminaire,
		/// celle que la grille reçoit déjà (au loin, (1-d/portée)²/(1+d²) et 1/d² se rejoignent : le direct et le
		/// rebond parlent de la même lampe). Elle porte son ombre ; son rayon (`sourceRadius`, la taille de l'émetteur)
		/// écarte l'émetteur de sa propre carte (le plan proche, NkVirtualShadowMaps).
		inline NkLightDesc NkLightFromFixture(const NkLightDesc &luminaire) {
			NkLightDesc l = luminaire;
			const float32 pi = 3.14159265f;
			float32 k = 1.f;
			if (l.type == NkLightType::NK_LightType_Point)
				k = 4.f * pi;
			else if (l.type == NkLightType::NK_LightType_Spot)
				k = 2.f * pi * (1.f - math::NkCos(l.outerAngle * pi / 180.f)) + 1e-4f;
			else if (l.type == NkLightType::NK_LightType_Area) {
				const float32 area = l.areaWidth * l.areaHeight;
				k = pi * (area > 1e-4f ? area : 1e-4f);
			}
			l.attenuationMode = kNkPhysicalLaw;
			l.intensity = luminaire.intensity * k;
			l.castShadow = l.sourceRadius <= kNkLuminaireMaxShadowRadius;
			return l;
		}

		/// @brief LE BUDGET D'OMBRES (22/12/2026) : seules les `n` lumières qui comptent le plus pour la vue gardent
		///        leur
		/// carte ; les autres éclairent sans ombre. Le soleil (une directionnelle) passe toujours d'abord ; une lampe
		/// vaut son intensité (NkLightIntensity) par la luminance de sa couleur, sur le carré de sa distance à l'œil
		/// (borné à 0,5 m). Rien ne change tant qu'il y a `n` ombres au plus. Rend le nombre de lumières privées de
		/// carte. Ce qu'une lumière compte pour la vue (le budget d'ombres, et l'ordre du partage de l'atlas plein,
		/// NkVirtualShadowMaps).
		inline float32 NkLightValueForView(const NkLightDesc &l, const NkVec3f &eye) {
			if (l.type == NkLightType::NK_LightType_Directional)
				return 3.0e38f;
			const float32 dx = l.position.x - eye.x, dy = l.position.y - eye.y, dz = l.position.z - eye.z;
			const float32 d2 = dx * dx + dy * dy + dz * dz;
			const float32 lightValue = 0.2126f * l.color.x + 0.7152f * l.color.y + 0.0722f * l.color.z;
			return NkLightIntensity(l) * lightValue / (d2 > 0.25f ? d2 : 0.25f);
		}

		/// @brief Répartit le budget d'ombres entre les lampes les plus utiles.
		/// @param lumieres Les lampes, modifiées.
		/// @param eye Position de l'œil.
		/// @param n Nombre.
		/// @return Le nombre de lampes à ombre.
		inline uint32 NkLightsShadowBudget(NkVector<NkLightDesc> &lumieres, const NkVec3f &eye, uint32 n) {
			uint32 portees = 0;
			for (usize i = 0; i < lumieres.Size(); ++i)
				portees += lumieres[i].castShadow ? 1u : 0u;
			if (portees <= n)
				return 0u;
			auto value = [&](const NkLightDesc &l) -> float32 {
				// Valeur de la lumière pour ce point de vue.
				return NkLightValueForView(l, eye);
			};
			// les `n` meilleures, une à une (quelques lumières : 32 au plus) ; à valeur égale, la première
			bool guard[32] = {false};
			for (uint32 k = 0; k < n; ++k) {
				int32 bestOne = -1;
				float32 vm = -1.f;
				for (usize i = 0; i < lumieres.Size() && i < 32u; ++i)
					if (lumieres[i].castShadow && !guard[i] && value(lumieres[i]) > vm) {
						vm = value(lumieres[i]);
						bestOne = (int32)i;
					}
				if (bestOne < 0)
					break;
				guard[bestOne] = true;
			}
			uint32 privees = 0;
			for (usize i = 0; i < lumieres.Size(); ++i)
				if (lumieres[i].castShadow && !(i < 32u && guard[i])) {
					lumieres[i].castShadow = false;
					++privees;
				}
			return privees;
		}

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKLIGHTLAW_H__
