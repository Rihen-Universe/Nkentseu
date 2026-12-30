/**
 * @file bits.cpp
 * @brief Exemple de la documentation (NKNetwork) : NkBitWriter et NkBitReader, écrire des paquets au bit près.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à bits.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKNetwork/Protocol/NkBitStream.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::net;

int main() {
	// [extrait:ecrire]
	// Un NkBitWriter écrit dans TON tampon. Tu donnes le tampon et sa taille.
	uint8 tampon[64] = {};
	NkBitWriter ecrivain(tampon, 64);

	ecrivain.WriteBool(true);
	ecrivain.WriteU8(200);
	ecrivain.WriteU16(60000);
	ecrivain.WriteI32(-12345);
	ecrivain.WriteF32(2.5f);
	ecrivain.WriteString("Aya");
	NkPrintln("bits écrits : {}", ecrivain.BitsWritten());
	NkPrintln("octets écrits : {}", ecrivain.BytesWritten());
	NkPrintln("débordement : {}", ecrivain.IsOverflowed());
	// [/extrait]

	// [extrait:lire]
	// Un NkBitReader relit dans le même ordre. Lire dans un autre ordre donne des valeurs fausses.
	NkBitReader lecteur(tampon, ecrivain.BytesWritten());
	NkPrintln("bool : {}", lecteur.ReadBool());
	NkPrintln("u8 : {}", lecteur.ReadU8());
	NkPrintln("u16 : {}", lecteur.ReadU16());
	NkPrintln("i32 : {}", lecteur.ReadI32());
	NkPrintln("f32 : {}", lecteur.ReadF32());
	NkString nom;
	lecteur.ReadString(nom);
	NkPrintln("texte : {}", nom.CStr());
	NkPrintln("débordement : {}", lecteur.IsOverflowed());
	// [/extrait]

	// [extrait:compact]
	// Pour gagner de la place, dis la plage de ta valeur. Un entier de 0 à 15 prend 4 bits, pas 32.
	uint8 petit[8] = {};
	NkBitWriter compact(petit, 8);
	compact.WriteInt(11, 0, 15);
	NkPrintln("bits pour un entier de 0 à 15 : {}", compact.BitsWritten());
	compact.WriteBits(5, 3);
	NkPrintln("après 3 bits de plus : {}", compact.BitsWritten());
	compact.AlignToByte();
	NkPrintln("après AlignToByte, octets : {}", compact.BytesWritten());

	NkBitReader relu(petit, 8);
	NkPrintln("entier relu : {}", relu.ReadInt(0, 15));
	NkPrintln("bits relus : {}", relu.ReadBits(3));
	// [/extrait]

	// [extrait:quantifie]
	// Un flottant quantifié : plage et précision. 1000 mètres au centimètre rentrent dans 17 bits environ, pas 32.
	uint8 position[8] = {};
	NkBitWriter q(position, 8);
	q.WriteF32Q(123.456f, -500.0f, 500.0f, 0.01f);
	NkPrintln("bits écrits : {}", q.BitsWritten());
	NkBitReader qr(position, 8);
	const float32 lu = qr.ReadF32Q(-500.0f, 500.0f, 0.01f);
	NkPrintln("valeur relue proche de 123.456 : {}", (lu > 123.45f && lu < 123.47f));

	// Hors de la plage, la valeur est ramenée au bord, jamais plus loin.
	uint8 bord[8] = {};
	NkBitWriter b(bord, 8);
	b.WriteF32Q(900.0f, -500.0f, 500.0f, 0.01f);
	NkBitReader br(bord, 8);
	NkPrintln("900 dans -500..500 devient : {}", br.ReadF32Q(-500.0f, 500.0f, 0.01f));
	// [/extrait]

	// [extrait:trop_petit]
	// Si le tampon est trop petit, l'écrivain le signale par IsOverflowed.
	uint8 minuscule[2] = {};
	NkBitWriter trop(minuscule, 2);
	trop.WriteU32(123456);
	NkPrintln("débordement avec un tampon de 2 octets : {}", trop.IsOverflowed());
	// [/extrait]

	return 0;
}
