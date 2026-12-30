// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKREADREAL_H__
#define __NKENTSEU_NKRENDERER_NKREADREAL_H__
/**
 * @file NkReadReal.h
 * @brief Le lecteur de réels des réglages du rendu lus dans l'environnement, sans la bibliothèque standard (il
 *        remplace atof et atoi).
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 */
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PostProcess/NkReadReal.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// (02/12/2026) LE LECTEUR DE REELS des reglages du rendu (variables d'environnement lues par
// env::GetEnvVar), sans la bibliotheque standard : il remplace atof et atoi dans NkPostProcessStack.cpp (le TAA
// agrandissant, RunTAAUInPass) et NkRendererImpl.cpp (les reglages des reflets, NkSsrReglage). Banc :
// Tests\temps_reel_realiste\outils\banc_lire_reel.cpp (chaque texte contre la valeur de (float32)atof, ecrite en bits).
// -----------------------------------------------------------------------------

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace renderer {

		/**
		 * @brief Lit un reel signe dans un texte : « -1 », « 0.2 », « 0,2 » (la virgule francaise), « 1e-3 », « +4 ».
		 * @param v Le texte ; nullptr ou vide : faux. Les espaces et tabulations de tete sont sautes (comme atof).
		 * @param out Le reel lu ; ecrit SEULEMENT en cas de succes (la valeur par defaut de l'appelant reste sinon).
		 * @return Vrai si TOUT le texte est un reel ; faux sinon (« abc », « 1.5x », « - »).
		 * @note Le meme resultat, au bit, que (float32)atof(v) pour un texte bien forme d'au plus 15 chiffres
		 *       significatifs et d'exposant decimal entre -22 et +22 : la mantisse entiere et la puissance de 10 sont
		 *       exactes en float64, leur quotient (ou produit) est donc arrondi au plus pres, comme strtod, puis
		 * converti en float32 comme le faisait le transtypage. Au-dela (plus de chiffres, exposants extremes), le
		 * resultat peut differer de atof au dernier bit pres ; les chiffres au-dela du 18e sont comptes, pas lus.
		 *       Differences voulues avec atof : un texte qui n'est pas un reel ne vaut plus 0 (faux est rendu) ; la
		 *       virgule est acceptee comme separateur decimal ; « inf » et « nan » ne sont pas lus.
		 *       Sans etat, sans allocation : appelable de plusieurs fils et a chaque image.
		 */
		inline bool NkReadSignedReal(const char *v, float32 &out) noexcept {
			if (!v)
				return false;
			const char *c = v;
			while (*c == ' ' || *c == '\t')
				++c;
			bool negatif = false;
			if (*c == '-' || *c == '+') {
				negatif = (*c == '-');
				++c;
			}
			uint64 mantisse = 0u; // les chiffres significatifs lus, en entier
			int32 exposant = 0;	  // la puissance de 10 qui multiplie la mantisse
			bool chiffre = false, comma = false;
			for (; *c; ++c) {
				if (*c >= '0' && *c <= '9') {
					chiffre = true;
					if (mantisse < 100000000000000000ull) { // 1e17 : un chiffre de plus tient dans 64 bits
						mantisse = mantisse * 10u + (uint64)(*c - '0');
						if (comma)
							--exposant;
					} else if (!comma)
						++exposant; // un chiffre de la partie entiere au-dela de la precision : compte, pas lu
				} else if ((*c == '.' || *c == ',') && !comma)
					comma = true;
				else
					break;
			}
			if (!chiffre)
				return false;
			if (*c == 'e' || *c == 'E') {
				++c;
				bool expNegatif = false;
				if (*c == '-' || *c == '+') {
					expNegatif = (*c == '-');
					++c;
				}
				if (*c < '0' || *c > '9')
					return false;
				int32 e = 0;
				for (; *c >= '0' && *c <= '9'; ++c)
					if (e < 10000)
						e = e * 10 + (int32)(*c - '0');
				exposant += expNegatif ? -e : e;
			}
			if (*c)
				return false; // un reste qui n'est pas un reel
			float64 r = 0.0;
			if (mantisse != 0u) {
				r = (float64)mantisse;
				int32 e = exposant < 0 ? -exposant : exposant;
				if (e > 400)
					e = 400; // au-dela, le float64 deborde ou s'annule de toute facon
				float64 p = 1.0;
				while (e > 0) { // 10^e exact jusqu'a 10^22
					p *= 10.0;
					--e;
				}
				r = exposant < 0 ? r / p : r * p;
			}
			out = (float32)(negatif ? -r : r);
			return true;
		}

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKREADREAL_H__
