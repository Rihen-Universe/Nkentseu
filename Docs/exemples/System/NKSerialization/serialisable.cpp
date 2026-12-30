/**
 * @file serialisable.cpp
 * @brief Exemple de la documentation (NKSerialization) : NkISerializable, sauvegarder à la main une classe, dans un texte et dans un fichier.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à serialisable.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKSerialization/NkArchive.h"
#include "NKSerialization/NkISerializable.h"
#include "NKSerialization/NkSerializer.h"
#include "NKFileSystem/NkFile.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkPath.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

// [extrait:classe]
// Une classe sauvegardable hérite de NkISerializable et écrit ses champs dans une archive.
class Joueur : public NkISerializable {
	public:
		NkString nom;
		nk_int32 niveau = 1;
		nk_float32 vie = 100.0f;

		// Serialize écrit les champs. Rend false si quelque chose a échoué.
		nk_bool Serialize(NkArchive& archive) const override {
			return archive.SetString("nom", nom.View()) && archive.SetInt32("niveau", niveau) &&
				   archive.SetFloat32("vie", vie);
		}

		// Deserialize relit les champs dans le même ordre.
		nk_bool Deserialize(const NkArchive& archive) override {
			return archive.GetString("nom", nom) && archive.GetInt32("niveau", niveau) && archive.GetFloat32("vie", vie);
		}

		// Le nom du type : il doit vivre aussi longtemps que le programme (un texte littéral).
		const char* GetTypeName() const noexcept override {
			return "Joueur";
		}
};
// [/extrait]

int main() {
	Joueur joueur;
	joueur.nom = NkString("Aya");
	joueur.niveau = 7;
	joueur.vie = 62.5f;

	// [extrait:texte]
	// Serialize (la fonction libre) écrit l'objet en texte, dans le format de ton choix.
	NkString json;
	NkPrintln("écrit : {}", Serialize(joueur, NkSerializationFormat::NK_SerializationFormat_JSON, json));
	NkPrintln("{}", json.CStr());

	// Deserialize relit un texte dans un objet existant.
	Joueur relu;
	NkString erreur;
	NkPrintln("relu : {}", Deserialize(json.View(), NkSerializationFormat::NK_SerializationFormat_JSON, relu, &erreur));
	NkPrintln("{} niveau {} vie {}", relu.nom.CStr(), relu.niveau, relu.vie);
	// [/extrait]

	// [extrait:fichier]
	// SaveToFile et LoadFromFile font tout : l'extension du fichier (.json, .xml, .yaml, .bin, .nk) choisit le format.
	NkPath dossier = NkPath::GetTempDirectory() / "nk_doc_exemple_serialisation";
	NkDirectory::Delete(dossier, true);
	NkDirectory::CreateRecursive(dossier);
	NkString chemin = (dossier / "joueur.json").ToString();

	NkPrintln("sauvé : {}", SaveToFile(joueur, chemin.CStr()));
	NkPrintln("le fichier existe : {}", NkFile::Exists(dossier / "joueur.json"));

	Joueur charge;
	NkPrintln("chargé : {}", LoadFromFile(chemin.CStr(), charge));
	NkPrintln("{} niveau {}", charge.nom.CStr(), charge.niveau);

	// Un fichier absent donne false et un message.
	Joueur rien;
	NkString message;
	NkPrintln("fichier absent chargé : {}", LoadFromFile((dossier / "absent.json").ToString().CStr(), rien,
														  NkSerializationFormat::NK_SerializationFormat_Auto_Detect, &message));
	// [/extrait]

	// [extrait:usine]
	// NK_REGISTER_SERIALIZABLE (dans un .cpp) inscrit la classe sous son nom. On peut alors créer un objet à partir du nom.
	// CreateFromArchive lit la clé « __type__ » de l'archive, crée l'objet de ce type, puis le remplit.
	NkSerializableRegistry::Register<Joueur>("Joueur");
	NkPrintln("Joueur inscrit : {}", NkSerializableRegistry::Global().IsRegistered("Joueur"));
	NkPrintln("Dragon inscrit : {}", NkSerializableRegistry::Global().IsRegistered("Dragon"));

	NkArchive archive;
	joueur.Serialize(archive);
	archive.SetString("__type__", "Joueur");
	auto objet = CreateFromArchive(archive);
	NkPrintln("objet créé : {}", objet.Get() != nullptr);
	NkPrintln("son type : {}", objet->GetTypeName());
	// [/extrait]

	NkDirectory::Delete(dossier, true);
	return 0;
}
