/**
 * @file NkExpliqueGabarit.h
 * @brief le gabarit d'une vidéo explicative (format .nkexplique), lu en mémoire.
 * @details Le gabarit est un fichier TEXTE qu'un humain écrit et relit : il décrit les plans (scène 3D, caméra, durée), la
 *          piste de texte dite mot par mot et les éléments posés par-dessus (étiquettes, pastilles, cartes de code). Le format
 *          complet, avec un exemple, est dans le README.md de l'outil. Ce fichier ne fait que LIRE : aucun calcul de temps
 *          (NkExpliqueTemps.h), aucune peinture (NkExplique2D.h).
 *
 *          Les nombres sont lus STRICTEMENT (tout le mot ; le point ou la virgule décimale) : une ligne illisible fait refuser
 *          le gabarit, avec son numéro de ligne, au lieu d'être ignorée en silence.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKEXPLIQUE_NKEXPLIQUEGABARIT_H__
#define __NKENTSEU_NKEXPLIQUE_NKEXPLIQUEGABARIT_H__

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"

namespace nkentseu {
	namespace explique {

		/// Une couleur 8 bits par canal (le gabarit l'écrit RRGGBB ou RRGGBBAA).
		struct Couleur {
				uint8 r = 255, g = 255, b = 255, a = 255;
		};

		/// Une clé de la caméra : au temps `t` (secondes, temps GLOBAL de la vidéo), l'œil et le point visé en mètres,
		/// la focale en millimètres (capteur de 36 mm, comme l'atelier de NKCraft). `arret` : vitesse nulle à la clé.
		struct CleCamera {
				float32 t = 0.f;
				float32 oeil[3] = {0.f, 0.f, 0.f};
				float32 cible[3] = {0.f, 0.f, 0.f};
				float32 focale = 50.f;
				bool arret = false;
		};

		/// Un mouvement d'une partie de la scène : entre t0 et t1 (temps GLOBAL), la partie (un nom, ou un préfixe
		/// suivi de `*`) va de son décalage courant au décalage `d` (mètres, depuis sa place dans le document), en
		/// douceur. Après t1, elle garde `d` jusqu'au mouvement suivant de la même partie.
		struct Mouvement {
				char partie[32] = {0};
				float32 t0 = 0.f, t1 = 0.f;
				float32 d[3] = {0.f, 0.f, 0.f};
				int32 ligne = 0;
		};

		/// Ce qui se peint par-dessus l'image 3D, pendant un plan.
		enum class Genre {
			Dit, ///< la piste de texte : des mots dits un par un, le mot courant surligné dans un cadre à poignées
			Etiquette, ///< un texte relié par un trait fin à un point de la scène 3D (qui suit sa partie si elle bouge)
			Pastille,  ///< une petite étiquette arrondie, posée à un endroit de l'image
			Code	   ///< une carte de code : un titre et des lignes en police à chasse fixe, colorées
		};

		struct Element {
				Genre genre = Genre::Dit;
				int32 ligne = 0;
				float32 t0 = 0.f, t1 = 0.f; ///< temps RELATIFS au début du plan
				NkString texte;				///< les mots (Dit), le texte (Etiquette, Pastille), le titre (Code)
				// Etiquette
				float32 ancre[3] = {0.f, 0.f, 0.f}; ///< le point de la scène (mètres, repère du document)
				char suit[32] = {0};				///< la partie dont l'ancre suit le décalage (vide : aucune)
				float32 vers[2] = {60.f, -40.f};	///< où se pose le texte, en pixels depuis le point projeté
				// Pastille (x, y : le centre) et Code (x, y, l, h : le rectangle)
				float32 x = 0.f, y = 0.f, l = 0.f, h = 0.f;
				Couleur couleur;
				NkVector<NkString> lignes; ///< les lignes d'une carte de code
		};

		/// Un plan : une durée, une scène (ou aucune), ses éléments. `fondu` : un fondu enchaîné depuis le plan
		/// d'avant.
		struct Plan {
				char nom[32] = {0};
				float32 duree = 0.f;
				float32 debut = 0.f; ///< temps global du début (calculé à la lecture)
				float32 fondu = 0.f;
				int32 groupe = -1; ///< le groupe de scène du plan (-1 : aucune scène)
				int32 ligne = 0;
				NkVector<Element> elements;
		};

		/// Un groupe de scène : des plans CONSÉCUTIFS sur le même document. L'atelier de NKCraft le pose une fois et en
		/// rend toutes les images ; la caméra et les mouvements y forment UNE trajectoire continue.
		struct Groupe {
				NkString scene; ///< le document .nkscene (chemin résolu)
				float32 debut = 0.f, fin = 0.f;
				NkVector<CleCamera> cles;
				NkVector<Mouvement> mouvements;
		};

		/// (24/12/2026, demande de Rodolf : « format vertical et non vertical ») Un format déclaré par le gabarit :
		/// `format <nom> <largeur> <hauteur> <ips>`. Une ligne préfixée `<nom>:` ne vaut que pour ce format : la mise
		/// en page (caméras, étiquettes, cartes) s'écrit pour chacun, sans recadrer l'un dans l'autre.
		struct Format {
				char nom[32] = {0};
				int32 l = 0, h = 0, ips = 30;
		};

		struct Gabarit {
				int32 l = 1080, h = 1920, ips = 30;
				char format[32] = {0}; ///< le nom du format choisi (le premier déclaré si rien n'est demandé)
				NkVector<Format> formats;
				int32 qp = 18;
				NkString
					sortie; ///< le film .mp4 : chemin absolu, ou nom relatif au dossier de travail (voir CheminFilm)
				bool sortieRelative =
					true;		  ///< (24/12) un nom relatif va dans le dossier de travail, jamais à côté du gabarit
				NkString dossier; ///< le dossier du gabarit (les chemins relatifs s'y résolvent)
				Couleur fondHaut, fondBas;
				float32 vignette = 0.3f;
				NkString policeTexte, policeGrasse, policeCode;
				float32 motsY = 190.f, motsTaille = 40.f;
				Couleur motsPasses, motsCourant, cadre;
				// les réglages de l'atelier de NKCraft (fond et sol de la scène, en couleurs LINÉAIRES 0..1)
				float32 atelierFond[3] = {0.010f, 0.011f, 0.013f};
				float32 atelierSol[3] = {0.020f, 0.021f, 0.024f};
				bool atelierSolActif = true;
				NkVector<Plan> plans;
				NkVector<Groupe> groupes;
				Gabarit();
		};

		/// Lit le gabarit `chemin` pour le format `format` (nullptr ou vide : le premier déclaré). Rend faux et écrit
		/// la raison (avec la ligne) dans `erreur` si une ligne est illisible, si un élément est posé hors d'un plan,
		/// si le format demandé n'est pas déclaré ou si aucun plan n'est décrit. Quand le gabarit déclare plusieurs
		/// formats, le nom du film reçoit `_<format>` avant son extension.
		bool LireGabarit(const char *chemin, Gabarit &g, NkString &erreur, const char *format = nullptr);

		/// Le chemin du film : `sortie` s'il est absolu, sinon `<travail>/<sortie>` (le dépôt qui porte le gabarit ne
		/// reçoit jamais de film).
		NkString CheminFilm(const Gabarit &g, const char *travail);

		/// Lit une couleur RRGGBB ou RRGGBBAA (sans « # »).
		bool LireCouleur(const char *s, Couleur &c);

		/// Un nombre STRICT : tout le mot est lu (signe, chiffres, point ou virgule décimale).
		bool LireNombre(const char *s, float32 &v);

	} // namespace explique
} // namespace nkentseu

#endif // __NKENTSEU_NKEXPLIQUE_NKEXPLIQUEGABARIT_H__
