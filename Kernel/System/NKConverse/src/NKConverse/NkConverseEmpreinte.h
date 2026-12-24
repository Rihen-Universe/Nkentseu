#pragma once
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkConverseEmpreinte.h — L'EMPREINTE SHA-256 D'UN FICHIER DE MODÈLE (19/12/2026, ilyana-partout-1).
//
// Le magasin de modèles (NkConverseMagasin.h) range les poids PAR LEUR EMPREINTE, comme Ollama
// (`blobs/sha256-<hex>`) : deux modèles qui partagent les mêmes poids ne les ont qu'une fois sur le disque,
// et un fichier déclaré ailleurs (F:\Rihen_Modeles, les blobs d'Ollama) est reconnu sans être copié.
// SHA-256 (FIPS 180-4), écrit ici sans bibliothèque standard ; le fichier se lit par morceaux de 1 Mio,
// donc un GGUF de 6 Go ne passe jamais en mémoire. Banc : tests/test_magasin.cpp (vecteurs du NIST).
// Contre-épreuve : NK_IA_MAGASIN_MUTATION=sha-faux fausse la dernière ronde ; les vecteurs doivent rougir.
// =============================================================================

/**
 * @file NkConverseEmpreinte.h
 * @brief L'empreinte SHA-256 d'un texte ou d'un fichier, sans bibliothèque externe.
 * @ingroup ConverseModule
 */
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"
#include "NKFileSystem/NkFile.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu::converse {

	/**
	 * @brief Le calcul en flux : Commencer, Ajouter autant de fois qu'il faut, Finir.
	 * (Nommé NkSha256Flux et non NkSha256 : NKCode a déjà sa classe nkcode::NkSha256, et un code qui ouvre les deux
	 * espaces de noms ne doit pas devenir ambigu.)
	 * @ingroup ConverseModule
	 * @note Exemple compilé : Docs/exemples/System/NKConverse/empreinte.cpp (le même texte par morceaux).
	 */
	struct NkSha256Flux {
			uint32 h[8] = {};
			uint8 bloc[64] = {};
			uint32 rempli = 0;
			uint64 total = 0;
			int32 rondes = 64; ///< 64 toujours ; 63 sous la contre-épreuve (lue UNE fois, dans Commencer)

			/**
			 * @brief Remet le calcul à zéro (valeurs initiales de SHA-256) avant une nouvelle empreinte.
			 * @note NK_IA_MAGASIN_MUTATION=sha-faux retire une ronde : c'est la contre-épreuve des bancs, jamais un
			 *       réglage.
			 */
			void Commencer() {
				// CONTRE-ÉPREUVE : une ronde de moins ; les vecteurs du NIST doivent rougir.
				const char *mut = env::GetEnvVar("NK_IA_MAGASIN_MUTATION");
				rondes = (mut && NkString(mut) == "sha-faux") ? 63 : 64;
				static const uint32 k0[8] = {0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au,
											 0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u};
				for (int32 i = 0; i < 8; ++i)
					h[i] = k0[i];
				rempli = 0;
				total = 0;
			}

			/**
			 * @brief Rotation à droite d'un mot de 32 bits.
			 * @param x le mot.
			 * @param n le nombre de bits (1 à 31).
			 * @return x tourné de n bits vers la droite.
			 */
			static uint32 Tourner(uint32 x, uint32 n) {
				return (x >> n) | (x << (32u - n));
			}

			/**
			 * @brief Mélange un bloc complet de 64 octets dans l'état du calcul.
			 * @param p le bloc de 64 octets.
			 */
			void Compresser(const uint8 *p) {
				static const uint32 k[64] = {
					0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u, 0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
					0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u, 0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
					0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu, 0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
					0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u, 0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
					0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u, 0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
					0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u, 0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
					0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u, 0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
					0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u, 0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u};
				uint32 w[64];
				for (int32 i = 0; i < 16; ++i)
					w[i] = (static_cast<uint32>(p[i * 4]) << 24) | (static_cast<uint32>(p[i * 4 + 1]) << 16) |
						   (static_cast<uint32>(p[i * 4 + 2]) << 8) | static_cast<uint32>(p[i * 4 + 3]);
				for (int32 i = 16; i < 64; ++i) {
					const uint32 s0 = Tourner(w[i - 15], 7) ^ Tourner(w[i - 15], 18) ^ (w[i - 15] >> 3);
					const uint32 s1 = Tourner(w[i - 2], 17) ^ Tourner(w[i - 2], 19) ^ (w[i - 2] >> 10);
					w[i] = w[i - 16] + s0 + w[i - 7] + s1;
				}
				uint32 a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
				for (int32 i = 0; i < rondes; ++i) {
					const uint32 S1 = Tourner(e, 6) ^ Tourner(e, 11) ^ Tourner(e, 25);
					const uint32 ch = (e & f) ^ ((~e) & g);
					const uint32 t1 = hh + S1 + ch + k[i] + w[i];
					const uint32 S0 = Tourner(a, 2) ^ Tourner(a, 13) ^ Tourner(a, 22);
					const uint32 maj = (a & b) ^ (a & c) ^ (b & c);
					const uint32 t2 = S0 + maj;
					hh = g;
					g = f;
					f = e;
					e = d + t1;
					d = c;
					c = b;
					b = a;
					a = t1 + t2;
				}
				h[0] += a;
				h[1] += b;
				h[2] += c;
				h[3] += d;
				h[4] += e;
				h[5] += f;
				h[6] += g;
				h[7] += hh;
			}

			/**
			 * @brief Ajoute des octets au calcul ; on peut l'appeler autant de fois qu'il faut.
			 * @param donnees les octets à ajouter.
			 * @param n leur nombre.
			 */
			void Ajouter(const void *donnees, usize n) {
				const uint8 *p = static_cast<const uint8 *>(donnees);
				total += static_cast<uint64>(n);
				while (n > 0) {
					if (rempli == 0 && n >= 64) {
						Compresser(p);
						p += 64;
						n -= 64;
						continue;
					}
					const usize place = static_cast<usize>(64u - rempli);
					const usize pris = n < place ? n : place;
					for (usize i = 0; i < pris; ++i)
						bloc[rempli + static_cast<uint32>(i)] = p[i];
					rempli += static_cast<uint32>(pris);
					p += pris;
					n -= pris;
					if (rempli == 64) {
						Compresser(bloc);
						rempli = 0;
					}
				}
			}

			/**
			 * @brief Termine le calcul (bourrage et longueur) et écrit l'empreinte.
			 * @param sortie reçoit les 32 octets de l'empreinte.
			 * @note Après Finir, appeler Commencer avant de calculer une autre empreinte.
			 */
			void Finir(uint8 sortie[32]) {
				const uint64 bits = total * 8u;
				const uint8 un = 0x80u;
				const uint8 zero = 0u;
				Ajouter(&un, 1);
				while (rempli != 56)
					Ajouter(&zero, 1);
				uint8 longueur[8];
				for (int32 i = 0; i < 8; ++i)
					longueur[i] = static_cast<uint8>((bits >> (56 - 8 * i)) & 0xffu);
				Ajouter(longueur, 8);
				for (int32 i = 0; i < 8; ++i) {
					sortie[i * 4] = static_cast<uint8>((h[i] >> 24) & 0xffu);
					sortie[i * 4 + 1] = static_cast<uint8>((h[i] >> 16) & 0xffu);
					sortie[i * 4 + 2] = static_cast<uint8>((h[i] >> 8) & 0xffu);
					sortie[i * 4 + 3] = static_cast<uint8>(h[i] & 0xffu);
				}
			}
	};

	/**
	 * @brief Écrit les 32 octets d'une empreinte en 64 chiffres hexadécimaux minuscules (la forme d'Ollama :
	 *        sha256-<hex>).
	 * @param d les 32 octets.
	 * @return le texte hexadécimal de 64 caractères.
	 */
	inline NkString NkSha256Hex(const uint8 d[32]) {
		static const char *chiffres = "0123456789abcdef";
		char t[65];
		for (int32 i = 0; i < 32; ++i) {
			t[i * 2] = chiffres[(d[i] >> 4) & 0x0f];
			t[i * 2 + 1] = chiffres[d[i] & 0x0f];
		}
		t[64] = '\0';
		return NkString(t);
	}

	/**
	 * @brief L'empreinte SHA-256 d'un texte en mémoire.
	 * @param t le début du texte.
	 * @param n sa longueur en octets.
	 * @return l'empreinte en hexadécimal minuscule.
	 * @note Exemple compilé : Docs/exemples/System/NKConverse/empreinte.cpp.
	 */
	inline NkString NkSha256Texte(const char *t, usize n) {
		NkSha256Flux s;
		s.Commencer();
		s.Ajouter(t, n);
		uint8 d[32];
		s.Finir(d);
		return NkSha256Hex(d);
	}

	/**
	 * @brief L'empreinte SHA-256 d'un fichier, lu par morceaux de 1 Mio (jamais en entier en mémoire).
	 * @param chemin le chemin du fichier.
	 * @param hex reçoit l'empreinte en hexadécimal minuscule (vide en cas d'échec).
	 * @param taille reçoit le nombre d'octets lus.
	 * @return false si le fichier ne s'ouvre pas.
	 */
	inline bool NkSha256Fichier(const char *chemin, NkString &hex, int64 &taille) {
		hex = NkString();
		taille = 0;
		NkFile f(chemin, NkFileMode::NK_READ_BINARY);
		if (!f.IsOpen())
			return false;
		const usize morceau = static_cast<usize>(1u << 20);
		uint8 *tampon = new uint8[morceau];
		NkSha256Flux s;
		s.Commencer();
		for (;;) {
			const usize lu = f.Read(tampon, morceau);
			if (lu == 0)
				break;
			s.Ajouter(tampon, lu);
			taille += static_cast<int64>(lu);
			if (lu < morceau)
				break;
		}
		delete[] tampon;
		f.Close();
		uint8 d[32];
		s.Finir(d);
		hex = NkSha256Hex(d);
		return true;
	}

} // namespace nkentseu::converse
