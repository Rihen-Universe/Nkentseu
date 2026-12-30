/**
 * @file NkPdfRender.h
 * @brief Rendu d'une page PDF vers un bitmap, et relevé de son texte sélectionnable.
 * @ingroup MediaModule
 * @note Interprète le flux de contenu (§ 8 et § 9) : état graphique, tracés, couleurs, découpage, texte, images ;
 *       chaque opérateur devient des appels au rastériseur (NkPdfRaster.h), qui ignore tout du PDF. Périmètre v1,
 *       décidé par mesure sur 95 PDF : tracés et remplissages (non nul, pair-impair), contours, transformations,
 *       découpage, gris, RVB et CMJN, texte (TrueType et CFF embarqués), images JPEG et brutes, alpha. Non rendus en
 *       v1 : dégradés et motifs, groupes de transparence, modes de fusion, Type 3, annotations. Depuis, les dégradés
 *       axiaux et radiaux (NkPdfShading.h), les motifs pavés et le Type 1 sont rendus. Ce qui reste hors rendu est
 *       signalé par Unsupported (maillages, Type 3, images en ligne, masques non décodés...), jamais tu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKPDFRENDER_H__
#define __NKENTSEU_NKMEDIA_NKPDFRENDER_H__

#include "NKMedia/Pdf/NkPdf.h"
#include "NKMedia/Pdf/NkPdfFont.h"
#include "NKMedia/Pdf/NkPdfRaster.h"
#include "NKMedia/Pdf/NkPdfShading.h"

namespace nkentseu {
	namespace media {
		namespace pdf {

			/**
			 * @struct NkPdfMat
			 * @brief Une matrice affine PDF [a b 0 ; c d 0 ; e f 1] ; l'identité par défaut.
			 * @ingroup MediaModule
			 */
			struct NkPdfMat {
					/// @brief Les six coefficients de la transformation affine.
					double a = 1, b = 0, c = 0, d = 1, e = 0, f = 0;

					/**
					 * @fn Apply
					 * @brief Transforme un point : (a x + c y + e, b x + d y + f).
					 * @param x Abscisse du point.
					 * @param y Ordonnée du point.
					 * @param ox Reçoit l'abscisse transformée ; non nul.
					 * @param oy Reçoit l'ordonnée transformée ; non nul.
					 */
					void Apply(double x, double y, double *ox, double *oy) const {
						*ox = a * x + c * y + e;
						*oy = b * x + d * y + f;
					}

					/**
					 * @fn Mul
					 * @brief Le produit m × n : m s'applique avant n (convention PDF de l'opérateur cm).
					 * @param m La matrice appliquée en premier.
					 * @param n La matrice appliquée ensuite.
					 * @return Le produit.
					 */
					static NkPdfMat Mul(const NkPdfMat &m, const NkPdfMat &n) {
						NkPdfMat r;
						r.a = m.a * n.a + m.b * n.c;
						r.b = m.a * n.b + m.b * n.d;
						r.c = m.c * n.a + m.d * n.c;
						r.d = m.c * n.b + m.d * n.d;
						r.e = m.e * n.a + m.f * n.c + n.e;
						r.f = m.e * n.b + m.f * n.d + n.f;
						return r;
					}

					/**
					 * @fn Scale
					 * @brief Le facteur d'échelle moyen, pour convertir une épaisseur de trait.
					 * @return La moyenne géométrique des échelles des deux axes, juste même pour une matrice
					 * anisotrope.
					 */
					double Scale() const;
			};

			/**
			 * @class NkPdfRenderer
			 * @brief Interprète le flux de contenu d'une page et la peint dans un NkPdfCanvas.
			 * @ingroup MediaModule
			 * @note Chaque rendu remet à zéro le texte relevé, les fonctions signalées et les compteurs.
			 */
			class NkPdfRenderer {
				public:
					/**
					 * @fn RenderPage
					 * @brief Rend une page dans un canevas recréé à sa taille.
					 * @param doc Le document ; non constant, ses objets se chargent à la demande.
					 * @param pageIdx Indice de la page, à partir de 0.
					 * @param dpi Points par pouce (72 = taille nominale).
					 * @param out Le canevas, recréé aux dimensions de la page (rotation comprise).
					 * @return Faux si la page est introuvable, si ses dimensions à dpi font moins d'un pixel, ou si le
					 *         canevas ne se crée pas ; vrai sinon. Sans /MediaBox, le format Lettre est pris et
					 * signalé.
					 */
					bool RenderPage(NkPdfDoc &doc, int32 pageIdx, double dpi, NkPdfCanvas &out);

					// Rend une FENETRE de la page dans un canevas DEJA dimensionne.
					// `offX`/`offY` sont le coin haut-gauche de la fenetre, en pixels de
					// la page rendue a `dpi`.
					//
					// C'est ce que fait tout vrai lecteur, et c'est necessaire ici pour
					// une raison precise : le backend fige la taille d'une texture a sa
					// CREATION, et n'offre aucune liberation. Rendre la page entiere
					// obligeait a reallouer une texture a chaque cran de zoom : fuite de
					// dizaines de mega-octets par cran, puis plantage. En rendant
					// toujours dans un canevas de la taille du PANNEAU, la texture ne
					// change jamais de dimensions : plus de reallocation, memoire bornee,
					// et le zoom peut monter aussi haut qu'on veut.
					/**
					 * @fn RenderPageWindow
					 * @brief Rend une fenêtre de la page dans un canevas déjà dimensionné (celui du panneau), effacé en
					 *        blanc d'abord.
					 * @param doc Le document.
					 * @param pageIdx Indice de la page, à partir de 0.
					 * @param dpi Points par pouce de la page entière.
					 * @param offX Abscisse du coin haut-gauche de la fenêtre, en pixels de la page rendue à dpi.
					 * @param offY Ordonnée du coin haut-gauche de la fenêtre, en pixels de la page rendue à dpi.
					 * @param out Le canevas, qui garde ses dimensions.
					 * @return Faux si le canevas n'est pas valide, ou pour les mêmes raisons que RenderPage ; vrai
					 * sinon.
					 * @note La texture du dorsal a une taille figée à sa création : rendre toujours à la taille du
					 * panneau évite une réallocation (et une fuite) à chaque cran de zoom.
					 */
					bool RenderPageWindow(NkPdfDoc &doc, int32 pageIdx, double dpi, double offX, double offY,
										  NkPdfCanvas &out);

					/**
					 * @fn PagePixelSize
					 * @brief Les dimensions de la page entière à dpi, rotation comprise, sans rien rendre (pour borner
					 * le défilement).
					 * @param doc Le document.
					 * @param pageIdx Indice de la page, à partir de 0.
					 * @param dpi Points par pouce.
					 * @param w Reçoit la largeur en pixels ; peut être nul.
					 * @param h Reçoit la hauteur en pixels ; peut être nul.
					 * @return Faux si une dimension fait moins d'un pixel ; vrai sinon. Sans /MediaBox, le format
					 * Lettre.
					 */
					static bool PagePixelSize(NkPdfDoc &doc, int32 pageIdx, double dpi, int32 *w, int32 *h);

					/**
					 * @fn Unsupported
					 * @brief Les fonctions rencontrées et non rendues au dernier rendu, chacune mentionnée une fois,
					 * pour le dire à l'utilisateur au lieu de laisser croire à un rendu fidèle.
					 * @return La liste, en texte ; vide si tout a été rendu.
					 */
					const NkString &Unsupported() const {
						return mUnsupported;
					}

					// ── Texte SELECTIONNABLE ──
					// Chaque caractere dessine laisse sa boite, en pixels du canevas, et
					// son equivalent UTF-8 issu de la table /ToUnicode de la police.
					//
					// C'est la SEULE facon honnete de selectionner du texte dans un PDF :
					// le format ne stocke pas de texte, mais des identifiants de glyphes
					// places un a un. Sans /ToUnicode on ne peut PAS deviner ce qu'un
					// glyphe represente : on laisse alors le caractere vide plutot que
					// d'inventer, et la selection le saute.
					/**
					 * @struct TextItem
					 * @brief Un caractère dessiné : sa boîte en pixels du canevas, son texte UTF-8 (vide si la police
					 * ne le dit pas) et le MCID du contenu marqué qui le porte (-1 hors de tout bloc).
					 * @note Le MCID est le seul lien entre l'ordre visuel et l'arbre de structure (NkPdfStruct.h).
					 */
					struct TextItem {
							float32 x = 0.f, y = 0.f, w = 0.f, h = 0.f; ///< Rectangle du texte.
							NkString text; ///< UTF-8 ; vide si la police n'a pas de /ToUnicode

							/// @brief Identifiant du CONTENU MARQUE dont ce caractere fait partie
							/// (operateurs BDC/EMC), ou -1 hors de tout bloc marque.
							///
							/// C'est le seul lien entre le texte et l'arbre /StructTreeRoot,
							/// donc entre l'ordre VISUEL et l'ordre LOGIQUE de lecture. Sans
							/// lui, un document a deux colonnes ressort entrelace : le texte
							/// reste plausible mais les phrases sont fausses.
							///
							/// ⚠️ L'identite d'un bloc est ici le couple (PAGE, mcid). Les
							/// MCID sont pourtant numerotes par FLUX de contenu, pas par
							/// page : un formulaire (Form XObject) a sa propre numerotation.
							/// Cette simplification repose sur une MESURE, pas sur une
							/// hypothese : sondage du 13/08/2026 sur 258 documents :
							/// AUCUN /MCR ne porte de cle /Stm (0 document, 0 occurrence),
							/// c'est-a-dire qu'aucun arbre de structure du corpus ne place
							/// de contenu marque hors du flux de sa page. Si un document se
							/// met a deraper, c'est CE chiffre qu'il faut revérifier :
							/// `NKIlyana --sonder` le remesure.
							int32 mcid = -1;
					};

					/**
					 * @fn TextItems
					 * @brief Les caractères dessinés au dernier rendu, dans l'ordre de peinture.
					 * @return La liste, valable jusqu'au rendu suivant.
					 */
					const NkVector<TextItem> &TextItems() const {
						return mText;
					}

					// Compteurs de DIAGNOSTIC : une page blanche sans avertissement ne
					// se diagnostique pas autrement. Ils disent OU la chaine se rompt
					// contenu vide, operateurs non executes, glyphes sans contour, ou
					// peinture hors cadre.
					/**
					 * @struct Stats
					 * @brief Les compteurs de diagnostic du dernier rendu : ils disent où la chaîne se rompt (contenu
					 * vide, opérateurs non exécutés, glyphes sans contour, peinture hors cadre), et la sonde
					 * /ToUnicode.
					 * @note tuDeclared > 0 avec tuRead == 0 désigne un défaut de notre lecture, pas une limite du
					 * document.
					 */
					struct Stats {
							int32 contentBytes = 0; ///< Octets du flux de contenu.
							int32 ops = 0; ///< Opérateurs exécutés.
							int32 fills = 0, strokes = 0; ///< Remplissages et traits.
							/// @brief Opérateurs de texte, glyphes demandés et glyphes obtenus.
							int32 textOps = 0, glyphsAsked = 0, glyphsGot = 0;
							/// @brief Emplois de police, comptes a chaque « Tf » (donc une police
							/// utilisee dix fois compte dix fois : c'est le RAPPORT entre
							/// les deux qui renseigne, pas leur valeur absolue).
							/// tuDeclared > 0 et tuRead == 0 designe sans ambiguite un
							/// defaut de NOTRE lecture, et non une limite du document.
							int32 tuDeclared = 0, tuRead = 0;
							int32 images = 0, forms = 0; ///< Images et formulaires dessinés.
							int32 strBytes = 0; ///< octets de chaine passes au rendu de texte
							/// @brief Premiers codes de caractères vus, pour le diagnostic.
							uint32 firstCodes[8] = {0, 0, 0, 0, 0, 0, 0, 0};
							int32 nFirstCodes = 0; ///< Nombre de codes relevés.
							/// @brief ── Sonde /ToUnicode NON BIAISEE ──
							/// firstCodes ci-dessus est preleve au fil des operations de
							/// texte, potentiellement sur PLUSIEURS polices : le confronter
							/// apres coup a la table d'une police choisie ailleurs compare
							/// deux objets sans rapport. Ici, tout est releve au MEME
							/// instant, sur la MEME police, au premier ToUnicode(code) qui
							/// rend vide alors que la table existe : les codes demandes a
							/// cette police, les premiers codes que SA table indexe, et sa
							/// nature (un ou deux octets).
							const NkPdfFont *probeFont = nullptr;
							uint32 probeCodes[6] = {0, 0, 0, 0, 0, 0}; ///< Codes sondés.
							int32 nProbeCodes = 0; ///< Nombre de codes sondés.
							/// @brief Valeur trouvée dans la table pour chaque code sondé.
							uint32 probeTable[6] = {0, 0, 0, 0, 0, 0};
							int32 nProbeTable = 0; ///< Nombre de valeurs relevées.
							int32 probeEntries = 0; ///< Entrées de la table sondée.
							bool probeTwoByte = false; ///< Vrai si la police sondée code sur deux octets.
							NkString probeFontName; ///< Nom de la police sondée.
					};

					/**
					 * @fn GetStats
					 * @brief Les compteurs de diagnostic du dernier rendu.
					 * @return Une référence valable jusqu'au rendu suivant.
					 */
					const Stats &GetStats() const {
						return mStats;
					}

					// Derniere police vue par Tf : sert au diagnostic des pages blanches.
					/**
					 * @fn LastFont
					 * @brief La dernière police choisie par un opérateur Tf au dernier rendu, pour le diagnostic.
					 * @return La police, possédée par le cache du moteur de rendu ; nulle si aucune.
					 */
					NkPdfFont *LastFont() const {
						return mLastFont;
					}

				private:
					struct GState {
							NkPdfMat ctm;
							double fill[3] = {0, 0, 0};
							double stroke[3] = {0, 0, 0};
							double fillAlpha = 1.0, strokeAlpha = 1.0;
							double lineWidth = 1.0;
							// Etat texte : conserve par q/Q comme le reste.
							double charSpace = 0.0, wordSpace = 0.0, hscale = 1.0;
							double leading = 0.0, rise = 0.0, fontSize = 0.0;
							int32 render = 0; // Tr : 3 = invisible (texte de calque OCR)
							// Motif/degrade non rendu : on s'ABSTIENT de peindre plutot que
							// de poser un aplat. Un aplat gris sur une grande forme couvre
							// le texte pose au-dessus et detruit la page ; ne rien peindre
							// laisse le contenu lisible. Mesure a l'appui : le repli gris
							// portait certaines pages a 95 % d'encre.
							bool fillIsPattern = false;
							bool strokeIsPattern = false;
							// Nom du motif courant : sert a le RETROUVER dans les ressources
							// au moment de peindre, pas au moment de le declarer (les
							// ressources peuvent changer entre les deux via un formulaire).
							NkString fillPattern, strokePattern;
							NkPdfFont *font = nullptr;
							// Le decoupage n'est PLUS ici : il vit dans la pile du canevas,
							// pour eviter de copier un masque de la taille de la page a
							// chaque q/Q. Voir NkPdfCanvas::PushClipState.
					};

					void Note(const char *what);
					void Run(const NkVector<uint8> &content, const NkPdfVal &resources, int32 depth);
					void DoXObject(const char *name, int32 nameLen, const NkPdfVal &resources, int32 depth);
					void DrawImage(const NkPdfVal &img, int32 depth);

					// Peint `path` avec un degrade, en resolvant la couleur PIXEL PAR
					// PIXEL : chaque point de l'image est ramene dans l'espace du
					// degrade par la matrice inverse.
					void FillWithShading(const NkPdfPath &path, bool evenOdd, const NkPdfVal &shDict,
										 const NkPdfMat &mat, double alpha);

					// Peint `path` avec un motif (PatternType 1 pave, 2 degrade).
					void FillWithPattern(const NkPdfPath &path, bool evenOdd, const NkString &name,
										 const NkPdfVal &resources, int32 depth);

					NkPdfDoc *mDoc = nullptr;
					NkPdfCanvas *mCv = nullptr;
					NkPdfFontCache mFonts;
					NkString mUnsupported;
					Stats mStats;
					NkPdfFont *mLastFont = nullptr;
					NkVector<TextItem> mText;
					bool mWindowMode = false; // rendu d'une fenetre dans un canevas fourni
					double mWinOffX = 0.0, mWinOffY = 0.0;

					NkVector<GState> mStack;
					GState mGs;
					NkPdfPath mPath; // trace en construction, en pixels
					bool mPendingClip = false;
					bool mPendingClipEO = false;

					// Etat texte inter-operateurs (BT/ET).
					NkPdfMat mTm, mTlm;
					// Matrice de la PAGE : espace de reference des motifs, qui ne
					// suivent PAS la matrice courante.
					NkPdfMat mBaseCtm;
			};

		} // namespace pdf
	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKPDFRENDER_H__
