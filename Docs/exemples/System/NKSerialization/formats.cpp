/**
 * @file formats.cpp
 * @brief Exemple de la documentation (NKSerialization) : écrire et relire une archive en JSON, XML, YAML, binaire et natif.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à formats.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKSerialization/NkArchive.h"
#include "NKSerialization/JSON/NkJSONReader.h"
#include "NKSerialization/JSON/NkJSONWriter.h"
#include "NKSerialization/XML/NkXMLReader.h"
#include "NKSerialization/XML/NkXMLWriter.h"
#include "NKSerialization/YAML/NkYAMLReader.h"
#include "NKSerialization/YAML/NkYAMLWriter.h"
#include "NKSerialization/Binary/NkBinaryReader.h"
#include "NKSerialization/Binary/NkBinaryWriter.h"
#include "NKSerialization/Native/NkNativeFormat.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

int main() {
	NkArchive source;
	source.SetString("nom", "Nkentseu");
	source.SetInt64("niveau", 12);
	source.SetBool("actif", true);
	NkArchive position;
	position.SetFloat64("x", 1.5);
	position.SetFloat64("y", -2.0);
	source.SetObject("position", position);

	// [extrait:json]
	// NkJSONWriter::WriteArchive écrit l'archive en texte. Le dernier argument demande une mise en page lisible.
	NkString json;
	NkPrintln("écrit : {}", NkJSONWriter::WriteArchive(source, json, true));
	NkPrintln("{}", json.CStr());

	// NkJSONReader::ReadArchive relit un texte. Le troisième argument reçoit le message d'erreur.
	NkArchive relue;
	NkString erreur;
	NkPrintln("relu : {}", NkJSONReader::ReadArchive(json.View(), relue, &erreur));
	nk_int64 niveau = 0;
	relue.GetInt64("niveau", niveau);
	NkPrintln("niveau relu : {}", niveau);

	// Un texte cassé donne false et un message.
	NkArchive cassee;
	NkString message;
	NkPrintln("texte cassé relu : {}", NkJSONReader::ReadArchive("{\"a\": ", cassee, &message));
	NkPrintln("message d'erreur écrit : {}", !message.Empty());
	// [/extrait]

	// [extrait:autres]
	// XML et YAML s'utilisent de la même façon. Le YAML n'a pas d'option de mise en page.
	NkString xml;
	NkXMLWriter::WriteArchive(source, xml, true);
	NkArchive depuisXml;
	NkPrintln("XML relu : {}", NkXMLReader::ReadArchive(xml.View(), depuisXml, nullptr));

	NkString yaml;
	NkYAMLWriter::WriteArchive(source, yaml);
	NkPrintln("{}", yaml.CStr());
	NkArchive depuisYaml;
	NkPrintln("YAML relu : {}", NkYAMLReader::ReadArchive(yaml.View(), depuisYaml, nullptr));
	NkString nom;
	depuisYaml.GetString("nom", nom);
	NkPrintln("nom relu dans le YAML : {}", nom.CStr());
	// [/extrait]

	// [extrait:binaire]
	// Le binaire écrit des octets dans un NkVector. C'est compact et rapide, mais illisible.
	NkVector<nk_uint8> octets;
	NkPrintln("binaire écrit : {}", NkBinaryWriter::WriteArchive(source, octets));
	NkArchive depuisBinaire;
	NkPrintln("binaire relu : {}", NkBinaryReader::ReadArchive(octets.Data(), octets.Size(), depuisBinaire, nullptr));
	depuisBinaire.GetInt64("niveau", niveau);
	NkPrintln("niveau relu : {}", niveau);

	// Le format natif de Nkentseu s'emploie pareil, dans l'espace de noms native.
	NkVector<nk_uint8> natif;
	NkPrintln("natif écrit : {}", native::NkNativeWriter::WriteArchive(source, natif));
	NkArchive depuisNatif;
	NkPrintln("natif relu : {}", native::NkNativeReader::ReadArchive(natif.Data(), natif.Size(), depuisNatif, nullptr));
	NkArchive positionRelue;
	depuisNatif.GetObject("position", positionRelue);
	nk_float64 y = 0.0;
	positionRelue.GetFloat64("y", y);
	NkPrintln("y relu : {}", y);
	// [/extrait]

	return 0;
}
