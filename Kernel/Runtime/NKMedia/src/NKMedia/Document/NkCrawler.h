// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : Propriétaire - usage régi par le fichier LICENSE à la
// racine du dépôt
// =============================================================================

/**
 * @file NkCrawler.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Les briques d'un parcours de site public : adresses, liens, robots.txt, règles de collecte.
 * @ingroup MediaModule
 * @note La collecte part d'une adresse, télécharge la page, en extrait l'article (NkWebPage.h), relève les liens qui
 *       restent sur le même site et recommence, jusqu'à une limite. Ce fichier ne télécharge rien : la boucle vit
 *       chez l'appelant. Quatre règles sont des conditions de succès, pas des scrupules (qui les ignore est bloqué en
 *       quelques minutes) : rester sur le domaine demandé ; respecter robots.txt ; espacer les requêtes (un site
 *       personnel tourne souvent sur une machine modeste) ; plafonner (calendriers et filtres font des pages sans
 *       fin). La requête se déclare : un visiteur identifié peut être contacté ou autorisé, un anonyme insistant est
 *       bloqué. Rien n'est contourné (authentification, blocage, page construite par script, qui revient vide et le
 *       dit).
 */

#ifndef NK_MEDIA_CRAWLER_H
#define NK_MEDIA_CRAWLER_H

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"
#include "NKMedia/Document/NkWebPage.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct CrawlRules
		 * @brief Les limites d'une collecte : plafond de pages, pause entre deux requêtes (ms), profondeur de liens
		 *        suivis depuis la page de départ, longueur minimale d'un bloc de texte gardé.
		 * @ingroup MediaModule
		 */
		struct CrawlRules {
				int64 maxPages = 200; // plafond dur
				int64 delayMs = 1000; // pause entre deux requetes
				int32 maxDepth = 3;	  // liens suivis depuis la page de depart
				nk_size minLength = 180;
		};

		/**
		 * @struct CrawledPage
		 * @brief Une page collectée : son adresse, son texte, et le nombre de blocs gardés et jetés à l'extraction.
		 * @ingroup MediaModule
		 */
		struct CrawledPage {
				NkString url;
				NkString text;
				int64 keptBlocks = 0;
				int64 droppedBlocks = 0;
		};

		// ── Adresses ─────────────────────────────────────────────────────────
		// Découpage minimal : schéma, hôte, chemin. Suffisant pour rester sur un
		// domaine et pour résoudre les liens relatifs, qui sont l'immense majorité.
		/**
		 * @fn HostOf
		 * @brief L'hôte d'une adresse : ce qui suit « :// » (ou le début) jusqu'au premier « / », « ? » ou « # ».
		 * @param url L'adresse.
		 * @return L'hôte, port compris s'il est écrit ; vide si l'adresse commence par l'un de ces séparateurs.
		 */
		inline NkString HostOf(const NkString &url) {
			nk_size deb = url.Find("://");
			deb = (deb == NkString::npos) ? 0 : deb + 3;
			nk_size end = deb;
			while (end < url.Size() && url.Data()[end] != '/' && url.Data()[end] != '?' && url.Data()[end] != '#')
				++end;
			return url.SubStr(deb, end - deb);
		}

		/**
		 * @fn RootOf
		 * @brief La racine d'une adresse : schéma et hôte, sans chemin (https://exemple.org).
		 * @param url L'adresse.
		 * @return Le schéma de l'adresse, « https:// » si elle n'en a pas, suivi de son hôte.
		 */
		inline NkString RootOf(const NkString &url) {
			const nk_size deb = url.Find("://");
			const NkString schema = (deb == NkString::npos) ? NkString("https://") : url.SubStr(0, deb + 3);
			NkString r = schema;
			r.Append(HostOf(url));
			return r;
		}

		/**
		 * @fn ResolveLink
		 * @brief Rend l'adresse absolue d'un lien, éventuellement relatif, lu dans la page base ; l'ancre (#...) est
		 *        retirée.
		 * @param base L'adresse de la page qui porte le lien.
		 * @param link Le lien tel qu'écrit dans href : absolu (http, https), depuis la racine (/...), ou relatif au
		 *        dossier de la page.
		 * @return L'adresse absolue ; vide pour ce qu'on ne suit pas : lien vide, ancre seule, mailto, javascript, tel,
		 *         data, et fichiers qui ne sont pas des pages (images, zip, mp4, mp3, css, js, ico, woff, pdf ; casse
		 *         ignorée).
		 * @note Le PDF est écarté parce que la collecte vise le texte des pages ; un PDF se dépose à la main.
		 */
		inline NkString ResolveLink(const NkString &base, const NkString &link) {
			if (link.Size() == 0)
				return NkString();
			if (link.Data()[0] == '#')
				return NkString();
			const char *rejected[] = {"mailto:", "javascript:", "tel:", "data:"};
			for (nk_size i = 0; i < 4; ++i)
				if (link.Size() > 4 && link.Find(rejected[i]) == 0)
					return NkString();
			// Extensions qui ne sont pas des pages. Le PDF est exclu ici parce que
			// la collecte vise le texte des pages ; un PDF se depose a la main,
			// ou l'on sait ce qu'on prend.
			const char *bin[] = {".jpg", ".jpeg", ".png", ".gif", ".svg", ".webp", ".zip",
								 ".mp4", ".mp3",  ".css", ".js",  ".ico", ".woff", ".pdf"};
			for (nk_size i = 0; i < 14; ++i) {
				const nk_size l = NkString(bin[i]).Size();
				if (link.Size() > l) {
					NkString ext = link.SubStr(link.Size() - l);
					for (nk_size k = 0; k < ext.Size(); ++k) {
						char *d = (char *)ext.Data();
						if (d[k] >= 'A' && d[k] <= 'Z')
							d[k] = (char)(d[k] - 'A' + 'a');
					}
					if (ext == NkString(bin[i]))
						return NkString();
				}
			}

			NkString abs;
			if (link.Find("http://") == 0 || link.Find("https://") == 0)
				abs = link;
			else if (link.Size() > 1 && link.Data()[0] == '/')
				abs = RootOf(base) + link;
			else {
				// Relatif au dossier de la page courante.
				NkString b = base;
				const nk_size q = b.Find("?");
				if (q != NkString::npos)
					b = b.SubStr(0, q);
				const nk_size slash = b.RFind("/");
				const nk_size schema = b.Find("://");
				if (slash != NkString::npos && (schema == NkString::npos || slash > schema + 2))
					b = b.SubStr(0, slash + 1);
				else
					b.Append('/');
				abs = b + link;
			}
			// L'ancre ne designe pas une autre page : deux adresses qui n'en
			// different que par elle seraient telechargees deux fois.
			const nk_size hash = abs.Find("#");
			if (hash != NkString::npos)
				abs = abs.SubStr(0, hash);
			return abs;
		}

		/**
		 * @fn CollectLinks
		 * @brief Relève les liens href entre guillemets d'une page et les résout par ResolveLink.
		 * @param html Le code HTML de la page.
		 * @param base L'adresse de la page, pour résoudre les liens relatifs.
		 * @param out Vidé, puis reçoit les adresses absolues retenues, dans l'ordre, doublons compris.
		 * @note Volontairement littéral : on ne cherche pas à comprendre le HTML, seulement à trouver les liens.
		 */
		inline void CollectLinks(const NkString &html, const NkString &base, NkVector<NkString> &out) {
			out.Clear();
			nk_size i = 0;
			while (i < html.Size()) {
				const nk_size h = html.Find("href", i);
				if (h == NkString::npos)
					break;
				nk_size p = h + 4;
				while (p < html.Size() && (html.Data()[p] == ' ' || html.Data()[p] == '='))
					++p;
				if (p >= html.Size()) {
					break;
				}
				const char quote = html.Data()[p];
				if (quote != '"' && quote != '\'') {
					i = h + 4;
					continue;
				}
				const nk_size deb = p + 1;
				nk_size end = deb;
				while (end < html.Size() && html.Data()[end] != quote)
					++end;
				if (end >= html.Size())
					break;
				const NkString link = ResolveLink(base, html.SubStr(deb, end - deb));
				if (link.Size() > 0)
					out.PushBack(link);
				i = end + 1;
			}
		}

		// ── robots.txt ───────────────────────────────────────────────────────
		// Lecture volontairement stricte et simple : on ne retient que les
		// « Disallow: » qui s'appliquent a tout le monde (User-agent: *). En cas
		// de doute sur la portee d'une regle, on la prend pour soi — se croire
		// autorise a tort coute plus cher que s'interdire un chemin de trop.
		/**
		 * @fn ReadRobots
		 * @brief Relève les chemins interdits à tous (« Disallow: » sous « User-agent: * ») d'un robots.txt.
		 * @param robots Le contenu du fichier robots.txt.
		 * @param disallowed Vidé, puis reçoit les préfixes de chemin interdits ; un Disallow vide n'interdit rien.
		 * @note Les groupes d'un autre agent et les lignes Allow sont ignorés ; les lignes commentées (#) aussi.
		 */
		inline void ReadRobots(const NkString &robots, NkVector<NkString> &disallowed) {
			disallowed.Clear();
			bool forAll = false;
			nk_size i = 0;
			while (i < robots.Size()) {
				nk_size end = robots.Find("\n", i);
				if (end == NkString::npos)
					end = robots.Size();
				NkString line = robots.SubStr(i, end - i);
				i = end + 1;
				while (line.Size() > 0 && (line.Data()[line.Size() - 1] == '\r' || line.Data()[line.Size() - 1] == ' '))
					line = line.SubStr(0, line.Size() - 1);
				if (line.Size() == 0 || line.Data()[0] == '#')
					continue;

				if (line.Find("User-agent:") == 0 || line.Find("User-Agent:") == 0) {
					NkString v = line.SubStr(11);
					while (v.Size() > 0 && v.Data()[0] == ' ')
						v = v.SubStr(1);
					forAll = (v == NkString("*"));
					continue;
				}
				if (forAll && line.Find("Disallow:") == 0) {
					NkString v = line.SubStr(9);
					while (v.Size() > 0 && v.Data()[0] == ' ')
						v = v.SubStr(1);
					if (v.Size() > 0)
						disallowed.PushBack(v);
				}
			}
		}

		/**
		 * @fn IsPathDisallowed
		 * @brief Dit si le chemin d'une adresse commence par l'un des préfixes interdits.
		 * @param url L'adresse ; son chemin va du premier « / » après l'hôte à la fin (requête comprise), « / » si
		 *        elle n'en a pas.
		 * @param disallowed Les préfixes rendus par ReadRobots.
		 * @return Vrai si un préfixe correspond ; faux sinon.
		 */
		inline bool IsPathDisallowed(const NkString &url, const NkVector<NkString> &disallowed) {
			// On compare sur le chemin, pas sur l'adresse entiere.
			nk_size deb = url.Find("://");
			deb = (deb == NkString::npos) ? 0 : deb + 3;
			nk_size slash = deb;
			while (slash < url.Size() && url.Data()[slash] != '/')
				++slash;
			const NkString path = (slash < url.Size()) ? url.SubStr(slash) : NkString("/");
			for (nk_size i = 0; i < disallowed.Size(); ++i)
				if (path.Find(disallowed[i].CStr()) == 0)
					return true;
			return false;
		}

	} // namespace media
} // namespace nkentseu

#endif // NK_MEDIA_CRAWLER_H
