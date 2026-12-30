/**
 * @file NkMaterialBindings.h
 * @brief Les numéros de liaison du jeu de descripteurs des matériaux (set 2), écrits en un seul endroit.
 * @details Les numeros de binding du SET MATERIAU (set 2), en un seul endroit.
 *
 *          POURQUOI CE FICHIER EXISTE : un defaut MESURE le 2026-08-22
 *            En ajoutant le masque par texture, j'ai voulu verifier que le temoin
 *            Demo4..Demo8 saurait attraper une erreur de binding. J'ai donc ecrit
 *            volontairement le descripteur sur le binding 10, ABSENT du layout.
 *
 *            Resultat : **aucune erreur, aucun avertissement, aucune ligne de journal, et
 *            les cinq signatures identiques.** Le moteur ecrit sans broncher un
 *            descripteur sur un binding que son propre layout ne declare pas. La texture
 *            n'arrive jamais au shader, et rien ne le dit.
 *
 *            C'est la forme exacte de la regle deja inscrite au CLAUDE.md parent : « un
 *            parametre qui n'est pas honore est pire qu'un parametre absent ». Un
 *            parametre absent casse ; un parametre ignore rend une image plausible.
 *
 *            Tant que le RHI ne saura pas refuser ce cas, la parade est ici : **UN SEUL
 *            nombre, cite par les DEUX cotes**. Le C++ construit son layout et ecrit ses
 *            descripteurs avec ces constantes ; le banc `NkMatGraphCheck` lit le SHADER
 *            sur le disque et compare le binding qu'il y trouve a la constante. Les deux
 *            chemins se valident l'un l'autre : changer un seul cote met le banc au
 *            rouge, ce que le temoin d'images ne sait pas faire.
 *
 *          AUCUNE DEPENDANCE, VOLONTAIREMENT. Ce fichier doit pouvoir etre inclus par un
 *            banc console qui ne lie ni NKRenderer ni NKRHI. C'est ce qui rend la
 *            verification croisee possible sans trainer un device.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKMATERIALBINDINGS_H__
#define __NKENTSEU_NKRENDERER_NKMATERIALBINDINGS_H__

namespace nkentseu {
	namespace renderer {

		// Set 2 = les ressources PAR INSTANCE de materiau. Le layout est UNIQUE et
		// partage par tous les archetypes : ajouter un binding ici le donne a
		// tout le monde, y compris aux gabarits qui n'en veulent pas.
		//
		// ⚠️ 0, 1, 2 sont pris par les sets globaux (camera, objet, lumieres) et
		// le binding 8 par l'UBO du materiau : d'ou le saut de 7 a 9. L'histoire
		// est dans NkMaterialSystem.cpp : un second Add(4, SAMPLER) ecrasait
		// l'Add(4, UBO) dans le tableau de descripteurs GL.
		/**
		 * @brief Les numéros de liaison du set 2, les ressources par instance de matériau (textures, bloc
		 *        uniforme du matériau en 8, masques et détails plus loin).
		 */
		enum : unsigned int {
			NK_MATBIND_ALBEDO = 3, ///< Liaison de la couleur.
			NK_MATBIND_NORMAL_OR_MATCAP = 4, ///< Liaison des normales ou de la capture de matière.
			NK_MATBIND_ORM = 5, ///< Liaison de la carte d'occlusion, rugosité et métal.
			NK_MATBIND_EMISSIVE = 6, ///< Liaison de l'émission.
			NK_MATBIND_HEIGHT = 7, ///< Liaison de la hauteur.
			NK_MATBIND_UBO = 8, ///< Liaison du bloc de paramètres.
			/// @brief Carte de masque des couches (LayeredV1). Quatre canaux = quatre
			/// masques dans une seule texture.
			/// (15/12/2026) 25 et plus 9 : sous DX11 le registre d'une texture est son binding QUEL
			/// QUE SOIT LE SET (voir NK_MATBIND_DETAIL juste dessous). Le binding 9 du set GLOBAL porte le prefiltre de
			/// l'IBL (TextureCube t9, NkRender3D.cpp, BindTextureSampler(gs, 9, ...)) ; chaque instance ecrivait son
			/// masque 2D sur le binding 9 de SON set, lie APRES le set global : t9 devenait une Texture2D, et le
			/// SampleLevel du prefiltre (pbr.frag) rendait 0. Mesure : sous DX11 les metaux rugueux sortaient NOIRS
			/// (sph, rugosite 0,5 et 1), avant comme apres le contrat demi. 25 est libre en texture partout (le set
			/// global n'y met qu'un tampon uniforme, b25, autre espace) ; la contre-epreuve : NK_MUTATION_MASQUE_T9=1
			/// (NkMaterialSystem.cpp, LiaisonMasqueCouches) remet 9.
			/// NK_MATBIND_LAYER_MASK = 9, // (avant le 15/12/2026 : collision t9 sous DX11, voir ci-dessus)
			NK_MATBIND_LAYER_MASK = 25,
			/// @brief (09/11/2026) La carte de DETAIL (micro-relief tuile : pores, fines
			/// rides), OPT-IN par materiau. 31 et pas 10 : le registre HLSL d'une
			/// texture est son binding QUEL QUE SOIT LE SET (NkSLCodeGenHLSL), et le
			/// nuanceur PBR prend deja t3..t30 sauf 25 dans ses sets 0 et 2 ; 31 est
			/// libre partout. Lue par pbr.frag.nksl seulement si uObj.wetParams.w > 0.
			NK_MATBIND_DETAIL = 31,
		};

		/// @brief Nom du sampler tel qu'il est ECRIT dans le shader. Le banc le cherche
		/// par ce nom : renommer d'un cote sans l'autre met le banc au rouge.
		static const char *const NK_MATBIND_LAYER_MASK_SAMPLER = "tMask";
		static const char *const NK_MATBIND_DETAIL_SAMPLER = "tDetail"; ///< Nom de l'échantillonneur de détail.

		// ─────────────────────────────────────────────────────────────────────
		// LES SLOTS DE TEXTURE UTILISABLES PAR UN GRAPHE DE MATERIAU
		// ─────────────────────────────────────────────────────────────────────
		/// @brief ⚠️ AUCUN BINDING NOUVEAU. C'est le resultat d'une mesure, pas une
		/// economie de paresse, et ca ecarte le risque le plus serieux du
		/// chantier : toucher au layout PARTAGE par tous les archetypes.
		///
		/// CE QUI A ETE MESURE le 2026-08-22, et qui change la reponse :
		///
		/// 1. Le shader PBR declare **27 samplers en fragment** a lui seul (5 dans
		///    le set materiau, 22 dans le set global : IBL, atlas d'ombres, 12
		///    lumieres, voxels, LTC, matcap). La specification OpenGL ne garantit
		///    que **16** unites de texture par etage ; le moteur depasse donc deja
		///    le minimum garanti et s'appuie sur les 32 que donnent les pilotes
		///    reels. ⚠️ C'est une dette ANTERIEURE a ce chantier : je la nomme,
		///    je ne l'aggrave pas. Un budget calcule sur « 16 moins ce qui est
		///    pris » serait deja negatif : le chiffre n'aurait aucun sens.
		///
		/// 2. Le depot REUTILISE DEJA le meme binding pour des usages differents
		///    selon le shader : le binding 3 porte `tAlbedo` en PBR et
		///    `tReflection` en sol miroir ; le binding 4 porte `tNormal`,
		///    `tMatcap`, `tReflectionBack` ou `tShadowRamp` selon l'archetype.
		///    **Le sens d'un binding est donc LOCAL AU SHADER**, et c'est une
		///    propriete etablie du depot, pas une invention.
		///
		/// CONSEQUENCE : un materiau ENGENDRE n'a que faire de `tAlbedo` ou de
		/// `tHeight` : ces slots sont morts pour lui. Il reutilise donc les six
		/// emplacements que le layout declare deja, dans l'ordre. Le plafond n'est
		/// pas un chiffre choisi : **c'est le nombre de slots existants**.
		///
		/// Ce que ca evite, et c'est le point : pas de binding neuf, donc pas de
		/// nouvelle occasion d'ecrire sur un binding que le layout ne declare pas
		/// la panne silencieuse mesuree le 22/08, qui ne produit ni erreur, ni
		/// journal, ni difference d'image.
		static const unsigned int NK_MATBIND_GRAPH_SLOTS[] = {
			NK_MATBIND_ALBEDO,			 // 3
			NK_MATBIND_NORMAL_OR_MATCAP, // 4
			NK_MATBIND_ORM,				 // 5
			NK_MATBIND_EMISSIVE,		 // 6
			NK_MATBIND_HEIGHT,			 // 7
			NK_MATBIND_LAYER_MASK,		 // 25 (9 avant le 15/12/2026)
		};

		/// @brief LE PLAFOND. Une seule source : le compilateur le lit ici, le banc le
		/// lit ici, et le banc verifie en plus que le shader emis ne declare aucun
		/// binding hors de cette table. S'il vivait a deux endroits, un
		/// compilateur qui autorise 8 et un layout qui en declare 6 ecrirait sur
		/// deux bindings inexistants, sans un mot.
		static const unsigned int NK_MATBIND_GRAPH_SLOT_COUNT = 6;

		/// @brief Le nom des samplers engendres. Numerotes, parce qu'un graphe ne sait
		/// pas ce que sa Nieme texture represente : c'est l'auteur qui le sait, et
		/// il l'a mis dans le nom du noeud, pas dans celui du slot.
		static const char *const NK_MATBIND_GRAPH_SAMPLER_PREFIX = "nkGraphTex";

		// ─────────────────────────────────────────────────────────────────────
		// LE BLOC DES PARAMETRES EXPOSES D'UN GRAPHE
		// ─────────────────────────────────────────────────────────────────────
		// Meme raisonnement que les slots de texture, et meme conclusion : AUCUN
		// binding neuf. Le binding 8 porte l'UBO du materiau pour les archetypes
		// ecrits a la main (`NkPBRParams`, `NkToonParams`...). Un materiau
		// ENGENDRE n'en a aucun usage : il n'a pas de struct figee, donc le slot
		// est libre pour lui, exactement comme `tAlbedo` l'etait.
		//
		// ⚠️ ET C'EST UN BLOC PAR INSTANCE, PAS PAR MATERIAU. Le cas qui compte
		// est « le meme materiau, deux objets, deux valeurs » : il exige que
		// chaque objet ait son propre contenu. Le cout est donc REEL et il est
		// nomme ici plutot que laisse a deduire : un tampon uniforme par objet
		// (ou des push constants pour les petits blocs), donc une ecriture et une
		// liaison de plus par objet dessine. Quelqu'un doit pouvoir contester ce
		// cout en le voyant ecrit, pas le decouvrir dans un profil.
		static const unsigned int NK_MATBIND_GRAPH_PARAMS = NK_MATBIND_UBO; ///< 8

		/// @brief Le nom du bloc dans le shader engendre. Le moteur ne s'en sert pas
		/// il ecrit a des DECALAGES : mais un humain qui lit le shader doit
		/// reconnaitre d'ou viennent ces valeurs.
		static const char *const NK_MATBIND_GRAPH_PARAMS_BLOCK = "NkGraphParams";
		/// @brief Nom de la variable des paramètres d'un graphe.
		static const char *const NK_MATBIND_GRAPH_PARAMS_VAR = "nkParams";

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKMATERIALBINDINGS_H__
