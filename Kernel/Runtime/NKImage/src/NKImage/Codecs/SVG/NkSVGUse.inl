/**
 * @file NkSVGUse.inl
 * @brief <use> et <symbol> dans le codec SVG (SECTION 7ter) : l'index des id, instancier un élément par
 *        référence, avec une profondeur bornée.
 * @note Morceau de NkSVGCodec.cpp, inclus DANS son espace de noms anonyme, après NkSVGText.inl : il ne se
 *       compile pas seul et ne s'inclut nulle part ailleurs.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

		// ═════════════════════════════════════════════════════════════════════════════
		// SECTION 7ter : <use> / <symbol> : INSTANCIER PAR REFERENCE
		// -----------------------------------------------------------------------------
		// MESURE QUI A DECIDE DE CE PALIER : les 10 SVG de `Resources/` portent 1691
		// <path>, 1677 <g>... et 824 <use>. Un decodeur qui ignore <use> ne rend PAS
		// ces fichiers -- il en rend le decor.
		//
		// COMMENT, SANS DOM. Le parseur est un flux : il ne peut pas « revenir » sur
		// un element deja passe, ni voir un element pas encore lu (un <use> peut
		// referencer ce qui vient APRES lui). D'ou deux temps :
		//   1. UN INDEX, construit une fois : id -> l'intervalle du sous-arbre dans le
		//      buffer. Une passe lineaire, une pile de profondeurs, aucune copie ;
		//   2. a <use href="#id">, ON RE-PARSE ce fragment -- le meme code, avec un
		//      etat initial (matrice et style du <use>). Une instanciation N'EST QUE
		//      ca : relire le meme texte dans un autre repere.
		// Ecrire un second chemin de rendu pour les elements instancies aurait fait
		// diverger les deux (le depot a deja paye ce prix : « le peintre a ete ecrit
		// deux fois, independamment »).
		//
		// LA RECURSION EST BORNEE ET LE DIT : <use> peut se referencer lui-meme,
		// directement ou en cycle. On s'arrete a une profondeur fixe et on NOMME le
		// cas -- une pile qui explose ne laisse aucun message, un compteur si.
		// ═════════════════════════════════════════════════════════════════════════════

		/// @brief Un element referencable : son id, et OU il vit dans le buffer.
		struct NkIdRange {
				char id[64] = {0};
				char tag[32] = {0};
				const char *fullStart = nullptr; ///< le '<' du tag ouvrant
				const char *endFull = nullptr;	 ///< juste apres le '>' de la fermeture
				const char *innerStart = nullptr;
				const char *endInner = nullptr;
		};

		/// @brief Contexte d'instanciation, partage par tous les niveaux de <use>.
		struct NkUseCtx {
				NkVector<NkIdRange> index;
				NkVector<NkCssRule> rules;  ///< les regles de tous les <style> du document
				char *nameBuf = nullptr;  ///< buffers PARTAGES : reallouer 1 Mo par <use>
				char *attrPool = nullptr; ///< couterait plus cher que tout le reste
				int32 depth = 0;
				bool indexed = false;
		};

		constexpr int32 kMaxUseDepth = 12;

		/// @brief Construit l'index des id. Une passe, une pile : O(n).
		void IndexIds(const char *start, const char *end, NkVector<NkIdRange> &out) noexcept {
			struct Open {
					int32 idx;	  ///< entree dans `out`, ou -1 si l'element n'a pas d'id
					char tag[32]; ///< pour apparier la fermeture
			};

			constexpr int32 kMaxStack = 64;
			Open stack[kMaxStack];
			int32 nStack = 0;

			const char *p = start;
			while (p < end) {
				while (p < end && *p != '<')
					++p;
				if (p >= end)
					break;
				const char *tagStart = p;
				++p;
				// commentaire / PI / doctype : sautes en bloc
				if (p + 2 < end && p[0] == '!' && p[1] == '-' && p[2] == '-') {
					p += 3;
					while (p + 2 < end && !(p[0] == '-' && p[1] == '-' && p[2] == '>'))
						++p;
					p = (p + 2 < end) ? p + 3 : end;
					continue;
				}
				if (p < end && (*p == '?' || *p == '!')) {
					while (p < end && *p != '>')
						++p;
					if (p < end)
						++p;
					continue;
				}
				// fermeture </tag>
				if (p < end && *p == '/') {
					++p;
					char name[32];
					int32 ni = 0;
					while (p < end && *p != '>' && !IsSpace(*p) && ni + 1 < (int32)sizeof(name))
						name[ni++] = *p++;
					name[ni] = 0;
					while (p < end && *p != '>')
						++p;
					if (p < end)
						++p;
					if (nStack > 0 && SvgStrCmp(stack[nStack - 1].tag, name) == 0) {
						--nStack;
						const int32 idx = stack[nStack].idx;
						if (idx >= 0) {
							out[(uint32)idx].endInner = tagStart;
							out[(uint32)idx].endFull = p;
						}
					}
					continue;
				}
				// ouverture
				char name[32];
				int32 ni = 0;
				while (p < end && *p != '>' && *p != '/' && !IsSpace(*p) && ni + 1 < (int32)sizeof(name))
					name[ni++] = *p++;
				name[ni] = 0;
				// l'attribut id="..." se lit a la main : on ne veut pas des buffers du
				// parseur complet pour une passe d'indexation
				char id[64];
				id[0] = 0;
				const char *q = p;
				while (q < end && *q != '>') {
					if ((q[0] == 'i' || q[0] == 'I') && (q[1] == 'd' || q[1] == 'D') && q > p &&
						(IsSpace(q[-1]) || q[-1] == '"' || q[-1] == '\'')) {
						const char *r = q + 2;
						while (r < end && IsSpace(*r))
							++r;
						if (r < end && *r == '=') {
							++r;
							while (r < end && IsSpace(*r))
								++r;
							if (r < end && (*r == '"' || *r == '\'')) {
								const char quote = *r++;
								int32 ii = 0;
								while (r < end && *r != quote && ii + 1 < (int32)sizeof(id))
									id[ii++] = *r++;
								id[ii] = 0;
								break;
							}
						}
					}
					++q;
				}
				while (p < end && *p != '>')
					++p;
				const bool selfClose = (p > tagStart && p[-1] == '/');
				if (p < end)
					++p;

				int32 idx = -1;
				if (id[0] && out.Size() < 4096u) {
					NkIdRange r;
					SvgStrNCpy(r.id, id, sizeof(r.id) - 1);
					SvgStrNCpy(r.tag, name, sizeof(r.tag) - 1);
					r.fullStart = tagStart;
					r.innerStart = p;
					r.endInner = p;
					r.endFull = p;
					out.PushBack(r);
					idx = (int32)out.Size() - 1;
				}
				if (!selfClose && nStack < kMaxStack) {
					stack[nStack].idx = idx;
					SvgStrNCpy(stack[nStack].tag, name, sizeof(stack[nStack].tag) - 1);
					stack[nStack].tag[sizeof(stack[nStack].tag) - 1] = 0;
					++nStack;
				}
			}
		}

		/// @brief Le parseur sait-il quoi faire de ce tag ? Une seule liste, pour que
		/// « connu » veuille dire la meme chose partout -- et pour qu'ajouter un
		/// palier consiste a l'ajouter ICI aussi, sinon il continuerait a se declarer
		/// saute alors qu'il est peint.
		bool KnownTag(const char *t) noexcept {
			static const char *const kKnown[] = {
				"svg",	   "g",		"defs",		"symbol",		  "use",		   "rect",	   "circle",
				"ellipse", "line",	"polyline", "polygon",		  "path",		   "image",	   "text",
				"tspan",   "title", "desc",		"metadata",		  "style",		   "clipPath", "mask",
				"pattern", "stop",	"filter",	"linearGradient", "radialGradient"};
			for (usize i = 0; i < sizeof(kKnown) / sizeof(kKnown[0]); ++i)
				if (SvgStrCmp(t, kKnown[i]) == 0)
					return true;
			return SvgStrNCmp(t, "fe", 2) == 0; // les primitives de filtre se disent ailleurs
		}

		/// @brief Retrouve un element par son id (« #id » ou « id »).
		const NkIdRange *FindId(const NkUseCtx &ctx, const char *href) noexcept {
			if (!href)
				return nullptr;
			const char *id = (*href == '#') ? href + 1 : href;
			if (!*id)
				return nullptr;
			for (uint32 i = 0; i < ctx.index.Size(); ++i)
				if (SvgStrCmp(ctx.index[i].id, id) == 0)
					return &ctx.index[i];
			return nullptr;
		}

