#pragma once
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexIA.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
//
// =============================================================================
//  UNE IA PILOTE LA TEXTURE (15/12/2026)
// =============================================================================
//  Rodolf (15/12) : « nos models d'ia devrons pouvoir la piloter, ajouter, retirer,
//  modifier, corriger, bref la totale », puis « generer ».
//
//  DU TEXTE, RIEN D'AUTRE. Cette couche ecrit les messages a envoyer et lit la reponse ;
//  elle ne connait ni reseau, ni modele. L'hote transporte (NKConverse) : la meme
//  session sert Ollama, Ilyana, ou un fichier de reponses dans un banc.
//
//      NkTexIASession s;
//      s.Commencer(doc, "ajoute de la mousse dans les creux");
//      do  reponse = transport(s.Messages());
//      while (s.Recevoir(reponse) == NkTexIAEtat::NK_ENCORE);
//      s.Poser(doc, compteRendu);          // UN cran d'annulation
//
//  LE DOCUMENT DE L'UTILISATEUR NE BOUGE QU'A « Poser ». La session travaille sur une
//  copie : une commande y est acceptee ou refusee, avec la meme porte (Executer) que
//  l'interface. Les refus, ET ce qui ne se voit pas (un noeud relie a rien, une image
//  restee la meme), reviennent au modele, qui corrige. Deux reponses au plus.
// =============================================================================

#include "NKTexture/NkTexDocument.h"

namespace nkentseu {
	namespace textures {

		/**
		 * @brief Qui parle dans un message de la conversation : la consigne (systeme), l'utilisateur ou le modele.
		 * @ingroup NKTexture
		 */
		enum class NkTexIARole : uint8 { NK_SYSTEME = 0, NK_UTILISATEUR, NK_ASSISTANT };
		/**
		 * @brief Un message envoye au modele de langage : son role et son texte.
		 * @ingroup NKTexture
		 */
		struct NkTexIAMessage {
				NkTexIARole role = NkTexIARole::NK_UTILISATEUR;
				NkString texte;
		};

		/**
		 * @brief CREER part d'un graphe vide (et d'un modele de la bibliotheque s'il y en a un) ;
		 * MODIFIER garde le document et refuse de l'ecraser. AUTO choisit d'apres la phrase.
		 * @ingroup NKTexture
		 */
		enum class NkTexIAMode : uint8 { NK_AUTO = 0, NK_CREER, NK_MODIFIER };
		/**
		 * @brief Ce que rend NkTexIASession::Recevoir : il faut encore une reponse du modele (ENCORE),
		 * la copie est prete a poser (FINI), ou rien d'utilisable n'est venu (ECHEC).
		 * @ingroup NKTexture
		 */
		enum class NkTexIAEtat : uint8 { NK_ENCORE = 0, NK_FINI, NK_ECHEC };

		/**
		 * @brief Le modele de la bibliotheque dont les mots sont dans la phrase (nullptr : aucun).
		 * @param sentence La demande, en texte libre ; elle est normalisee avant la recherche. Apres « sur »,
		 *        la matiere du dessous l'emporte (« de la peinture sur un beton » donne le beton).
		 * @return Le modele qui compte le plus de mots cles dans la phrase (a egalite, celui nomme le premier),
		 *         ou nullptr si aucun ne s'y lit.
		 */
		const NkTexModele *NkTexModeleProche(const char *phrase);
		/**
		 * @brief Le mot dit-il quelque chose a notre lexique (couleur, matiere, adjectif, geste) ou a personne ?
		 * @param word Le mot a juger, deja normalise.
		 * @param sentence La phrase d'ou vient le mot, ou nullptr ; donnee, un mot cle compose qui contient `word`
		 *        et se lit dans la phrase (voir NkTexIACompose) le rend connu.
		 * @return true si un mot vide, une couleur, un modele, un motif, une demande impossible, un element, un
		 *         verbe ou une entree du lexique le reconnait.
		 */
		bool NkTexIAMotConnu(const char *mot, const char *phrase = nullptr);
		/**
		 * @brief Le modele dont un mot cle a plusieurs mots (« ciel_etoile ») se lit dans la phrase ; avec `word`, un mot cle qui
		 * le contient. Sert quand aucun mot seul ne suffit : « ciel » et « nuit » sont d'abord des bleus.
		 * @param sentence La demande, normalisee avant la recherche ; « ciel etoilee » et « ciels etoiles » se lisent aussi.
		 * @param word nullptr pour tout mot cle compose ; sinon, seuls comptent les mots cles dont une partie
		 *        de plus de deux lettres est le debut de `word` (« etoile » pour « etoilee »).
		 * @return Le premier modele de la bibliotheque qui convient, ou nullptr.
		 */
		const NkTexModele *NkTexIACompose(const char *phrase, const char *mot = nullptr);

		/**
		 * @brief La reponse d'un modele -> des commandes, une par ligne : puces, numeros, blocs de
		 * code, commentaires et phrases retires ; un verbe oublie (« a -> b », « bruit t
		 * echelle_x=4 ») est remis. Les phrases vont dans `prose`. Rend le nombre de lignes.
		 * @param doc Le document de travail : un mot de tete qui y nomme un noeud recoit le verbe « regler ».
		 * @param answer Le texte brut du modele (nullptr vaut une reponse vide).
		 * @param lines Les commandes retenues ; videe avant d'etre remplie.
		 * @param prose Recoit, a la suite de ce qu'elle contient deja, les phrases qui ne sont pas des commandes.
		 * @return Le nombre de commandes dans `lines`.
		 */
		uint32 NkTexIALire(const NkTexDocument &doc, const char *reponse, NkVector<NkString> &lignes, NkString &prose);

		/**
		 * @brief Le document DECRIT (et non ecrit en commandes) : un noeud par ligne, ses reglages, ce qui
		 * l'alimente ; une couche tient en une ligne. Un petit modele a qui l'on montre des
		 * commandes les recopie (mesure du 15/12) ; a qui l'on decrit un graphe, il repond.
		 * Avec une `request`, un grand graphe se resume : seuls les noeuds qu'elle nomme gardent leurs
		 * reglages (seize noeuds detailles noient un petit modele : il les recopie un par un).
		 * `count` : les autres noeuds sont comptes, sans leurs noms.
		 * @param doc Le document a decrire.
		 * @param out Recoit la description, ajoutee a la suite de son contenu.
		 * @param request La demande de l'utilisateur, ou nullptr pour tout detailler ; le resume ne joue
		 *        qu'au-dela de huit noeuds vivants.
		 * @param count Vrai : les noeuds non detailles sont seulement comptes ; faux : ils sont nommes.
		 */
		void NkTexIADecrire(const NkTexDocument &doc, NkString &out, const char *demande = nullptr, bool compte = false);

		/**
		 * @brief Les PROPOSITIONS : pour chaque mot connu de la demande, une commande toute faite.
		 * `create` : la demande cree une matiere, et `doc` est le modele de depart. `approach` : une couleur n'est
		 * connue qu'a moitie (« vert amande »), celle d'un modele de langage peut etre plus juste.
		 * @param doc Le document modifie, ou le modele de depart quand `create` est vrai.
		 * @param request La demande de l'utilisateur, relue par NkTexIALirePhrase.
		 * @param out Les commandes proposees ; videe avant d'etre remplie.
		 * @param create Vrai si la demande cree une matiere (le modele de base se cherche dans la demande,
		 *        et non dans le titre du document).
		 * @param approach Si non nul, mis a vrai quand une couleur n'est connue qu'a moitie, faux sinon.
		 */
		void NkTexIAConseils(const NkTexDocument &doc, const char *demande, NkVector<NkString> &out, bool creer = false, bool *approche = nullptr);

		// ── LES MOTS (NkTexIAMots.cpp) ───────────────────────────────────────────
		/**
		 * @brief La phrase normalisee, fautes d'une lettre corrigees, anglais traduit : « une moquete » -> « une moquette ».
		 * @param sentence La phrase brute de l'utilisateur.
		 * @return La phrase relue, prete pour les autres fonctions de lecture.
		 */
		NkString NkTexIALirePhrase(const char *phrase);
		/**
		 * @brief Un mot qui ne dit rien de l'image (« fais », « une », « truc »).
		 * @param word Le mot normalise.
		 * @return true si le mot a moins de trois lettres, est dans la liste des mots vides, ou n'est fait que de chiffres.
		 */
		bool NkTexIAMotVide(const char *mot);
		/**
		 * @brief Les mots de la demande que ni la bibliotheque, ni les couleurs, ni le lexique ne connaissent.
		 * @param sentence La demande brute ; elle est relue par NkTexIALirePhrase.
		 * @param out Les mots inconnus ; videe avant d'etre remplie.
		 */
		void NkTexIAInconnus(const char *phrase, NkVector<NkString> &out);
		/**
		 * @brief La demande veut une odeur, un son, un gout : `what` le dit en une phrase.
		 * @param sentence La demande brute ; elle est normalisee ici.
		 * @param what Recoit la phrase d'explication quand la demande est impossible ; intact sinon.
		 * @return true si la demande vise ce qu'une image fixe ne rend pas (odeur, son, gout, mouvement).
		 */
		bool NkTexIAImpossible(const char *phrase, NkString &quoi);
		/**
		 * @brief Les commandes redites en francais, pour l'utilisateur : « assombrie, couche « rouille » posee ».
		 * @param commands Les commandes appliquees, une par entree.
		 * @param out Recoit le recit, ajoute a la suite de son contenu, les gestes separes par des virgules.
		 */
		void NkTexIARaconter(const NkVector<NkString> &commandes, NkString &out);

		/**
		 * @brief La consigne : constante, donc gardee en memoire par le service d'un appel a l'autre.
		 * @param out Recoit la consigne, ajoutee a la suite de son contenu.
		 */
		void NkTexIAConsigne(NkString &out);

		/**
		 * @brief Une conversation avec un modele de langage pour creer ou modifier une matiere : la session
		 * travaille sur une copie du document, et seul Poser touche au document de l'utilisateur.
		 * @note Le deroule (Commencer, Messages, Recevoir, Poser) est decrit en tete de ce fichier.
		 * @ingroup NKTexture
		 */
		class NkTexIASession {
			public:
				/** @brief Le nombre de reponses du modele acceptees avant d'arreter (deux par defaut). */
				uint32 reponsesMax = 2;
				/**
				 * @brief Faux : l'IA ne peut ni exporter ni ecrire d'apercu (elle ne choisit pas un
				 * chemin du disque a la place de l'utilisateur).
				 */
				bool autoriseFichiers = false;
				/**
				 * @brief Vrai : dans une modification, quand les PROPOSITIONS couvrent la demande, une commande
				 * qui vise un noeud dont elle ne parle pas est ecartee (un petit modele ajoute un geste de
				 * trop, et abime ce qui etait juste). Faux pour un modele de confiance.
				 */
				bool prudent = true;

				/**
				 * @brief Ouvre une session : copie le document, oublie la session d'avant, et prepare le premier message.
				 * @param doc Le document de l'utilisateur ; il est copie (son historique compris) et ne bouge pas.
				 * @param request La demande de l'utilisateur, en texte libre (nullptr vaut une demande vide).
				 * @param mode CREER, MODIFIER, ou AUTO : creer si la phrase le dit (« cree », « genere »...) ou si le
				 *        document est vierge, modifier sinon. Creer sur un document non vierge le videra a Poser.
				 */
				void Commencer(const NkTexDocument &doc, const char *demande, NkTexIAMode mode = NkTexIAMode::NK_AUTO);
				/**
				 * @brief Ce qu'il faut envoyer au modele, dans l'ordre.
				 * @return Les messages de la conversation, la consigne d'abord.
				 */
				const NkVector<NkTexIAMessage> &Messages() const {
					return mMessages;
				}
				/**
				 * @brief Lit une reponse du modele, joue ses commandes sur la copie, et prepare la relance si
				 * des refus ou des defauts restent.
				 * @param answer Le texte brut rendu par le modele (nullptr vaut une reponse vide).
				 * @return NK_ENCORE si un nouveau message attend dans Messages ; sinon NK_FINI si au moins une
				 *         commande est acceptee, NK_ECHEC si aucune.
				 */
				NkTexIAEtat Recevoir(const char *reponse);
				/**
				 * @brief Joue les commandes acceptees sur le document, en UN lot. `render` : ce qui a ete
				 * fait, pour l'utilisateur. Faux : rien n'a ete pose.
				 * @param doc Le document de l'utilisateur ; « annuler » et « retablir » de tete s'y jouent hors du lot.
				 * @param render Recoit (apres avoir ete vide) une ligne par commande jouee, « REFUSE » devant les refus,
				 *        puis ce qui reste a corriger.
				 * @return true si au moins une commande a ete acceptee par le document ; false si aucune.
				 */
				bool Poser(NkTexDocument &doc, NkString &rendu) const;

				/**
				 * @brief Le mode retenu par Commencer (AUTO y est deja tranche).
				 * @return NK_CREER ou NK_MODIFIER.
				 */
				NkTexIAMode Mode() const {
					return mMode;
				}
				/**
				 * @brief Les commandes acceptees sur la copie, dans l'ordre.
				 * @return La liste que Poser jouera.
				 */
				const NkVector<NkString> &Commandes() const {
					return mFaites;
				}
				/**
				 * @brief Ce qui reste a corriger apres la derniere reponse.
				 * @return Le texte des defauts ; vide s'il ne reste rien.
				 */
				const NkString &Defauts() const {
					return mDefauts;
				}
				/**
				 * @brief Les phrases du modele qui ne sont pas des commandes.
				 * @return Toutes les phrases ecartees des reponses recues, a la suite.
				 */
				const NkString &Prose() const {
					return mProse;
				}
				/**
				 * @brief Le nombre de reponses du modele recues depuis Commencer.
				 * @return Ce nombre (Recevoir l'augmente de un a chaque appel).
				 */
				uint32 Reponses() const {
					return mReponses;
				}
				/**
				 * @brief Les propositions de la demande, telles qu'un modele pourrait les rendre (le modele de
				 * la bibliotheque compris) : la REFERENCE « sans modele », et le recours quand il echoue.
				 * @param out Recoit (apres avoir ete vide) une commande par ligne, « modele ... » en tete s'il y a lieu.
				 */
				void Propositions(NkString &out) const;
				/**
				 * @brief Ce qu'on dit a l'utilisateur, en francais : fait, pas fait, impossible, question.
				 * @return Le message, ecrit quand la session conclut.
				 */
				const NkString &Message() const {
					return mMessage;
				}
				/**
				 * @brief Une part de la demande n'est pas une image (une odeur, un son...) : c'est dit dans Message.
				 * @return true si NkTexIAImpossible a reconnu la demande a Commencer.
				 */
				bool Impossible() const {
					return mImpossible;
				}
				/**
				 * @brief L'IA demande une precision (dans Message).
				 * @return true si le modele a pose une question au lieu d'agir.
				 */
				bool Interroge() const {
					return mInterroge;
				}

			private:
				void Verifier(const NkVector<NkString> &noms, NkString &out);
				/**
				 * @brief Les paroles (« dire ... », « demander ... ») sortent de la reponse.
				 */
				NkString Paroles(const char *reponse);
				/**
				 * @brief Les propositions oubliees sont jouees ; la matiere d'abord, les couches ensuite.
				 */
				void Completer();
				void Rejouer();
				void Conclure();
				void Dire(NkTexIARole role, const NkString &texte);

				NkTexDocument mEssai;
				NkTexCartes mAvant; ///< les cartes d'avant la demande, en petit
				NkVector<NkTexIAMessage> mMessages;
				NkVector<NkString> mFaites;
				NkVector<NkString> mPropositions;
				NkVector<NkString> mTenus; ///< les noeuds neufs qui SE VOIENT : une correction ne les defait pas
				NkString mDemande, mDefauts, mProse, mMessage;
				const NkTexModele *mBase = nullptr; ///< creer : le modele de la bibliotheque le plus proche
				bool mImpossible = false, mInterroge = false;
				bool mApproche = false;	  ///< la couleur proposee n'est qu'approchee
				bool mRecours = false;	  ///< le modele n'a rien donne d'utile : les propositions ont ete jouees
				uint32 mAjoutees = 0;	  ///< propositions que le modele avait oubliees
				NkTexDocument mDepart;	  ///< la copie d'avant, pour rejouer dans l'ordre
				NkString mDit;			  ///< ce que l'IA dit d'elle-meme : impossible, ou sa question
				NkString mPhrase;		  ///< la demande, lue par NkTexIALirePhrase
				NkTexIAMode mMode = NkTexIAMode::NK_MODIFIER;
				uint32 mReponses = 0;
				bool mEfface = false; ///< creer par-dessus un document : le vider d'abord
		};

		/**
		 * @brief CONTRE-EPREUVE des bancs : vrai, les refus ne reviennent plus au modele, les propositions
		 * oubliees ne sont plus jouees, et les fautes ne sont plus corrigees.
		 * @param active true pour arreter les retours, false pour revenir au fonctionnement normal.
		 */
		void NkTexMutationIASansRetour(bool actif);
		/**
		 * @brief L'etat de la contre-epreuve posee par NkTexMutationIASansRetour.
		 * @return true si les retours au modele sont coupes.
		 */
		bool NkTexMutationIA();

	} // namespace textures
} // namespace nkentseu
