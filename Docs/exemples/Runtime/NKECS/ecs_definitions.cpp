/**
 * @file ecs_definitions.cpp
 * @brief Exemples compilés de la page a_compiler/NkECSDefines.md : NkEntityId (validité, Pack, Unpack, Invalid),
 *        NkSpan et les macros NKECS_ASSERT / NKECS_UNREACHABLE. Sortie comparée à ecs_definitions.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKECS/NkECSDefines.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::ecs;

namespace {
	enum class Couleur { Rouge, Vert, Bleu };

	const char *Nom(Couleur c) {
		switch (c) {
			case Couleur::Rouge: return "rouge";
			case Couleur::Vert: return "vert";
			case Couleur::Bleu: return "bleu";
		}
		NKECS_UNREACHABLE(); // le switch est exhaustif
	}
} // namespace

int main() {
	// ── Exemple 1 : NkEntityId ──
	NkEntityId id1{42, 1};
	NkPrintln("id1 valide : {}", id1.IsValid() ? "oui" : "non");
	const uint64 empaquete = id1.Pack();
	NkPrintln("Pack = {} (génération en haut, index en bas)", empaquete);
	const NkEntityId id2 = NkEntityId::Unpack(empaquete);
	NkPrintln("Unpack(Pack) == id1 : {}", id1 == id2 ? "oui" : "non");
	NkPrintln("index {} génération {}", id2.index, id2.gen);
	// Contre-épreuves : l'identifiant invalide, et une génération réservée.
	const NkEntityId invalide = NkEntityId::Invalid();
	NkPrintln("Invalid() valide : {}", invalide.IsValid() ? "oui" : "non");
	NkPrintln("(42, 0) valide : {}", NkEntityId{42, 0}.IsValid() ? "oui" : "non");
	NkPrintln("(42, 2) == (42, 1) : {}", (NkEntityId{42, 2} == id1) ? "oui" : "non");

	// ── Exemple 2 : NkSpan ──
	int32 tableau[] = {1, 2, 3, 4, 5};
	NkSpan<int32> vue(tableau); // taille déduite du tableau C
	for (int32 &valeur : vue) {
		valeur *= 2;
	}
	vue[0] = 10;
	NkPrintln("taille {} premier {} dernier {}", static_cast<int32>(vue.size), tableau[0], tableau[4]);
	NkPrintln("vue vide : {}", vue.empty() ? "oui" : "non");
	NkSpan<int32> rien;
	NkPrintln("vue par défaut vide : {}", rien.empty() ? "oui" : "non");

	// ── Exemple 3 : assertions et chemin inatteignable ──
	int32 valeur = 5;
	NKECS_ASSERT(valeur == 5); // vraie : ne dit rien
	NkPrintln("assertion vraie : rien de signalé, le programme continue");
	NkPrintln("couleurs : {} {} {}", Nom(Couleur::Rouge), Nom(Couleur::Vert), Nom(Couleur::Bleu));
	return 0;
}
