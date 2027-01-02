/**
 * @file test_format.cpp
 * @brief Le banc du texte .nksfx, écriture et lecture (critères F1 à F5).
 * @details Chaque critère porte sa contre-épreuve :
 *            F1 ALLER-RETOUR : une recette qui remplit toutes les sections, aux valeurs retorses, s'écrit, se relit et
 * se réécrit aux mêmes octets ; 20 000 réels tirés au hasard reviennent au bit près ; NÉGATIF : un seul bit changé
 * change le texte ; F2 À LA MAIN : commentaires, espaces, CRLF, clés en désordre se lisent et donnent le texte
 * canonique, différent de l'entrée ; F3 ERREURS : chaque texte cassé est refusé à SA ligne, avec un mot attendu dans la
 * raison, et rend la recette par défaut ; NÉGATIF : le texte sans la faute passe ; CONTRE-ÉPREUVE : sfx-format-laxiste
 * le rougit ; F4 AU HASARD : 20 000 recettes abîmées (octets changés, retirés, doublés, texte coupé) : jamais de
 * plantage ; ce qui est accepté se réécrit et se relit aux mêmes octets ; F5 EN MÉMOIRE : une recette fabriquée hors
 * bornes ne s'écrit pas et dit pourquoi.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include <Unitest/TestMacro.h>
#include <Unitest/Unitest.h>

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/Text/NkOutput.h"
#include "NKSFXCore/NkSfxFormat.h"
#include "NKSFXCore/NkSfxRandom.h"

using namespace nkentseu;

namespace {

	/// Une recette valide qui passe par toutes les sections du texte, avec des réels difficiles.
	const char kFullText[] =
		"nksfx 1\n"
		"recette nom=complet graine=4294967295 duree=1.33333337 boucle=non canaux=2 frequence=44100 gain=-0 "
		"plafond=-1.5\n"
		"variation hauteur=0.100000001 volume=1e-07\n"
		"parametre nom=vitesse min=-1 max=3 defaut=0.333333343\n"
		"parametre nom=matière min=0 max=2 defaut=0\n"
		"couche nom=a type=ton debut=0.1 duree=0.5 volume=-6.02059984 cote=-0.25 largeur=0 graine=3\n"
		"ton forme=impulsion frequence=123.456787 largeur=0.3 phase=0.25 rapport=1.5 indice=2\n"
		"enveloppe attaque=0.001 chute=0.1 soutien=0.5 relache=0.2\n"
		"hasard hauteur=1 volume=2 filtre=0.5 debit=0 debut=0.01\n"
		"saturation type=chaude force=3 sortie=0.5\n"
		"filtre type=passe-bas frequence=1200 q=0.707 gain=0\n"
		"filtre type=etagere-haute frequence=8000 q=1 gain=-3\n"
		"courbe cible=volume mode=lisse cles=0:0,0.5:-3.3,1:-60\n"
		"ondulation cible=hauteur forme=hasard frequence=6 profondeur=0.3\n"
		"pilote parametre=vitesse cible=filtre mode=palier cles=-1:0,0.5:1,3:2\n"
		"fin\n"
		"couche nom=b type=modes debut=0 duree=1 volume=-6 cote=0 largeur=0.5 graine=1\n"
		"modes frequence=300 nombre=5 etendue=2 pente=-3 chute=0.3 penteChute=0.5 desaccord=0.1 attaque=0 "
		"rapports=1,2.756,5.404\n"
		"fin\n"
		"couche nom=c type=echantillon debut=0 duree=1 volume=-6 cote=0 largeur=0 graine=1\n"
		"echantillon fichier=sons/porte.wav vitesse=1\n"
		"fin\n"
		"saturation type=douce force=1.5 sortie=0.8\n"
		"egaliseur grave=1 milieu=-2 aigu=3 frequenceGrave=100 frequenceMilieu=900 frequenceAigu=7000 q=1\n"
		"choeur vitesse=0.8 profondeur=0.003 retour=0.1 melange=0.3\n"
		"echo temps=0.2 retour=0.3 melange=0.25\n"
		"compresseur seuil=-18 rapport=3 attaque=5 relache=80 gain=0\n"
		"reverberation salle=0.6 etouffement=0.5 avance=0.01 niveau=0.2\n";

	/// Un texte fautif : où il casse, et ce que la raison doit nommer.
	struct NkBrokenText {
			const char *text;
			uint32 line;
			const char *word;
	};

#define NK_TEST_HEAD "nksfx 1\nrecette nom=r duree=1 boucle=non\n"
#define NK_TEST_LAYER "couche nom=a type=ton\n"

	const NkBrokenText kBroken[] = {
		{"", 0u, "vide"},
		{"bonjour\n", 1u, "pas une recette"},
		{"nksfx 9\n", 1u, "version 9"},
		{"nksfx 1\ncouche nom=a type=ton\nfin\n", 2u, "recette"},
		{NK_TEST_HEAD, 2u, "sans couche"},
		{NK_TEST_HEAD NK_TEST_LAYER, 3u, "sans « fin »"},
		{NK_TEST_HEAD NK_TEST_LAYER "ton frequense=3\nfin\n", 4u, "frequense"},
		{NK_TEST_HEAD NK_TEST_LAYER "ton frequence=abc\nfin\n", 4u, "abc"},
		{NK_TEST_HEAD NK_TEST_LAYER "ton frequence=nan\nfin\n", 4u, "nan"},
		{NK_TEST_HEAD NK_TEST_LAYER "ton frequence=1e99\nfin\n", 4u, "hors de"},
		{NK_TEST_HEAD NK_TEST_LAYER "ton frequence=-5\nfin\n", 4u, "hors de"},
		{NK_TEST_HEAD NK_TEST_LAYER "ton frequence\nfin\n", 4u, "clé=valeur"},
		{NK_TEST_HEAD NK_TEST_LAYER "ton forme=carré\nfin\n", 4u, "carré"},
		{NK_TEST_HEAD NK_TEST_LAYER "ton phase=0 phase=1\nfin\n", 4u, "deux fois"},
		{NK_TEST_HEAD NK_TEST_LAYER "bruit couleur=rose\nfin\n", 4u, "de type « ton »"},
		{NK_TEST_HEAD NK_TEST_LAYER "trompette x=1\nfin\n", 4u, "trompette"},
		{NK_TEST_HEAD NK_TEST_LAYER "reverberation salle=0.5\nfin\n", 4u, "pas sa place"},
		{NK_TEST_HEAD NK_TEST_LAYER "courbe cible=volume cles=0:0,0:1\nfin\n", 4u, "croissent pas"},
		{NK_TEST_HEAD NK_TEST_LAYER "courbe cible=volume cles=0:0,2:1\nfin\n", 4u, "position 2"},
		{NK_TEST_HEAD NK_TEST_LAYER "courbe cible=volume\nfin\n", 4u, "sans clés"},
		{NK_TEST_HEAD NK_TEST_LAYER "pilote parametre=vent cible=volume cles=0:0\nfin\n", 4u, "vent"},
		{NK_TEST_HEAD NK_TEST_LAYER "fin\n" NK_TEST_LAYER "fin\n", 5u, "nommées « a »"},
		{NK_TEST_HEAD "couche nom=e type=echantillon\nechantillon fichier=../secret.wav\nfin\n", 4u, "remonte"},
		{NK_TEST_HEAD "couche nom=e type=echantillon\nechantillon fichier=C:/secret.wav\nfin\n", 4u, "absolu"},
		{NK_TEST_HEAD "couche nom=g type=grains\ngrains frequenceMin=900 frequenceMax=100\nfin\n", 4u, "minimum"},
		{NK_TEST_HEAD "parametre nom=v min=1 max=0 defaut=0\n", 3u, "min < max"},
		{"nksfx 1\nrecette nom=r duree=1 boucle=oui\n" NK_TEST_LAYER "courbe cible=volume cles=0:0,1:-9\nfin\n", 4u,
		 "boucle"},
		{NK_TEST_HEAD "fin\n", 3u, "sans couche ouverte"}};

	/// Vrai si `word` apparaît dans `text`.
	bool Contains(const char *text, const char *word) {
		for (const char *at = text; *at != '\0'; ++at) {
			uint32 i = 0u;
			while (word[i] != '\0' && at[i] == word[i]) {
				++i;
			}
			if (word[i] == '\0') {
				return true;
			}
		}
		return false;
	}

	/// Les bits d'un flottant.
	uint32 Bits(float32 x) {
		union {
				float32 real;
				uint32 bits;
		} pun;

		pun.real = x;
		return pun.bits;
	}

	/// Le flottant dont les bits sont donnés.
	float32 FromBits(uint32 bits) {
		union {
				float32 real;
				uint32 bits;
		} pun;

		pun.bits = bits;
		return pun.real;
	}

	sfx::NkSfxRecipe gFirst;  ///< hors de la pile : une recette pèse une vingtaine de kilo-octets
	sfx::NkSfxRecipe gSecond; ///< idem

} // namespace

TEST_CASE(NKSFXCoreFormat, F1_RoundTrip) {
	sfx::NkSfxFormatError error;
	const bool read = sfx::NkSfxReadText(kFullText, sizeof(kFullText) - 1u, gFirst, &error);
	NkPrintfOutput("[F1] lecture : %s (ligne %u : %s)\n", read ? "oui" : "non", error.line, error.reason);
	ASSERT_TRUE_MSG(read, "la recette complète se lit");
	ASSERT_TRUE_MSG(gFirst.layerCount == 3u && gFirst.parameterCount == 2u && gFirst.reverb.present,
					"couches, paramètres et effets sont là");
	ASSERT_TRUE_MSG(Bits(gFirst.gain) == 0x80000000u, "le zéro négatif garde son signe");

	NkString once;
	NkString twice;
	ASSERT_TRUE_MSG(sfx::NkSfxWriteText(gFirst, once), "elle s'écrit");
	ASSERT_TRUE_MSG(sfx::NkSfxReadText(once.CStr(), once.Size(), gSecond), "elle se relit");
	ASSERT_TRUE_MSG(sfx::NkSfxWriteText(gSecond, twice), "elle se réécrit");
	ASSERT_TRUE_MSG(once == twice, "les deux textes sont les mêmes octets");

	gSecond.layers[0].tone.frequency = FromBits(Bits(gSecond.layers[0].tone.frequency) + 1u);
	ASSERT_TRUE_MSG(sfx::NkSfxWriteText(gSecond, twice) && !(once == twice), "NÉGATIF : un seul bit de plus se voit");

	sfx::NkSfxRandom random(77u);
	uint32 different = 0u;
	for (uint32 i = 0u; i < 20000u; ++i) {
		const float32 frequency = 1.f + 19999.f * random.Unit() * random.Unit() * random.Unit();
		const float32 volume = -100.f * random.Unit();
		gSecond.layers[0].tone.frequency = frequency;
		gSecond.layers[0].volume = volume;
		if (!sfx::NkSfxWriteText(gSecond, once) || !sfx::NkSfxReadText(once.CStr(), once.Size(), gFirst)) {
			++different;
			continue;
		}
		const bool same =
			Bits(gFirst.layers[0].tone.frequency) == Bits(frequency) && Bits(gFirst.layers[0].volume) == Bits(volume);
		different += same ? 0u : 1u;
	}
	NkPrintfOutput("[F1] 40 000 réels au hasard : %u écarts\n", different);
	ASSERT_TRUE_MSG(different == 0u, "chaque réel revient au bit près");
}

TEST_CASE(NKSFXCoreFormat, F2_HandWritten) {
	const char hand[] = "# un essai\r\n\r\n  nksfx   1 # version\r\n"
						"recette\tduree=0.50 nom=r   boucle=non\r\n"
						"  couche type=bruit nom=souffle # la couche\r\n"
						"    bruit couleur=rose\r\n  fin\r\n";
	ASSERT_TRUE_MSG(sfx::NkSfxReadText(hand, sizeof(hand) - 1u, gFirst), "le texte écrit à la main se lit");
	ASSERT_TRUE_MSG(gFirst.duration == 0.5f &&
						gFirst.layers[0].noise.color == sfx::NkSfxNoiseColor::NK_SfxNoiseColor_Pink,
					"ses valeurs sont les bonnes");
	NkString canonical;
	ASSERT_TRUE_MSG(sfx::NkSfxWriteText(gFirst, canonical), "il s'écrit en forme canonique");
	ASSERT_TRUE_MSG(!(canonical == NkString(hand)) && Contains(canonical.CStr(), "duree=0.5 "),
					"NÉGATIF : la forme canonique n'est pas l'entrée");
}

TEST_CASE(NKSFXCoreFormat, F3_ClearErrors) {
	uint32 wrong = 0u;
	const uint32 count = static_cast<uint32>(sizeof(kBroken) / sizeof(kBroken[0]));
	for (uint32 i = 0u; i < count; ++i) {
		uint32 size = 0u;
		while (kBroken[i].text[size] != '\0') {
			++size;
		}
		sfx::NkSfxFormatError error;
		gFirst.layerCount = 5u;
		const bool accepted = sfx::NkSfxReadText(kBroken[i].text, size, gFirst, &error);
		const bool good = !accepted && error.line == kBroken[i].line && Contains(error.reason, kBroken[i].word) &&
						  gFirst.layerCount == 0u;
		if (!good) {
			++wrong;
			NkPrintfOutput("[F3] cas %u : accepté %d, ligne %u (attendu %u), « %s » (attendu « %s »)\n", i,
						   accepted ? 1 : 0, error.line, kBroken[i].line, error.reason, kBroken[i].word);
		}
	}
	NkPrintfOutput("[F3] %u textes cassés, %u mal jugés\n", count, wrong);
	ASSERT_TRUE_MSG(wrong == 0u, "chaque faute est refusée à sa ligne, avec sa raison");
	const char correct[] = NK_TEST_HEAD NK_TEST_LAYER "ton frequence=3\nfin\n";
	ASSERT_TRUE_MSG(sfx::NkSfxReadText(correct, sizeof(correct) - 1u, gFirst),
					"NÉGATIF : sans la faute, le texte passe");
}

TEST_CASE(NKSFXCoreFormat, F4_DamagedTexts) {
	sfx::NkSfxRandom random(2027u);
	uint32 accepted = 0u;
	uint32 refused = 0u;
	uint32 unstable = 0u;
	for (uint32 round = 0u; round < 20000u; ++round) {
		NkVector<char> text;
		for (uint32 i = 0u; i + 1u < sizeof(kFullText); ++i) {
			text.PushBack(kFullText[i]);
		}
		const uint32 wounds = 1u + static_cast<uint32>(random.Next() % 4u);
		for (uint32 w = 0u; w < wounds && text.Size() > 1u; ++w) {
			const usize at = static_cast<usize>(random.Next() % text.Size());
			switch (random.Next() % 5u) {
				case 0u:
					text[at] = static_cast<char>(random.Next() & 0xFFu);
					break;
				case 1u:
					text[at] = static_cast<char>('0' + random.Next() % 10u);
					break;
				case 2u:
					text[at] = ' ';
					break;
				case 3u:
					text[at] = text[static_cast<usize>(random.Next() % text.Size())];
					break;
				default:
					text.Resize(at + 1u);
					break;
			}
		}
		sfx::NkSfxFormatError error;
		if (!sfx::NkSfxReadText(text.Data(), text.Size(), gFirst, &error)) {
			++refused;
			unstable += error.reason[0] == '\0' ? 1u : 0u;
			continue;
		}
		++accepted;
		NkString once;
		NkString twice;
		const bool stable = sfx::NkSfxWriteText(gFirst, once) &&
							sfx::NkSfxReadText(once.CStr(), once.Size(), gSecond) &&
							sfx::NkSfxWriteText(gSecond, twice) && once == twice;
		unstable += stable ? 0u : 1u;
	}
	NkPrintfOutput("[F4] 20 000 textes abîmés : %u refusés, %u acceptés, %u sans raison ou instables\n", refused,
				   accepted, unstable);
	ASSERT_TRUE_MSG(unstable == 0u, "un refus dit toujours pourquoi, un accord est stable");
	ASSERT_TRUE_MSG(accepted > 100u && refused > 1000u, "NÉGATIF : les deux issues arrivent vraiment");
}

TEST_CASE(NKSFXCoreFormat, F5_InMemory) {
	const char correct[] = NK_TEST_HEAD NK_TEST_LAYER "fin\n";
	sfx::NkSfxFormatError error;
	ASSERT_TRUE_MSG(sfx::NkSfxReadText(correct, sizeof(correct) - 1u, gFirst) && sfx::NkSfxValidate(gFirst),
					"NÉGATIF : la recette intacte est valide");
	gSecond = gFirst;
	gSecond.layers[0].tone.frequency = FromBits(0x7FC00000u);
	ASSERT_TRUE_MSG(!sfx::NkSfxValidate(gSecond, &error) && error.reason[0] != '\0', "un NaN est refusé");
	gSecond = gFirst;
	gSecond.layers[0].filterCount = 99u;
	ASSERT_TRUE_MSG(!sfx::NkSfxValidate(gSecond, &error) && Contains(error.reason, "tableau"),
					"un compte trop grand est refusé");
	gSecond = gFirst;
	gSecond.layers[0].name[0] = '#';
	ASSERT_TRUE_MSG(!sfx::NkSfxValidate(gSecond, &error) && error.reason[0] != '\0', "un « # » dans un nom est refusé");
	gSecond = gFirst;
	gSecond.layers[0].source = static_cast<sfx::NkSfxSource>(9);
	ASSERT_TRUE_MSG(!sfx::NkSfxValidate(gSecond, &error) && error.reason[0] != '\0', "une source inconnue est refusée");
	NkString text("reste");
	ASSERT_TRUE_MSG(!sfx::NkSfxWriteText(gSecond, text) && text.Size() == 0u, "rien n'est écrit en cas de refus");
}
