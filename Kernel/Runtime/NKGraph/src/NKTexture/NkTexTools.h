#pragma once

#ifndef __NKENTSEU_NKGRAPH_NKTEXTOOLS_H__
#define __NKENTSEU_NKGRAPH_NKTEXTOOLS_H__
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexTools.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
//
// =============================================================================
//  LES OUTILS D'UN MODELE DE LANGAGE SUR UNE MATIERE (16/12/2026)
// =============================================================================
//  Rodolf (16/12) : « pourquoi le message ne peut pas etre libre et permettre a lagent
//  dutiliser les outils de generation creation edition de texture? »
//
//  Un outil a un nom, une phrase, un schema JSON et un exemple. L'appeler, c'est faire
//  ce que la main ferait : chaque outil finit en COMMANDES sur le document de l'atelier
//  (la porte unique), avec les memes refus motives et la meme annulation.
//
//  NI RESEAU, NI FENETRE, NI MODELE. NKCraft s'en sert par NkTexAgent ; Noge, Unkeny ou
//  un serveur MCP appellent la meme table :
//
//      NkTexTooling outils(atelier);
//      NkTexEffect e;
//      outils.All("poser_couche", "{\"nom\":\"mousse\",\"matiere\":\"mousse\"}", e);
//
//  UN OUTIL QUI CALCULE (regarder, comparer, les variantes) SE FAIT EN TROIS TEMPS, pour
//  qu'aucune fenetre ne gele : Call prepare et copie, Compute tourne sur n'importe
//  quel fil, Conclude rend le resultat sur le fil de l'application. `All` fait les trois.
// =============================================================================

#include "NKTexture/NkTexWorkshop.h"
#include "NKTexture/NkTexLook.h"

namespace nkentseu {
	namespace textures {

		/**
		 * @struct NkTexTool
		 * @brief Un outil qu'un modele de langage peut appeler sur une matiere : nom, phrase, schema, exemple.
		 * @note Chaque outil finit en COMMANDES sur le document de l'atelier : memes refus motives, meme annulation.
		 * @ingroup NKTexture
		 */
		struct NkTexTool {
				const char *name;		 ///< le nom que le modele appelle, ex. « poser_couche »
				const char *description; ///< ce que l'outil fait, pour le modele
				const char *schema;		 ///< ses parametres, en schema JSON
				const char *example;	 ///< des arguments justes : rendus avec chaque refus de forme
				const char *alias;		 ///< « voir|lire » : ce qu'un petit modele ecrit a la place
				bool essential;			 ///< garde dans le jeu reduit (petits modeles)
		};

		/**
		 * @fn NkTexToolCount
		 * @brief Le nombre d'outils de la table.
		 * @return Le nombre d'outils.
		 * @ingroup NKTexture
		 */
		uint32 NkTexToolCount();
		/**
		 * @fn NkTexToolAt
		 * @brief Un outil de la table.
		 * @param i Son rang ; hors des bornes, le premier outil.
		 * @return L'outil.
		 * @ingroup NKTexture
		 */
		const NkTexTool &NkTexToolAt(uint32 i);
		/**
		 * @fn NkTexFindTool
		 * @brief Cherche un outil par son nom, puis par ses alias.
		 * @param name Le nom ecrit par le modele.
		 * @return L'outil, ou nullptr.
		 * @ingroup NKTexture
		 */
		const NkTexTool *NkTexFindTool(const char *name);

		/**
		 * @struct NkTexEffect
		 * @brief Ce qu'un appel d'outil a donne.
		 * @ingroup NKTexture
		 */
		struct NkTexEffect {
				bool ok = false;	 ///< l'appel a reussi
				bool change = false; ///< la matiere a change
				NkString text;		 ///< rendu au modele : le resultat, ou le refus et ce qui est permis
				NkString line;		 ///< pour l'utilisateur, une ligne : « Couche « mousse » posée »
				NkString image;		 ///< un PNG en base64 a montrer au modele (vide : aucune)
				NkString pattern;	 ///< pourquoi c'est refuse, sans plus : pour un geste de la main
		};

		/**
		 * @struct NkTexToolsHost
		 * @brief Ce que l'application permet d'ecrire sur le disque. Un modele ne choisit JAMAIS un chemin :
		 * l'application range la matiere la ou elle l'entend, ou refuse en disant quel bouton le fait.
		 * @note Chaque rappel nul est un geste refuse.
		 * @ingroup NKTexture
		 */
		struct NkTexToolsHost {
				void *data = nullptr; ///< rendu tel quel a chaque rappel (`d`)
				/** @brief Enregistre la matiere ; faux : refuse, et `answer` dit pourquoi. */
				bool (*Save)(void *d, NkTexWorkshop &a, NkString &answer) = nullptr;
				/** @brief Exporte les images a la taille `size` ; faux : refuse, et `answer` dit pourquoi. */
				bool (*ExportToFolder)(void *d, NkTexWorkshop &a, int32 size, NkString &answer) = nullptr;
				/**
				 * @brief Ou iront les images, demande AVANT de les calculer.
				 * @note `object` nul : un export ; sinon l'objet vise (vide : celui qui est choisi). Faux : refuse, et
				 *       `answer` dit pourquoi. Les fichiers s'ecrivent alors sur un autre fil, et le geste qui suit les
				 *       trouve faits. Absent : tout se fait d'un trait.
				 */
				bool (*Folder)(void *d, NkTexWorkshop &a, const char *object, NkString &folder,
							   NkString &answer) = nullptr;
				/** @brief Les fichiers que l'application tire des PNG (sur n'importe quel fil). */
				bool (*Bake)(const NkString &base, NkString &answer) = nullptr;
		};

		struct NkTexArguments;

		/**
		 * @class NkTexTooling
		 * @brief La table des outils appliquee a un atelier : ce qu'un modele appelle, fait comme la main le ferait.
		 * @note Ni reseau, ni fenetre, ni modele. Un outil qui calcule (regarder, comparer, les variantes) se fait en
		 *       trois temps pour qu'aucune fenetre ne gele : Call, Compute (n'importe quel fil), Conclude. All fait les
		 * trois.
		 * @ingroup NKTexture
		 */
		class NkTexTooling {
			public:
				NkTexToolsHost host; ///< ce que l'application permet d'ecrire sur le disque
				/** @brief Vrai : le modele lit les images, il les recoit avec les mesures. */
				bool images = false;
				/** @brief Ce que l'utilisateur a ecrit : un chemin de fichier n'est accepte que s'il y figure. */
				NkString speech;

				/**
				 * @brief Applique la table des outils a un atelier.
				 * @param a L'atelier ; il doit vivre plus longtemps que l'outillage.
				 */
				explicit NkTexTooling(NkTexWorkshop &a) : mA(a) {
				}

				/**
				 * @fn Begin
				 * @brief Une demande commence : « avant » sera la matiere de maintenant.
				 */
				void Begin();

				/**
				 * @fn Call
				 * @brief Premier temps d'un appel d'outil, sur le fil de l'application : prepare et copie.
				 * @param name Le nom de l'outil (ou un alias).
				 * @param arguments Ses arguments, en JSON (un JSON presque juste est repare).
				 * @param e Recoit l'effet ; complet si l'appel rend vrai.
				 * @return Vrai : `e` est complet. Faux : un calcul reste a faire (Compute, puis Conclude).
				 */
				bool Call(const char *name, const char *arguments, NkTexEffect &e);
				/**
				 * @fn Compute
				 * @brief Deuxieme temps : le calcul, sur n'importe quel fil ; ne touche pas a l'atelier.
				 */
				void Compute(); ///< sur n'importe quel fil ; ne touche pas a l'atelier
				/**
				 * @fn Conclude
				 * @brief Troisieme temps, sur le fil de l'application : rend le resultat du calcul.
				 * @param e Recoit l'effet complet.
				 */
				void Conclude(NkTexEffect &e);

				/**
				 * @fn All
				 * @brief Les trois temps d'un trait : Call, puis au besoin Compute et Conclude.
				 * @param name Le nom de l'outil.
				 * @param arguments Ses arguments, en JSON.
				 * @param e Recoit l'effet complet.
				 */
				void All(const char *name, const char *arguments, NkTexEffect &e) {
					if (!Call(name, arguments, e)) {
						Compute();
						Conclude(e);
					}
				}

			private:
				enum class Category : uint8 { NK_Category_Look, NK_Category_Compare, NK_Category_Variants };

				struct View {
						graph::NkNodeGraph graph;
						float32 tile = 1.f;
						NkTexMaps maps;
						NkTexMeasures measures;
						bool ok = false;
						NkString error, title;
				};

				void Add(const graph::NkNodeGraph &g, float32 tile, const char *title = "");
				bool Reject(NkTexEffect &e, const NkTexTool *o, const NkString &why);
				/**
				 * @brief Joue des lignes de commande, en un cran. Au premier refus, rien n'est fait.
				 */
				bool Apply(const NkString &lines, const NkString &line, NkTexEffect &e);
				/**
				 * @brief Des commandes qu'un modele n'ecrit pas lui-meme : un fichier que l'utilisateur n'a pas donne,
				 * un geste qui a son outil.
				 */
				bool Forbidden(const NkString &lines, NkString &why) const;
				bool Look(const NkTexArguments &a, NkTexEffect &e);
				bool Compare(const NkTexArguments &a, NkTexEffect &e);
				bool Variants(const NkTexArguments &a, NkTexEffect &e);
				void ViewGraph(const NkString &node, NkTexEffect &e);
				void Problems(NkString &o);
				bool
				Gesture(NkTexEffect &e); ///< poser, enregistrer, exporter : ce que l'application fait. Toujours complet

				NkTexWorkshop &mA;
				// un geste qui ecrit des images : elles se font dans Compute
				NkString mGesture, mObject, mFolder, mTextCopy, mError;
				int32 mSize = 1024;
				uint32 mVersionCopy = 0;
				NkTexDocument::Export mExport;
				bool mWritten = false;
				graph::NkNodeGraph mStart; ///< la matiere au debut de la demande
				float32 mTileStart = 1.f;
				uint32 mVersionStart = 0;

				Category mCategory = Category::NK_Category_Look;
				NkVector<View> mViews; ///< ce que Compute calcule
				NkString mNode;		   ///< regarder un seul noeud
				NkTexMeasures mMeasuresNode;
				bool mNodeSeen = false;
				NkString mImage;
				NkTexEvaluator mMemory;

				// le dernier regard : ce qu'on compare au suivant
				NkTexMaps mSeen;
				NkTexMeasures mMeasuresViews;
				uint32 mVersionView = 0, mVersionInProgress = 0;
		};

		/**
		 * @struct NkTexCall
		 * @brief Ce qu'un modele a ECRIT au lieu d'appeler : blocs <outil nom="...">, <tool_call>, objets JSON nus ou
		 * dans un bloc de code, « nom_outil({...}) », et des lignes de commande.
		 * @ingroup NKTexture
		 */
		struct NkTexCall {
				NkString id, name, arguments; ///< l'identifiant de l'appel, le nom de l'outil, ses arguments JSON
		};

		/**
		 * @fn NkTexCallsOfText
		 * @brief Releve les appels d'outils qu'un modele a ECRITS dans son texte au lieu de les appeler.
		 * @param text Le texte du modele.
		 * @param out Recoit les appels trouves.
		 * @param prose Recoit le reste, ce qui se lit.
		 * @ingroup NKTexture
		 */
		void NkTexCallsOfText(const char *text, NkVector<NkTexCall> &out, NkString &prose);
		/**
		 * @fn NkTexRepairJson
		 * @brief Un JSON presque juste, remis d'aplomb : virgule de trop, apostrophes pour guillemets, accolades
		 * oubliees.
		 * @param text Le JSON ecrit par le modele.
		 * @return Le JSON repare.
		 * @ingroup NKTexture
		 */
		NkString NkTexRepairJson(const char *text);

		/**
		 * @fn NkTexMutationSwallowedRefusal
		 * @brief CONTRE-EPREUVE des bancs : un refus se tait (le modele lit « fait »).
		 * @param active Vrai pour casser volontairement, faux pour le comportement normal.
		 * @ingroup NKTexture
		 */
		void NkTexMutationSwallowedRefusal(bool active);

	} // namespace textures
} // namespace nkentseu

#endif // __NKENTSEU_NKGRAPH_NKTEXTOOLS_H__
