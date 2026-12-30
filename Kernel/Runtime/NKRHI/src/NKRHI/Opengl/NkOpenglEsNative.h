/**
 * @file NkOpenglEsNative.h
 * @brief LE GLSL DE BUREAU DONNÉ À UN GL ES NATIF (Android, HarmonyOS)
 * @details POURQUOI (24/12/2026, mesuré sur l'APK de ConquerrorMonde) : sur Android, le moteur passe par
 *          le dorsal OpenGL (contexte EGL en GL ES 3.x) mais tous ses nuanceurs viennent du chemin NkSL, dont la cible GLSL
 *          est celle du BUREAU (« #version 430 core » ; NkSLTarget n'a pas de cible ES). Le pilote ES refusait chacun d'eux
 *          (« 'core' : invalid version directive », « No precision specified for (float) ») : PBR, ciel, ombres, 2D... ;
 *          NKRenderer ne s'initialisait pas et le jeu quittait au démarrage.
 *
 *          CE QUE FAIT CE MODULE : il remplace la SEULE ligne « #version » de bureau par « #version 310 es » ou « 320 es »
 *          (selon le contexte) et pose les précisions par défaut qu'ES exige. Le reste du texte n'est pas touché : les
 *          layout(binding = N) et les layout(location = N) des variables entre étages, que le générateur NkSL écrit, sont
 *          légaux en GLSL ES 3.10 et plus. Mesure hors appareil (glslangValidator du SDK Vulkan, 68 nuanceurs générés par NkSL
 *          pour ConquerrorMonde) : 68 sur 68 acceptés en 310 es et en 320 es ; sans les précisions, 35 refusés ; en 300 es,
 *          65 refusés (location sur les variables entre étages : ES 3.0 ne le permet pas).
 *
 *          CE QU'IL NE FAIT PAS : un contexte GL ES 3.0 (l'émulateur Android en rendu logiciel, de vieux téléphones) demande
 *          l'adaptation complète de WebGL2 (NkWebGL2AdaptGLSL, NkOpenglDevice.cpp : liaisons retirées puis reposées par nom).
 *          Ici, un contexte 3.0 reçoit « 310 es » et le pilote le refuse PAR SON NOM au journal (jamais un silence).
 *
 *          Un source déjà ES (« #version 3x0 es ») ou sans ligne #version est rendu tel quel.
 *          Fonctions pures (texte vers texte) : compilées partout, appelées seulement par le device GL des cibles ES natives ;
 *          le banc hors appareil les appelle sur un PC.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRHI_NKOPENGLESNATIVE_H__
#define __NKENTSEU_NKRHI_NKOPENGLESNATIVE_H__

#include "NKContainers/String/NkString.h"

namespace nkentseu {

	/// @brief Vrai si `src` commence (après blancs et commentaires) par une ligne « #version » SANS le profil « es ».
	bool NkGlslIsDesktop(const char *src);

	/// @brief La version GLSL ES à viser pour un contexte GL ES <majeur>.<mineur> : 320 dès 3.2, 310 sinon.
	int NkGlslEsVersionForContext(int major, int minor);

	/// @brief Réécrit un GLSL de bureau pour GL ES : la ligne « #version ... » devient « #version <versionEs> es »
	///        suivie des
	/// précisions par défaut. Rend le texte inchangé s'il n'est pas de bureau (NkGlslIsDesktop faux).
	/// `versionEs` : 310 ou 320 (une autre valeur est ramenée à 310).
	NkString NkGlslDesktopToEs(const char *src, int versionEs);

	// (24/12/2026, mesuré sur l'émulateur Android en GL ES 3.1) UN SOURCE DÉJÀ ES PLUS RÉCENT QUE
	// LE CONTEXTE : le chemin VK -> GL (SPIRV-Cross, NkShaderConvert.cpp) écrit « #version 320 es » en dur ; un
	// contexte 3.1 le refuse (« '320' : client/version number not supported ») : Decal et Trail ne se dessinaient pas.
	// Ramené à « 310 es », le même texte passe s'il n'emploie rien de propre à 3.2 (mesure : decal et trail, sommet et
	// fragment, acceptés en 310 par glslangValidator). S'il emploie du 3.2, le pilote le refuse par son nom, comme
	// avant.

	/// @brief Vrai si `src` est un GLSL ES dont la version (« #version 320 es ») dépasse `versionEs`.
	bool NkGlslEsExceedsContext(const char *src, int versionEs);

	/// @brief Ramène la ligne « #version NNN es » à « #version <versionEs> es ». Rend le texte inchangé si
	/// NkGlslEsExceedsContext est faux.
	NkString NkGlslEsClampToContext(const char *src, int versionEs);

} // namespace nkentseu

#endif // __NKENTSEU_NKRHI_NKOPENGLESNATIVE_H__
