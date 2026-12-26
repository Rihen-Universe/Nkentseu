// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Applications/NKCharacterStudio/src/main.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// NKCharacter Studio (25/11/2026) : d'abord le visage, en ligne de commande (bancs et sondes) ; l'interface viendra.
//   --visage <f.nkchar> <sortie.obj>                    le visage parametrique (NkCsVisage.h)
//   --nkchar-aller-retour <f.nkchar> <copie.nkchar>      la sauvegarde sans perte
//   --source-mh <donnees> <reglages.nkmh> <sortie.obj>   la source B seule (NkSourceMakeHuman.h)
//   --subdiviser <cage.obj> <sortie.obj> <niveaux>       Catmull-Clark par-dessus une cage (NkCsLissage.h)
//   --valider <maillage.obj> [brut.obj]                  le validateur (NkCsValidateur.h)
//   --valider-rig <donnees> <reglages.nkmh|->            le squelette regresse sous des poses types
//   --poser-ik <squelette.txt> <cibles.txt> <sortie.txt>   (26/12/2026) la pose par cibles et IK (NkCsPoseIK.h)
//   --zones-param <base> <zones> <pile> <sortie.obj>      (25/12/2026) les deformations par zone (NkAvatarZonesParam.h),
//                                                        le banc de « gonfler » (criteres_gonfler.json)
//   (sans argument)                                      lance la fenetre, NKCharacterStudioFenetre.exe (24/12)
// Se lance depuis la racine Nkentseu\ ; aucune fenetre a lui (la fenetre est un autre executable).
// -----------------------------------------------------------------------------
#include "NKCharacterStudio/NkCsLancerFenetre.h"
#include "NKCharacterStudio/NkCsLissage.h"
#include "NKCharacterStudio/NkCsPoseIK.h"
#include "NKCharacterStudio/NkCsValidateur.h"
#include "NKCharacterStudio/NkCsVisage.h"
#include "NKCharacterStudio/Sources/NkSourceMakeHuman.h"
#include "NKAvatar/NkAvatarZonesParam.h"
#include "NKCore/Text/NkSortie.h"

namespace {
	bool Egal(const char *a, const char *b) {
		while (*a && *a == *b) {
			++a;
			++b;
		}
		return *a == *b;
	}
} // namespace

int main(int argc, char **argv) {
	using namespace nkentseu;
	if (argc >= 4 && Egal(argv[1], "--visage"))
		return (int)studio::NkCsVisage(argv[2], argv[3]);
	if (argc >= 4 && Egal(argv[1], "--nkchar-aller-retour"))
		return (int)studio::NkCsAllerRetour(argv[2], argv[3]);
	if (argc >= 5 && Egal(argv[1], "--source-mh"))
		return (int)avatar::NkAvBancMh(argv[2], argv[3], argv[4]);
	// (06/12, nkcharacter-modele-1) le validateur (NkCsValidateur.h) : mesure, ne juge pas
	if (argc >= 3 && Egal(argv[1], "--valider"))
		return (int)studio::NkCsValider(argv[2], argc >= 4 ? argv[3] : nullptr);
	if (argc >= 4 && Egal(argv[1], "--valider-rig"))
		return (int)studio::NkCsValiderRig(argv[2], argv[3]);
	// (25/12/2026, criteres_gonfler.json) les deformations par zone sur n'importe quelle base, comme NKCraft
	// --avatar-zones-param : le banc de « gonfler » se construit avec le studio
	if (argc >= 6 && Egal(argv[1], "--zones-param"))
		return (int)avatar::NkAvBancZonesParam(argv[2], argv[3], argv[4], argv[5]);
	// (26/12/2026) la pose d'une image de reference : des cibles appliquees au squelette Rihen par l'IK de NKAnima
	if (argc >= 5 && Egal(argv[1], "--poser-ik"))
		return (int)studio::NkCsPoserIK(argv[2], argv[3], argv[4]);
	// (25/11, nkcharacter-visage-2) la subdivision seule, sur une cage deja ecrite (le temoin du « au bit » : elle doit
	// redonner les octets du .lisse.obj que --visage ecrit quand le .nkchar porte « subdivision N »)
	if (argc >= 5 && Egal(argv[1], "--subdiviser")) {
		uint32 n = 0u;
		for (const char *c = argv[4]; *c >= '0' && *c <= '9'; ++c)
			n = n * 10u + (uint32)(*c - '0');
		if (n < 1u || n > 4u) {
			NkPrintfSortie("[subdiviser] ECHEC : niveaux %s (1 a 4)\n", argv[4]);
			return 2;
		}
		return (int)studio::NkCsSubdiviser(argv[2], argv[3], n);
	}
	// (24/12, « oui » du coordinateur) SANS argument (un double-clic) : la fenetre du studio,
	// NKCharacterStudioFenetre.exe posee a cote ; absente, l'aide comme avant. Avec des arguments, rien ne change.
	if (argc == 1) {
		int32 code = 0;
		if (studio::NkCsLancerFenetre(code))
			return (int)code;
	}
	NkPrintfSortie("NKCharacterStudio : --visage <f.nkchar> <sortie.obj> | --nkchar-aller-retour <f.nkchar> <copie> | "
				   "--source-mh <donnees> <reglages.nkmh> <sortie.obj> | --subdiviser <cage.obj> <sortie.obj> <niveaux>\n");
	return 1;
}
