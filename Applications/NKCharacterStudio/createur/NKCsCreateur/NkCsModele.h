// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Applications/NKCharacterStudio/createur/NKCsCreateur/NkCsModele.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
//
// =============================================================================
//  LES CHEVEUX MODELISES (NKCharacter Studio, lot 4 du createur, 25/12/2026)
// =============================================================================
//  Rodolf : « on pourra aussi faire des cheveux modelises, pas toujours en air, et ajouter juste de petites particules
//  de cheveux pour donner l'impression que tout est ainsi ». Tire des MEMES meches que les lots 1 a 3 :
//    la forme       un champ de densite des meches sur une grille (chaque point de meche compte dans sa case, puis un
//                   flou 3 x 3 x 3), dont on extrait la surface au seuil par la methode des « surface nets » (un sommet
//                   par case traversee, a la moyenne des passages du seuil sur ses aretes ; un quad par arete
//                   traversee). Les tresses et les locs donnent des tubes, l'afro un volume : la forme suit les meches.
//                   Le pas de la grille grandit jusqu'a tenir dans le budget d'affichage (voir plus bas). Les sommets
//                   entres dans le corps en sont ressortis ;
//    les uv         projection cylindrique autour de l'axe vertical du crane (u : l'angle, v : la hauteur) ;
//    le reflet      chaque sommet porte la direction des cheveux (celle du point de meche le plus proche), pour un
//                   reflet etire le long des meches (Kajiya et Kay) ; ecrite dans l'OBJ en commentaire « # t x y z »
//                   apres son « v » ;
//    les particules une meche sur 30 parmi celles qui poussent au-dessus du repere du crane, reechantillonnee en 8
//                   points et sortie du corps : les meches fines qui depassent de la forme.
//  Budget : triangles de la forme + 2 x segments des particules <= 1,5 x les triangles de 600 cartes du lot 2
//  (600 x 23 quads x 2). Criteres et contre-epreuves : Tests/agents_14-10/nkavatar_createur/criteres_modelises.json.
// -----------------------------------------------------------------------------
#pragma once
#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace studio {

		/**
		 * @brief La commande `--modeler <corps.obj> <meches.nkmeches> <sortie.obj> [coiffure.nkcoiffure]`.
		 * @param corps Le corps (OBJ, metres) sur lequel la coiffure a pousse.
		 * @param meches La coiffure calculee (.nkmeches v1).
		 * @param sortie L'OBJ de la forme ; les particules s'ecrivent a cote (<sortie>_particules.nkmeches).
		 * @param coiffure La .nkcoiffure (nullptr : aucune ; reservee aux reglages a venir).
		 * @return 0 si les deux fichiers sont ecrits, 2 sinon (le motif est ecrit sur la sortie).
		 */
		int32 NkCsModelerCommande(const char *corps, const char *meches, const char *sortie, const char *coiffure);

	} // namespace studio
} // namespace nkentseu
