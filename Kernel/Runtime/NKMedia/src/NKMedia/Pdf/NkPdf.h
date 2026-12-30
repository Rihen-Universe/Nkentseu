/**
 * @file NkPdf.h
 * @brief Lecture de documents PDF : structure, objets et accès aux pages, en lecture seule.
 * @ingroup MediaModule
 * @note Périmètre décidé par mesure sur un corpus de 95 PDF réels (30/07/2026, ROADMAP « Lecteur PDF ») : ce que le
 *       corpus contient, pas toute la spécification. FlateDecode 98,9 %, flux d'index et d'objets 35 %, TrueType
 *       59 %, Type0/CID 50 %, JPEG 24 %, CFF 3 %. Hors v1 à l'époque : Type 1 brut (2,1 %), chiffrement (2,1 %),
 *       LZW, CCITT, JBIG2, JPX (0 %). Aucune écriture ni modification. Les objets vivent en arène : un objet PDF est
 *       récursif, et un NkVector<NkPdfVal> dans NkPdfVal exigerait un type incomplet ; les enfants vivent dans des
 *       tableaux plats du document et les objets ne portent que des indices (aucune allocation par nœud, durée de vie
 *       du document).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKPDF_H__
#define __NKENTSEU_NKMEDIA_NKPDF_H__

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace media {
		namespace pdf {

			/**
			 * @enum NkPdfKind
			 * @brief La nature d'un objet PDF (§ 7.3 de la spécification).
			 * @ingroup MediaModule
			 */
			enum NkPdfKind : uint8 {
				NK_PdfKind_Null = 0, ///< Objet nul.
				NK_PdfKind_Bool, ///< Booléen.
				NK_PdfKind_Int, ///< Entier.
				NK_PdfKind_Real, ///< Réel.
				NK_PdfKind_String, ///< chaine litterale ou hexadecimale, deja decodee
				/// @brief Nom, sans la barre oblique, séquences résolues.
				NK_PdfKind_Name,   // /Nom, sans la barre oblique, sequences #xx resolues
				NK_PdfKind_Array, ///< Tableau.
				NK_PdfKind_Dict, ///< Dictionnaire.
				NK_PdfKind_Stream, ///< dictionnaire + donnees brutes
				NK_PdfKind_Ref	   ///< « 12 0 R » : reference indirecte, a resoudre
			};

			/**
			 * @struct NkPdfVal
			 * @brief Une valeur PDF, compacte et copiable : le contenu variable vit dans les tableaux du document,
			 *        désigné par indices (a, b), et n'a de sens qu'avec le NkPdfDoc qui l'a rendue.
			 * @ingroup MediaModule
			 */
			struct NkPdfVal {
					uint8 kind = NK_PdfKind_Null; ///< La nature de l'objet.
					double num = 0.0; ///< INT / REAL / BOOL

					/// @brief STRING, NAME  : a = position dans le pool, b = longueur
					/// ARRAY         : a = 1er index dans mKids, b = nombre d'elements
					/// DICT, STREAM  : a = 1re entree dans mEnts, b = nombre d'entrees
					/// REF           : a = numero d'objet, b = numero de generation
					int32 a = 0, b = 0;

					/// @brief STREAM : emplacement des octets BRUTS (encore filtres) dans le
					/// tampon source. Le decodage est explicite (`DecodeStream`) pour ne
					/// jamais decompresser un flux dont on n'a pas besoin.
					usize rawOff = 0, rawLen = 0;

					/**
					 * @fn IsNull
					 * @brief Dit si la valeur est l'objet nul (aussi le résultat d'une recherche qui échoue).
					 * @return Vrai pour NK_PdfKind_Null.
					 */
					bool IsNull() const {
						return kind == NK_PdfKind_Null;
					}

					/**
					 * @fn IsNum
					 * @brief Dit si la valeur est un nombre.
					 * @return Vrai pour NK_PdfKind_Int et NK_PdfKind_Real ; faux pour un booléen.
					 */
					bool IsNum() const {
						return kind == NK_PdfKind_Int || kind == NK_PdfKind_Real;
					}

					/**
					 * @fn IsDictLike
					 * @brief Dit si la valeur a des clés : un dictionnaire ou un flux.
					 * @return Vrai pour NK_PdfKind_Dict et NK_PdfKind_Stream.
					 */
					bool IsDictLike() const {
						return kind == NK_PdfKind_Dict || kind == NK_PdfKind_Stream;
					}
			};

			/// @brief Profondeur maximale d'imbrication et de chainage. Un PDF malforme peut
			/// contenir des cycles (/Parent, /Prev, references croisees) : toutes les
			/// descentes recursives sont bornees par cette valeur.
			static constexpr int32 kMaxDepth = 64;

			/**
			 * @enum NkPdfStatus
			 * @brief L'état de chargement d'un document : les échecs sont distingués pour être dits à l'utilisateur
			 *        plutôt que d'afficher une page blanche.
			 * @ingroup MediaModule
			 */
			enum NkPdfStatus : uint8 {
				NK_PdfStatus_OK = 0, ///< Succès.
				NK_PdfStatus_Err_Open,		///< fichier illisible
				NK_PdfStatus_Err_Signature, ///< pas un PDF (%PDF- absent)
				NK_PdfStatus_Err_Xref,		///< index introuvable ou incoherent
				/// @brief Fichier chiffré : hors du périmètre de cette version, signalé tel quel.
				NK_PdfStatus_Err_Encrypted, // /Encrypt : hors perimetre v1, dit franchement
				NK_PdfStatus_Err_Structure	///< catalogue ou arbre des pages inexploitable
			};

			/**
			 * @class NkPdfDoc
			 * @brief Un document PDF chargé : il possède le tampon du fichier et l'arène d'objets.
			 * @ingroup MediaModule
			 * @note Les objets se chargent à la demande, à la première lecture. Un document ne se copie pas.
			 */
			class NkPdfDoc {
				public:
					/**
					 * @brief Crée un document vide, dans l'état NK_PdfStatus_Err_Open.
					 */
					NkPdfDoc() = default;

					/**
					 * @brief Libère le document (Close).
					 */
					~NkPdfDoc() {
						Close();
					}

					/**
					 * @brief Copie interdite : le document possède son tampon et son arène.
					 */
					NkPdfDoc(const NkPdfDoc &) = delete;
					/**
					 * @brief Affectation interdite : le document possède son tampon et son arène.
					 * @return Rien : la fonction est supprimée.
					 */
					NkPdfDoc &operator=(const NkPdfDoc &) = delete;

					/**
					 * @fn Open
					 * @brief Charge un document ; ferme d'abord le précédent.
					 * @param path Chemin du fichier PDF.
					 * @return NK_PdfStatus_OK, ou la raison de l'échec : NK_PdfStatus_Err_Open (chemin nul ou vide,
					 * fichier de moins de 8 octets), NK_PdfStatus_Err_Signature (« %PDF- » absent des 1 024 premiers
					 * octets), NK_PdfStatus_Err_Xref (index illisible et aucun « N G obj » trouvé par balayage),
					 *         NK_PdfStatus_Err_Encrypted (/Encrypt dans le trailer), NK_PdfStatus_Err_Structure (pas
					 * d'arbre des pages exploitable). La valeur est aussi gardée pour StatusCode.
					 * @note Un index absent ou incohérent est remplacé par un balayage complet du fichier, comme le
					 *       font les lecteurs courants sur les fichiers abîmés.
					 */
					NkPdfStatus Open(const char *path);
					/**
					 * @fn Close
					 * @brief Libère tout et remet l'état à NK_PdfStatus_Err_Open.
					 */
					void Close();

					// Nom : surtout PAS `Status()`. X11 definit `#define Status int`, ce
					// qui transformait cette ligne en `NkPdfStatus int() const`. Retirer
					// la macro n'est pas une option : les en-tetes X11 s'en servent comme
					// type (details dans NkX11Clean.h). C'est a notre nom de ceder.
					/**
					 * @fn StatusCode
					 * @brief L'état du dernier chargement.
					 * @return NK_PdfStatus_OK après un Open réussi ; NK_PdfStatus_Err_Open avant tout Open et après
					 * Close.
					 * @note Le nom n'est surtout pas Status : X11 définit « #define Status int » (voir NkX11Clean.h).
					 */
					NkPdfStatus StatusCode() const {
						return mStatus;
					}

					/**
					 * @fn StatusText
					 * @brief Le message, en français, de l'état courant, prêt à afficher.
					 * @return Une chaîne constante ; vide pour NK_PdfStatus_OK.
					 */
					const char *StatusText() const;

					/**
					 * @fn PageCount
					 * @brief Le nombre de pages du document.
					 * @return Le nombre de pages ; 0 si rien n'est chargé.
					 */
					int32 PageCount() const {
						return static_cast<int32>(mPages.Size());
					}

					/**
					 * @fn Page
					 * @brief Le dictionnaire d'une page.
					 * @param i Indice de la page, à partir de 0.
					 * @return Le dictionnaire ; l'objet nul si i est hors bornes.
					 */
					NkPdfVal Page(int32 i) const;

					/**
					 * @fn PageMediaBox
					 * @brief La boîte d'affichage (/MediaBox) d'une page, en points PDF (1/72 pouce), héritée de
					 * l'arbre des pages si la page ne la porte pas ; les coins sont remis dans l'ordre.
					 * @param i Indice de la page, à partir de 0.
					 * @param x0 Reçoit l'abscisse minimale ; peut être nul.
					 * @param y0 Reçoit l'ordonnée minimale ; peut être nul.
					 * @param x1 Reçoit l'abscisse maximale ; peut être nul.
					 * @param y1 Reçoit l'ordonnée maximale ; peut être nul.
					 * @return Faux si la boîte est introuvable, a moins de 4 nombres, ou une largeur ou une hauteur
					 *         nulle : l'appelant se rabat alors sur un format par défaut. Vrai sinon.
					 */
					bool PageMediaBox(int32 i, double *x0, double *y0, double *x1, double *y1) const;

					/**
					 * @fn PageRotate
					 * @brief La rotation d'affichage d'une page (/Rotate), héritée elle aussi.
					 * @param i Indice de la page, à partir de 0.
					 * @return 0, 90, 180 ou 270 (une valeur négative ou hors multiple de 90 est ramenée) ; 0 si
					 * absente.
					 */
					int32 PageRotate(int32 i) const;

					// ── Navigation dans les objets ──

					/**
					 * @fn Resolve
					 * @brief Suit une référence indirecte jusqu'à l'objet réel ; un objet direct est rendu tel quel.
					 * @param v La valeur à résoudre.
					 * @return L'objet ; l'objet nul si la référence ne se charge pas ou après 32 sauts (cycle de
					 *         références d'un PDF malformé).
					 */
					NkPdfVal Resolve(const NkPdfVal &v) const;

					/**
					 * @fn DictGet
					 * @brief La valeur d'une clé de dictionnaire (ou de flux), déjà résolue.
					 * @param dict Le dictionnaire ou le flux.
					 * @param key Le nom de la clé, sans barre oblique (« Type »).
					 * @return La valeur ; l'objet nul si la clé est absente ou si dict n'a pas de clés.
					 */
					NkPdfVal DictGet(const NkPdfVal &dict, const char *key) const;

					/**
					 * @fn ArrayAt
					 * @brief L'élément i d'un tableau, déjà résolu.
					 * @param arr Le tableau.
					 * @param i L'indice, à partir de 0.
					 * @return L'élément ; l'objet nul si arr n'est pas un tableau ou si i est hors bornes.
					 */
					NkPdfVal ArrayAt(const NkPdfVal &arr, int32 i) const;

					// ── Parcours d'un dictionnaire dont on ne connait pas les cles ──
					//
					// `DictGet` suppose qu'on sait ce qu'on cherche. Or le /Font des
					// ressources d'une page nomme ses polices librement (/F1, /TT3,
					// /g_d0...) : sans iteration, il est impossible de les examiner
					// toutes : donc impossible de MESURER ce que les polices d'un
					// corpus declarent avant de decider quoi implementer.
					/**
					 * @fn DictSize
					 * @brief Le nombre d'entrées d'un dictionnaire ou d'un flux, pour le parcourir sans connaître ses
					 *        clés.
					 * @param dict Le dictionnaire ou le flux.
					 * @return Le nombre d'entrées ; 0 si dict n'a pas de clés.
					 */
					int32 DictSize(const NkPdfVal &dict) const {
						return dict.IsDictLike() ? dict.b : 0;
					}

					/**
					 * @fn DictValueAt
					 * @brief La valeur de la i-ème entrée d'un dictionnaire, déjà résolue.
					 * @param dict Le dictionnaire ou le flux.
					 * @param i L'indice d'entrée, de 0 à DictSize - 1.
					 * @return La valeur ; l'objet nul si dict n'a pas de clés ou si i est hors bornes.
					 */
					NkPdfVal DictValueAt(const NkPdfVal &dict, int32 i) const;

					/**
					 * @fn ArraySize
					 * @brief Le nombre d'éléments d'un tableau.
					 * @param arr Le tableau.
					 * @return Le nombre d'éléments ; 0 si arr n'est pas un tableau.
					 */
					int32 ArraySize(const NkPdfVal &arr) const {
						return arr.kind == NK_PdfKind_Array ? arr.b : 0;
					}

					/**
					 * @fn Text
					 * @brief Le texte d'un nom ou d'une chaîne, déjà décodé.
					 * @param v Un NK_PdfKind_Name ou un NK_PdfKind_String.
					 * @param len Si non nul, reçoit la longueur en octets (0 pour un autre type) ; le texte peut
					 * contenir des octets nuls, seule cette longueur fait foi.
					 * @return Un pointeur dans le stock du document, valable tant qu'il vit ; jamais nul ("" pour un
					 * autre type).
					 */
					const char *Text(const NkPdfVal &v, int32 *len = nullptr) const;
					/**
					 * @fn NameIs
					 * @brief Dit si une valeur est le nom PDF donné.
					 * @param v La valeur.
					 * @param name Le nom attendu, sans barre oblique, terminé par un zéro.
					 * @return Vrai si v est un NK_PdfKind_Name de même texte, à l'octet près ; faux sinon.
					 */
					bool NameIs(const NkPdfVal &v, const char *name) const;

					/**
					 * @fn Num
					 * @brief La valeur numérique d'un objet.
					 * @param v La valeur.
					 * @param def La valeur rendue si v n'est pas un nombre.
					 * @return Le nombre de v, entier ou réel ; def sinon.
					 */
					double Num(const NkPdfVal &v, double def = 0.0) const {
						return v.IsNum() ? v.num : def;
					}

					/**
					 * @fn DecodeStream
					 * @brief Décode les octets d'un flux en appliquant sa chaîne /Filter (ou /F) et ses /DecodeParms
					 * (ou /DP), dans l'ordre.
					 * @param stream Le flux.
					 * @param out Vidé, puis reçoit les octets décodés en cas de succès.
					 * @return Faux si stream n'est pas un flux, déborde du fichier, ou si un filtre n'est pas pris en
					 *         charge ou échoue ; l'appelant le signale alors, sans faire semblant. Vrai sinon.
					 * @note Pris en charge : FlateDecode, ASCII85Decode, ASCIIHexDecode, RunLengthDecode, LZWDecode,
					 *       Crypt (identité), avec les prédicteurs. Les filtres d'image (DCT, JPX, CCITTFax, JBIG2)
					 * rendent les octets tels quels, pour le décodeur d'image.
					 */
					bool DecodeStream(const NkPdfVal &stream, NkVector<uint8> &out) const;

					/**
					 * @fn UnsupportedFilter
					 * @brief Le nom du premier filtre non pris en charge rencontré, pour le diagnostic.
					 * @return Le nom ; vide si aucun.
					 */
					const NkString &UnsupportedFilter() const {
						return mUnsupported;
					}

					// ── Racines du document ──
					//
					// Le TRAILER porte /Info (metadonnees) et /Encrypt ; le CATALOGUE
					// porte /Outlines, /Names, /Dests, /AcroForm, /StructTreeRoot,
					// /Metadata et /Lang. Sans ces deux points d'entree, AUCUNE couche
					// exterieure ne peut atteindre autre chose que les pages : elles
					// sont donc le minimum indispensable a toute extension en lecture
					// (NkPdfInfo et suivants), et n'exposent rien de plus que ce que le
					// modele d'objets rend deja public.
					//
					// Objet nul si le document n'est pas charge.
					/**
					 * @fn Trailer
					 * @brief Le dictionnaire trailer, qui porte /Info (métadonnées) et /Encrypt.
					 * @return Le trailer ; l'objet nul si le document n'est pas chargé ou n'en a pas.
					 */
					NkPdfVal Trailer() const {
						return (mTrailer >= 0 && (usize)mTrailer < mVals.Size()) ? mVals[(usize)mTrailer] : NkPdfVal();
					}

					/**
					 * @fn Catalog
					 * @brief Le catalogue du document, qui porte /Outlines, /Names, /Dests, /AcroForm, /StructTreeRoot,
					 *        /Metadata et /Lang.
					 * @return Le catalogue ; l'objet nul si le document n'est pas chargé.
					 */
					NkPdfVal Catalog() const {
						return (mRoot >= 0 && (usize)mRoot < mVals.Size()) ? mVals[(usize)mRoot] : NkPdfVal();
					}

				private:
					// ── Analyse lexicale/syntaxique ──
					struct Lexer;
					int32 ParseValueAt(usize &p, int32 depth); // renvoie un index dans mVals
					void SkipWs(usize &p) const;

					// ── Index (xref) ──
					bool LoadXref();
					bool LoadXrefAt(usize pos, int32 depth);
					bool LoadXrefTable(usize &p, int32 depth);	// « xref » classique
					bool LoadXrefStream(usize &p, int32 depth); // flux /Type /XRef (PDF 1.5+)
					bool LoadObjStm(int32 objNum);				// flux d'objets compresses

					// Charge (paresseusement) l'objet `num` et renvoie son index dans mVals.
					int32 LoadObject(int32 num) const;

					// Aligne mCache/mLoading sur la taille de mXref. INDISPENSABLE :
					// l'analyse d'un flux d'index resout deja des references (un /Length
					// indirect) AVANT la fin de la construction de l'index : sans cet
					// alignement, LoadObject indexait des tableaux encore vides.
					void EnsureTables() const;

					// Variantes « par index » : renvoient un index dans mVals au lieu
					// d'une copie de valeur. Necessaires pour parcourir l'arbre des pages,
					// ou l'on doit MEMORISER quel objet est une page (une copie de valeur
					// ne permet pas de retrouver son index sans une recherche fragile).
					int32 ResolveIdx(int32 rawIdx) const;
					int32 DictGetIdx(const NkPdfVal &dict, const char *key) const;
					int32 ArrayRawAt(const NkPdfVal &arr, int32 i) const;

					// ── Arbre des pages ──
					bool BuildPageList();
					void WalkPages(int32 nodeIdx, int32 depth);

					// Attribut herite : remonte la chaine /Parent depuis la page.
					NkPdfVal Inherited(int32 pageIdx, const char *key) const;

					// ── Filtres ──
					bool ApplyFilter(const char *name, int32 nameLen, const NkPdfVal &parms, const NkVector<uint8> &in,
									 NkVector<uint8> &out) const;
					static bool Inflate(const uint8 *in, usize inSz, NkVector<uint8> &out);
					static bool Ascii85(const uint8 *in, usize inSz, NkVector<uint8> &out);
					static bool AsciiHex(const uint8 *in, usize inSz, NkVector<uint8> &out);
					static bool RunLength(const uint8 *in, usize inSz, NkVector<uint8> &out);
					// LZW variante TIFF (codes 9->12 bits, gros-boutiste). Ajoute par
					// MESURE : 5 documents du corpus l'emploient sur leurs flux de
					// CONTENU DE PAGE, et sont illisibles sans lui.
					static bool LzwDecode(const uint8 *in, usize inSz, NkVector<uint8> &out, int32 earlyChange);
					// Predicteurs PNG/TIFF de /DecodeParms : INDISPENSABLE : les flux
					// d'index les utilisent presque toujours, sans quoi la table est du
					// bruit et le document parait corrompu.
					bool Unpredict(const NkPdfVal &parms, NkVector<uint8> &data) const;

					int32 PoolPush(const char *s, int32 n);

					// ── Donnees ──
					NkVector<uint8> mBuf;  // contenu integral du fichier
					NkString mPool;		   // noms et chaines, concatenes
					NkString mUnsupported; // 1er filtre non supporte rencontre
					NkPdfStatus mStatus = NK_PdfStatus_Err_Open;

					// Arene. `mutable` : le chargement d'un objet est PARESSEUX, donc
					// declenche par des accesseurs const (Resolve/DictGet). L'etat
					// logique du document ne change pas, seul le cache se remplit.
					mutable NkVector<NkPdfVal> mVals;
					mutable NkVector<int32> mKids; // elements des tableaux

					struct Ent {
							int32 keyOff = 0, keyLen = 0, val = 0;
					};

					mutable NkVector<Ent> mEnts; // entrees des dictionnaires

					// Table des objets : offset dans le fichier, ou (flux d'objets, rang).
					struct XEntry {
							usize off = 0;	  // type 1 : position de « N G obj »
							int32 stmNum = 0; // type 2 : numero du flux d'objets porteur
							int32 stmIdx = 0; // type 2 : rang dans ce flux
							uint8 type = 0;	  // 0 libre, 1 direct, 2 dans un flux d'objets
					};

					mutable NkVector<XEntry> mXref;
					mutable NkVector<int32> mCache;	  // numero d'objet -> index mVals (-1 = pas encore lu)
					mutable NkVector<uint8> mLoading; // garde anti-recursion par objet

					NkVector<usize> mXrefSeen;			 // offsets xref deja charges (anti-cycle /Prev)
					int32 mTrailer = -1;				 // index du dictionnaire trailer
					int32 mRoot = -1;					 // index du catalogue
					NkVector<int32> mPages;				 // index des dictionnaires de page, dans l'ordre
					NkVector<int32> mPageParent;		 // parent de chaque page (attributs herites)
					mutable NkVector<int32> mObjStmDone; // flux d'objets deja depaquetes
			};

		} // namespace pdf
	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKPDF_H__
