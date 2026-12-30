/**
 * @file objets_reflechis.cpp
 * @brief Exemple de la documentation (NKSerialization) : sauvegarder une classe réfléchie par NKReflection, sans écrire de code de sauvegarde.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à objets_reflechis.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKSerialization/NkArchive.h"
#include "NKSerialization/JSON/NkJSONReader.h"
#include "NKSerialization/JSON/NkJSONWriter.h"
#include "NKSerialization/Reflection/NkReflectSerializer.h"
#include "NKReflection/NkReflection.h"
#include "NKReflection/NkReflectMeta.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

// [extrait:classes]
// Deux classes réfléchies (voir NKReflection). Le membre « cache » est marqué TRANSIENT : il ne sera pas sauvegardé.
NKENTSEU_DISABLE_WARNING_PUSH
NKENTSEU_DISABLE_WARNING_CLANG("-Winvalid-offsetof")
class Point3 {
		NKENTSEU_REFLECT_CLASS(Point3)
	public:
		NKENTSEU_PROPERTY(nk_float32, x)
	public:
		NKENTSEU_PROPERTY(nk_float32, y)
	public:
		NKENTSEU_PROPERTY(nk_float32, z)
};

class Personnage {
		NKENTSEU_REFLECT_CLASS(Personnage)
	public:
		NKENTSEU_PROPERTY(NkString, nom)
	public:
		NKENTSEU_PROPERTY(nk_int32, vie)
	public:
		NKENTSEU_PROPERTY(nk_bool, vivant)
	public:
		NKENTSEU_PROPERTY(Point3, position)
	public:
		NKENTSEU_PROPERTY(NkVector<nk_int32>, notes)
	public:
		NKENTSEU_PROPERTY_FLAGS(nk_int32, cache, reflection::NK_REFLECT_TRANSIENT)
};
NKENTSEU_DISABLE_WARNING_POP

NKENTSEU_REGISTER_CLASS(Point3)
NKENTSEU_REGISTER_CLASS(Personnage)
// [/extrait]

int main() {
	// [extrait:sauver]
	Personnage heros;
	heros.nom = NkString("Aya");
	heros.vie = 80;
	heros.vivant = true;
	heros.position.x = 1.5f;
	heros.position.y = 0.0f;
	heros.position.z = -4.0f;
	heros.notes.PushBack(12);
	heros.notes.PushBack(15);
	heros.cache = 999;

	// SerializeObject lit les propriétés réfléchies et remplit une archive.
	NkArchive archive;
	NkPrintln("sérialisé : {}", NkReflectSerializer::SerializeObject(heros, archive));
	NkPrintln("la propriété transitoire est absente : {}", !archive.Has("cache"));

	NkString json;
	NkJSONWriter::WriteArchive(archive, json, true);
	NkPrintln("{}", json.CStr());
	// [/extrait]

	// [extrait:charger]
	// On relit le texte dans une archive, puis DeserializeObject remplit un objet neuf.
	NkArchive relue;
	NkJSONReader::ReadArchive(json.View(), relue, nullptr);

	Personnage copie;
	copie.vie = 0;
	copie.cache = 5;
	NkPrintln("désérialisé : {}", NkReflectSerializer::DeserializeObject(copie, relue));
	NkPrintln("nom : {}", copie.nom.CStr());
	NkPrintln("vie : {}, vivant : {}", copie.vie, copie.vivant);
	NkPrintln("position : {} {} {}", copie.position.x, copie.position.y, copie.position.z);
	NkPrintln("notes : {}", copie.notes.Size());
	NkPrintln("la propriété transitoire n'est pas touchée : {}", copie.cache);
	// [/extrait]

	return 0;
}
