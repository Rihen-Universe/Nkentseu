// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
#pragma once
/**
 * @file NkPostChoix.h
 * @brief Les choix de réglage des passes (NkPostConfig contre la variable de mesure), en un seul endroit et
 *        sans effet de bord, pour qu'un banc les éprouve.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 */
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PostProcess/NkPostChoix.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// (02/12/2026, temps-reel-realiste-21) LES CHOIX DE REGLAGE DES PASSES : la configuration (NkPostConfig) contre la
// variable d'environnement de mesure, a un seul endroit et sans effet de bord (ni device ni environnement lus ici), pour
// qu'un banc les eprouve hors de l'application : Tests\temps_reel_realiste\outils\banc_post_choix.cpp (la table de
// verite, et sa contre-epreuve). Appeles par NkPostProcessStack.cpp (RunTAAInPass, RunTAAUInPass, DrawSSAOPass), qui
// lit les variables. Les demandes D1 et D2 de noge-rendu-3 (Tests\agents_14-10\ETAT_noge-rendu-3.md) : que Noge pose
// ses reglages dans la configuration au lieu d'ecrire dans l'environnement du processus.
// -----------------------------------------------------------------------------

#include "NKCore/NkTypes.h"
#include "NKRenderer/Tools/PostProcess/NkLireReel.h"

namespace nkentseu {
	namespace renderer {

		/**
		 * @brief Les bits de variantes du TAA retenus pour une image (le nuanceur recoit 1 + bits ; pp_taa.frag.nksl et
		 * pp_taau.frag.nksl les lisent).
		 * @param texteVariable Le texte de NK_TAA_VARIANTE (nullptr : absente). Posee et non vide, elle l'emporte : sa
		 * partie entiere (« 7168 », « 2,7 » -> 2) ; un texte mal forme vaut 0, comme l'atoi d'avant le 02/12.
		 * @param champConfig NkPostConfig::taaVariantes ; -1 (le defaut) ou 0 : aucune variante.
		 * @return Les bits ; 0 = le TAA d'avant (aucune variante).
		 */
		inline int32 NkTaaVariantesBits(const char *texteVariable, int32 champConfig) noexcept {
			if (texteVariable && texteVariable[0]) {
				float32 v = 0.f;
				if (NkLireReelSigne(texteVariable, v))
					return (int32)v;
				return 0;
			}
			return champConfig > 0 ? champConfig : 0;
		}

		/// (02/12/2026, temps-reel-realiste-28) Le bit des variantes qui demande LE TAA DU FEUILLAGE (la demande de
		/// noge-rendu-8) : le masque du feuillage dans la cible du mouvement (MotionMasque, RGBA16F) et le nuanceur PP_TAAF.
		constexpr int32 kNkTaaBitFeuillage = 8192;

		/**
		 * @brief Le TAA du feuillage est-il demande par ces bits de variantes ?
		 * @param bits Les bits rendus par NkTaaVariantesBits.
		 * @return Vrai si le bit kNkTaaBitFeuillage (8192) est pose.
		 */
		inline bool NkTaaMasqueFeuillage(int32 bits) noexcept {
			return bits > 0 && (bits & kNkTaaBitFeuillage) != 0;
		}

		/**
		 * @brief Range les deux reglages du TAA du feuillage au-dessus du bit 8192 (pp_taa.frag.nksl les lit dans PP_TAAF) :
		 * G (bits 14 a 17) : le gamma de la boite de variance sous le masque = 0,25 x G ; H (bits 18 a 21) : le melange a
		 * faible vitesse sous le masque = 0,90 + 0,005 x H. Un champ a 0 garde le defaut du nuanceur (gamma 2,0, melange 0,95).
		 * Sans le bit 8192, les bits reviennent tels quels (le TAA d'avant, au bit).
		 * @param bits Les bits rendus par NkTaaVariantesBits.
		 * @param texteGamma Le texte de NK_TAA_FEUILLAGE_GAMMA (nullptr : absente) : de 0,25 a 3,75, arrondi au quart.
		 * @param texteMelange Le texte de NK_TAA_FEUILLAGE_MELANGE (nullptr : absente) : de 0,905 a 0,975, arrondi a 0,005.
		 * @return Les bits a pousser (1 + bits dans p2.y). Une valeur hors bornes est ramenee a la borne ; un texte mal forme
		 * laisse le champ tel que les bits le portaient.
		 */
		inline int32 NkTaaFeuillageBits(int32 bits, const char *texteGamma, const char *texteMelange) noexcept {
			if (!NkTaaMasqueFeuillage(bits))
				return bits;
			float32 g = 0.f;
			if (texteGamma && texteGamma[0] && NkLireReelSigne(texteGamma, g)) {
				int32 G = (int32)(g * 4.f + 0.5f);
				G = G < 1 ? 1 : (G > 15 ? 15 : G);
				bits = (bits & ~(15 << 14)) | (G << 14);
			}
			float32 h = 0.f;
			if (texteMelange && texteMelange[0] && NkLireReelSigne(texteMelange, h)) {
				int32 H = (int32)((h - 0.90f) * 200.f + 0.5f);
				H = H < 1 ? 1 : (H > 15 ? 15 : H);
				bits = (bits & ~(15 << 18)) | (H << 18);
			}
			return bits;
		}

		/**
		 * @brief Le SSAO lit-il la profondeur au centre d'un texel choisi sans ambiguite (pp_ssao.frag.nksl,
		 * NkCentreTexel) ?
		 * @param texteVariable Le texte de NK_SSAO_CENTRE_TEXEL (nullptr : absente) : « 1 » l'allume, « 0 » l'eteint ;
		 * tout autre texte est sans effet.
		 * @param champConfig NkPostConfig::ssaoCentreTexel.
		 * @return Vrai si la lecture au centre du texel est active.
		 */
		inline bool NkSsaoCentreTexel(const char *texteVariable, bool champConfig) noexcept {
			if (texteVariable && texteVariable[0] && texteVariable[1] == '\0') {
				if (texteVariable[0] == '1')
					return true;
				if (texteVariable[0] == '0')
					return false;
			}
			return champConfig;
		}

		/**
		 * @brief (22/12/2026, rendu-tr-socle-31) L'ombre de contact tourne-t-elle (NkPostConfig::contact) ? Jamais quand la
		 * SSAO tourne : elle l'emporte, au bit.
		 * @param texteVariable Le texte de NK_OMBRE_CONTACT (nullptr : absente) : « 0 » l'eteint (l'avant, au bit), « 1 »
		 * l'allume ; tout autre texte est sans effet.
		 * @param ssao NkPostConfig::ssao.
		 * @param champConfig NkPostConfig::contact.
		 * @return true si l'ombre de contact tourne.
		 */
		inline bool NkOmbreContact(const char *texteVariable, bool ssao, bool champConfig) noexcept {
			return !ssao && NkSsaoCentreTexel(texteVariable, champConfig);
		}

		/**
		 * @brief (22/12/2026, rendu-tr-socle-31) Un reglage de l'ombre de contact : la variable de mesure (NK_OMBRE_CONTACT_RAYON,
		 * _BIAIS, _FORCE : un reel positif ou nul) l'emporte sur le champ de la configuration.
		 * @param texteVariable Le texte de la variable de mesure (nullptr ou vide : absente).
		 * @param champConfig La valeur du champ de NkPostConfig.
		 * @return La valeur de la variable si c'est un réel positif ou nul, sinon celle du champ.
		 */
		inline float32 NkOmbreContactReglage(const char *texteVariable, float32 champConfig) noexcept {
			float32 v = 0.f;
			if (texteVariable && texteVariable[0] && NkLireReelSigne(texteVariable, v) && v >= 0.f)
				return v;
			return champConfig;
		}

	} // namespace renderer
} // namespace nkentseu
