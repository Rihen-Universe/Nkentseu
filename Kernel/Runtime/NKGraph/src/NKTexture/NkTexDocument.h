/**
 * @file NkTexDocument.h
 * @brief LE DOCUMENT D'UNE TEXTURE NODALE, ET SES COMMANDES (15/12/2026)
 * @details Rodolf (15/12) : « nos models d'ia devrons pouvoir la piloter, ajouter, retirer,
 *          modifier, corriger, bref la totale. »
 *
 *          UNE SEULE PORTE : `Execute(line)`. Un geste de l'interface, une ligne tapee et
 *          une reponse d'IA passent par elle ; rien d'autre ne modifie le graphe. Une
 *          commande refusee ne change RIEN et dit pourquoi, et ce qui est permis.
 *
 *          LE FICHIER EST LA MEME LANGUE : `.nktexg` est la suite de commandes qui refait le
 *          graphe. Un modele qui sait lire un document sait donc en ecrire un.
 *
 *              titre "Lin ecru"
 *              tuile 0.12
 *              ajouter tissage fils fils_x=96 fils_y=96
 *              ajouter rampe teinte arrets="0 #8d7f68; 1 #d9cdb4"
 *              ajouter sortie sortie rugosite=0.9
 *              relier fils.hauteur -> teinte.entree
 *              relier teinte.couleur -> sortie.couleur
 *
 *          ANNULER rend une COPIE ENTIERE de l'etat d'avant (identites des noeuds comprises).
 *          Un LOT (une demande a l'IA) compte pour un seul cran.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKGRAPH_NKTEXDOCUMENT_H__
#define __NKENTSEU_NKGRAPH_NKTEXDOCUMENT_H__

#include "NKTexture/NkTexGraph.h"

namespace nkentseu {
	namespace textures {

		class NkTexDocument;

		/**
		 * @struct NkTexOverlay
		 * @brief UNE COUCHE : une matiere posee par-dessus (rouille, mousse, rayures, briques). Le
		 * verbe « couche » s'ecrit en commandes ordinaires : le graphe reste modifiable.
		 * @ingroup NKTexture
		 */
		struct NkTexOverlay {
				NkString name, pattern = NkString("taches"); ///< le nom de la couche et son motif
				float32 color[3] = {0.f, 0.f, 0.f}; ///< la couleur, lineaire
				bool aColor = false; ///< `color` est renseignee
				float32 quantity = 0.3f; ///< la part couverte, mesuree sur le motif (quantile)
				float32 scale = 0.f;	 ///< 0 : celle du motif
				float32 opacity = 1.f; ///< l'opacite, de 0 a 1
				float32 roughness = -1.f, metal = -1.f; ///< negatif : la carte n'est pas touchee
				float32 relief = 0.f;					///< -1..1, en part de la hauteur
				bool aRelief = false; ///< `relief` est renseigne
				int32 seed = -1;   ///< -1 : tiree du nombre de noeuds
				NkString material; ///< un modele de la bibliotheque : la couche est CETTE matiere (lierre : feuillage)
		};

		/**
		 * @fn NkTexOverlayPatterns
		 * @brief Les motifs d'une couche : « taches|rayures|... », pour les refus, l'interface et l'IA.
		 * @return La liste des motifs, separes par « | ».
		 */
		const char *NkTexOverlayPatterns();
		/**
		 * @fn NkTexOverlayMeasures
		 * @brief Combien de motifs ont ete mesures pour leur quantite : une mesure retenue ne se refait pas.
		 * @return Le nombre de mesures retenues jusqu'ici.
		 */
		uint32 NkTexOverlayMeasures();
		/**
		 * @fn NkTexOverlayPattern
		 * @brief Le motif que ce mot designe (« tache » -> « taches »), ou nullptr.
		 * @param word Le mot a lire.
		 * @return La cle du motif, ou nullptr si le mot n'en designe aucun.
		 */
		const char *NkTexOverlayPattern(const char *word);
		/**
		 * @fn NkTexOverlayText
		 * @brief Les commandes qui posent la couche sur `d`. Faux : refus motive dans `rep`.
		 * @param d Le document sur lequel la couche se pose (il n'est pas modifie).
		 * @param c La couche ; elle doit changer au moins une chose (couleur, rugosite, metal, relief ou matiere).
		 * @param lines Recoit les commandes, ajoutees a la suite.
		 * @param rep Recoit le refus, ajoute a la suite.
		 * @return false si le motif est inconnu ou si la couche ne change rien ; true sinon.
		 */
		bool NkTexOverlayText(const NkTexDocument &d, const NkTexOverlay &c, NkString &lines, NkString &rep);

		/**
		 * @fn NkTexMaskText
		 * @brief Les commandes d'un MASQUE de calque sous le nom `name` : un motif de couche, ou « relief » (les
		 * hauts), « occlusion » (les creux larges). `height`, `occlusion` : ce qu'il y a dessous (« noeud.prise », ou
		 * vide). `value` : la prise qui porte le masque ; vide : tout est couvert.
		 * @param d Le document (il n'est pas modifie).
		 * @param name Le nom du masque ; ses noeuds en portent le prefixe.
		 * @param pattern Un motif de couche, « relief » ou « occlusion ».
		 * @param quantity La part couverte, de 0 a 1.
		 * @param scale L'echelle du motif ; 0 ou moins : celle du motif.
		 * @param seed La graine des bruits.
		 * @param height Le relief du dessous (« noeud.prise »), ou une chaine vide.
		 * @param occlusion L'occlusion du dessous (« noeud.prise »), ou une chaine vide.
		 * @param lines Recoit les commandes, ajoutees a la suite.
		 * @param value Recoit la prise qui porte le masque ; vide : tout est couvert.
		 * @param rep Recoit le refus, ajoute a la suite.
		 * @return false si le motif est inconnu, ou si « relief » (ou « occlusion » sans occlusion dessous)
		 *         n'a aucun relief a lire ; true sinon.
		 */
		bool NkTexMaskText(const NkTexDocument &d, const char *name, const char *pattern, float32 quantity,
						   float32 scale, int32 seed, const char *height, const char *occlusion, NkString &lines,
						   NkString &value, NkString &rep);

		/**
		 * @struct NkTexHost
		 * @brief Ce que l'application prete au document (facultatif).
		 * @ingroup NKTexture
		 */
		struct NkTexHost {
				void *data = nullptr; ///< ce que l'application veut retrouver dans ses rappels
				/**
				 * @brief Pose la matiere sur l'objet nomme (vide : l'objet choisi). `answer` dit quoi, ou pourquoi non.
				 */
				bool (*Apply)(void *d, NkTexDocument &doc, const char *object, NkString &answer) = nullptr;
		};

		/**
		 * @class NkTexDocument
		 * @brief Le document d'une texture nodale : son graphe, son titre, sa tuile, et l'historique
		 * d'annulation. Execute est la seule porte qui le modifie.
		 * @note Le langage des commandes et le format .nktexg sont decrits en tete de ce fichier.
		 * @ingroup NKTexture
		 */
		class NkTexDocument {
			public:
				/**
				 * @brief Un document neuf : une sortie, rien d'autre, et un historique vide.
				 */
				NkTexDocument();
				/**
				 * @fn New
				 * @brief Remet un graphe neuf : titre « Texture », une seule sortie. L'historique n'est pas touche.
				 */
				void New();

				/**
				 * @fn TakeState
				 * @brief L'etat d'un autre document, sans son historique : une copie de travail, pour un autre fil. Au
				 * bit pres : un document ecrit puis relu peut bouger d'un dernier chiffre.
				 * @param d Le document dont l'etat est copie.
				 */
				void TakeState(const NkTexDocument &d) {
					mE = d.mE;
					++mVersion;
				}

				/**
				 * @fn Execute
				 * @brief LA PORTE. `answer` : le resultat, ou le refus motive. Une ligne vide ou un
				 * commentaire (#) est acceptee et ne fait rien.
				 * @param line Une commande, du verbe a ses arguments.
				 * @param answer Recoit (apres avoir ete videe) le resultat, ou le refus et ce qui est permis.
				 * @return true si la commande est acceptee ; false si elle est refusee, et l'etat d'avant revient en
				 * entier.
				 */
				bool Execute(const char *line, NkString &answer);

				/**
				 * @fn ExecuteText
				 * @brief Un texte de plusieurs lignes, en UN lot. Rend le nombre de refus ; chaque refus
				 * est situe (« ligne 3 : ... »). `allOrNothing` : au premier refus, l'etat d'avant revient.
				 * @param text Les commandes, une par ligne.
				 * @param answer Recoit (apres avoir ete videe) les refus, un par ligne.
				 * @param allOrNothing Vrai : au premier refus, l'etat d'avant le lot revient et la lecture s'arrete.
				 * @param outDone Si non nul, recoit le nombre de lignes acceptees qui ont repondu quelque chose.
				 * @return Le nombre de refus ; 0 : tout est passe.
				 */
				uint32 ExecuteText(const char *text, NkString &answer, bool allOrNothing = false,
								   uint32 *outDone = nullptr);

				/**
				 * @fn OpenBatch
				 * @brief Ouvre un lot : les commandes jusqu'a CloseBatch comptent pour un seul cran d'annulation.
				 * Les lots s'emboitent ; seul le plus exterieur compte.
				 */
				void OpenBatch();
				/**
				 * @fn CloseBatch
				 * @brief Ferme le lot ouvert par OpenBatch ; si le plus exterieur a change le document, il devient un
				 * cran.
				 */
				void CloseBatch();

				/**
				 * @fn OpenJob
				 * @brief UN CHANTIER (16/12/2026) : l'assistant travaille en plusieurs étapes, et chacune peut être
				 * défaite seule (il se corrige). « SetJobActing(true) » ouvre la main de l'assistant,
				 * « SetJobActing(false) » la ferme ; CloseJob fond SES étapes en UN seul cran. Un geste de
				 * l'utilisateur fait au milieu garde le sien.
				 */
				void OpenJob();

				/**
				 * @fn SetJobActing
				 * @brief Dit si les commandes qui suivent sont celles de l'assistant (elles appartiennent au chantier)
				 * ou celles de l'utilisateur. Sans chantier ouvert, rien.
				 * @param yes true : la main est a l'assistant ; false : a l'utilisateur.
				 */
				void SetJobActing(bool yes) {
					mActs = yes && mJob != 0;
				}

				/**
				 * @fn CloseJob
				 * @brief Ferme le chantier : ses etapes se fondent en un seul cran, et ce qu'il a essaye puis rejete
				 * ne se retablit pas. Sans chantier ouvert, rien.
				 */
				void CloseJob();

				/**
				 * @fn InJob
				 * @brief Un chantier est-il ouvert ?
				 * @return true entre OpenJob et CloseJob.
				 */
				bool InJob() const {
					return mJob != 0;
				}

				/**
				 * @fn Undo
				 * @brief Revient au cran d'avant ; pendant un lot, defait le lot en cours.
				 * @return true si quelque chose a ete defait ; false sinon.
				 */
				bool Undo();
				/**
				 * @fn Redo
				 * @brief Refait le dernier cran annule.
				 * @return false pendant un lot ou s'il n'y a rien a retablir ; true sinon.
				 */
				bool Redo();

				/**
				 * @fn UndoCount
				 * @brief Le nombre de crans que l'on peut annuler.
				 * @return Ce nombre.
				 */
				uint32 UndoCount() const {
					return (uint32)mPass.Size();
				}

				/**
				 * @fn RedoCount
				 * @brief Le nombre de crans que l'on peut retablir.
				 * @return Ce nombre.
				 */
				uint32 RedoCount() const {
					return (uint32)mFuture.Size();
				}

				/**
				 * @fn Write
				 * @brief Le texte du document. `positions` : avec les « placer » (le fichier) ; sans, la
				 * version courte qu'on donne a une IA.
				 * @param out Recoit le texte (apres avoir ete vide).
				 * @param positions Vrai : la version fichier, avec son en-tete et les « placer » ; faux : la version
				 * courte.
				 */
				void Write(NkString &out, bool positions = true) const;
				/**
				 * @fn Read
				 * @brief Remplace le document (annulable). Au premier refus, rien ne change.
				 * @param text Le document, en commandes (le format .nktexg).
				 * @param error Si non nul, recoit les refus quand la lecture echoue.
				 * @return true si tout le texte est passe ; false sinon, et le document n'a pas change.
				 */
				bool Read(const char *text, NkString *error = nullptr);

				/**
				 * @fn Graph
				 * @brief Le graphe de la matiere, en lecture : seul Execute le modifie.
				 * @return Le graphe courant.
				 */
				const graph::NkNodeGraph &Graph() const {
					return mE.g;
				}

				/**
				 * @fn Title
				 * @brief Le titre de la matiere.
				 * @return Le titre (« Texture » pour un document neuf).
				 */
				const NkString &Title() const {
					return mE.title;
				}

				/**
				 * @fn Size
				 * @brief La taille de calcul voulue par le document, en pixels.
				 * @return Le cote des cartes (1024 par defaut).
				 */
				int32 Size() const {
					return mE.size;
				}

				/**
				 * @fn Tile
				 * @brief La taille d'une tuile de la matiere, en metres.
				 * @return La tuile (1 par defaut).
				 */
				float32 Tile() const {
					return mE.tile;
				}

				/**
				 * @fn Version
				 * @brief Monte a chaque changement (l'apercu se recalcule quand il bouge).
				 * @return Le numero de version courant.
				 */
				uint32 Version() const {
					return mVersion;
				}

				/**
				 * @fn FindNode
				 * @brief Le noeud vivant qui porte ce nom.
				 * @param name Le nom du noeud.
				 * @return Son identifiant, ou NK_NODE_INVALID s'il est absent.
				 */
				graph::NkNodeId FindNode(const char *name) const;
				/**
				 * @fn ColorNode
				 * @brief Le noeud qui donne sa couleur a la MATIERE, sous ses couches : une rampe, ou (si `ramp`
				 * est faux) une couleur unie. NK_NODE_INVALID : aucun.
				 * @param ramp Vrai : seule une rampe convient ; faux : une rampe ou un noeud uniforme.
				 * @return Le noeud trouve en remontant de la sortie, ou NK_NODE_INVALID.
				 */
				graph::NkNodeId ColorNode(bool ramp = false) const;

				/**
				 * @fn Compute
				 * @brief Calcule les cartes (memoire par noeud gardee d'un appel a l'autre).
				 * @param size Le cote des cartes, en pixels (16 a 4096).
				 * @param out Recoit les cartes.
				 * @param error Si non nul, recoit la raison d'un refus.
				 * @param all Vrai : calcule aussi les noeuds que la sortie ne lit pas.
				 * @return Le resultat de NkTexEvaluator::Compute.
				 */
				bool Compute(int32 size, NkTexMaps &out, NkString *error = nullptr, bool all = false);
				/**
				 * @fn ExportToFolder
				 * @brief Ecrit les quatre cartes en PNG et le document `.nktexg` dans `folder`.
				 * Rien n'a change depuis le dernier export au meme endroit : les fichiers sont la, il ne refait rien.
				 * @param folder Le dossier ; les fichiers y portent le nom du titre (« titre_couleur.png », «
				 * titre.nktexg »).
				 * @param size Le cote des cartes, en pixels.
				 * @param answer Recoit (apres avoir ete videe) ce qui a ete ecrit, ou l'erreur.
				 * @return false si le calcul ou une ecriture echoue ; true sinon.
				 */
				bool ExportToFolder(const char *folder, int32 size, NkString &answer);

				/**
				 * @struct Export
				 * @brief Le dernier export : sa version, sa taille, son chemin de base et sa reponse, pour ne pas le
				 * refaire.
				 */
				struct Export {
						uint32 version = 0; ///< la version du document exportee
						int32 size = 0; ///< la taille des cartes, en pixels
						NkString base, answer; ///< le chemin de base et la reponse de l'application
						bool baked = false; ///< l'application a fait les siens a partir de ceux-la
				};

				Export exported; ///< le dernier export

				NkTexHost host; ///< ce que l'application prete au document
				NkTexEvaluator evaluator; ///< le calcul du graphe

			private:
				struct State {
						graph::NkNodeGraph g;
						NkString title;
						int32 size = 1024;
						float32 tile = 1.f;
						uint32 number = 0; ///< l'identité de cet état dans l'historique
						uint32 job = 0;	   ///< le chantier qui l'a produit (0 : la main de l'utilisateur)
				};

				/**
				 * @brief Un état neuf : il reçoit son numéro, et le chantier en cours s'il est de lui.
				 */
				void Number();
				struct Words;

				graph::NkNodeId AddNode(const NkTexKind &nat, const char *name);
				bool SetSetting(graph::NkNodeId n, const char *name, const char *value, NkString &rep);
				bool Link(const char *of, const char *to, NkString &rep);
				/**
				 * @brief Les prises d'image du noeud, telles que sa propriete les dit : les fils de celles qui restent
				 * sont gardes.
				 */
				void SetSockets(graph::NkNodeId n, const char *sockets);
				/**
				 * @brief Ouvre la prise d'image d'un reglage (deja ouverte : rien ne change).
				 */
				bool OpenSocket(graph::NkNodeId n, const char *setting, NkString &rep);
				bool Verb(const NkString &verb, Words &m, NkString &rep, bool &change);
				/**
				 * @brief `single` : un noeud (« regler fils taille=2 ») ; sinon toute la matiere.
				 */
				bool Variant(Words &m, NkString &rep, graph::NkNodeId single = graph::NK_NODE_INVALID);
				bool Palette(Words &m, NkString &rep);
				bool Overlay(Words &m, NkString &rep);
				/**
				 * @brief Le verbe « pile » (NkTexStack.cpp) : les calques, lus et ecrits dans les noeuds.
				 */
				bool Push(const NkVector<NkString> &bare, const NkVector<NkString> &key,
						  const NkVector<NkString> &value, NkString &rep, bool &change);
				friend struct NkTexStackEditor;
				/**
				 * @brief Retire un noeud et RECOUD : ce qui l'alimentait alimente ceux qui le lisaient.
				 */
				void Restitch(graph::NkNodeId n, NkString &rep);
				void ArrangeNew();

			public:
				/**
				 * @fn SpreadOut
				 * @brief Ecarte les rangees d'un fichier d'avant les reglages sur les noeuds. Vrai : des noeuds ont
				 * bouge.
				 * @return true si des noeuds ont bouge.
				 */
				bool SpreadOut();

			private:
				bool Measure(const char *what, NkString &rep);
				void Arrange();
				graph::NkNodeId Require(const char *name, NkString &rep) const;

				State mE, mBeforeBatch;
				NkVector<State> mPass, mFuture;
				uint32 mBatch = 0;
				bool mBatchChange = false;
				bool mReload =
					false; ///< un fichier se relit : un reglage inconnu se garde (NK_TP_UNKNOWN) au lieu d'etre refuse
				uint32 mVersion = 1;
				State mStart; ///< l'état d'avant le chantier
				uint32 mNumber = 0, mJob = 0, mJobs = 0;
				bool mActs = false;
		};

		/**
		 * @fn NkTexMutationJob
		 * @brief CONTRE-EPREUVE des bancs : vrai, un chantier fermé garde toutes ses étapes (autant de Ctrl+Z).
		 * @param active true pour garder les etapes, false pour revenir au fonctionnement normal.
		 */
		void NkTexMutationJob(bool active);

		/**
		 * @fn NkTexVerb
		 * @brief Le verbe qu'une personne ou un modele voulait dire (« supprimer » -> « retirer ») ;
		 * nullptr : ce mot n'est pas un verbe.
		 * @param word Le mot a lire ; il est normalise.
		 * @return Le verbe du langage des commandes, ou nullptr.
		 */
		const char *NkTexVerb(const char *word);

		/**
		 * @fn NkTexCatalogText
		 * @brief Le catalogue, pour une IA : une ligne par type de noeud (son aide, ses entrees, ses sorties,
		 * ses reglages et leurs defauts). La fiche d'un seul type est NkTexKindSheet.
		 * @param out Recoit le catalogue, ajoute a la suite.
		 */
		void NkTexCatalogText(NkString &out);
		/**
		 * @fn NkTexKindSheet
		 * @brief La fiche d'un type de noeud : son aide, ses entrees, ses sorties et ce qu'attend chaque reglage.
		 * @param type La cle ou un synonyme du type.
		 * @param out Recoit la fiche, ou le refus, ajoute a la suite.
		 * @return false si le type est inconnu ; true sinon.
		 */
		bool NkTexKindSheet(const char *type, NkString &out);

		/**
		 * @fn NkTexWritePNG
		 * @brief Ecrit une image du graphe en PNG (couleur : encodee en sRGB si `srgb`).
		 * `opacity` (de la meme taille) devient la transparence de l'image ; nulle ou vide : tout est plein.
		 * @param im L'image a ecrire.
		 * @param path Le chemin du fichier PNG.
		 * @param srgb Vrai : les canaux sont encodes en sRGB.
		 * @param opacity Une image grise de la meme taille, ou nullptr.
		 * @return false si l'image ne se cree pas ou si l'ecriture echoue ; true sinon.
		 */
		bool NkTexWritePNG(const NkTexImage &im, const char *path, bool srgb, const NkTexImage *opacity = nullptr);

		/**
		 * @fn NkTexWriteNumber
		 * @brief Un nombre au plus court, relu a l'identique par NkTexReadNumber.
		 * @param v Le nombre.
		 * @return Le texte le plus court (de 0 a 9 decimales) qui se relit a l'identique ; « -0 » s'ecrit « 0 ».
		 */
		NkString NkTexWriteNumber(float32 v);
		/**
		 * @fn NkTexReadNumber
		 * @brief Lit un nombre : un signe, des chiffres, un point ou une virgule, et un « % » final qui divise par 100.
		 * @param s Le texte ; les espaces de tete sont sautees, rien ne doit suivre le nombre.
		 * @param out Recoit le nombre ; intact en cas d'echec.
		 * @return true si tout le texte est un nombre ; false sinon.
		 */
		bool NkTexReadNumber(const char *s, float32 &out);

		// ── LA BIBLIOTHEQUE DE DEPART (NkTexPresets.cpp) ─────────────────────────
		/**
		 * @struct NkTexPreset
		 * @brief Un modele de la bibliotheque de depart : sa cle, son titre, ses mots cles et son document.
		 * @ingroup NKTexture
		 */
		struct NkTexPreset {
				const char *key; ///< « bois »
				const char *title; ///< le titre affiche
				const char *wordsKeys; ///< « parquet|planche|chene » : pour choisir d'apres une phrase
				const char *text;	   ///< le document
		};

		/**
		 * @fn NkTexPresetCount
		 * @brief Le nombre de modeles de la bibliotheque.
		 * @return Ce nombre.
		 */
		uint32 NkTexPresetCount();
		/**
		 * @fn NkTexPresetAt
		 * @brief Un modele de la bibliotheque, par son rang.
		 * @param i Son rang ; hors bornes, le premier modele est rendu.
		 * @return Le modele.
		 */
		const NkTexPreset &NkTexPresetAt(uint32 i);
		/**
		 * @fn NkTexFindPreset
		 * @brief Un modele par sa cle, ou par un de ses mots cles (« parquet » mene au bois).
		 * @param key La cle ou le mot ; il est normalise.
		 * @return Le modele, ou nullptr.
		 */
		const NkTexPreset *NkTexFindPreset(const char *key);

		/**
		 * @fn NkTexHowItIsMade
		 * @brief « COMMENT C'EST FAIT » (NkTexExamples.cpp) : les commandes qui refont un motif pret avec les seuls
		 * elements de base. Le dernier noeud s'appelle « refait ». nullptr : pas encore ecrit pour ce motif.
		 * @param key La cle du motif.
		 * @return Les commandes, ou nullptr.
		 */
		const char *NkTexHowItIsMade(const char *key);
		/**
		 * @fn NkTexRemakeText
		 * @brief Les memes commandes, avec des noms libres dans `d` (la commande « refaire nom »). `last` : le noeud a
		 * regarder.
		 * @param d Le document ou les commandes seront jouees (pour choisir des noms libres).
		 * @param key La cle du motif.
		 * @param last Recoit le nom du dernier noeud (« refait » suivi du suffixe).
		 * @return Les commandes renommees ; vide si le motif n'a pas de recette.
		 */
		NkString NkTexRemakeText(const NkTexDocument &d, const char *key, NkString &last);

	} // namespace textures
} // namespace nkentseu

#endif // __NKENTSEU_NKGRAPH_NKTEXDOCUMENT_H__
