/**
 * @file NkDeflate.cpp
 * @brief NkDeflate : la décompression inflate (RFC 1951, enveloppe zlib RFC 1950) et la compression deflate
 *        en blocs stockés, avec la somme Adler-32.
 * @note L'inflate est adapté de stb_image v2.16 (Sean Barrett, domaine public) : lecture des bits par le bit
 *       de poids faible, table rapide indexée directement, chemin lent par bitrev16 (voir NkImage.cpp,
 *       @inflate_correctness).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKImage/Core/NkImage.h"
#include "NKImage/Core/NkImageMemory.h" // NkImageCopyBytes, NkImageSetBytes

namespace nkentseu {
	using namespace nkentseu::memory;

	// =========================================================================
	//  §4  NkDeflate — tables statiques DEFLATE (RFC 1951)
	//      Ces tables sont des constantes de la norme, elles ne changent jamais.
	// =========================================================================

	/**
	 * kLenBase[i] : longueur de base pour les codes de longueur 257+i.
	 * RFC 1951, section 3.2.5, tableau 1.
	 * Les codes 257–285 encodent des longueurs de 3 à 258 octets.
	 */
	const uint16 NkDeflate::kLenBase[29] = {3,	4,	5,	6,	7,	8,	9,	10, 11,	 13,  15,  17,	19,	 23, 27,
											31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};

	/**
	 * kLenExtra[i] : nombre de bits supplémentaires à lire pour affiner la longueur.
	 * Correspond à kLenBase[i].
	 */
	const uint8 NkDeflate::kLenExtra[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2,
											2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};

	/**
	 * kDistBase[i] : distance de base pour les codes de distance 0–29.
	 * RFC 1951, section 3.2.5, tableau 2.
	 * Les distances vont de 1 à 32768 octets en arrière dans le flux déjà décodé.
	 */
	const uint16 NkDeflate::kDistBase[30] = {1,	   2,	 3,	   4,	 5,	   7,	 9,	   13,	  17,	 25,
											 33,   49,	 65,   97,	 129,  193,	 257,  385,	  513,	 769,
											 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};

	/**
	 * kDistExtra[i] : bits supplémentaires pour affiner la distance.
	 */
	const uint8 NkDeflate::kDistExtra[30] = {0, 0, 0, 0, 1, 1, 2, 2,  3,  3,  4,  4,  5,  5,  6,
											 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};

	/**
	 * kCLOrder[19] : ordre de lecture des longueurs CL dans un bloc dynamique.
	 * RFC 1951 : l'ordre spécial minimise les codes les plus fréquents (16, 17, 18).
	 */
	const uint8 NkDeflate::kCLOrder[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};

	/**
	 * kZDefLen[288] : longueurs de codes pour les symboles littéraux/longueur
	 * dans un bloc à codes fixes (BTYPE=01, RFC 1951 section 3.2.6).
	 * Symboles 0–143   → 8 bits
	 * Symboles 144–255 → 9 bits
	 * Symboles 256–279 → 7 bits
	 * Symboles 280–287 → 8 bits
	 */
	const uint8 NkDeflate::kZDefLen[288] = {
		8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
		8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
		8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
		8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
		9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9,
		9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9,
		9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9,
		9, 9, 9, 9, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 8, 8, 8, 8, 8, 8, 8, 8};

	/**
	 * kZDefDist[32] : longueurs de codes pour les codes de distance fixes.
	 * Tous sur 5 bits (RFC 1951).
	 */
	const uint8 NkDeflate::kZDefDist[32] = {5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
											5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5};

	// =========================================================================
	//  §5  NkDeflate — inflate LSB-first (algorithme stb_image v2.16 exact)
	//
	//  DEFLATE est un format bit-serial LSB-first :
	//    - Les bits d'un octet sont lus du LSB vers le MSB.
	//    - Le registre d'accumulation `bits` contient les bits dans l'ordre
	//      d'arrivée : bit 0 du registre = prochain bit à consommer.
	//    - L'index dans la fast table Huffman = les FAST premiers bits du
	//      registre, qui correspondent au code Huffman bit-reversed.
	// =========================================================================

	// -------------------------------------------------------------------------
	//  5.1  Utilitaire bit-reverse (identique à stbi__bit_reverse)
	// -------------------------------------------------------------------------

	/**
	 * Renverse les 16 bits de poids faible de `n`.
	 * Utilisé par zBuildH (construction de la LUT fast) et zDecode (slow path).
	 * Algorithme : échange par paires de bits croissantes (butterfly).
	 */
	static int32 nkBR16(int32 n) noexcept {
		n = ((n & 0xAAAA) >> 1) | ((n & 0x5555) << 1);
		n = ((n & 0xCCCC) >> 2) | ((n & 0x3333) << 2);
		n = ((n & 0xF0F0) >> 4) | ((n & 0x0F0F) << 4);
		n = ((n & 0xFF00) >> 8) | ((n & 0x00FF) << 8);
		return n;
	}

	/**
	 * Renverse les `bits` premiers bits de `v`.
	 * Utilisé lors de la construction de la fast table : pour un code canonique
	 * `v` de longueur `bits`, l'index dans la fast table est nkBR(v, bits).
	 */
	static int32 nkBR(int32 v, int32 bits) noexcept {
		return nkBR16(v) >> (16 - bits);
	}

	// -------------------------------------------------------------------------
	//  5.2  Primitives de décodage de bits
	// -------------------------------------------------------------------------

	/**
	 * Remplit le registre de bits `z.bits` depuis le flux compressé.
	 * On accumule au moins 25 bits valides (suffisant pour un code Huffman max
	 * de 15 bits + 10 bits d'extras de distance).
	 *
	 * Accumulation LSB-first :
	 *   bits |= byte << nbits
	 * Le prochain bit à lire est toujours dans le bit 0 de z.bits.
	 *
	 * En cas de fin de flux prématurée, z.err=true est positionné.
	 */
	void NkDeflate::zFill(ZBuf &z) noexcept {
		// On continue tant qu'il reste de la place dans le registre 32 bits
		while (z.nbits <= 24) {
			if (z.pos >= z.size) {
				// Fin du flux d'octets : ce N'EST PAS une erreur en soi. Les
				// derniers symboles (dont le code 256 de fin de bloc) sont
				// peut-etre deja dans le registre — un flux BRUT (entree ZIP,
				// corps gzip) se termine a l'octet pres, sans les 4 octets
				// d'Adler-32 qui, sur un flux zlib, servaient ici de marge
				// silencieuse. On complete donc par des zeros, bornes : si le
				// decodage consomme au-dela, le flux etait reellement tronque
				// et un code invalide declenchera l'erreur ou on la force.
				// (Ce defaut declarait faux un decodage entierement produit :
				// tout gzip valide etait rejete, et sans doute une partie des
				// archives ZIP du chantier bibliotheque.)
				if (z.eofZeros >= 4) {
					z.err = true;
					return;
				}
				++z.eofZeros;
				z.nbits += 8; // huit bits a zero
				continue;
			}
			// Accumulation LSB-first : le nouvel octet occupe les bits [nbits..nbits+7]
			z.bits |= uint32(z.data[z.pos++]) << z.nbits;
			z.nbits += 8;
		}
	}

	/**
	 * Extrait et consomme `n` bits depuis le registre (LSB-first).
	 * Remplit le registre si nécessaire via zFill().
	 *
	 * @param n  Nombre de bits à extraire (0..25).
	 * @return   Les `n` bits de poids faible du registre avant consommation.
	 */
	uint32 NkDeflate::zBits(ZBuf &z, int32 n) noexcept {
		if (!n)
			return 0;
		if (z.nbits < n)
			zFill(z);						 // garantit nbits >= n
		uint32 v = z.bits & ((1u << n) - 1); // masque les n bits LSB
		z.bits >>= n;						 // consomme en décalant vers le bas
		z.nbits -= n;
		return v;
	}

	// -------------------------------------------------------------------------
	//  5.3  Construction des tables Huffman canoniques
	// -------------------------------------------------------------------------

	/**
	 * Construit une table de décodage Huffman depuis la liste des longueurs `szList`.
	 *
	 * Structure duale :
	 *  1. Fast table (h.fast[1<<FAST]) : pour les codes <= FAST(=9) bits,
	 *     indexée directement par les FAST bits LSB du registre (= code bit-reversed).
	 *     Valeur : (longueur << 9) | symbole, ou 0 si non utilisé.
	 *  2. Slow table (firstcode, maxcode, firstsym, sizes, values) :
	 *     pour les codes > FAST bits, utilise maxcode[] pré-shifté pour
	 *     comparer avec le bit-reverse des 16 bits LSB du registre.
	 *
	 * @param h       Table à initialiser.
	 * @param szList  Longueurs de code pour chaque symbole (0 = symbole absent).
	 * @param num     Nombre de symboles (taille de szList).
	 * @return false si la liste est invalide (trop de codes pour une longueur donnée).
	 */
	bool NkDeflate::zBuildH(ZHuff &h, const uint8 *szList, int32 num) noexcept {
		int32 i, k = 0, code;
		int32 nc[16];	 // compteur de codes courant par longueur (pour l'assignation)
		int32 sizes[17]; // nombre de codes pour chaque longueur 0..16

		// Zéro-init des structures de sortie
		NkImageSetBytes(sizes, 0, sizeof(sizes));
		NkImageSetBytes(h.fast, 0, sizeof(h.fast));

		// Passe 1 : compte les symboles par longueur de code
		for (i = 0; i < num; ++i) {
			if (szList[i])
				++sizes[szList[i]];
		}
		sizes[0] = 0; // les symboles de longueur 0 n'ont pas de code

		// Validation : on ne peut pas avoir plus de 2^l codes de longueur l
		for (i = 1; i < 16; ++i) {
			if (sizes[i] > (1 << i)) {
				NkImageSetBytes(&h, 0, sizeof(h));
				return false;
			}
		}

		// Passe 2 : assigne les codes canoniques (algorithme RFC 1951)
		// et calcule firstcode[], firstsym[], maxcode[] pour le slow path.
		code = 0;
		for (i = 1; i < 16; ++i) {
			nc[i] = code; // premier code pour cette longueur
			h.firstcode[i] = uint16(code);
			h.firstsym[i] = uint16(k); // premier index dans sizes[]/values[]
			code += sizes[i];
			if (sizes[i] && code - 1 >= (1 << i)) {
				// Dépassement de capacité : liste invalide
				NkImageSetBytes(&h, 0, sizeof(h));
				return false;
			}
			// maxcode[i] pré-shifté de (16-i) bits pour le slow path :
			// la comparaison se fait avec le registre bit-reversed sur 16 bits.
			h.maxcode[i] = code << (16 - i);
			code <<= 1; // décalage pour la longueur suivante
			k += sizes[i];
		}
		h.maxcode[16] = 0x10000; // sentinelle (aucun code de longueur > 15)

		// Passe 3 : remplit la fast table et les tableaux sizes[]/values[]
		for (i = 0; i < num; ++i) {
			int32 s = szList[i];
			if (!s)
				continue; // symbole absent

			// Position de ce symbole dans les tableaux triés par code
			int32 c = nc[s] - h.firstcode[s] + h.firstsym[s];
			uint16 fv = uint16((s << 9) | i); // (longueur << 9) | symbole

			h.sizes[c] = uint8(s);
			h.values[c] = uint16(i);

			// Remplit la fast table si le code est assez court
			if (s <= ZHuff::FAST) {
				// L'index dans la fast table est le code Huffman bit-reversed
				// (car le registre stocke les bits dans l'ordre LSB-first,
				//  ce qui correspond au code bit-reversed).
				int32 j = nkBR(nc[s], s);
				while (j < (1 << ZHuff::FAST)) {
					h.fast[j] = fv;
					j += (1 << s); // toutes les entrées qui partagent ce préfixe
				}
			}
			++nc[s]; // prochain code pour cette longueur
		}
		return true;
	}

	// -------------------------------------------------------------------------
	//  5.4  Décodage d'un symbole Huffman
	// -------------------------------------------------------------------------

	/**
	 * Décode un symbole Huffman depuis le registre de bits.
	 *
	 * Fast path O(1) : si les FAST bits LSB du registre donnent une entrée
	 * valide dans h.fast[], on consomme directement le code et retourne le symbole.
	 *
	 * Slow path O(longueur) : pour les codes > FAST bits, on bit-reverse les
	 * 16 bits LSB et on cherche la longueur par comparaison avec maxcode[].
	 * Puis on retrouve le symbole dans values[] via firstsym[].
	 *
	 * @return Symbole décodé (0..287 pour littéraux/longueurs, 0..29 pour distances),
	 *         ou -1 si erreur (code invalide ou fin de flux).
	 */
	int32 NkDeflate::zDecode(ZBuf &z, const ZHuff &h) noexcept {
		// Garantit au moins 16 bits valides pour le slow path
		if (z.nbits < 16)
			zFill(z);

		// ── Fast path : O(1) pour les codes <= FAST bits ──────────────────────
		// Les FAST bits LSB du registre = le code Huffman bit-reversed
		// (car DEFLATE est LSB-first et la fast table est indexée par bit-reverse).
		uint16 fv = h.fast[z.bits & ((1 << ZHuff::FAST) - 1)];
		if (fv) {
			int32 s = fv >> 9; // longueur du code
			z.bits >>= s;
			z.nbits -= s;
			return fv & 511; // symbole (9 bits de poids faible)
		}

		// ── Slow path : O(longueur) pour les codes > FAST bits ────────────────
		// On bit-reverse les 16 bits LSB du registre pour obtenir le code
		// dans l'espace canonique (MSB-first).
		int32 k = nkBR16(int32(z.bits & 0xFFFF));
		int32 s;
		for (s = ZHuff::FAST + 1;; ++s) {
			if (k < h.maxcode[s])
				break; // longueur trouvée
		}
		if (s == 16) {
			// Aucune longueur valide trouvée : code invalide
			z.err = true;
			return -1;
		}
		{
			// Index du symbole dans le tableau trié
			int32 b = (k >> (16 - s)) - h.firstcode[s] + h.firstsym[s];
			if (b < 0 || b >= 288 || h.sizes[b] != s) {
				z.err = true;
				return -1;
			}
			z.bits >>= s;
			z.nbits -= s;
			return h.values[b];
		}
	}

	// -------------------------------------------------------------------------
	//  5.5  Décodage d'un bloc Huffman (types 1 et 2)
	// -------------------------------------------------------------------------

	/**
	 * Décode le contenu d'un bloc Huffman (fixed ou dynamic) jusqu'au
	 * code fin de bloc (symbole 256).
	 *
	 * Les symboles < 256 sont copiés tels quels dans le buffer de sortie.
	 * Les symboles 257–285 encodent des paires (longueur, distance) qui
	 * référencent une copie dans les données déjà décodées (LZ77).
	 *
	 * @param zl  Table Huffman des littéraux/longueurs.
	 * @param zd  Table Huffman des distances.
	 */
	bool NkDeflate::zHuffBlock(ZBuf &z, const ZHuff &zl, const ZHuff &zd) noexcept {
		for (;;) {
			int32 sym = zDecode(z, zl);
			if (z.err || sym < 0)
				return false;

			if (sym < 256) {
				// ── Littéral : copie directe dans le buffer de sortie ──────────
				if (z.outPos >= z.outCap) {
					z.err = true;
					return false;
				}
				z.out[z.outPos++] = uint8(sym);

			} else if (sym == 256) {
				// ── Fin de bloc ────────────────────────────────────────────────
				return true;

			} else {
				// ── Référence arrière LZ77 : copie (longueur, distance) ────────
				int32 li = sym - 257; // index dans kLenBase[]
				if (li < 0 || li >= 29) {
					z.err = true;
					return false;
				}
				uint32 len = kLenBase[li] + zBits(z, kLenExtra[li]);

				int32 ds = zDecode(z, zd); // code de distance
				if (z.err || ds < 0 || ds >= 30) {
					z.err = true;
					return false;
				}
				uint32 dist = kDistBase[ds] + zBits(z, kDistExtra[ds]);

				// Vérification de cohérence : la référence doit pointer dans
				// les données déjà décodées (pas avant le début du buffer).
				if (z.outPos < dist) {
					z.err = true;
					return false;
				}
				if (z.outPos + len > z.outCap) {
					z.err = true;
					return false;
				}

				// Copie octets par octets (la source peut chevaucher la dest
				// quand dist < len, ce qui est valide en DEFLATE).
				for (uint32 i = 0; i < len; ++i) {
					z.out[z.outPos] = z.out[z.outPos - dist];
					++z.outPos;
				}
			}
		}
	}

	// -------------------------------------------------------------------------
	//  5.6  Bloc non compressé (BTYPE = 00)
	// -------------------------------------------------------------------------

	/**
	 * Décode un bloc stored (non compressé).
	 *
	 * Structure d'un bloc stored :
	 *   - Alignement sur octet (jette les bits restants du bloc courant)
	 *   - LEN  : longueur sur 2 octets little-endian
	 *   - NLEN : complément 1 de LEN (vérification d'intégrité)
	 *   - LEN octets de données verbatim
	 *
	 * ATTENTION : zFill() peut avoir préchargé des octets du flux dans le
	 * registre z.bits. Il faut reculer le pointeur z.pos pour les "rendre".
	 */
	bool NkDeflate::zStored(ZBuf &z) noexcept {
		// Jette les bits partiels pour s'aligner sur l'octet suivant
		if (z.nbits & 7)
			zBits(z, z.nbits & 7);

		// Rend les octets préchargés dans le registre (zFill en avance trop)
		{
			int32 extra = z.nbits / 8;
			if (int32(z.pos) >= extra)
				z.pos -= extra;
		}
		// Le registre est maintenant vide
		z.bits = 0;
		z.nbits = 0;

		// Lecture de LEN et NLEN
		if (z.pos + 4 > z.size) {
			z.err = true;
			return false;
		}
		uint16 len = z.data[z.pos] | (uint16(z.data[z.pos + 1]) << 8);
		z.pos += 2;
		uint16 nlen = z.data[z.pos] | (uint16(z.data[z.pos + 1]) << 8);
		z.pos += 2;

		// Vérification LEN ^ NLEN == 0xFFFF
		if (uint16(len ^ nlen) != 0xFFFF) {
			z.err = true;
			return false;
		}

		// Vérification des bornes source et destination
		if (z.pos + len > z.size) {
			z.err = true;
			return false;
		}
		if (z.outPos + len > z.outCap) {
			z.err = true;
			return false;
		}

		// Copie verbatim des données non compressées
		NkImageCopyBytes(z.out + z.outPos, z.data + z.pos, len);
		z.pos += len;
		z.outPos += len;
		return true;
	}

	// -------------------------------------------------------------------------
	//  5.7  Bloc à codes fixes (BTYPE = 01)
	// -------------------------------------------------------------------------

	/**
	 * Décode un bloc à codes Huffman fixes (RFC 1951 section 3.2.6).
	 * Les tables de décodage sont construites à partir des longueurs
	 * kZDefLen (288 symboles littéraux/longueurs) et kZDefDist (32 distances).
	 */
	bool NkDeflate::zFixed(ZBuf &z) noexcept {
		ZHuff zl, zd;
		if (!zBuildH(zl, kZDefLen, 288)) {
			z.err = true;
			return false;
		}
		if (!zBuildH(zd, kZDefDist, 32)) {
			z.err = true;
			return false;
		}
		return zHuffBlock(z, zl, zd);
	}

	// -------------------------------------------------------------------------
	//  5.8  Bloc à codes dynamiques (BTYPE = 10)
	// -------------------------------------------------------------------------

	/**
	 * Décode un bloc à codes Huffman dynamiques (RFC 1951 section 3.2.7).
	 *
	 * En-tête dynamique :
	 *   - HLIT  (5 bits) : nombre de codes littéraux/longueur - 257
	 *   - HDIST (5 bits) : nombre de codes de distance - 1
	 *   - HCLEN (4 bits) : nombre de longueurs de la table CL - 4
	 *
	 * Étape 1 : on lit HCLEN longueurs pour construire la table CL (code-length).
	 * Étape 2 : on utilise la table CL pour décoder HLIT+HDIST longueurs
	 *           qui définissent les tables litérales et de distance.
	 * Étape 3 : décodage du contenu avec zHuffBlock().
	 */
	bool NkDeflate::zDynamic(ZBuf &z) noexcept {
		int32 hlit = int32(zBits(z, 5)) + 257; // [257..286]
		int32 hdist = int32(zBits(z, 5)) + 1;  // [1..32]
		int32 hclen = int32(zBits(z, 4)) + 4;  // [4..19]
		if (z.err)
			return false;

		// ── Étape 1 : table CL (code-length, pour décoder les autres tables) ──
		uint8 clen[19] = {};
		for (int32 i = 0; i < hclen; ++i) {
			clen[kCLOrder[i]] = uint8(zBits(z, 3));
		}
		ZHuff zc;
		if (!zBuildH(zc, clen, 19)) {
			z.err = true;
			return false;
		}

		// ── Étape 2 : décodage de HLIT+HDIST longueurs ─────────────────────
		uint8 lens[320] = {}; // 286 + 32 max
		int32 n = 0, total = hlit + hdist;
		while (n < total && !z.err) {
			int32 c = zDecode(z, zc);
			if (z.err || c < 0)
				return false;

			if (c < 16) {
				// Longueur directe
				lens[n++] = uint8(c);
			} else if (c == 16) {
				// Répétition de la longueur précédente, 3..6 fois
				if (n == 0) {
					z.err = true;
					return false;
				}
				int32 r = int32(zBits(z, 2)) + 3;
				uint8 p = lens[n - 1];
				while (r-- && n < total)
					lens[n++] = p;
			} else if (c == 17) {
				// Zéros répétés, 3..10 fois
				int32 r = int32(zBits(z, 3)) + 3;
				while (r-- && n < total)
					lens[n++] = 0;
			} else { // c == 18
				// Zéros répétés, 11..138 fois
				int32 r = int32(zBits(z, 7)) + 11;
				while (r-- && n < total)
					lens[n++] = 0;
			}
		}

		// ── Étape 3 : construction des tables litérale et de distance ─────────
		ZHuff zl, zd;
		if (!zBuildH(zl, lens, hlit)) {
			z.err = true;
			return false;
		}
		if (!zBuildH(zd, lens + hlit, hdist)) {
			z.err = true;
			return false;
		}
		return zHuffBlock(z, zl, zd);
	}

	// -------------------------------------------------------------------------
	//  5.9  Dispatch de bloc
	// -------------------------------------------------------------------------

	/**
	 * Décode un bloc DEFLATE : lit BFINAL (1 bit) et BTYPE (2 bits),
	 * puis dispatch vers zStored, zFixed ou zDynamic.
	 *
	 * @param last  Reçoit true si BFINAL=1 (dernier bloc du flux).
	 */
	bool NkDeflate::zBlock(ZBuf &z, bool &last) noexcept {
		last = bool(zBits(z, 1));  // BFINAL
		uint32 type = zBits(z, 2); // BTYPE
		if (z.err)
			return false;
		switch (type) {
			case 0:
				return zStored(z); // non compressé
			case 1:
				return zFixed(z); // codes fixes RFC 1951
			case 2:
				return zDynamic(z); // codes dynamiques
			default:
				z.err = true;
				return false; // BTYPE=11 réservé, invalide
		}
	}

	// -------------------------------------------------------------------------
	//  5.10  Entrée inflate principale
	// -------------------------------------------------------------------------

	/**
	 * Point d'entrée principal du décompresseur.
	 * Si `hdr == true` : parse l'en-tête zlib RFC 1950 (CMF + FLG).
	 *
	 * ─── FIX CRITIQUE (en-tête zlib) ───────────────────────────────────────
	 *  RFC 1950 : CMF = in[0], FLG = in[1].
	 *  Le bit FDICT est le bit 5 de FLG (in[1]), PAS de CMF (in[0]).
	 *  CMF=0x78 (le plus courant pour PNG : compression niveau 6) a toujours
	 *  le bit 5 positionné à 1 (CINFO=7 dans les bits 4..7 de CMF).
	 *  L'ancienne version testait if(in[0] & 0x20) et rejetait donc TOUS les
	 *  PNG standard. Correction : if(flg & 0x20).
	 * ────────────────────────────────────────────────────────────────────────
	 *
	 * Après l'en-tête (si présent), décode les blocs jusqu'au dernier.
	 */
	bool NkDeflate::zInflate(ZBuf &z, bool hdr) noexcept {
		if (hdr) {
			if (z.size < 2) {
				z.err = true;
				return false;
			}
			uint8 cmf = z.data[z.pos++];
			uint8 flg = z.data[z.pos++];

			// CM (bits 0..3 de CMF) doit être 8 (DEFLATE)
			if ((cmf & 0x0F) != 8) {
				z.err = true;
				return false;
			}
			// Vérification de la somme de contrôle zlib : (CMF*256 + FLG) % 31 == 0
			if (((uint16(cmf) << 8) | flg) % 31 != 0) {
				z.err = true;
				return false;
			}
			// FDICT (dictionnaire preset) : bit 5 de FLG — NON supporté
			// (aucun PNG standard n'utilise FDICT=1)
			if (flg & 0x20) {
				z.err = true;
				return false;
			}
		}

		// Décode tous les blocs jusqu'au bloc final (BFINAL=1)
		bool last = false;
		while (!last && !z.err) {
			if (!zBlock(z, last))
				return false;
		}
		return !z.err;
	}

	// =========================================================================
	//  §6  NkDeflate — API publique inflate/deflate
	// =========================================================================

	/**
	 * Décompresse un flux zlib RFC 1950 (avec en-tête CMF/FLG et Adler-32).
	 * C'est la fonction utilisée par le codec PNG pour décoder les blocs IDAT.
	 *
	 * @param in      Buffer compressé (flux zlib complet).
	 * @param inSz    Taille du flux compressé.
	 * @param out     Buffer de sortie pré-alloué par l'appelant.
	 * @param outCap  Capacité du buffer de sortie en octets.
	 * @param w       [out] Nombre d'octets effectivement écrits.
	 * @return true si la décompression a réussi sans erreur.
	 */
	bool NkDeflate::Decompress(const uint8 *in, usize inSz, uint8 *out, usize outCap, usize &w) noexcept {
		w = 0;
		if (!in || !out || inSz < 2)
			return false;

		ZBuf z{};
		z.data = in;
		z.size = inSz;
		z.out = out;
		z.outCap = outCap;

		if (!zInflate(z, /*parseHeader=*/true))
			return false;
		w = z.outPos;
		return true;
	}

	/**
	 * Décompresse un flux zlib RFC 1950 et vérifie sa somme Adler-32 de fin (25/12/2026).
	 * La somme commence à l'octet qui suit le dernier bit du flux DEFLATE : les bits lus par avance dans
	 * le registre (et les zéros ajoutés après la fin des données, eofZeros) sont rendus avant de la lire.
	 */
	bool NkDeflate::DecompressVerified(const uint8 *in, usize inSz, uint8 *out, usize outCap, usize &w) noexcept {
		w = 0;
		if (!in || !out || inSz < 2)
			return false;

		ZBuf z{};
		z.data = in;
		z.size = inSz;
		z.out = out;
		z.outCap = outCap;

		if (!zInflate(z, /*parseHeader=*/true))
			return false;
		const usize consumedBits = (z.pos + usize(z.eofZeros)) * 8u - usize(z.nbits);
		const usize end = (consumedBits + 7u) / 8u;
		if (end + 4u > inSz)
			return false; // la somme manque
		const uint32 stored =
			(uint32(in[end]) << 24) | (uint32(in[end + 1]) << 16) | (uint32(in[end + 2]) << 8) | uint32(in[end + 3]);
		if (stored != Adler32(out, z.outPos, 1))
			return false;
		w = z.outPos;
		return true;
	}

	/**
	 * Décompresse un flux DEFLATE brut RFC 1951 (sans en-tête zlib ni Adler-32).
	 * Utile pour les formats qui embarquent du DEFLATE brut (ZIP, gzip body, etc.).
	 *
	 * @param in      Buffer DEFLATE brut.
	 * @param inSz    Taille du flux.
	 * @param out     Buffer de sortie pré-alloué.
	 * @param outCap  Capacité du buffer de sortie.
	 * @param w       [out] Octets écrits.
	 */
	bool NkDeflate::DecompressRaw(const uint8 *in, usize inSz, uint8 *out, usize outCap, usize &w) noexcept {
		w = 0;
		if (!in || !out)
			return false;

		ZBuf z{};
		z.data = in;
		z.size = inSz;
		z.out = out;
		z.outCap = outCap;

		if (!zInflate(z, /*parseHeader=*/false))
			return false;
		w = z.outPos;
		return true;
	}

	/**
	 * Calcule la somme de contrôle Adler-32 d'un bloc de données.
	 *
	 * Adler-32 RFC 1950 :
	 *   s1 = (s1 + byte)  mod 65521   (65521 = plus grand premier < 2^16)
	 *   s2 = (s2 + s1)    mod 65521
	 *   résultat = (s2 << 16) | s1
	 *
	 * @param data  Données à hasher.
	 * @param size  Taille en octets.
	 * @param prev  Checksum initial (1 pour un nouveau calcul, valeur précédente
	 *              pour un calcul incrémental sur plusieurs appels).
	 */
	uint32 NkDeflate::Adler32(const uint8 *data, usize size, uint32 prev) noexcept {
		uint32 s1 = prev & 0xFFFF;		   // octet bas
		uint32 s2 = (prev >> 16) & 0xFFFF; // octet haut
		for (usize i = 0; i < size; ++i) {
			s1 = (s1 + data[i]) % 65521;
			s2 = (s2 + s1) % 65521;
		}
		return (s2 << 16) | s1;
	}

	/**
	 * Compresse `in` en un flux zlib RFC 1950 avec stored blocks (BTYPE=00).
	 *
	 * Un stored block est un bloc DEFLATE sans compression :
	 *   - BFINAL (1 bit) + BTYPE=00 (2 bits) : 0x01 pour le dernier bloc
	 *   - LEN  (2 octets LE) : longueur des données (max 65535)
	 *   - NLEN (2 octets LE) : complément 1 de LEN
	 *   - données verbatim
	 *
	 * Le flux produit est un zlib valide avec en-tête CMF/FLG et checksum
	 * Adler-32 en fin. Tout décompresseur standard peut le relire.
	 *
	 * Note : le ratio de compression est 1:1 + ~6 octets d'overhead par bloc.
	 * C'est suffisant pour les PNG produits par NkPNGCodec (correctitude > vitesse).
	 *
	 * @param in      Données brutes à "compresser".
	 * @param inSz    Taille des données.
	 * @param outData [out] Buffer zlib alloué via NkAlloc — DOIT être NkFree par l'appelant.
	 * @param outSz   [out] Taille du buffer produit.
	 * @param level   Niveau de compression (ignoré : stored uniquement pour l'instant).
	 */
	bool NkDeflate::Compress(const uint8 *in, usize inSz, uint8 *&outData, usize &outSz, int32 /*level*/) noexcept {
		NkImageStream s; // buffer d'écriture dynamique

		// ── En-tête zlib (CMF + FLG) ──────────────────────────────────────────
		uint8 cmf = 0x78; // CM=8 (DEFLATE), CINFO=7 (fenêtre 32 KiB)
		uint8 flg = uint8(31 - (uint16(cmf) * 256u % 31u));
		flg &= ~0x20u; // FDICT=0
		if (((uint16(cmf) << 8) | flg) % 31 != 0)
			flg = 0;
		s.WriteU8(cmf);
		s.WriteU8(flg);

		// ── DEFLATE réel : UN bloc Huffman FIXE (BTYPE=01) + LZ77 (RFC 1951) ──
		// Écriture des bits LSB-first (convention DEFLATE, ≠ JPEG MSB-first).
		uint32 bitBuf = 0;
		int32 bitCnt = 0;
		auto putBits = [&](uint32 val, int32 n) {
			bitBuf |= (val & ((n < 32) ? ((1u << n) - 1u) : 0xFFFFFFFFu)) << bitCnt;
			bitCnt += n;
			while (bitCnt >= 8) {
				s.WriteU8(uint8(bitBuf & 0xFFu));
				bitBuf >>= 8;
				bitCnt -= 8;
			}
		};
		// Un code de Huffman est packé MSB-first → on inverse ses `n` bits.
		auto putCode = [&](uint32 code, int32 n) {
			uint32 r = 0;
			for (int32 i = 0; i < n; ++i)
				r |= ((code >> i) & 1u) << (n - 1 - i);
			putBits(r, n);
		};
		// Symbole littéral/longueur (0..287) via la table de Huffman FIXE (RFC 3.2.6).
		auto putLitLen = [&](int32 sym) {
			if (sym < 144)
				putCode(uint32(0x30 + sym), 8);
			else if (sym < 256)
				putCode(uint32(0x190 + (sym - 144)), 9);
			else if (sym < 280)
				putCode(uint32(0x00 + (sym - 256)), 7);
			else
				putCode(uint32(0xC0 + (sym - 280)), 8);
		};
		auto putDistSym = [&](int32 sym) {
			// Code de distance fixe, sur 5 bits.
			putCode(uint32(sym), 5);
		};

		// Tables longueur (3..258) et distance (1..32768) : base + bits extra (RFC 3.2.5).
		static const uint16 kLenBase[29] = {3,	4,	5,	6,	7,	8,	9,	10, 11,	 13,  15,  17,	19,	 23, 27,
											31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
		static const uint8 kLenExtra[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2,
											2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
		static const uint16 kDistBase[30] = {1,	   2,	 3,	   4,	 5,	   7,	 9,	   13,	  17,	 25,
											 33,   49,	 65,   97,	 129,  193,	 257,  385,	  513,	 769,
											 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
		static const uint8 kDistExtra[30] = {0, 0, 0, 0, 1, 1, 2, 2,  3,  3,  4,  4,  5,  5,  6,
											 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};
		auto lenToSym = [&](int32 len, int32 &extra, int32 &nExtra) {
			int32 sym = 28;
			for (int32 i = 0; i < 29; ++i)
				if (len < (int32)kLenBase[i]) {
					sym = i - 1;
					break;
				}
			if (len >= 258)
				sym = 28;
			extra = len - kLenBase[sym];
			nExtra = kLenExtra[sym];
			return 257 + sym;
		};
		auto distToSym = [&](int32 d, int32 &extra, int32 &nExtra) {
			int32 sym = 29;
			for (int32 i = 0; i < 30; ++i)
				if (d < (int32)kDistBase[i]) {
					sym = i - 1;
					break;
				}
			extra = d - kDistBase[sym];
			nExtra = kDistExtra[sym];
			return sym;
		};

		putBits(1, 1); // BFINAL = 1 (bloc unique)
		putBits(1, 2); // BTYPE = 01 (Huffman fixe)

		// LZ77 par CHAÎNES DE HASH (hachage 3 octets). Fenêtre 32 KiB, recherche bornée.
		const int32 n = (int32)inSz;
		const uint32 HSIZE = 1u << 15; // 32768 têtes
		const int32 kMaxChain = 128, kMinMatch = 3, kMaxMatch = 258;
		int32 *head = (int32 *)memory::NkAlloc(HSIZE * sizeof(int32));
		int32 *prev = (int32 *)memory::NkAlloc((usize)(n > 0 ? n : 1) * sizeof(int32));
		if (!head || !prev) {
			if (head)
				memory::NkFree(head);
			if (prev)
				memory::NkFree(prev);
			return false;
		}
		for (uint32 i = 0; i < HSIZE; ++i)
			head[i] = -1;
		auto hash3 = [&](int32 p) -> uint32 {
			return ((uint32(in[p]) << 10) ^ (uint32(in[p + 1]) << 5) ^ uint32(in[p + 2])) & (HSIZE - 1);
		};

		int32 i = 0;
		while (i < n) {
			int32 bestLen = 0, bestDist = 0;
			if (i + kMinMatch <= n) {
				const uint32 h = hash3(i);
				int32 cand = head[h];
				int32 chain = kMaxChain;
				const int32 maxLen = (n - i < kMaxMatch) ? (n - i) : kMaxMatch;
				while (cand >= 0 && chain-- > 0) {
					const int32 dist = i - cand;
					if (dist > 32768)
						break;
					// compare
					int32 l = 0;
					while (l < maxLen && in[cand + l] == in[i + l])
						++l;
					if (l > bestLen) {
						bestLen = l;
						bestDist = dist;
						if (l >= maxLen)
							break;
					}
					cand = prev[cand];
				}
			}
			if (bestLen >= kMinMatch) {
				int32 le, ne, de, dne;
				const int32 lsym = lenToSym(bestLen, le, ne);
				putLitLen(lsym);
				if (ne)
					putBits(uint32(le), ne);
				const int32 dsym = distToSym(bestDist, de, dne);
				putDistSym(dsym);
				if (dne)
					putBits(uint32(de), dne);
				// insère les positions couvertes dans la table de hash.
				const int32 end = i + bestLen;
				while (i < end) {
					if (i + kMinMatch <= n) {
						const uint32 h = hash3(i);
						prev[i] = head[h];
						head[h] = i;
					}
					++i;
				}
			} else {
				putLitLen(int32(in[i])); // littéral
				if (i + kMinMatch <= n) {
					const uint32 h = hash3(i);
					prev[i] = head[h];
					head[h] = i;
				}
				++i;
			}
		}
		putLitLen(256); // symbole de fin de bloc
		if (bitCnt > 0)
			putBits(0, 8 - bitCnt); // aligne sur l'octet (les bits restants sont déjà écrits)

		memory::NkFree(head);
		memory::NkFree(prev);

		// ── Checksum Adler-32 (big-endian, fin du flux zlib) ─────────────────
		s.WriteU32BE(Adler32(in, inSz, 1));
		return s.TakeBuffer(outData, outSz);
	}

} // namespace nkentseu
