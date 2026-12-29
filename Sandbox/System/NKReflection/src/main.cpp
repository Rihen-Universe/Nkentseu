// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
//
// main.cpp (Sandbox/System/NKReflection, projet SandboxNKReflection)
// =============================================================================
// Description :
//   Bac à sable du module NKReflection : prouve que le module se compile, se
//   lie et s'exécute, par un type primitif retrouvé par son nom et par une
//   classe enregistrée avant main().
//
// Caractéristiques :
//   - Le code de sortie juge : 0 si le type et la classe sont retrouvés dans
//     le registre, 1 sinon.
//   - La classe de démonstration vit dans un espace de noms anonyme : elle
//     n'existe que pour cette unité de traduction.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis — Rihen Universe.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

#include "NKReflection/NkType.h"
#include "NKReflection/NkRegistry.h"

#include <cstdio>

using namespace nkentseu;
using namespace nkentseu::reflection;

namespace {

	/**
	 * @brief Classe témoin : la plus petite classe réfléchie possible, une propriété.
	 *
	 * Elle n'est jamais instanciée : seule sa description (NkClass) sert, pour
	 * prouver que les macros de réflexion se développent et s'enregistrent.
	 *
	 * @note NKENTSEU_REFLECT_CLASS ouvre elle-même une section « public: » : la
	 *       placer en tête de classe, avant tout spécificateur d'accès, suffit.
	 */
	class NkDemoObject {
			NKENTSEU_REFLECT_CLASS(NkDemoObject)

		public:
			/// @brief Seule propriété réfléchie ; sa valeur n'est jamais lue.
			nk_int32 value;
			// La macro vient après le membre : elle calcule son décalage dans la classe.
			NKENTSEU_REFLECT_PROPERTY(value)
	};

	// Enregistre la classe par un objet statique, donc avant main() : c'est ce
	// qui permet à FindClass de la trouver sans appel explicite plus bas.
	NKENTSEU_REGISTER_CLASS(NkDemoObject)

} // namespace

/**
 * @brief Point d'entrée du bac à sable : enregistre deux types primitifs, puis interroge le registre.
 *
 * Deux chemins sont éprouvés : l'enregistrement explicite (RegisterType) et
 * l'enregistrement statique de la classe témoin (NKENTSEU_REGISTER_CLASS).
 *
 * @return 0 si le type entier et la classe NkDemoObject sont retrouvés, 1 sinon.
 * @note Le type flottant est enregistré et sa taille affichée, mais il n'est pas
 *       recherché : il ne compte pas dans le code de sortie.
 */
int main() {
	const NkType &tInt = NkTypeOf<nk_int32>();
	const NkType &tFloat = NkTypeOf<nk_float32>();

	// Enregistrement explicite, par adresse.
	// À vérifier : ce que le registre fait de cette adresse, et la durée de vie
	// de l'objet rendu par NkTypeOf, n'ont pas été lus pour écrire ce commentaire.
	NkRegistry::Get().RegisterType(&tInt);
	NkRegistry::Get().RegisterType(&tFloat);

	// La recherche se fait par le nom que le type donne lui-même, pas par une
	// chaîne écrite ici : le bac à sable ne suppose rien de l'orthographe du nom.
	// La classe, elle, est cherchée par le nom littéral passé aux macros.
	const NkType *intFound = NkRegistry::Get().FindType(tInt.GetName());
	const NkClass *cls = NkRegistry::Get().FindClass("NkDemoObject");

	// Une seule ligne de sortie, lisible par un banc : tailles et résultats des recherches.
	std::printf("[SandboxNKReflection] intSize=%zu floatSize=%zu intFound=%d classFound=%d\n",
				static_cast<size_t>(tInt.GetSize()), static_cast<size_t>(tFloat.GetSize()), intFound ? 1 : 0,
				cls ? 1 : 0);

	return (intFound && cls) ? 0 : 1;
}
