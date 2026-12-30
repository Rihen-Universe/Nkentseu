/**
 * @file NkVp8BoolDecoder.h
 * @brief Décodeur booléen VP8 (RFC 6386 § 7.3), sur lequel repose toute la lecture d'un
 *        flux VP8 : en-têtes, modes, vecteurs de mouvement et coefficients.
 * @details (12/12/2026) Descendu de NKMedia/Codecs/Video/VP8 vers NKImage/Codecs/VP8 : une image
 *          WebP avec pertes EST une image clé VP8, et NKMedia dépend de NKImage, pas l'inverse.
 *          Les vidéos s'en servent toujours, par les en-têtes de renvoi restés dans NKMedia.
 *
 *          Décodeur booléen (arithmétique binaire) VP8 : RFC 6386 §7.3 "Boolean Entropy
 *          Decoder". C'est l'épine dorsale de TOUT le bitstream VP8 (en-têtes ET résidus) :
 *          contrairement à la CABAC H.264 (machine à états + tables de transition par
 *          contexte), le décodeur booléen VP8 est un simple codeur arithmétique binaire à
 *          probabilité EXPLICITE (0..255) fournie par l'appelant à chaque appel : pas de
 *          table d'état à transcrire, donc bien moins de surface pour un bug de table
 *          (leçon des ×5 bugs de table du décodeur H.264, voir ROADMAP).
 *
 *          Utilisé pour : tous les indicateurs d'en-tête (key_frame, dimensions,
 *          segmentation, filtre de boucle, quantification…), les modes de prédiction
 *          (arbres de probabilités, §8.2 GetTree), les vecteurs de mouvement, et les
 *          coefficients résiduels (tokens DCT, contexte par catégorie).
 *
 *          Header-only, zero-STL, namespace nkentseu::media.
 * @ingroup NKImage
 * @note Entièrement dans l'en-tête, sans bibliothèque standard.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKIMAGE_NKVP8BOOLDECODER_H__
#define __NKENTSEU_NKIMAGE_NKVP8BOOLDECODER_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace media {

		// Nœud d'arbre de probabilités (§8.2) : un indice négatif = feuille (valeur =
		// -indice), un indice positif = nœud interne (indice dans le même tableau).
		// Convention RFC : les tables sont des tableaux de int8, deux entrées par nœud
		// (branche 0 / branche 1).
		/**
		 * @struct NkVp8BoolDecoder
		 * @brief Décodeur booléen VP8 (RFC 6386 § 7.3) : décodeur arithmétique binaire à probabilité explicite, qui lit
		 * tout le flux VP8 (en-têtes, modes, vecteurs, coefficients).
		 *
		 * Ne possède pas son tampon (il doit vivre plus longtemps que le décodeur). Un décodeur par fil ; plusieurs
		 * décodeurs sur des tampons différents sont indépendants.
		 */
		struct NkVp8BoolDecoder {
				const uint8 *buf = nullptr; ///< Données compressées (non possédées)
				usize size = 0; ///< Taille des données, en octets
				usize pos = 0;	  ///< prochain octet à consommer
				uint32 value = 0; ///< accumulateur (16 bits utiles, marge pour le décalage)
				uint32 range = 255; ///< Largeur courante de l'intervalle du codeur arithmétique
				int32 bitCount = 0; ///< nb de décalages avant de recharger un octet

				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkVp8BoolDecoder() = default;

				/// @brief Prépare le décodage d'une partition.
				/// @param d Données compressées, qui doivent vivre aussi longtemps que le décodeur.
				/// @param n Taille des données, en octets.
				NkVp8BoolDecoder(const uint8 *d, usize n) {
					Init(d, n);
				}

				// Nombre d'octets demandés AU-DELÀ de la fin du tampon. Le décodeur booléen lit
				// structurellement ~2 octets d'avance (pré-chargement à l'init + renormalisation),
				// donc une valeur de 1-2 en fin de partition est NORMALE et n'indique pas une
				// erreur. En revanche une valeur qui s'envole signale un désalignement du
				// bitstream. ⚠️ Indispensable comme contrôle : `pos` seul est plafonné à `size`
				// (voir NextByte), donc `pos == size` NE distingue PAS "tout consommé" de
				// "consommé puis débordé silencieusement".
				/// @brief Octets lus au-delà de la fin des données ; une valeur qui s'envole signale un flux désaligné
				int32 overreadBytes = 0;

				/**
				 * @fn NextByte
				 * @brief Lit l'octet suivant du tampon.
				 * @return L'octet lu ; 0 au-delà de la fin (comportement standard), en comptant le dépassement dans
				 *         overreadBytes.
				 */
				uint8 NextByte() {
					if (pos < size)
						return buf[pos++];
					++overreadBytes;
					return 0; // 0 au-delà de la fin (comportement standard)
				}

				/**
				 * @fn Init
				 * @brief Place le décodeur au début d'une partition et précharge ses deux premiers octets.
				 * @param d Début de la partition, non copiée.
				 * @param n Taille de la partition en octets.
				 */
				void Init(const uint8 *d, usize n) {
					buf = d;
					size = n;
					pos = 0;
					overreadBytes = 0;
					value = ((uint32)NextByte() << 8);
					value |= NextByte();
					range = 255;
					bitCount = 0;
				}

				/**
				 * @fn GetBool
				 * @brief Décode UN bit sachant P(bit = 0) = probability / 256 (§ 7.3 bool_get).
				 * @param probability Probabilité du zéro, de 0 à 255, en 256es.
				 * @return Le bit décodé, 0 ou 1.
				 */
				int32 GetBool(int32 probability) {
					const uint32 split = 1u + (((range - 1u) * (uint32)probability) >> 8);
					const uint32 SPLIT = split << 8;
					int32 bit;
					if (value >= SPLIT) {
						bit = 1;
						range -= split;
						value -= SPLIT;
					} else {
						bit = 0;
						range = split;
					}
					while (range < 128u) {
						value <<= 1;
						range <<= 1;
						if (++bitCount == 8) {
							bitCount = 0;
							value |= NextByte();
						}
					}
					return bit;
				}

				/**
				 * @fn GetFlag
				 * @brief Décode un bit non biaisé (probabilité 1/2) : les indicateurs simples de l'en-tête.
				 * @return Le bit décodé, 0 ou 1.
				 */
				int32 GetFlag() {
					return GetBool(128);
				}

				/**
				 * @fn GetLiteral
				 * @brief Décode L(n) : n bits non biaisés, poids fort en premier (§ 9.1, littéraux d'en-tête).
				 * @param n Nombre de bits, de 0 à 32.
				 * @return La valeur non signée lue.
				 */
				uint32 GetLiteral(int32 n) {
					uint32 v = 0;
					for (int32 i = 0; i < n; ++i)
						v = (v << 1) | (uint32)GetFlag();
					return v;
				}

				/**
				 * @fn GetSignedLiteral
				 * @brief Décode un littéral signé : magnitude sur n bits PUIS un bit de signe (1 = négatif).
				 *
				 * Convention utilisée pour delta_q, les ajustements de segmentation, etc.
				 * @param n Nombre de bits de la magnitude.
				 * @return La valeur signée.
				 */
				int32 GetSignedLiteral(int32 n) {
					const int32 mag = (int32)GetLiteral(n);
					return GetFlag() ? -mag : mag;
				}

				/**
				 * @fn GetFlagged
				 * @brief Décode une valeur optionnelle : un bit de présence PUIS, s'il vaut 1, la valeur sur n bits.
				 *
				 * Motif très fréquent dans l'en-tête (probabilités mises à jour « si et seulement si » un bit précède).
				 * @param n Nombre de bits de la valeur.
				 * @param outValue Reçoit la valeur si elle est présente ; inchangée sinon.
				 * @return true si la valeur était présente.
				 */
				bool GetFlagged(int32 n, int32 &outValue) {
					if (GetFlag()) {
						outValue = (int32)GetLiteral(n);
						return true;
					}
					return false;
				}

				/**
				 * @fn GetTree
				 * @brief Décode un symbole en descendant un arbre binaire de probabilités (§ 8.2).
				 * @param tree Paires (branche 0, branche 1) : une valeur > 0 est l'indice du nœud suivant, une valeur
				 * <= 0 est une feuille dont le symbole vaut -valeur.
				 * @param probs Une probabilité par nœud INTERNE, à l'indice (indice du nœud) / 2.
				 * @param start Indice du nœud de départ (0 = la racine).
				 * @return Le symbole de la feuille atteinte.
				 */
				int32 GetTree(const int8 *tree, const uint8 *probs, int32 start = 0) {
					int32 i = start;
					while ((i = tree[i + GetBool(probs[i >> 1])]) > 0) {
					}
					return -i;
				}

				/**
				 * @fn GetOptionalSignedLiteral
				 * @brief Décode le motif « présence puis valeur signée » : 1 bit de présence, puis magnitude sur n bits
				 * et signe.
				 *
				 * Utilisé partout dans l'en-tête compressé (deltas de quantification § 9.6, segmentation § 9.3, deltas
				 * du filtre de boucle § 9.4).
				 * @param n Nombre de bits de la magnitude.
				 * @return La valeur signée, ou 0 si elle est absente.
				 */
				int32 GetOptionalSignedLiteral(int32 n) {
					if (!GetFlag())
						return 0;
					const int32 mag = (int32)GetLiteral(n);
					return GetFlag() ? -mag : mag;
				}

				/**
				 * @fn Eof
				 * @brief Dit, de façon approchée, si la partition est épuisée.
				 * @return true quand tous les octets ont été chargés et qu'aucun bit n'attend dans l'accumulateur ;
				 * pour savoir si la lecture a DÉPASSÉ la fin, lire overreadBytes.
				 */
				bool Eof() const {
					return pos >= size && bitCount == 0; // heuristique : plus d'octets neufs à charger
				}
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKIMAGE_NKVP8BOOLDECODER_H__
