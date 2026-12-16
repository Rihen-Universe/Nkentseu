#pragma once
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexDocument.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
//
// =============================================================================
//  LE DOCUMENT D'UNE TEXTURE NODALE, ET SES COMMANDES (15/12/2026)
// =============================================================================
//  Rodolf (15/12) : « nos models d'ia devrons pouvoir la piloter, ajouter, retirer,
//  modifier, corriger, bref la totale. »
//
//  UNE SEULE PORTE : `Executer(ligne)`. Un geste de l'interface, une ligne tapee et
//  une reponse d'IA passent par elle ; rien d'autre ne modifie le graphe. Une
//  commande refusee ne change RIEN et dit pourquoi, et ce qui est permis.
//
//  LE FICHIER EST LA MEME LANGUE : `.nktexg` est la suite de commandes qui refait le
//  graphe. Un modele qui sait lire un document sait donc en ecrire un.
//
//      titre "Lin ecru"
//      tuile 0.12
//      ajouter tissage fils fils_x=96 fils_y=96
//      ajouter rampe teinte arrets="0 #8d7f68; 1 #d9cdb4"
//      ajouter sortie sortie rugosite=0.9
//      relier fils.hauteur -> teinte.entree
//      relier teinte.couleur -> sortie.couleur
//
//  ANNULER rend une COPIE ENTIERE de l'etat d'avant (identites des noeuds comprises).
//  Un LOT (une demande a l'IA) compte pour un seul cran.
// =============================================================================

#include "NKTexture/NkTexGraphe.h"

namespace nkentseu {
	namespace textures {

		class NkTexDocument;

		/// UNE COUCHE : une matiere posee par-dessus (rouille, mousse, rayures, briques). Le
		/// verbe « couche » s'ecrit en commandes ordinaires : le graphe reste modifiable.
		struct NkTexCouche {
				NkString nom, motif = NkString("taches");
				float32 couleur[3] = {0.f, 0.f, 0.f};
				bool aCouleur = false;
				float32 quantite = 0.3f; ///< la part couverte, mesuree sur le motif (quantile)
				float32 echelle = 0.f;	 ///< 0 : celle du motif
				float32 opacite = 1.f;
				float32 rugosite = -1.f, metal = -1.f; ///< negatif : la carte n'est pas touchee
				float32 relief = 0.f;				   ///< -1..1, en part de la hauteur
				bool aRelief = false;
				int32 graine = -1; ///< -1 : tiree du nombre de noeuds
				NkString matiere;  ///< un modele de la bibliotheque : la couche est CETTE matiere (lierre : feuillage)
		};
		/// Les motifs d'une couche : « taches|rayures|... », pour les refus, l'interface et l'IA.
		const char *NkTexCoucheMotifs();
		/// Combien de motifs ont ete mesures pour leur quantite : une mesure retenue ne se refait pas.
		uint32 NkTexCoucheMesures();
		/// Le motif que ce mot designe (« tache » -> « taches »), ou nullptr.
		const char *NkTexCoucheMotif(const char *mot);
		/// Les commandes qui posent la couche sur `d`. Faux : refus motive dans `rep`.
		bool NkTexCoucheTexte(const NkTexDocument &d, const NkTexCouche &c, NkString &lignes, NkString &rep);

		/// Les commandes d'un MASQUE de calque sous le nom `nom` : un motif de couche, ou « relief » (les hauts),
		/// « occlusion » (les creux larges). `hauteur`, `occlusion` : ce qu'il y a dessous (« noeud.prise », ou vide).
		/// `valeur` : la prise qui porte le masque ; vide : tout est couvert.
		bool NkTexMasqueTexte(const NkTexDocument &d, const char *nom, const char *motif, float32 quantite, float32 echelle, int32 graine,
							  const char *hauteur, const char *occlusion, NkString &lignes, NkString &valeur, NkString &rep);

		/// Ce que l'application prete au document (facultatif).
		struct NkTexHote {
				void *donnees = nullptr;
				/// Pose la matiere sur l'objet nomme (vide : l'objet choisi). `reponse` dit quoi, ou pourquoi non.
				bool (*Appliquer)(void *d, NkTexDocument &doc, const char *objet, NkString &reponse) = nullptr;
		};

		class NkTexDocument {
			public:
				NkTexDocument(); ///< un graphe neuf : une sortie, rien d'autre
				void Nouveau();
				/// L'etat d'un autre document, sans son historique : une copie de travail, pour un autre fil. Au bit pres : un
				/// document ecrit puis relu peut bouger d'un dernier chiffre.
				void Reprendre(const NkTexDocument &d) {
					mE = d.mE;
					++mVersion;
				}

				/// LA PORTE. `reponse` : le resultat, ou le refus motive. Une ligne vide ou un
				/// commentaire (#) est acceptee et ne fait rien.
				bool Executer(const char *ligne, NkString &reponse);

				/// Un texte de plusieurs lignes, en UN lot. Rend le nombre de refus ; chaque refus
				/// est situe (« ligne 3 : ... »). `toutOuRien` : au premier refus, l'etat d'avant revient.
				uint32 ExecuterTexte(const char *texte, NkString &reponse, bool toutOuRien = false, uint32 *outFaites = nullptr);

				void OuvrirLot();
				void FermerLot();

				/// UN CHANTIER (16/12/2026) : l'assistant travaille en plusieurs étapes, et chacune peut être
				/// défaite seule (il se corrige). « ChantierAgit(true) » ouvre la main de l'assistant,
				/// « ChantierAgit(false) » la ferme ; FermerChantier fond SES étapes en UN seul cran. Un geste de
				/// l'utilisateur fait au milieu garde le sien.
				void OuvrirChantier();
				void ChantierAgit(bool oui) {
					mAgit = oui && mChantier != 0;
				}
				void FermerChantier();
				bool EnChantier() const {
					return mChantier != 0;
				}
				bool Annuler();
				bool Retablir();
				uint32 NbAnnuler() const {
					return (uint32)mPasse.Size();
				}
				uint32 NbRetablir() const {
					return (uint32)mFutur.Size();
				}

				/// Le texte du document. `positions` : avec les « placer » (le fichier) ; sans, la
				/// version courte qu'on donne a une IA.
				void Ecrire(NkString &out, bool positions = true) const;
				/// Remplace le document (annulable). Au premier refus, rien ne change.
				bool Lire(const char *texte, NkString *erreur = nullptr);

				const graph::NkNodeGraph &Graphe() const {
					return mE.g;
				}
				const NkString &Titre() const {
					return mE.titre;
				}
				int32 Taille() const {
					return mE.taille;
				}
				float32 Tuile() const {
					return mE.tuile;
				}
				/// Monte a chaque changement (l'apercu se recalcule quand il bouge).
				uint32 Version() const {
					return mVersion;
				}
				graph::NkNodeId Trouve(const char *nom) const; ///< NK_NODE_INVALID : absent
				/// Le noeud qui donne sa couleur a la MATIERE, sous ses couches : une rampe, ou (si `rampe`
				/// est faux) une couleur unie. NK_NODE_INVALID : aucun.
				graph::NkNodeId NoeudCouleur(bool rampe = false) const;

				/// Calcule les cartes (memoire par noeud gardee d'un appel a l'autre).
				bool Calculer(int32 taille, NkTexCartes &out, NkString *erreur = nullptr, bool tout = false);
				/// Ecrit les quatre cartes en PNG et le document `.nktexg` dans `dossier`.
				/// Rien n'a change depuis le dernier export au meme endroit : les fichiers sont la, il ne refait rien.
				bool Exporter(const char *dossier, int32 taille, NkString &reponse);
				struct Export {
						uint32 version = 0;
						int32 taille = 0;
						NkString base, reponse;
						bool cuit = false; ///< l'application a fait les siens a partir de ceux-la
				};
				Export exporte;

				NkTexHote hote;
				NkTexCalcul calcul;

			private:
				struct Etat {
						graph::NkNodeGraph g;
						NkString titre;
						int32 taille = 1024;
						float32 tuile = 1.f;
						uint32 numero = 0;	 ///< l'identité de cet état dans l'historique
						uint32 chantier = 0; ///< le chantier qui l'a produit (0 : la main de l'utilisateur)
				};
				/// Un état neuf : il reçoit son numéro, et le chantier en cours s'il est de lui.
				void Numeroter();
				struct Mots;

				graph::NkNodeId AjouterNoeud(const NkTexNature &nat, const char *nom);
				bool PoserReglage(graph::NkNodeId n, const char *nom, const char *valeur, NkString &rep);
				bool Relier(const char *de, const char *vers, NkString &rep);
				/// Les prises d'image du noeud, telles que sa propriete les dit : les fils de celles qui restent sont gardes.
				void PoserPrises(graph::NkNodeId n, const char *prises);
				/// Ouvre la prise d'image d'un reglage (deja ouverte : rien ne change).
				bool OuvrirPrise(graph::NkNodeId n, const char *reglage, NkString &rep);
				bool Verbe(const NkString &verbe, Mots &m, NkString &rep, bool &change);
				/// `seul` : un noeud (« regler fils taille=2 ») ; sinon toute la matiere.
				bool Variante(Mots &m, NkString &rep, graph::NkNodeId seul = graph::NK_NODE_INVALID);
				bool Palette(Mots &m, NkString &rep);
				bool Couche(Mots &m, NkString &rep);
				/// Le verbe « pile » (NkTexPile.cpp) : les calques, lus et ecrits dans les noeuds.
				bool Empiler(const NkVector<NkString> &nu, const NkVector<NkString> &cle, const NkVector<NkString> &valeur, NkString &rep, bool &change);
				friend struct NkTexPileMain;
				/// Retire un noeud et RECOUD : ce qui l'alimentait alimente ceux qui le lisaient.
				void Recoudre(graph::NkNodeId n, NkString &rep);
				void RangerNeufs();
			public:
				/// Ecarte les rangees d'un fichier d'avant les reglages sur les noeuds. Vrai : des noeuds ont bouge.
				bool Desserrer();
			private:
				bool Mesurer(const char *quoi, NkString &rep);
				void Ranger();
				graph::NkNodeId Exiger(const char *nom, NkString &rep) const;

				Etat mE, mAvantLot;
				NkVector<Etat> mPasse, mFutur;
				uint32 mLot = 0;
				bool mLotChange = false;
				bool mRelit = false; ///< un fichier se relit : un reglage inconnu se garde (NK_TP_INCONNUS) au lieu d'etre refuse
				uint32 mVersion = 1;
				Etat mDebut; ///< l'état d'avant le chantier
				uint32 mNumero = 0, mChantier = 0, mChantiers = 0;
				bool mAgit = false;
		};

		/// CONTRE-EPREUVE des bancs : vrai, un chantier fermé garde toutes ses étapes (autant de Ctrl+Z).
		void NkTexMutationChantier(bool actif);

		/// Le verbe qu'une personne ou un modele voulait dire (« supprimer » -> « retirer ») ;
		/// nullptr : ce mot n'est pas un verbe.
		const char *NkTexVerbe(const char *mot);

		/// Le catalogue, pour une IA : une ligne par noeud (`court`), ou la fiche d'un type.
		void NkTexCatalogueTexte(NkString &out);
		bool NkTexFiche(const char *type, NkString &out);

		/// Ecrit une image du graphe en PNG (couleur : encodee en sRGB si `srgb`).
		/// `opacite` (de la meme taille) devient la transparence de l'image ; nulle ou vide : tout est plein.
		bool NkTexEcrirePNG(const NkTexImage &im, const char *chemin, bool srgb, const NkTexImage *opacite = nullptr);

		/// Un nombre au plus court, relu a l'identique par NkTexLireNombre.
		NkString NkTexEcrireNombre(float32 v);
		bool NkTexLireNombre(const char *s, float32 &out);

		// ── LA BIBLIOTHEQUE DE DEPART (NkTexModeles.cpp) ─────────────────────────
		struct NkTexModele {
				const char *cle;	  ///< « bois »
				const char *titre;
				const char *motsCles; ///< « parquet|planche|chene » : pour choisir d'apres une phrase
				const char *texte;	  ///< le document
		};
		uint32 NkTexModeleCount();
		const NkTexModele &NkTexModeleAt(uint32 i);
		const NkTexModele *NkTexTrouveModele(const char *cle);

		/// « COMMENT C'EST FAIT » (NkTexExemples.cpp) : les commandes qui refont un motif pret avec les seuls elements de
		/// base. Le dernier noeud s'appelle « refait ». nullptr : pas encore ecrit pour ce motif.
		const char *NkTexCommentCestFait(const char *cle);
		/// Les memes commandes, avec des noms libres dans `d` (la commande « refaire nom »). `dernier` : le noeud a regarder.
		NkString NkTexRefaireTexte(const NkTexDocument &d, const char *cle, NkString &dernier);

	} // namespace textures
} // namespace nkentseu
