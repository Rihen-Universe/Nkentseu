/**
 * @file NkXMLParser.h
 * @brief Parser XML complet : tokenizer, DOM tree, namespaces, entités.
 * @design Ce module produit un arbre DOM minimal conforme aux besoins du SVG :
 *
 *         Fonctionnalités XML supportées :
 *           - Éléments, attributs, texte, CDATA, commentaires, PI
 *           - Namespaces (xmlns, xmlns:prefix)
 *           - Entités prédéfinies : &amp; &lt; &gt; &apos; &quot;
 *           - Entités numériques : &#NNN; &#xHH;
 *           - Balises auto-fermantes (<br/>)
 *           - DOCTYPE minimal (ignoré, pas de validation)
 *           - Encodage : UTF-8 uniquement (suffisant pour SVG)
 *
 *         Structure DOM :
 *           NkXMLDocument : racine
 *           NkXMLNode : nœud générique (élément, texte, commentaire, CDATA, PI)
 *           NkXMLAttr : attribut d'un élément
 *           NkXMLNodeList : liste de nœuds (vecteur simple)
 *
 *         API de recherche :
 *           getElementById(id) : recherche récursive par attribut id
 *           getElementsByTagName(tag) : tous les descendants avec ce tag
 *           getElementsByLocalName(name) : sans préfixe de namespace
 *           querySelector(selector) : sélecteur CSS minimal (#id, .class, tag)
 *
 *         Gestion mémoire :
 *           Tous les nœuds sont alloués dans une NkMemArena fournie à l'init.
 *           Les chaînes sont internées (dupliquées dans l'arena).
 *           Pas de malloc/free individuel : tout libéré d'un coup avec l'arena.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKIMAGE_NKXMLPARSER_H__
#define __NKENTSEU_NKIMAGE_NKXMLPARSER_H__

#include "NKImage/Core/NkImageExport.h"
#include <cstdio>
#include "NKMemory/NkAllocator.h"
#include "NKMemory/NkFunction.h"
#include "NKContainers/String/NkStringView.h"

namespace nkentseu {

	// ─────────────────────────────────────────────────────────────────────────────
	//  NkXMLArena : allocateur linéaire interne (pas de dépendance NKFont)
	// ─────────────────────────────────────────────────────────────────────────────

	/**
	 * @struct NkXMLArena
	 * @brief Allocateur linéaire de l'analyseur XML : tous les nœuds et chaînes d'un document y vivent et se libèrent
	 * d'un coup.
	 *
	 * Pas de destructeur : appeler Destroy() pour rendre la mémoire possédée. Aucune synchronisation : une arène par
	 * fil.
	 */
	struct NKENTSEU_IMAGE_API NkXMLArena {
			uint8 *base = nullptr; ///< Début du bloc de mémoire
			usize size = 0; ///< Taille du bloc, en octets
			usize offset = 0; ///< Octets déjà distribués
			bool owning = false; ///< true si l'arène a alloué le bloc et doit le rendre

			/**
			 * @fn Init
			 * @brief Alloue un bloc de `bytes` octets par NkAlloc, que l'arène possède.
			 * @param bytes Capacité de l'arène en octets.
			 * @return false si l'allocation a échoué.
			 * @note Un Init() sur une arène déjà possédante ne libère pas l'ancien bloc : appeler Destroy() avant.
			 */
			bool Init(usize bytes) noexcept {
				base = static_cast<uint8 *>(nkentseu::memory::NkAlloc(bytes));
				if (!base)
					return false;
				size = bytes;
				offset = 0;
				owning = true;
				return true;
			}

			/**
			 * @fn InitView
			 * @brief Fait travailler l'arène dans un tampon fourni par l'appelant, sans le posséder.
			 * @param buf Tampon à utiliser ; il doit vivre plus longtemps que l'arène et que le document.
			 * @param bytes Taille du tampon en octets.
			 */
			void InitView(uint8 *buf, usize bytes) noexcept {
				base = buf;
				size = bytes;
				offset = 0;
				owning = false;
			}

			/**
			 * @fn Destroy
			 * @brief Libère le bloc si l'arène le possède (rien pour une vue) ; tous les nœuds deviennent invalides.
			 */
			void Destroy() noexcept {
				if (owning && base) {
					nkentseu::memory::NkFree(base);
					base = nullptr;
				}
				owning = false;
			}

			/**
			 * @fn Reset
			 * @brief Vide l'arène sans libérer son bloc : la mémoire se réutilise, les anciens nœuds deviennent
			 * invalides.
			 */
			void Reset() noexcept {
				offset = 0;
			}

			/**
			 * @fn Alloc
			 * @brief Réserve `count` objets T mis à zéro (alignés sur 8 octets), sans appeler de constructeur.
			 * @param count Nombre d'objets.
			 * @return Pointeur vers la zone, ou nullptr si l'arène est pleine. La zone appartient à l'arène.
			 */
			template <typename T> T *Alloc(int32 count = 1) noexcept {
				const usize bytes = (sizeof(T) * count + 7) & ~7u;
				if (offset + bytes > size)
					return nullptr;
				T *p = reinterpret_cast<T *>(base + offset);
				nkentseu::memory::NkSet(p, 0, bytes);
				offset += bytes;
				return p;
			}

			/**
			 * @fn Dup
			 * @brief Copie une chaîne dans l'arène et la termine par un zéro.
			 * @param str Chaîne source ; nullptr donne nullptr.
			 * @param len Nombre d'octets à copier ; -1 = jusqu'au zéro final de `str`.
			 * @return La copie, qui appartient à l'arène ; nullptr si l'arène est pleine.
			 */
			const char *Dup(const char *str, int32 len = -1) noexcept {
				if (!str)
					return nullptr;
				const int32 n = (len < 0) ? (int32)NkStringView(str).Length() : len;
				char *dst = Alloc<char>(n + 1);
				if (!dst)
					return nullptr;
				nkentseu::memory::NkCopy(dst, str, n);
				dst[n] = 0;
				return dst;
			}
	};

	// ─────────────────────────────────────────────────────────────────────────────
	//  Types de nœuds
	// ─────────────────────────────────────────────────────────────────────────────

	/**
	 * @enum NkXMLNodeType
	 * @brief Type d'un nœud XML ; les valeurs numériques sont celles du DOM du W3C.
	 */
	enum class NkXMLNodeType : uint8 {
		NK_XMLNodeType_Element = 1, ///< Élément (<nom ...>)
		NK_XMLNodeType_Text = 3, ///< Texte entre deux balises
		NK_XMLNodeType_CDATA = 4, ///< Section CDATA
		NK_XMLNodeType_Comment = 8, ///< Commentaire
		NK_XMLNodeType_PI = 7, ///< Processing Instruction
		NK_XMLNodeType_Document = 9, ///< Racine du document
	};

	// ─────────────────────────────────────────────────────────────────────────────
	//  NkXMLAttr : attribut d'un élément
	// ─────────────────────────────────────────────────────────────────────────────

	/**
	 * @struct NkXMLAttr
	 * @brief Attribut d'un élément XML, maillon d'une liste chaînée ; toutes ses chaînes vivent dans l'arène du
	 * document.
	 */
	struct NKENTSEU_IMAGE_API NkXMLAttr {
			const char *name = nullptr;		 ///< nom complet (avec préfixe si namespace)
			const char *value = nullptr;	 ///< valeur déjà décodée (entités résolues)
			const char *prefix = nullptr;	 ///< préfixe de namespace (peut être nullptr)
			const char *localName = nullptr; ///< nom local sans préfixe
			const char *ns = nullptr;		 ///< URI du namespace (peut être nullptr)
			NkXMLAttr *next = nullptr;		 ///< liste chaînée
	};

	// ─────────────────────────────────────────────────────────────────────────────
	//  NkXMLNode : nœud DOM
	// ─────────────────────────────────────────────────────────────────────────────

	/**
	 * @struct NkXMLNode
	 * @brief Nœud de l'arbre DOM (élément, texte, CDATA, commentaire, PI ou document), avec ses liens de parenté.
	 *
	 * Alloué dans l'arène du document : il ne se libère pas seul et devient invalide quand l'arène est détruite ou
	 * remise à zéro. Les méthodes de lecture ne modifient rien : plusieurs fils peuvent lire le même arbre.
	 */
	struct NKENTSEU_IMAGE_API NkXMLNode {
			NkXMLNodeType type = NkXMLNodeType::NK_XMLNodeType_Element; ///< Nature du nœud
			const char *tagName = nullptr; ///< nom de l'élément (ou nullptr pour texte)
			const char *prefix = nullptr;  ///< préfixe namespace
			const char *localName = nullptr; ///< Nom local, sans préfixe
			const char *ns = nullptr;	///< URI namespace résolu
			const char *text = nullptr; ///< contenu texte (type Text/CDATA/Comment/PI)
			NkXMLAttr *attrs = nullptr; ///< liste des attributs
			int32 numAttrs = 0; ///< Nombre d'attributs
			NkXMLNode *parent = nullptr; ///< Nœud parent (nullptr pour la racine)
			NkXMLNode *firstChild = nullptr; ///< Premier enfant
			NkXMLNode *lastChild = nullptr; ///< Dernier enfant
			NkXMLNode *nextSibling = nullptr; ///< Frère suivant
			NkXMLNode *prevSibling = nullptr; ///< Frère précédent
			int32 childCount = 0; ///< Nombre d'enfants
			int32 lineNumber = 0; ///< pour le débogage

			// ── Navigation ────────────────────────────────────────────────────────────

			/**
			 * @fn GetAttr
			 * @brief Cherche un attribut par son nom complet (préfixe compris, par exemple "xlink:href").
			 * @param name Nom complet, comparé exactement (sensible à la casse).
			 * @return La valeur décodée (entités résolues), ou nullptr si l'attribut est absent.
			 */
			NKIMG_NODISCARD const char *GetAttr(const char *name) const noexcept {
				for (NkXMLAttr *a = attrs; a; a = a->next)
					if (a->name && NkStringView(a->name) == NkStringView(name))
						return a->value;
				return nullptr;
			}

			/**
			 * @fn GetAttrLocal
			 * @brief Cherche un attribut par son nom local, sans préfixe d'espace de noms ("href" trouve "xlink:href").
			 * @param localName_ Nom local, comparé exactement.
			 * @return La valeur du premier attribut qui correspond, ou nullptr.
			 */
			NKIMG_NODISCARD const char *GetAttrLocal(const char *localName_) const noexcept {
				for (NkXMLAttr *a = attrs; a; a = a->next)
					if (a->localName && NkStringView(a->localName) == NkStringView(localName_))
						return a->value;
				return nullptr;
			}

			/**
			 * @fn GetAttrF
			 * @brief Lit un attribut comme un nombre réel (par strtof ; l'unité éventuelle, comme "px", est ignorée).
			 * @param name Nom complet de l'attribut.
			 * @param def Valeur rendue si l'attribut est absent ou ne commence pas par un nombre.
			 * @return Le nombre lu, ou `def`.
			 */
			NKIMG_NODISCARD float GetAttrF(const char *name, float def = 0.f) const noexcept {
				const char *v = GetAttr(name);
				if (!v)
					return def;
				char *end;
				float r = ::strtof(v, &end);
				return (end > v) ? r : def;
			}

			/**
			 * @fn HasAttr
			 * @brief Dit si l'élément porte un attribut de ce nom complet.
			 * @param name Nom complet de l'attribut.
			 * @return true si l'attribut est présent.
			 */
			NKIMG_NODISCARD bool HasAttr(const char *name) const noexcept {
				return GetAttr(name) != nullptr;
			}

			/**
			 * @fn Is
			 * @brief Dit si le nom local de l'élément (sans préfixe) est `localTag`.
			 * @param localTag Nom de balise local, par exemple "rect".
			 * @return true s'il correspond exactement ; false pour un nœud sans nom (texte, commentaire).
			 */
			NKIMG_NODISCARD bool Is(const char *localTag) const noexcept {
				if (!localName)
					return false;
				return NkStringView(localName) == NkStringView(localTag);
			}

			/**
			 * @fn FirstChildNamed
			 * @brief Donne le premier enfant ÉLÉMENT dont le nom local est `tag`.
			 * @param tag Nom de balise local.
			 * @return L'enfant trouvé, ou nullptr.
			 */
			NKIMG_NODISCARD NkXMLNode *FirstChildNamed(const char *tag) const noexcept {
				for (NkXMLNode *c = firstChild; c; c = c->nextSibling)
					if (c->type == NkXMLNodeType::NK_XMLNodeType_Element && c->Is(tag))
						return c;
				return nullptr;
			}

			/**
			 * @fn NextSiblingNamed
			 * @brief Donne le frère ÉLÉMENT suivant dont le nom local est `tag`.
			 * @param tag Nom de balise local.
			 * @return Le frère trouvé, ou nullptr.
			 */
			NKIMG_NODISCARD NkXMLNode *NextSiblingNamed(const char *tag) const noexcept {
				for (NkXMLNode *s = nextSibling; s; s = s->nextSibling)
					if (s->type == NkXMLNodeType::NK_XMLNodeType_Element && s->Is(tag))
						return s;
				return nullptr;
			}

			/**
			 * @fn GetTextContent
			 * @brief Concatène le texte des enfants DIRECTS de type texte ou CDATA (pas des petits-enfants).
			 * @param buf Tampon de sortie, toujours terminé par un zéro.
			 * @param bufLen Taille de `buf` en octets (au moins 1) ; le texte trop long est tronqué.
			 */
			void GetTextContent(char *buf, int32 bufLen) const noexcept {
				int32 pos = 0;
				for (NkXMLNode *c = firstChild; c && pos < bufLen - 1; c = c->nextSibling) {
					if (c->type == NkXMLNodeType::NK_XMLNodeType_Text ||
						c->type == NkXMLNodeType::NK_XMLNodeType_CDATA) {
						const int32 len = c->text ? (int32)NkStringView(c->text).Length() : 0;
						const int32 rem = bufLen - 1 - pos;
						const int32 n = len < rem ? len : rem;
						if (n > 0) {
							nkentseu::memory::NkCopy(buf + pos, c->text, n);
							pos += n;
						}
					}
				}
				buf[pos] = 0;
			}
	};

	// ─────────────────────────────────────────────────────────────────────────────
	//  NkXMLNamespaceCtx : contexte de résolution des namespaces
	//  (pile de bindings prefix → URI)
	// ─────────────────────────────────────────────────────────────────────────────

	/**
	 * @struct NkXMLNSBinding
	 * @brief Liaison d'un préfixe d'espace de noms à son URI, maillon d'une pile de portées.
	 */
	struct NkXMLNSBinding {
			const char *prefix; ///< nullptr = namespace par défaut
			const char *uri; ///< URI de l'espace de noms lié au préfixe
			NkXMLNSBinding *prev; ///< lien vers le binding précédent du même scope
	};

	/**
	 * @struct NkXMLNamespaceCtx
	 * @brief Pile des liaisons d'espaces de noms en cours pendant l'analyse ; la plus récente masque les précédentes.
	 */
	struct NkXMLNamespaceCtx {
			NkXMLNSBinding *head = nullptr; ///< Liaison la plus récente (tête de la pile des liaisons)

			/**
			 * @fn Push
			 * @brief Empile une liaison préfixe → URI, allouée dans l'arène (rien n'est empilé si l'arène est pleine).
			 * @param prefix Préfixe lié, ou nullptr pour l'espace de noms par défaut.
			 * @param uri URI de l'espace de noms ; la chaîne doit vivre aussi longtemps que l'arène.
			 * @param arena Arène où allouer le maillon.
			 */
			void Push(const char *prefix, const char *uri, NkXMLArena &arena) noexcept {
				NkXMLNSBinding *b = arena.Alloc<NkXMLNSBinding>();
				if (!b)
					return;
				b->prefix = prefix;
				b->uri = uri;
				b->prev = head;
				head = b;
			}

			/**
			 * @fn Resolve
			 * @brief Trouve l'URI liée à un préfixe, en partant de la liaison la plus récente.
			 * @param prefix Préfixe cherché, ou nullptr pour l'espace de noms par défaut.
			 * @return L'URI, ou nullptr si le préfixe n'est lié nulle part.
			 */
			const char *Resolve(const char *prefix) const noexcept {
				for (NkXMLNSBinding *b = head; b; b = b->prev) {
					const bool match = (!prefix && !b->prefix) ||
									   (prefix && b->prefix && NkStringView(prefix) == NkStringView(b->prefix));
					if (match)
						return b->uri;
				}
				return nullptr;
			}
	};

	// ─────────────────────────────────────────────────────────────────────────────
	//  NkXMLDocument : racine du DOM
	// ─────────────────────────────────────────────────────────────────────────────

	/**
	 * @struct NkXMLDocument
	 * @brief Document XML analysé : son arène, sa racine, son premier élément, et l'erreur éventuelle.
	 *
	 * Cycle : Init() → NkXMLParser::Parse() → lecture → Destroy(). Pas de destructeur : sans Destroy(), l'arène fuit.
	 * Les lectures ne modifient rien : plusieurs fils peuvent lire un document déjà analysé.
	 */
	struct NKENTSEU_IMAGE_API NkXMLDocument {
			NkXMLArena arena; ///< Arène qui possède tous les nœuds, attributs et chaînes du document
			NkXMLNode *root = nullptr;		 ///< racine document (type Document)
			NkXMLNode *docElement = nullptr; ///< premier élément racine (ex: <svg>)
			bool isValid = false; ///< true si l'analyse a réussi
			char errorMsg[128] = {}; ///< Message d'erreur quand isValid vaut false
			int32 errorLine = 0; ///< Ligne de l'erreur dans la source

			/**
			 * @fn Init
			 * @brief Prépare l'arène du document ; à appeler avant NkXMLParser::Parse().
			 * @param arenaBytes Capacité de l'arène en octets (4 Mo par défaut) : tous les nœuds et chaînes y tiennent.
			 */
			void Init(usize arenaBytes = 4 * 1024 * 1024) noexcept {
				arena.Init(arenaBytes);
			}

			/**
			 * @fn Destroy
			 * @brief Libère l'arène et oublie l'arbre : tous les nœuds rendus auparavant deviennent invalides.
			 */
			void Destroy() noexcept {
				arena.Destroy();
				root = nullptr;
				docElement = nullptr;
				isValid = false;
			}

			// ── Recherche ─────────────────────────────────────────────────────────────

			/**
			 * @fn GetElementById
			 * @brief Trouve un élément par attribut id="...", en profondeur d'abord depuis le premier élément.
			 * @param id Valeur de l'attribut id, comparée exactement.
			 * @return Le premier élément trouvé, ou nullptr.
			 */
			NKIMG_NODISCARD NkXMLNode *GetElementById(const char *id) const noexcept {
				return docElement ? FindById(docElement, id) : nullptr;
			}

			/**
			 * @fn GetElementsByTagName
			 * @brief Tous les descendants avec ce tag (résultat dans outNodes, max maxOut)
			 * @param tag Nom de balise local, ou "*" pour tous les éléments.
			 * @param outNodes Tableau fourni par l'appelant, d'au moins `maxOut` cases.
			 * @param maxOut Nombre maximal de nœuds rangés.
			 * @return Le nombre de nœuds rangés dans outNodes (au plus maxOut), dans l'ordre du document.
			 */
			int32 GetElementsByTagName(const char *tag, NkXMLNode **outNodes, int32 maxOut) const noexcept {
				int32 count = 0;
				if (docElement)
					FindByTag(docElement, tag, outNodes, count, maxOut);
				return count;
			}

			/**
			 * @fn QuerySelector
			 * @brief Sélecteur CSS minimal : "#id", ".class", "tag", "tag.class", "tag#id".
			 * @param selector Le sélecteur (pas de combinateurs ni de pseudo-classes).
			 * @return Le premier élément qui correspond, ou nullptr.
			 */
			NKIMG_NODISCARD NkXMLNode *QuerySelector(const char *selector) const noexcept;

			// ── Itérateur ─────────────────────────────────────────────────────────────

			/**
			 * @typedef VisitFn
			 * @brief Fonction de visite de ForEach() : rend false pour arrêter le parcours.
			 */
			using VisitFn = bool (*)(NkXMLNode *node, void *userdata);

			/**
			 * @fn ForEach
			 * @brief Visite tous les nœuds en profondeur d'abord (DFS), à partir du premier élément.
			 * @param fn Fonction appelée pour chaque nœud ; le parcours s'arrête dès qu'elle rend false.
			 * @param ud Donnée de l'appelant, transmise telle quelle à `fn`.
			 */
			void ForEach(VisitFn fn, void *ud) const noexcept {
				if (docElement)
					WalkDFS(docElement, fn, ud);
			}

		private:
			static NkXMLNode *FindById(NkXMLNode *node, const char *id) noexcept {
				if (node->type == NkXMLNodeType::NK_XMLNodeType_Element) {
					const char *v = node->GetAttr("id");
					if (v && NkStringView(v) == NkStringView(id))
						return node;
				}
				for (NkXMLNode *c = node->firstChild; c; c = c->nextSibling) {
					NkXMLNode *found = FindById(c, id);
					if (found)
						return found;
				}
				return nullptr;
			}

			static void FindByTag(NkXMLNode *node, const char *tag, NkXMLNode **out, int32 &cnt, int32 max) noexcept {
				if (node->type == NkXMLNodeType::NK_XMLNodeType_Element && node->localName &&
					(NkStringView(tag) == "*" || NkStringView(tag) == NkStringView(node->localName))) {
					if (cnt < max)
						out[cnt++] = node;
				}
				for (NkXMLNode *c = node->firstChild; c; c = c->nextSibling)
					FindByTag(c, tag, out, cnt, max);
			}

			static bool WalkDFS(NkXMLNode *node, VisitFn fn, void *ud) noexcept {
				if (!fn(node, ud))
					return false;
				for (NkXMLNode *c = node->firstChild; c; c = c->nextSibling)
					if (!WalkDFS(c, fn, ud))
						return false;
				return true;
			}
	};

	// ─────────────────────────────────────────────────────────────────────────────
	//  NkXMLParser : parse du XML vers NkXMLDocument
	// ─────────────────────────────────────────────────────────────────────────────

	/**
	 * @class NkXMLParser
	 * @brief Analyseur XML vers un arbre DOM minimal, suffisant pour le SVG (UTF-8, espaces de noms, entités).
	 *
	 * Fonctions statiques sans état partagé : plusieurs fils peuvent analyser en même temps, chacun dans son document.
	 */
	class NKENTSEU_IMAGE_API NkXMLParser {
		public:
			/**
			 * @fn Parse
			 * @brief Parse un buffer XML UTF-8 et produit un NkXMLDocument.
			 * @param xml     Données XML (pas forcément null-terminées), lues pendant l'appel seulement : les chaînes
			 *                sont copiées dans l'arène.
			 * @param size    Taille en octets.
			 * @param doc     Document de sortie (doit être initialisé avec Init()).
			 * @return true si l'analyse a réussi et qu'un élément racine existe ; sinon false, avec doc.errorMsg et
			 *         doc.errorLine remplis quand une erreur de syntaxe est en cause.
			 */
			static bool Parse(const uint8 *xml, usize size, NkXMLDocument &doc) noexcept;

			/**
			 * @fn Parse
			 * @brief Version avec C-string null-terminée.
			 * @param xml Texte XML terminé par un zéro ; nullptr rend false.
			 * @param doc Document de sortie, initialisé par Init().
			 * @return Comme Parse(const uint8 *, usize, NkXMLDocument &).
			 */
			static bool Parse(const char *xml, NkXMLDocument &doc) noexcept {
				return xml ? Parse(reinterpret_cast<const uint8 *>(xml), NkStringView(xml).Length(), doc) : false;
			}

			/**
			 * @fn ParseFile
			 * @brief Lit un fichier en entier puis l'analyse.
			 * @param path Chemin du fichier XML.
			 * @param doc Document de sortie, initialisé par Init().
			 * @return false si le fichier est illisible ou vide, sinon le résultat de Parse().
			 */
			static bool ParseFile(const char *path, NkXMLDocument &doc) noexcept;

		private:
			// ── Tokenizer ─────────────────────────────────────────────────────────────

			struct Ctx {
					const uint8 *data;
					usize size;
					usize pos;
					int32 line;
					NkXMLDocument *doc;
					NkXMLArena *arena;
					NkXMLNode *current; // nœud courant
					NkXMLNamespaceCtx nsCtx;
					bool error;
					char errorMsg[128];
			};

			static bool ParseDocument(Ctx &c) noexcept;
			static bool ParseElement(Ctx &c) noexcept; // parse <tag ... > content </tag>
			static bool ParseAttributes(Ctx &c, NkXMLNode *node) noexcept;
			static bool ParseContent(Ctx &c, NkXMLNode *parent) noexcept;
			static bool ParseText(Ctx &c, NkXMLNode *parent) noexcept;
			static bool ParseComment(Ctx &c) noexcept;
			static bool ParseCDATA(Ctx &c, NkXMLNode *parent) noexcept;
			static bool ParsePI(Ctx &c) noexcept;
			static bool ParseDoctype(Ctx &c) noexcept;

			// ── Helpers ───────────────────────────────────────────────────────────────

			static NKIMG_INLINE uint8 Peek(Ctx &c, int32 offset = 0) noexcept {
				return (c.pos + offset < c.size) ? c.data[c.pos + offset] : 0;
			}

			static NKIMG_INLINE uint8 Consume(Ctx &c) noexcept {
				const uint8 b = (c.pos < c.size) ? c.data[c.pos++] : 0;
				if (b == '\n')
					++c.line;
				return b;
			}

			static void SkipWS(Ctx &c) noexcept;
			static bool Match(Ctx &c, const char *str) noexcept; // consomme si match
			static bool Expect(Ctx &c, char ch) noexcept;
			static const char *ReadName(Ctx &c) noexcept;	   // retour dans arena
			static const char *ReadAttrValue(Ctx &c) noexcept; // avec résolution entités
			static const char *ReadText(Ctx &c, bool inCDATA) noexcept;
			static const char *DecodeEntities(const char *raw, int32 len, NkXMLArena &arena) noexcept;

			// ── Résolution des namespaces ─────────────────────────────────────────────
			static void ResolveNamespaces(Ctx &c, NkXMLNode *node) noexcept;

			// ── Construction DOM ──────────────────────────────────────────────────────
			static NkXMLNode *AllocNode(Ctx &c, NkXMLNodeType type) noexcept;
			static NkXMLAttr *AllocAttr(Ctx &c) noexcept;
			static void AppendChild(NkXMLNode *parent, NkXMLNode *child) noexcept;
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKIMAGE_NKXMLPARSER_H__
