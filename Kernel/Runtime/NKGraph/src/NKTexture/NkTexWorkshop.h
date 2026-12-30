/**
 * @file NkTexWorkshop.h
 * @brief L'ATELIER DE TEXTURES, SANS SON ECRAN (16/12/2026). Tout ce qu'un bouton, une souris sur le
 * @details canevas ou une phrase fait a la matiere passe ici, et finit en COMMANDES sur le document :
 *          l'application (l'espace « Texturing » de NKCraft) ne fait que peindre et appeler.
 *
 *            NkTexWorkshop   la matiere ouverte, la copie que le canevas edite, l'annulation, le fichier,
 *                           les couleurs, et la demande ecrite a l'IA.
 *            NkTexRenderWorker  les images, calculees sur un AUTRE fil : l'ecran ne s'arrete jamais.
 *
 *          Aucun dessin, aucune fenetre, aucun reseau : le banc (NkTexGrapheBanc) les joue tels quels.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKGRAPH_NKTEXWORKSHOP_H__
#define __NKENTSEU_NKGRAPH_NKTEXWORKSHOP_H__

#include "NKTexture/NkTexDiff.h"
#include "NKTexture/NkTexAI.h"
#include "NKTexture/NkTexStack.h"

#include "NKThreading/NkConditionVariable.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkThread.h"
// <windows.h> arrive avec les fils et renomme nos methodes : SetProp y est une macro (SetPropA).
#ifdef SetProp
#undef SetProp
#endif
#ifdef GetProp
#undef GetProp
#endif

namespace nkentseu {
	namespace textures {

		/**
		 * @struct NkTexPixels
		 * @brief Une image prete a montrer : RGBA, huit bits, sRGB.
		 * @ingroup NKTexture
		 */
		struct NkTexPixels {
				int32 w = 0, h = 0; ///< largeur et hauteur, en pixels
				NkVector<uint8> px; ///< les pixels RGBA
				/**
				 * @fn From
				 * @brief Remplit l'image a montrer depuis une image calculee ; chaque pixel est la moyenne de ceux
				 * qu'il couvre (une reduction par saut ferait scintiller un tissage).
				 * @param im L'image calculee (lineaire) ; invalide, l'image devient vide (w = h = 0).
				 * @param srgb Vrai : les valeurs sont converties en sRGB ; faux : copiees telles quelles.
				 * @param side Reduite a ce carre si 0 < cote < la taille de `im` ; 0 garde la taille.
				 */
				void From(const NkTexImage &im, bool srgb, int32 side = 0);
		};

		/**
		 * @struct NkTexProposal
		 * @brief Une variante a choisir (l'assistant les propose) : un document entier, et son image.
		 * @ingroup NKTexture
		 */
		struct NkTexProposal {
				NkString title, commands, document; ///< le titre, les commandes et le document de la variante
				NkTexPixels image; ///< son image
		};

		/**
		 * @class NkTexWorkshop
		 * @brief L'atelier de textures sans son ecran : la matiere ouverte, la toile que le canevas edite,
		 * l'annulation, le fichier, les couleurs et la demande ecrite a l'IA ; tout finit en commandes sur `doc`.
		 * @note Chaque methode qui agit ecrit `message` et `refusal` (voir Say).
		 * @ingroup NKTexture
		 */
		class NkTexWorkshop {
			public:
				NkTexDocument doc; ///< la matiere ouverte
				graph::NkNodeGraph canvas; ///< CE QUE LE CANEVAS EDITE : une copie, jamais le document
				bool open = false;		   ///< faux : l'accueil (choisir un modele ou ecrire une phrase)
				NkString path;			   ///< le fichier de la matiere ; vide : jamais enregistree
				NkString message;		   ///< la derniere chose a dire a l'utilisateur
				bool refusal = false;	   ///< le message dit un refus

				// ── Commencer ────────────────────────────────────────────────────
				/**
				 * @fn ChoosePreset
				 * @brief Ouvre un modele de la bibliotheque : il devient la matiere, sans fichier.
				 * @param model La cle ou le nom du modele (voir NkTexFindPreset).
				 * @return true si le modele existe et a ete pose ; false sinon (le message dit pourquoi).
				 */
				bool ChoosePreset(const char *model);
				/**
				 * @fn NewBlank
				 * @brief Ouvre une matiere grise (un noeud uniforme relie a la sortie), a construire noeud par noeud.
				 */
				void NewBlank();
				/**
				 * @fn Close
				 * @brief Retour a l'accueil : le geste en cours est lache, la demande a l'IA abandonnee, les variantes
				 * oubliees ; la matiere reste dans l'annulation.
				 */
				void Close();

				// ── Modifier ─────────────────────────────────────────────────────
				/**
				 * @fn Apply
				 * @brief Joue une commande sur le document ; acceptee, la toile suit.
				 * @param command Une ligne du langage des commandes (voir NkTexDocument::Execute).
				 * @return true si le document l'a acceptee ; false sinon, et le message dit le refus.
				 */
				bool Apply(const char *command);
				/**
				 * @fn ApplyCanvas
				 * @brief Le canevas a change `canvas` : son ecart est joue sur le document. Refuse, la toile
				 * redevient celle du document.
				 * @return true si l'ecart est accepte, ou s'il n'y avait rien a jouer ; false s'il est refuse.
				 */
				bool ApplyCanvas();
				/**
				 * @fn Grab
				 * @brief Un geste continu (glisser un curseur) : UN cran d'annulation, quel qu'en soit le trajet.
				 */
				void Grab();
				/**
				 * @fn Release
				 * @brief Fin du geste continu commence par Grab : le cran d'annulation se ferme. Sans geste en cours,
				 * rien.
				 */
				void Release();

				/**
				 * @fn IsInGesture
				 * @brief Un geste continu est-il en cours ?
				 * @return true entre Grab et Release.
				 */
				bool IsInGesture() const {
					return mGesture;
				}

				/**
				 * @fn Adjust
				 * @brief Change un reglage d'un noeud, par la commande « regler » ; une valeur qui contient une espace
				 * ou un point-virgule est mise entre guillemets.
				 * @param n Le noeud a regler.
				 * @param setting Le nom du reglage.
				 * @param value La valeur, en texte.
				 * @return false si le noeud n'existe pas ou si la commande est refusee ; true sinon.
				 */
				bool Adjust(graph::NkNodeId n, const char *setting, const char *value);
				/**
				 * @fn Undo
				 * @brief Annule le dernier cran (le geste en cours est d'abord lache).
				 * @return true si un cran a ete annule ; false s'il n'y avait rien a annuler.
				 */
				bool Undo();
				/**
				 * @fn Redo
				 * @brief Retablit le dernier cran annule (le geste en cours est d'abord lache).
				 * @return true si un cran a ete retabli ; false s'il n'y avait rien a retablir.
				 */
				bool Redo();
				/**
				 * @fn SyncCanvas
				 * @brief La toile redevient celle du document (apres des commandes jouees sans passer par Apply).
				 */
				void SyncCanvas();

				// ── Les variantes proposees ──────────────────────────────────────
				NkVector<NkTexProposal> proposals; ///< les variantes a choisir
				/**
				 * @fn TakeProposal
				 * @brief La variante choisie devient la matiere, en un cran.
				 * @param rank Son rang dans `proposals`.
				 * @return false si le rang n'existe pas ou si son document ne se relit pas ; true sinon.
				 */
				bool TakeProposal(uint32 rank);

				// ── Les couleurs de la matiere (sous ses couches) ────────────────
				/**
				 * @fn Colors
				 * @brief Les couleurs de la matiere, sous ses couches : celle du noeud uniforme, ou les arrets de la
				 * rampe.
				 * @param out Les couleurs, lineaires ; videe avant d'etre remplie.
				 * @return Le nombre de couleurs ; 0 si la matiere n'a pas de noeud de couleur.
				 */
				uint32 Colors(NkVector<NkTexRampStop> &out) const;
				/**
				 * @fn SetColor
				 * @brief Change une couleur de la matiere (voir Colors), par une commande « regler ».
				 * @param rank Le rang de la couleur, comme Colors les rend.
				 * @param lin La couleur neuve, lineaire (rouge, vert, bleu).
				 * @return false si ce rang n'existe pas ou si le reglage est refuse ; true sinon.
				 */
				bool SetColor(uint32 rank, const float32 lin[3]);

				// ── Le fichier ───────────────────────────────────────────────────
				/**
				 * @fn Save
				 * @brief Ecrit la matiere dans un fichier ; il devient le fichier de la matiere.
				 * @param file Le chemin du fichier a ecrire.
				 * @return false si le chemin est vide ou si l'ecriture echoue ; true sinon.
				 */
				bool Save(const char *file);
				/**
				 * @fn Open
				 * @brief Lit une matiere depuis un fichier ; les variantes sont oubliees.
				 * @param file Le chemin du fichier a lire.
				 * @return false si le fichier n'existe pas, est vide ou n'est pas une matiere ; true sinon.
				 */
				bool Open(const char *file);
				/**
				 * @fn ExportToFolder
				 * @brief Exporte les cartes de la matiere en images (voir NkTexDocument::ExportToFolder).
				 * @param folder Le dossier ou ecrire les images.
				 * @param size Le cote des images, en pixels.
				 * @return true si l'export a reussi ; le message dit ce qui a ete ecrit, ou l'erreur.
				 */
				bool ExportToFolder(const char *folder, int32 size);

				/**
				 * @fn NeedsSave
				 * @brief La matiere ouverte a-t-elle change depuis le fichier (ou depuis son ouverture) ?
				 * @return true si une matiere est ouverte et que sa version differe de celle du fichier.
				 */
				bool NeedsSave() const {
					return open && doc.Version() != mVersionFile;
				}

				// ── La phrase ecrite a l'IA ──────────────────────────────────────
				/**
				 * @fn Ask
				 * @brief Commence. Puis l'hote envoie Session().Messages() a un modele et rend sa reponse a
				 * ReceiveAnswer, tant que celui-ci dit NK_TexAIState_Still ; ou SolveWithoutModel s'il n'y en a pas.
				 * @param sentence La demande de l'utilisateur ; a l'accueil la session cree, sinon elle choisit seule.
				 */
				void Ask(const char *sentence);

				/**
				 * @fn Session
				 * @brief La session avec le modele de langage, pour l'hote.
				 * @return La session commencee par Ask.
				 */
				const NkTexAISession &Session() const {
					return mAI;
				}

				/**
				 * @fn IsWaiting
				 * @brief Une demande attend-elle encore une reponse ?
				 * @return true entre Ask et la fin de la conversation (ou Abandon).
				 */
				bool IsWaiting() const {
					return mWait;
				}

				/**
				 * @fn ReceiveAnswer
				 * @brief Rend a la session la reponse du modele ; a la fin, la copie est posee sur la matiere.
				 * @param answer Le texte brut du modele.
				 * @return L'etat rendu par NkTexAISession::Receive ; NK_TexAIState_Failure si aucune demande n'attend.
				 */
				NkTexAIState ReceiveAnswer(const char *answer);
				/**
				 * @fn SolveWithoutModel
				 * @brief Ce que l'atelier sait faire seul de la phrase (couleurs, matieres, usure...).
				 * @return true si les propositions de la phrase ont ete posees sans refus ; false si aucune demande
				 * n'attend, ou si rien n'a pu etre pose.
				 */
				bool SolveWithoutModel();

				/**
				 * @fn Abandon
				 * @brief Abandonne la demande en cours, sans rien poser.
				 */
				void Abandon() {
					mWait = false;
				}

				/**
				 * @fn Say
				 * @brief Ce qu'on dit a l'utilisateur, dans la barre.
				 * @param ok Faux : le message dit un refus (`refusal` passe a vrai).
				 * @param text Le message, recopie dans `message`.
				 * @return `ok`, pour qu'une methode puisse finir par « return Say(...) ».
				 */
				bool Say(bool ok, const NkString &text);

			private:
				NkTexAISession mAI;
				NkString mSentence;
				bool mWait = false, mGesture = false;
				uint32 mVersionFile = 0;
		};

		/**
		 * @struct NkTexThumbnail
		 * @brief La petite image d'un noeud, montree sur sa carte dans le canevas.
		 * @ingroup NKTexture
		 */
		struct NkTexThumbnail {
				graph::NkNodeId node = graph::NK_NODE_INVALID; ///< le noeud montre
				NkTexPixels im; ///< son image
		};

		/**
		 * @struct NkTexView
		 * @brief Ce que l'apercu a plat montre : la matiere, une de ses cartes, ou l'image d'un noeud (l'oeil d'un
		 * element).
		 * @ingroup NKTexture
		 */
		struct NkTexView {
				int32 map = -1; ///< un canal (NkTexChannel) ; -1 : la matiere
				graph::NkNodeId node = graph::NK_NODE_INVALID; ///< le noeud montre, s'il y en a un

				/**
				 * @fn operator==
				 * @brief Deux vues sont egales quand elles montrent la meme carte du meme noeud.
				 * @param v La vue a comparer.
				 * @return true si `map` et `node` sont egaux.
				 */
				bool operator==(const NkTexView &v) const {
					return map == v.map && node == v.node;
				}
		};

		/**
		 * @fn NkTexKindExample
		 * @brief UN TYPE DE NOEUD MONTRE PAR LUI-MEME (NkTexExamples.cpp) : le noeud, dans un petit graphe ou il fait
		 * ce qu'il sait faire. Un type sans exemple ecrit en recoit un selon ses prises : un catalogue qui grandit n'a
		 * pas de case vide.
		 * @param n Le type de noeud a montrer.
		 * @param d Le document ou l'exemple est construit ; il est vide d'abord.
		 * @param node Recoit le noeud a regarder (« vue », ou la sortie pour le type « sortie »).
		 * @return true si l'exemple s'est construit sans refus et que le noeud existe.
		 */
		bool NkTexKindExample(const NkTexKind &n, NkTexDocument &d, graph::NkNodeId &node);

		/**
		 * @struct NkTexRenderResult
		 * @brief Ce que la fabrique rend pour une version du document : l'apercu a plat, la matiere repetee,
		 * l'objet, et avec l'esquisse les vignettes et les cartes.
		 * @ingroup NKTexture
		 */
		struct NkTexRenderResult {
				uint32 version = 0; ///< celle du document
				bool sketch = true; ///< le premier jet, petit ; le rendu fin suit
				NkTexView view;		///< ce que `flat` et `repeat` montrent
				NkTexPixels flat, repeat, object; ///< l'apercu a plat, la matiere repetee et l'objet
				NkVector<NkTexThumbnail> thumbnails; ///< avec l'esquisse seulement
				NkTexPixels maps[NK_TEX_CHANNELS];	 ///< avec l'esquisse : couleur, rugosite, metal, hauteur, occlusion
				NkString error; ///< pourquoi le calcul a echoue ; vide : reussi
				float32 ms = 0.f; ///< la duree du calcul, en ms
		};

		/**
		 * @class NkTexRenderWorker
		 * @brief Les images de l'atelier, calculees sur un autre fil : l'ecran ne s'arrete jamais.
		 * L'hote demande, puis recoit ce qui est pret a chaque image.
		 * @ingroup NKTexture
		 */
		class NkTexRenderWorker {
			public:
				int32 sizeThumbnail = 96, sizeFine = 512; ///< le cote des vignettes et celui du rendu fin, en pixels

				/**
				 * @brief Arrete le fil de calcul (voir Stop).
				 */
				~NkTexRenderWorker() {
					Stop();
				}

				/**
				 * @fn Request
				 * @brief La matiere a montrer ; la derniere demandee l'emporte. Rien si sa version est deja faite.
				 * @param doc Le document a calculer ; son graphe est copie, le fil ne le lit plus ensuite.
				 * @param view Ce que l'apercu a plat doit montrer.
				 */
				void Request(const NkTexDocument &doc, const NkTexView &view = NkTexView());
				/**
				 * @fn SetThumbnailSize
				 * @brief Le cote des vignettes des noeuds, en pixels : la matiere montree se refait a cette taille.
				 * @param side Le cote en pixels ; egal a l'actuel, rien ne se refait.
				 */
				void SetThumbnailSize(int32 side);
				/**
				 * @fn Receive
				 * @brief Ce qui est pret depuis le dernier appel (faux : rien de neuf).
				 * @param out Recoit le plus ancien rendu pret.
				 * @return true si un rendu a ete rendu ; false si rien n'est pret.
				 */
				bool Receive(NkTexRenderResult &out);
				/**
				 * @fn LibraryThumbnails
				 * @brief Les vignettes de la bibliotheque, calculees quand rien d'autre n'attend.
				 * @param side Le cote des vignettes en pixels ; seul le premier appel compte.
				 */
				void LibraryThumbnails(int32 side);
				/**
				 * @fn ReceivePreset
				 * @brief La vignette suivante de la bibliotheque, dans l'ordre des modeles ; la fabrique ne la garde
				 * pas.
				 * @param index Recoit le rang du modele.
				 * @param out Recoit la vignette.
				 * @return true si une vignette neuve etait prete ; false sinon.
				 */
				bool ReceivePreset(uint32 &index, NkTexPixels &out);
				/**
				 * @fn CatalogThumbnails
				 * @brief Une vignette par type de noeud du catalogue, dans son ordre (vide : il ne peut pas se montrer
				 * seul).
				 * @param side Le cote des vignettes en pixels ; seul le premier appel compte.
				 */
				void CatalogThumbnails(int32 side);
				/**
				 * @fn ReceiveKind
				 * @brief La vignette suivante du catalogue des types de noeud, dans son ordre ; la fabrique ne la garde
				 * pas.
				 * @param index Recoit le rang du type de noeud.
				 * @param out Recoit la vignette (vide si le type ne peut pas se montrer seul).
				 * @return true si une vignette neuve etait prete ; false sinon.
				 */
				bool ReceiveKind(uint32 &index, NkTexPixels &out);

				/**
				 * @fn Busy
				 * @brief Le fil a-t-il une demande en cours ?
				 * @return true depuis une demande jusqu'a ce que le fil l'ait finie.
				 */
				bool Busy() const {
					return mBusy;
				}

				/**
				 * @fn Stop
				 * @brief Arrete le fil de calcul et l'attend ; le destructeur l'appelle. Sans fil lance, rien.
				 */
				void Stop();

			private:
				void Start();
				void RunLoop();

				threading::NkThread mThread;
				threading::NkMutex mLock;
				threading::NkConditionVariable mWake;
				bool mRun = false, mEnd = false;
				volatile bool mBusy = false;

				graph::NkNodeGraph mGraph; ///< sous le verrou
				float32 mTile = 1.f;
				uint32 mWanted = 0; ///< la version demandee
				NkTexView mView;
				uint32 mTurn = 0, mTaken = 0; ///< une demande de plus, et la derniere commencee
				NkVector<NkTexRenderResult> mReady;
				int32 mSideModels = 0;
				uint32 mModel = 0;
				NkVector<NkTexPixels> mModels;
				uint32 mModelsRendered = 0;
				int32 mSideKinds = 0;
				uint32 mKind = 0, mKindsRendered = 0;
				NkVector<NkTexPixels> mKinds;

				NkTexEvaluator mSmall, mBig; ///< au fil de calcul, la memoire par noeud de chaque taille
		};

		/**
		 * @fn NkTexMutationWorkshop
		 * @brief CONTRE-EPREUVE des bancs : vrai, un geste continu n'est plus groupe en un cran.
		 * @param active true pour ne plus grouper, false pour revenir au fonctionnement normal.
		 */
		void NkTexMutationWorkshop(bool active);

	} // namespace textures
} // namespace nkentseu

#endif // __NKENTSEU_NKGRAPH_NKTEXWORKSHOP_H__
