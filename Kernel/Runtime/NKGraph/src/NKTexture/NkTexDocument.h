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

				/// LA PORTE. `reponse` : le resultat, ou le refus motive. Une ligne vide ou un
				/// commentaire (#) est acceptee et ne fait rien.
				bool Executer(const char *ligne, NkString &reponse);

				/// Un texte de plusieurs lignes, en UN lot. Rend le nombre de refus ; chaque refus
				/// est situe (« ligne 3 : ... »). `toutOuRien` : au premier refus, l'etat d'avant revient.
				uint32 ExecuterTexte(const char *texte, NkString &reponse, bool toutOuRien = false, uint32 *outFaites = nullptr);

				void OuvrirLot();
				void FermerLot();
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

				/// Calcule les cartes (memoire par noeud gardee d'un appel a l'autre).
				bool Calculer(int32 taille, NkTexCartes &out, NkString *erreur = nullptr, bool tout = false);
				/// Ecrit les quatre cartes en PNG et le document `.nktexg` dans `dossier`.
				bool Exporter(const char *dossier, int32 taille, NkString &reponse);

				NkTexHote hote;
				NkTexCalcul calcul;

			private:
				struct Etat {
						graph::NkNodeGraph g;
						NkString titre;
						int32 taille = 1024;
						float32 tuile = 1.f;
				};
				struct Mots;

				graph::NkNodeId AjouterNoeud(const NkTexNature &nat, const char *nom);
				bool PoserReglage(graph::NkNodeId n, const char *nom, const char *valeur, NkString &rep);
				bool Relier(const char *de, const char *vers, NkString &rep);
				bool Verbe(const NkString &verbe, Mots &m, NkString &rep, bool &change);
				bool Variante(Mots &m, NkString &rep);
				bool Palette(Mots &m, NkString &rep);
				bool Mesurer(const char *quoi, NkString &rep);
				void Ranger();
				graph::NkNodeId Exiger(const char *nom, NkString &rep) const;

				Etat mE, mAvantLot;
				NkVector<Etat> mPasse, mFutur;
				uint32 mLot = 0;
				bool mLotChange = false;
				uint32 mVersion = 1;
		};

		/// Le catalogue, pour une IA : une ligne par noeud (`court`), ou la fiche d'un type.
		void NkTexCatalogueTexte(NkString &out);
		bool NkTexFiche(const char *type, NkString &out);

		/// Ecrit une image du graphe en PNG (couleur : encodee en sRGB si `srgb`).
		bool NkTexEcrirePNG(const NkTexImage &im, const char *chemin, bool srgb);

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

	} // namespace textures
} // namespace nkentseu
