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

		enum class NkTexIARole : uint8 { NK_SYSTEME = 0, NK_UTILISATEUR, NK_ASSISTANT };
		struct NkTexIAMessage {
				NkTexIARole role = NkTexIARole::NK_UTILISATEUR;
				NkString texte;
		};

		/// CREER part d'un graphe vide (et d'un modele de la bibliotheque s'il y en a un) ;
		/// MODIFIER garde le document et refuse de l'ecraser. AUTO choisit d'apres la phrase.
		enum class NkTexIAMode : uint8 { NK_AUTO = 0, NK_CREER, NK_MODIFIER };
		enum class NkTexIAEtat : uint8 { NK_ENCORE = 0, NK_FINI, NK_ECHEC };

		/// Le modele de la bibliotheque dont les mots sont dans la phrase (nullptr : aucun).
		const NkTexModele *NkTexModeleProche(const char *phrase);
		/// Le modele dont un mot cle a plusieurs mots (« ciel_etoile ») se lit dans la phrase ; avec `mot`, un mot cle qui
		/// le contient. Sert quand aucun mot seul ne suffit : « ciel » et « nuit » sont d'abord des bleus.
		/// Le mot dit-il quelque chose a notre lexique (couleur, matiere, adjectif, geste) ou a personne ?
		bool NkTexIAMotConnu(const char *mot, const char *phrase = nullptr);
		const NkTexModele *NkTexIACompose(const char *phrase, const char *mot = nullptr);

		/// La reponse d'un modele -> des commandes, une par ligne : puces, numeros, blocs de
		/// code, commentaires et phrases retires ; un verbe oublie (« a -> b », « bruit t
		/// echelle_x=4 ») est remis. Les phrases vont dans `prose`. Rend le nombre de lignes.
		uint32 NkTexIALire(const NkTexDocument &doc, const char *reponse, NkVector<NkString> &lignes, NkString &prose);

		/// Le document DECRIT (et non ecrit en commandes) : un noeud par ligne, ses reglages, ce qui
		/// l'alimente ; une couche tient en une ligne. Un petit modele a qui l'on montre des
		/// commandes les recopie (mesure du 15/12) ; a qui l'on decrit un graphe, il repond.
		/// Avec une `demande`, un grand graphe se resume : seuls les noeuds qu'elle nomme gardent leurs
		/// reglages (seize noeuds detailles noient un petit modele : il les recopie un par un).
		/// `compte` : les autres noeuds sont comptes, sans leurs noms.
		void NkTexIADecrire(const NkTexDocument &doc, NkString &out, const char *demande = nullptr, bool compte = false);

		/// Les PROPOSITIONS : pour chaque mot connu de la demande, une commande toute faite.
		/// `creer` : la demande cree une matiere, et `doc` est le modele de depart. `approche` : une couleur n'est
		/// connue qu'a moitie (« vert amande »), celle d'un modele de langage peut etre plus juste.
		void NkTexIAConseils(const NkTexDocument &doc, const char *demande, NkVector<NkString> &out, bool creer = false, bool *approche = nullptr);

		// ── LES MOTS (NkTexIAMots.cpp) ───────────────────────────────────────────
		/// La phrase normalisee, fautes d'une lettre corrigees, anglais traduit : « une moquete » -> « une moquette ».
		NkString NkTexIALirePhrase(const char *phrase);
		/// Un mot qui ne dit rien de l'image (« fais », « une », « truc »).
		bool NkTexIAMotVide(const char *mot);
		/// Les mots de la demande que ni la bibliotheque, ni les couleurs, ni le lexique ne connaissent.
		void NkTexIAInconnus(const char *phrase, NkVector<NkString> &out);
		/// La demande veut une odeur, un son, un gout : `quoi` le dit en une phrase.
		bool NkTexIAImpossible(const char *phrase, NkString &quoi);
		/// Les commandes redites en francais, pour l'utilisateur : « assombrie, couche « rouille » posee ».
		void NkTexIARaconter(const NkVector<NkString> &commandes, NkString &out);

		/// La consigne : constante, donc gardee en memoire par le service d'un appel a l'autre.
		void NkTexIAConsigne(NkString &out);

		class NkTexIASession {
			public:
				uint32 reponsesMax = 2;
				/// Faux : l'IA ne peut ni exporter ni ecrire d'apercu (elle ne choisit pas un
				/// chemin du disque a la place de l'utilisateur).
				bool autoriseFichiers = false;
				/// Vrai : dans une modification, quand les PROPOSITIONS couvrent la demande, une commande
				/// qui vise un noeud dont elle ne parle pas est ecartee (un petit modele ajoute un geste de
				/// trop, et abime ce qui etait juste). Faux pour un modele de confiance.
				bool prudent = true;

				void Commencer(const NkTexDocument &doc, const char *demande, NkTexIAMode mode = NkTexIAMode::NK_AUTO);
				/// Ce qu'il faut envoyer au modele, dans l'ordre.
				const NkVector<NkTexIAMessage> &Messages() const {
					return mMessages;
				}
				NkTexIAEtat Recevoir(const char *reponse);
				/// Joue les commandes acceptees sur le document, en UN lot. `rendu` : ce qui a ete
				/// fait, pour l'utilisateur. Faux : rien n'a ete pose.
				bool Poser(NkTexDocument &doc, NkString &rendu) const;

				NkTexIAMode Mode() const {
					return mMode;
				}
				const NkVector<NkString> &Commandes() const { ///< acceptees, dans l'ordre
					return mFaites;
				}
				const NkString &Defauts() const { ///< ce qui reste a corriger (vide : rien)
					return mDefauts;
				}
				const NkString &Prose() const { ///< les phrases du modele, hors commandes
					return mProse;
				}
				uint32 Reponses() const {
					return mReponses;
				}
				/// Les propositions de la demande, telles qu'un modele pourrait les rendre (le modele de
				/// la bibliotheque compris) : la REFERENCE « sans modele », et le recours quand il echoue.
				void Propositions(NkString &out) const;
				/// Ce qu'on dit a l'utilisateur, en francais : fait, pas fait, impossible, question.
				const NkString &Message() const {
					return mMessage;
				}
				/// Une part de la demande n'est pas une image (une odeur, un son...) : c'est dit dans Message.
				bool Impossible() const {
					return mImpossible;
				}
				/// L'IA demande une precision (dans Message).
				bool Interroge() const {
					return mInterroge;
				}

			private:
				void Verifier(const NkVector<NkString> &noms, NkString &out);
				/// Les paroles (« dire ... », « demander ... ») sortent de la reponse.
				NkString Paroles(const char *reponse);
				/// Les propositions oubliees sont jouees ; la matiere d'abord, les couches ensuite.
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

		/// CONTRE-EPREUVE des bancs : vrai, les refus ne reviennent plus au modele, les propositions
		/// oubliees ne sont plus jouees, et les fautes ne sont plus corrigees.
		void NkTexMutationIASansRetour(bool actif);
		bool NkTexMutationIA();

	} // namespace textures
} // namespace nkentseu
