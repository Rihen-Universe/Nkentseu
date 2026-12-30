/**
 * @file exp_golomb.cpp
 * @brief Exemple de la documentation (NKMedia) : les codes Exp-Golomb de H.264 (NkH264BitWriter.h et NkH264BitReader.h).
 * @details On écrit des valeurs ue(v) et se(v), on les relit, puis on encapsule un RBSP en unité NAL Annex-B pour voir la
 *          prévention d'émulation. Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à
 *          exp_golomb.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKMedia/Codecs/Video/H264/NkH264BitWriter.h"
#include "NKMedia/Codecs/Video/H264/NkH264BitReader.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkPrint.h"

int main() {
	using namespace nkentseu;
	using namespace nkentseu::media;

	// [extrait:ecrire]
	// L'écrivain empile les bits, poids fort d'abord. ue(v) et se(v) sont les codes Exp-Golomb du § 9.1.
	const uint32 nonSignes[5] = {0, 1, 2, 7, 255};
	const int32 signes[5] = {0, 1, -1, 5, -5};
	NkH264BitWriter ecrivain;
	for (int32 i = 0; i < 5; ++i)
		ecrivain.Ue(nonSignes[i]);
	for (int32 i = 0; i < 5; ++i)
		ecrivain.Se(signes[i]);
	NkVector<uint8> octets;
	ecrivain.Finalize(octets); // 52 bits, complétés par des 0 jusqu'à l'octet
	NkPrintln("octets ecrits : {}", (int32)octets.Size());
	// [/extrait]

	// [extrait:relire]
	// Le lecteur relit les mêmes codes, dans le même ordre.
	NkH264BitReader lecteur(octets.Data(), (usize)octets.Size());
	const uint32 u0 = lecteur.UE(), u1 = lecteur.UE(), u2 = lecteur.UE(), u3 = lecteur.UE(), u4 = lecteur.UE();
	NkPrintln("ue lus : {} {} {} {} {}", u0, u1, u2, u3, u4);
	const int32 s0 = lecteur.SE(), s1 = lecteur.SE(), s2 = lecteur.SE(), s3 = lecteur.SE(), s4 = lecteur.SE();
	NkPrintln("se lus : {} {} {} {} {}", s0, s1, s2, s3, s4);
	// [/extrait]

	// [extrait:nal]
	// Un RBSP 00 00 01 imiterait un code de départ : EmitNal insère 0x03 après les deux 0x00.
	NkH264BitWriter nal;
	nal.PutBits(0, 16);
	nal.PutBits(1, 8);
	NkVector<uint8> flux;
	nal.EmitNal(flux, 3, 7); // nal_ref_idc = 3, nal_unit_type = 7 (SPS)
	const bool emulation = flux.Size() == 9 && flux[7] == 0x03;
	NkPrintln("nal : {} octets, en-tete {}, emulation inseree : {}", (int32)flux.Size(), (int32)flux[4],
			  emulation ? "oui" : "non");
	// [/extrait]
	return 0;
}
