#pragma once
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkLoiLumiere.h — CE QU'UNE LAMPE ENVOIE, UNE SEULE ÉCRITURE (21/12/2026, rendu-tr-socle-25)
// Avant : trois lois pour la même lampe. L'image directe (NkRender3D et pbr.frag) suivait la loi de la lampe ; le rebond
// (NkVoxelAOSystem::VersLumiere, les sondes et la grille) en suivait une autre, intensité x (1-d/portée)²/(1+d²), sans
// convertir les watts : en loi physique, un rebond une douzaine de fois trop fort. Le traceur : P/4π/d².
//   NkLumiereIntensite    : l'intensité de la lampe dans l'unité de sa loi (celle que le tampon des lumières porte) ;
//   NkLumiereAttenuation  : la part qui arrive à la distance `d` (pbr.frag, « LOI PHYSIQUE » et « LOI HERITEE ») ;
// L'éclairement d'une face vaut leur produit, par le cosinus à la face. Le cône d'un projecteur est à part (les deux
// appelants l'ont déjà) ; une directionnelle ne s'atténue pas.
// =============================================================================
#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKMath/NkFunctions.h"

namespace nkentseu {
	namespace renderer {

		/// NkLightDesc::attenuationMode
		constexpr int32 kNkLoiHeritee = 0;	///< (1 - d/portée)² ; l'intensité telle quelle
		constexpr int32 kNkLoiPhysique = 1; ///< 1/d² fenêtrée par la portée ; l'intensité est une puissance (watts, ou kilolumens
											///< quand le soleil est en kilolux : l'unité de la description et du traceur)
		/// La lumière qu'un objet ÉMISSIF envoie dans la grille et les sondes, jamais dans l'image directe : (1-d/portée)²/(1+d²),
		/// sa force réglée à l'œil avec cette loi (les luminaires de NkRrGrille). Posée par qui les ajoute aux lumières.
		constexpr int32 kNkLoiLuminaire = 2;

		/// La puissance devient une intensité radiante selon la géométrie de l'émetteur (déplacé de NkRender3D) :
		///   ponctuelle : P / 4π ; projecteur : P / (2π(1-cos θext)) ; panneau : la RADIANCE, P / (π x aire).
		inline float32 NkLumiereIntensite(const NkLightDesc &l) {
			if (l.attenuationMode != kNkLoiPhysique)
				return l.intensity;
			const float32 pi = 3.14159265f;
			if (l.type == NkLightType::NK_POINT)
				return l.intensity / (4.f * pi);
			if (l.type == NkLightType::NK_SPOT)
				return l.intensity / (2.f * pi * (1.f - math::NkCos(l.outerAngle * pi / 180.f)) + 1e-4f);
			if (l.type == NkLightType::NK_AREA) {
				const float32 aire = l.areaWidth * l.areaHeight;
				return l.intensity / (pi * (aire > 1e-4f ? aire : 1e-4f));
			}
			return l.intensity;
		}

		/// `dMin` : la distance sous laquelle 1/d² ne monte plus (1 cm au point, comme le nuanceur ; une face de la grille, qui est
		/// grande, passe la sienne : sinon une seule face touchant la lampe renverrait plus que la lampe n'émet).
		inline float32 NkLumiereAttenuation(const NkLightDesc &l, float32 d, float32 dMin = 0.01f) {
			const float32 portee = l.range > 1e-3f ? l.range : 1e-3f;
			if (l.attenuationMode == kNkLoiPhysique) {
				const float32 q = d / portee, q2 = q * q, w = math::NkClamp(1.f - q2 * q2, 0.f, 1.f), dm = d > dMin ? d : dMin;
				return (w * w) / (dm * dm);
			}
			const float32 t = math::NkClamp(1.f - (d / portee), 0.f, 1.f);
			return l.attenuationMode == kNkLoiLuminaire ? (t * t) / (1.f + d * d) : t * t;
		}

		/// Le panneau, vu de loin : le nuanceur intègre le rectangle ; une face de la grille prend son centre. L'aire et le cosinus
		/// au panneau (un seul côté : rien derrière lui). `cosPanneau` : entre son avant et la face.
		inline float32 NkLumierePanneau(const NkLightDesc &l, float32 cosPanneau) {
			return cosPanneau > 0.f ? cosPanneau * l.areaWidth * l.areaHeight : 0.f;
		}

		/// Les luminaires d'une grille, ajoutés aux lumières de la scène avec LEUR loi : le seul endroit qui la pose.
		inline void NkLumieresAjouterLuminaires(const NkVector<NkLightDesc> &luminaires, NkVector<NkLightDesc> &lumieres) {
			for (usize k = 0; k < luminaires.Size(); ++k) {
				NkLightDesc l = luminaires[k];
				l.attenuationMode = kNkLoiLuminaire;
				lumieres.PushBack(l);
			}
		}

	} // namespace renderer
} // namespace nkentseu
