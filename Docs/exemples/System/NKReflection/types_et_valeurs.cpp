/**
 * @file types_et_valeurs.cpp
 * @brief Exemple de la documentation (NKReflection) : les types connus à l'exécution (NkType) et les valeurs sans type fixe (NkReflectVariant).
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à types_et_valeurs.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKReflection/NkReflection.h"
#include "NKReflection/NkReflectVariant.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::reflection;

int main() {
	// [extrait:types]
	// NkTypeOf<T>() rend la fiche d'un type : sa taille, son alignement, sa catégorie.
	const NkType& entier = NkTypeOf<nk_int32>();
	const NkType& flottant = NkTypeOf<nk_float32>();
	NkPrintln("nk_int32 : taille {}, entier signé : {}", entier.GetSize(), entier.GetCategory() == NkTypeCategory::NK_INT32);
	NkPrintln("nk_float32 : taille {}, flottant : {}", flottant.GetSize(), flottant.GetCategory() == NkTypeCategory::NK_FLOAT32);
	NkPrintln("un entier est primitif : {}", entier.IsPrimitive());
	NkPrintln("un entier est une classe : {}", entier.IsClass());
	// [/extrait]

	// [extrait:registre]
	// Le registre garde les fiches des types. GetType<T>() rend la fiche de T (jamais nulle pour un type connu).
	const NkType* trouve = NkRegistry::Get().GetType<nk_uint64>();
	NkPrintln("nk_uint64 trouvé : {}", trouve != nullptr);
	NkPrintln("sa taille est celle de nk_uint64 : {}", trouve->GetSize() == sizeof(nk_uint64));
	// [/extrait]

	// [extrait:variant]
	// Un NkReflectVariant garde une valeur de n'importe quel type reflétable, avec sa catégorie.
	NkReflectVariant v = NkReflectVariant::From<nk_int32>(42);
	NkPrintln("valide : {}", v.IsValid());
	NkPrintln("catégorie entier 32 bits : {}", v.GetCategory() == NkTypeCategory::NK_INT32);

	// Get<T> rend vrai et remplit la variable si le type est le bon.
	nk_int32 relu = 0;
	NkPrintln("Get<nk_int32> : {}", v.Get<nk_int32>(relu));
	NkPrintln("valeur relue : {}", relu);

	// Les conversions numériques sont permises.
	NkPrintln("en entier 64 bits : {}", v.ToInt64());
	NkPrintln("en flottant 64 bits : {}", v.ToFloat64());
	NkPrintln("en booléen : {}", v.ToBool());

	// Un variant vide est invalide.
	NkReflectVariant vide;
	NkPrintln("variant vide valide : {}", vide.IsValid());
	// [/extrait]

	// [extrait:chaine]
	// Une chaîne se garde aussi. La copie d'un variant est indépendante de la source.
	NkReflectVariant salut = NkReflectVariant::From<NkString>(NkString("bonjour"));
	NkPrintln("catégorie chaîne : {}", salut.GetCategory() == NkTypeCategory::NK_STRING);
	NkReflectVariant copie = salut;
	salut.Clear();
	NkString texte;
	copie.Get<NkString>(texte);
	NkPrintln("la copie garde : {}", texte.CStr());
	NkPrintln("la source vidée est valide : {}", salut.IsValid());
	// [/extrait]

	return 0;
}
