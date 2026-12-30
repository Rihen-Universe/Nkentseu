/**
 * @file archive.cpp
 * @brief Exemple de la documentation (NKSerialization) : NkArchive, l'arbre de données (valeurs, objets, tableaux, chemins).
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à archive.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKSerialization/NkArchive.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

int main() {
	// [extrait:valeurs]
	// Une archive est un dictionnaire : une clé, une valeur. Chaque Set rend true si c'est réussi.
	NkArchive archive;
	archive.SetString("nom", "Nkentseu");
	archive.SetInt64("niveau", 12);
	archive.SetBool("actif", true);
	archive.SetFloat64("echelle", 1.25);

	// Chaque Get remplit la variable et rend true si la clé existe avec un type compatible.
	NkString nom;
	nk_int64 niveau = 0;
	nk_bool actif = false;
	nk_float64 echelle = 0.0;
	NkPrintln("GetString : {}", archive.GetString("nom", nom));
	NkPrintln("GetInt64 : {}", archive.GetInt64("niveau", niveau));
	archive.GetBool("actif", actif);
	archive.GetFloat64("echelle", echelle);
	NkPrintln("{} {} {} {}", nom.CStr(), niveau, actif, echelle);

	// Une clé absente fait rendre false, et la variable ne change pas.
	NkPrintln("clé absente : {}", archive.GetString("absente", nom));
	NkPrintln("Has(\"nom\") : {}", archive.Has("nom"));
	NkPrintln("nombre de clés : {}", archive.Size());
	NkPrintln("Remove(\"actif\") : {}", archive.Remove("actif"));
	NkPrintln("Has(\"actif\") : {}", archive.Has("actif"));
	// [/extrait]

	// [extrait:objets]
	// Un objet imbriqué est une autre archive.
	NkArchive position;
	position.SetFloat64("x", 1.5);
	position.SetFloat64("y", -2.0);
	archive.SetObject("position", position);

	NkArchive relue;
	NkPrintln("objet lu : {}", archive.GetObject("position", relue));
	nk_float64 x = 0.0;
	relue.GetFloat64("x", x);
	NkPrintln("x : {}", x);
	// [/extrait]

	// [extrait:tableaux]
	// Un tableau de valeurs simples. Chaque valeur garde son type : IsInt(), IsFloat()...
	NkVector<NkArchiveValue> notes;
	notes.PushBack(NkArchiveValue::FromInt64(12));
	notes.PushBack(NkArchiveValue::FromInt64(15));
	notes.PushBack(NkArchiveValue::FromInt64(9));
	archive.SetArray("notes", notes);

	NkVector<NkArchiveValue> lues;
	NkPrintln("tableau lu : {}", archive.GetArray("notes", lues));
	NkPrintln("éléments : {}", lues.Size());
	nk_int64 somme = 0;
	for (nk_usize i = 0; i < lues.Size(); ++i) {
		if (lues[i].IsInt()) {
			somme += lues[i].raw.i;
		}
	}
	NkPrintln("somme : {}", somme);
	// [/extrait]

	// [extrait:chemins]
	// Un chemin avec des points descend dans les objets, et crée ceux qui manquent.
	NkArchive config;
	config.SetPath("reseau.serveur.port", NkArchiveNode(NkArchiveValue::FromInt32(8080)));
	config.SetPath("reseau.serveur.hote", NkArchiveNode(NkArchiveValue::FromString("localhost")));

	const NkArchiveNode* port = config.GetPath("reseau.serveur.port");
	NkPrintln("port trouvé : {}", port != nullptr);
	NkPrintln("c'est une valeur simple : {}", port->IsScalar());
	NkPrintln("valeur : {}", port->value.raw.i);
	NkPrintln("chemin absent : {}", config.GetPath("reseau.client.port") == nullptr);
	// [/extrait]

	// [extrait:meta]
	// Les métadonnées sont de petites notes sur l'archive elle-même (auteur, version...).
	archive.SetMeta("auteur", "Rihen");
	NkString auteur;
	NkPrintln("meta lue : {}", archive.GetMeta("auteur", auteur));
	NkPrintln("auteur : {}", auteur.CStr());

	// Merge copie les clés d'une archive dans une autre. Le second argument dit si on écrase.
	NkArchive defauts;
	defauts.SetInt64("niveau", 1);
	defauts.SetString("langue", "fr");
	defauts.Merge(archive, false);
	nk_int64 niveauFinal = 0;
	defauts.GetInt64("niveau", niveauFinal);
	NkPrintln("niveau après Merge sans écraser : {}", niveauFinal);
	NkPrintln("clé ajoutée par Merge : {}", defauts.Has("nom"));
	// [/extrait]

	return 0;
}
