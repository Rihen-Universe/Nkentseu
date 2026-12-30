/**
 * @file producteur_etincelles.cpp
 * @brief Exemple de la documentation (NKVFXCore) : un effet neuf écrit en texte .nkvfx, relu, puis joué par le producteur.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à producteur_etincelles.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKVFXCore/NkVfxFormat.h"
#include "NKVFXCore/NkVfxPreview.h"
#include "NKVFXCore/NkVfxProducer.h"
#include "NKContainers/String/NkPrint.h"

int main() {
	using namespace nkentseu;
	using namespace nkentseu::vfx;

	// [extrait:effet-neuf]
	// L'effet que « Nouvel effet » écrit : un seul émetteur, des étincelles qui montent.
	NkVfxSystem effet;
	NkVfxNewEffect(effet);

	char resume[96];
	NkVfxDescribe(effet, resume, sizeof(resume));
	NkPrintln("effet neuf : {} (émetteur « {} »)", resume, effet.emitters[0].name);
	// [/extrait]

	// [extrait:texte]
	// Le texte .nkvfx passe par un tampon de l'appelant : NKVFXCore n'ouvre aucun fichier.
	static char texte[8192];
	const uint32 taille = NkVfxWriteText(effet, texte, sizeof(texte));
	NkPrintln("texte écrit : {}", taille > 0u ? "oui" : "non");

	// La lecture rend le même système ; le réécrire redonne les mêmes octets.
	NkVfxSystem relu;
	NkVfxFormatError erreur;
	const bool lu = NkVfxReadText(texte, taille, relu, &erreur);

	static char texte2[8192];
	const uint32 taille2 = NkVfxWriteText(relu, texte2, sizeof(texte2));
	bool memesOctets = (taille2 == taille);
	for (uint32 i = 0u; memesOctets && i < taille; ++i) {
		memesOctets = (texte[i] == texte2[i]);
	}
	NkPrintln("relu : {} ; réécrit à l'octet près : {}", lu ? "oui" : "non", memesOctets ? "oui" : "non");
	// [/extrait]

	// [extrait:erreur]
	// La lecture est stricte : une clé mal tapée est refusée, avec sa ligne et sa raison.
	const char faute[] = "nkvfx 2\nsysteme graine=1 plafon=64\n";
	NkVfxSystem refuse;
	const bool accepte = NkVfxReadText(faute, sizeof(faute) - 1u, refuse, &erreur);
	NkPrintln("texte fautif accepté : {} ; ligne {} : {}", accepte ? "oui" : "non", erreur.line, erreur.reason);
	// [/extrait]

	// [extrait:producteur]
	// Le producteur avance par pas fixes de 1/60 s dans une mémoire fournie par l'appelant.
	static NkVfxParticle memoire[256];
	NkVfxProducer producteur;
	producteur.Start(relu, memoire, 256u);
	for (uint32 image = 0u; image < 60u; ++image) {
		producteur.Advance(NK_VFX_STEP); // une image à 60 Hz : un pas
	}
	const NkVfxProducerStats &bilan = producteur.Stats();
	NkPrintln("après une seconde : {} pas, {} naissances, {} morts, {} vivantes", bilan.steps, bilan.births,
			  bilan.deaths, producteur.Count());

	// Le même effet rejoué donne exactement les mêmes particules.
	static NkVfxParticle memoire2[256];
	NkVfxProducer second;
	second.Start(relu, memoire2, 256u);
	for (uint32 image = 0u; image < 60u; ++image) {
		second.Advance(NK_VFX_STEP);
	}
	bool memesParticules = (second.Count() == producteur.Count());
	for (uint32 i = 0u; memesParticules && i < producteur.Count(); ++i) {
		memesParticules = (memoire[i].x == memoire2[i].x && memoire[i].y == memoire2[i].y &&
						   memoire[i].color == memoire2[i].color);
	}
	NkPrintln("rejoué à l'identique : {}", memesParticules ? "oui" : "non");
	// [/extrait]

	return 0;
}
