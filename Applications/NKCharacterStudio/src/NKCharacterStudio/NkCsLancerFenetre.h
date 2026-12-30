// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkCsLancerFenetre.h
 * @brief LANCER LA FENETRE DU STUDIO (24/12/2026, « oui » du coordinateur)
 * @details Rodolf a lance NKCharacterStudio.exe par un double-clic et n'a eu que l'aide de la ligne de commande.
 * Desormais, SANS argument, NKCharacterStudio lance la fenetre du studio, NKCharacterStudioFenetre.exe, cherchee dans
 * son propre dossier, puis dans le dossier voisin NKCharacterStudioFenetre\ (Jenga range chaque projet dans
 *          Build/Bin/<config>/<projet>/). Avec des arguments, rien ne change.
 *
 *          Deux manieres d'attendre :
 *            - lance d'une console ou par un double-clic : la fenetre part, NKCharacterStudio rend la main tout de
 * suite (la console ne reste pas ouverte derriere la fenetre) ;
 *            - lance par un script, la sortie redirigee dans un fichier ou un tube : la fenetre ecrit dans la meme
 * sortie, NKCharacterStudio attend qu'elle se ferme et rend son code (c'est ce que mesurent les bancs). Hors Windows :
 * rend faux (l'aide s'affiche comme avant) ; a ecrire quand le studio sortira sur ces systemes. Banc :
 * Tests/agents_14-10/nkavatar_createur/banc_lanceur.py (criteres_lanceur.json, ecrits avant le code).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace studio {

		/// Lance NKCharacterStudioFenetre.exe pose a cote de l'executable courant. Rend vrai si la fenetre a ete lancee
		/// (`code` recoit alors son code de sortie quand la sortie est redirigee, 0 sinon) ; faux si elle est absente
		/// ou n'a pas pu partir (l'appelant affiche alors l'aide).
		bool NkCsLancerFenetre(int32 &code) noexcept;

	} // namespace studio
} // namespace nkentseu
