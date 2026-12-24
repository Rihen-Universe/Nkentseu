#pragma once
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexOutils.h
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
//      NkTexOutillage outils(atelier);
//      NkTexEffet e;
//      outils.Tout("poser_couche", "{\"nom\":\"mousse\",\"matiere\":\"mousse\"}", e);
//
//  UN OUTIL QUI CALCULE (regarder, comparer, les variantes) SE FAIT EN TROIS TEMPS, pour
//  qu'aucune fenetre ne gele : Appeler prepare et copie, Calculer tourne sur n'importe
//  quel fil, Conclure rend le resultat sur le fil de l'application. `Tout` fait les trois.
// =============================================================================

#include "NKTexture/NkTexAtelier.h"
#include "NKTexture/NkTexRegard.h"

namespace nkentseu {
	namespace textures {

		/**
		 * @brief Un outil qu'un modele de langage peut appeler sur une matiere : nom, phrase, schema, exemple.
		 * @note Chaque outil finit en COMMANDES sur le document de l'atelier : memes refus motives, meme annulation.
		 * @ingroup NKTexture
		 */
		struct NkTexOutil {
				const char *nom; ///< le nom que le modele appelle, ex. « poser_couche »
				const char *description; ///< ce que l'outil fait, pour le modele
				const char *schema;		 ///< ses parametres, en schema JSON
				const char *exemple;	 ///< des arguments justes : rendus avec chaque refus de forme
				const char *alias;		 ///< « voir|lire » : ce qu'un petit modele ecrit a la place
				bool essentiel;			 ///< garde dans le jeu reduit (petits modeles)
		};
		/**
		 * @brief Le nombre d'outils de la table.
		 * @return Le nombre d'outils.
		 * @ingroup NKTexture
		 */
		uint32 NkTexOutilCount();
		/**
		 * @brief Un outil de la table.
		 * @param i Son rang ; hors des bornes, le premier outil.
		 * @return L'outil.
		 * @ingroup NKTexture
		 */
		const NkTexOutil &NkTexOutilAt(uint32 i);
		/**
		 * @brief Cherche un outil par son nom, puis par ses alias.
		 * @param name Le nom ecrit par le modele.
		 * @return L'outil, ou nullptr.
		 * @ingroup NKTexture
		 */
		const NkTexOutil *NkTexTrouveOutil(const char *nom);

		/**
		 * @brief Ce qu'un appel d'outil a donne.
		 * @ingroup NKTexture
		 */
		struct NkTexEffet {
				bool ok = false; ///< l'appel a reussi
				bool change = false; ///< la matiere a change
				NkString texte;		 ///< rendu au modele : le resultat, ou le refus et ce qui est permis
				NkString ligne;		 ///< pour l'utilisateur, une ligne : « Couche « mousse » posée »
				NkString image;		 ///< un PNG en base64 a montrer au modele (vide : aucune)
				NkString motif;		 ///< pourquoi c'est refuse, sans plus : pour un geste de la main
		};

		/**
		 * @brief Ce que l'application permet d'ecrire sur le disque. Un modele ne choisit JAMAIS un chemin : l'application range
		 * la matiere la ou elle l'entend, ou refuse en disant quel bouton le fait.
		 * @note Chaque rappel nul est un geste refuse.
		 * @ingroup NKTexture
		 */
		struct NkTexOutilsHote {
				void *donnees = nullptr; ///< rendu tel quel a chaque rappel (`d`)
				/** @brief Enregistre la matiere ; faux : refuse, et `reponse` dit pourquoi. */
				bool (*Enregistrer)(void *d, NkTexAtelier &a, NkString &reponse) = nullptr;
				/** @brief Exporte les images a la taille `taille` ; faux : refuse, et `reponse` dit pourquoi. */
				bool (*Exporter)(void *d, NkTexAtelier &a, int32 taille, NkString &reponse) = nullptr;
				/**
				 * @brief Ou iront les images, demande AVANT de les calculer.
				 * @note `object` nul : un export ; sinon l'objet vise (vide : celui qui est choisi). Faux : refuse, et
				 *       `answer` dit pourquoi. Les fichiers s'ecrivent alors sur un autre fil, et le geste qui suit les
				 *       trouve faits. Absent : tout se fait d'un trait.
				 */
				bool (*Dossier)(void *d, NkTexAtelier &a, const char *objet, NkString &dossier, NkString &reponse) = nullptr;
				/** @brief Les fichiers que l'application tire des PNG (sur n'importe quel fil). */
				bool (*Cuire)(const NkString &base, NkString &reponse) = nullptr;
		};

		struct NkTexArguments;

		/**
		 * @brief La table des outils appliquee a un atelier : ce qu'un modele appelle, fait comme la main le ferait.
		 * @note Ni reseau, ni fenetre, ni modele. Un outil qui calcule (regarder, comparer, les variantes) se fait en
		 *       trois temps pour qu'aucune fenetre ne gele : Appeler, Calculer (n'importe quel fil), Conclure. Tout fait les trois.
		 * @ingroup NKTexture
		 */
		class NkTexOutillage {
			public:
				NkTexOutilsHote hote; ///< ce que l'application permet d'ecrire sur le disque
				/** @brief Vrai : le modele lit les images, il les recoit avec les mesures. */
				bool images = false;
				/** @brief Ce que l'utilisateur a ecrit : un chemin de fichier n'est accepte que s'il y figure. */
				NkString parole;

				/**
				 * @brief Applique la table des outils a un atelier.
				 * @param a L'atelier ; il doit vivre plus longtemps que l'outillage.
				 */
				explicit NkTexOutillage(NkTexAtelier &a) : mA(a) {
				}
				/**
				 * @brief Une demande commence : « avant » sera la matiere de maintenant.
				 */
				void Commencer();

				/**
				 * @brief Premier temps d'un appel d'outil, sur le fil de l'application : prepare et copie.
				 * @param name Le nom de l'outil (ou un alias).
				 * @param arguments Ses arguments, en JSON (un JSON presque juste est repare).
				 * @param e Recoit l'effet ; complet si l'appel rend vrai.
				 * @return Vrai : `e` est complet. Faux : un calcul reste a faire (Calculer, puis Conclure).
				 */
				bool Appeler(const char *nom, const char *arguments, NkTexEffet &e);
				/**
				 * @brief Deuxieme temps : le calcul, sur n'importe quel fil ; ne touche pas a l'atelier.
				 */
				void Calculer(); ///< sur n'importe quel fil ; ne touche pas a l'atelier
				/**
				 * @brief Troisieme temps, sur le fil de l'application : rend le resultat du calcul.
				 * @param e Recoit l'effet complet.
				 */
				void Conclure(NkTexEffet &e);
				/**
				 * @brief Les trois temps d'un trait : Appeler, puis au besoin Calculer et Conclure.
				 * @param name Le nom de l'outil.
				 * @param arguments Ses arguments, en JSON.
				 * @param e Recoit l'effet complet.
				 */
				void Tout(const char *nom, const char *arguments, NkTexEffet &e) {
					if (!Appeler(nom, arguments, e)) {
						Calculer();
						Conclure(e);
					}
				}

			private:
				enum class Genre : uint8 { NK_REGARDER, NK_COMPARER, NK_VARIANTES };
				struct Vue {
						graph::NkNodeGraph graphe;
						float32 tuile = 1.f;
						NkTexCartes cartes;
						NkTexMesures mesures;
						bool ok = false;
						NkString erreur, titre;
				};
				void Ajouter(const graph::NkNodeGraph &g, float32 tuile, const char *titre = "");
				bool Refuser(NkTexEffet &e, const NkTexOutil *o, const NkString &pourquoi);
				/**
				 * @brief Joue des lignes de commande, en un cran. Au premier refus, rien n'est fait.
				 */
				bool Jouer(const NkString &lignes, const NkString &ligne, NkTexEffet &e);
				/**
				 * @brief Des commandes qu'un modele n'ecrit pas lui-meme : un fichier que l'utilisateur n'a pas donne, un geste
				 * qui a son outil.
				 */
				bool Interdit(const NkString &lignes, NkString &pourquoi) const;
				bool Regarder(const NkTexArguments &a, NkTexEffet &e);
				bool Comparer(const NkTexArguments &a, NkTexEffet &e);
				bool Variantes(const NkTexArguments &a, NkTexEffet &e);
				void VoirGraphe(const NkString &noeud, NkTexEffet &e);
				void Problemes(NkString &o);
				bool Geste(NkTexEffet &e); ///< poser, enregistrer, exporter : ce que l'application fait. Toujours complet

				NkTexAtelier &mA;
				// un geste qui ecrit des images : elles se font dans Calculer
				NkString mGeste, mObjet, mDossier, mTexteCopie, mErreur;
				int32 mTaille = 1024;
				uint32 mVersionCopie = 0;
				NkTexDocument::Export mExporte;
				bool mEcrit = false;
				graph::NkNodeGraph mDebut; ///< la matiere au debut de la demande
				float32 mTuileDebut = 1.f;
				uint32 mVersionDebut = 0;

				Genre mGenre = Genre::NK_REGARDER;
				NkVector<Vue> mVues; ///< ce que Calculer calcule
				NkString mNoeud;	 ///< regarder un seul noeud
				NkTexMesures mMesuresNoeud;
				bool mNoeudVu = false;
				NkString mImage;
				NkTexCalcul mMemoire;

				// le dernier regard : ce qu'on compare au suivant
				NkTexCartes mVu;
				NkTexMesures mMesuresVues;
				uint32 mVersionVue = 0, mVersionEnCours = 0;
		};

		/**
		 * @brief Ce qu'un modele a ECRIT au lieu d'appeler : blocs <outil nom="...">, <tool_call>, objets JSON nus ou dans un bloc
		 * de code, « nom_outil({...}) », et des lignes de commande.
		 * @ingroup NKTexture
		 */
		struct NkTexAppel {
				NkString id, nom, arguments; ///< l'identifiant de l'appel, le nom de l'outil, ses arguments JSON
		};
		/**
		 * @brief Releve les appels d'outils qu'un modele a ECRITS dans son texte au lieu de les appeler.
		 * @param text Le texte du modele.
		 * @param out Recoit les appels trouves.
		 * @param prose Recoit le reste, ce qui se lit.
		 * @ingroup NKTexture
		 */
		void NkTexAppelsDuTexte(const char *texte, NkVector<NkTexAppel> &out, NkString &prose);
		/**
		 * @brief Un JSON presque juste, remis d'aplomb : virgule de trop, apostrophes pour guillemets, accolades oubliees.
		 * @param text Le JSON ecrit par le modele.
		 * @return Le JSON repare.
		 * @ingroup NKTexture
		 */
		NkString NkTexReparerJson(const char *texte);

		/**
		 * @brief CONTRE-EPREUVE des bancs : un refus se tait (le modele lit « fait »).
		 * @param active Vrai pour casser volontairement, faux pour le comportement normal.
		 * @ingroup NKTexture
		 */
		void NkTexMutationRefusAvale(bool actif);

	} // namespace textures
} // namespace nkentseu
