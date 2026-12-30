/**
 * @file NkSVGFilters.inl
 * @brief Les filtres du codec SVG (SECTION 9, troisième partie) : ombre portée, flou gaussien, composition des
 *        calques et évaluation du graphe des primitives de filtre.
 * @note Morceau de NkSVGCodec.cpp, inclus DANS son espace de noms anonyme, après NkSVGStroke.inl : il ne se
 *       compile pas seul et ne s'inclut nulle part ailleurs.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

		// ─────────────────────────────────────────────────────────────────────────────
		// <feDropShadow> : L'OMBRE EST L'ALPHA DU GROUPE, FLOUTE, DECALE, TEINTE
		// -----------------------------------------------------------------------------
		// Un filtre ne s'applique pas a une forme mais a un GROUPE : deux rectangles
		// qui se chevauchent sous le meme <g filter> portent UNE ombre commune, pas
		// deux. Il faut donc un CALQUE -- rendre le groupe a part, puis composer. La
		// forme de l'ombre ne depend que de l'ALPHA du calque (feDropShadow est
		// monochrome) : on ne floute qu'un canal, pas quatre.
		//
		// Le flou gaussien est SEPARABLE : deux passes a une dimension au lieu d'une
		// convolution carree. Pour un rayon de 3 ecarts-types, ca fait 6σ additions
		// par pixel au lieu de 36σ² -- la difference entre « instantane » et « on
		// attend ».
		// ─────────────────────────────────────────────────────────────────────────────

		/// Flou gaussien separable d'un canal 8 bits, en place (via un tampon).
		void GaussianBlurXY(uint8 *channel, int32 W, int32 H, float32 sigmaX, float32 sigmaY) noexcept {
			if ((sigmaX < 0.05f && sigmaY < 0.05f) || W <= 0 || H <= 0)
				return;
			// DEUX NOYAUX, un par direction : `stdDeviation` accepte « x y » et un
			// flou anisotrope est un usage courant (une ombre ecrasee). Reutiliser le
			// meme sigma dans les deux sens rendrait un flou rond la ou le fichier en
			// demande un ovale -- une erreur qui ne se voit que sur les cas obliques.
			constexpr int32 kMaxRadius = 128;
			float32 weightX[kMaxRadius * 2 + 1], weightY[kMaxRadius * 2 + 1];
			int32 rx = 0, ry = 0;
			auto kernel = [](float32 sigma, float32 *weight, int32 &radius) {
				if (sigma < 0.05f) {
					radius = 0;
					weight[0] = 1.f;
					return;
				}
				radius = (int32)math::NkCeil(sigma * 3.f);
				if (radius < 1)
					radius = 1;
				if (radius > kMaxRadius)
					radius = kMaxRadius; // au-dela, le noyau coute plus que le resultat ne montre
				const int32 n = radius * 2 + 1;
				const float32 two = 2.f * sigma * sigma;
				float32 sum = 0.f;
				for (int32 i = 0; i < n; ++i) {
					const float32 d = (float32)(i - radius);
					weight[i] = math::NkExp(-(d * d) / two);
					sum += weight[i];
				}
				for (int32 i = 0; i < n; ++i)
					weight[i] /= sum;
			};
			kernel(sigmaX, weightX, rx);
			kernel(sigmaY, weightY, ry);

			uint8 *tmp = (uint8 *)NkAlloc((usize)W * (usize)H);
			if (!tmp)
				return;
			// passe horizontale
			for (int32 y = 0; y < H; ++y) {
				const uint8 *line = channel + (usize)y * (usize)W;
				uint8 *output = tmp + (usize)y * (usize)W;
				for (int32 x = 0; x < W; ++x) {
					if (rx == 0) {
						output[x] = line[x];
						continue;
					}
					float32 acc = 0.f;
					for (int32 i = 0; i < rx * 2 + 1; ++i) {
						int32 sx = x + i - rx;
						if (sx < 0)
							sx = 0;
						if (sx >= W)
							sx = W - 1;
						acc += (float32)line[sx] * weightX[i];
					}
					output[x] = (uint8)(acc + 0.5f);
				}
			}
			// passe verticale
			for (int32 y = 0; y < H; ++y) {
				for (int32 x = 0; x < W; ++x) {
					if (ry == 0) {
						channel[(usize)y * (usize)W + (usize)x] = tmp[(usize)y * (usize)W + (usize)x];
						continue;
					}
					float32 acc = 0.f;
					for (int32 i = 0; i < ry * 2 + 1; ++i) {
						int32 sy = y + i - ry;
						if (sy < 0)
							sy = 0;
						if (sy >= H)
							sy = H - 1;
						acc += (float32)tmp[(usize)sy * (usize)W + (usize)x] * weightY[i];
					}
					channel[(usize)y * (usize)W + (usize)x] = (uint8)(acc + 0.5f);
				}
			}
			NkFree(tmp);
		}

		/// @brief Compose @p calque (RGBA, alpha droit) sur @p dst, en « dessus » ordinaire.
		void ComposeLayer(NkImage &dst, const NkImage &layer) noexcept {
			const int32 W = dst.Width(), H = dst.Height();
			uint8 *d = dst.Pixels();
			const uint8 *s2 = layer.Pixels();
			if (!d || !s2)
				return;
			for (int32 y = 0; y < H; ++y) {
				for (int32 x = 0; x < W; ++x) {
					const usize o = ((usize)y * (usize)W + (usize)x) * 4u;
					const int32 sa = (int32)s2[o + 3];
					if (sa <= 0)
						continue;
					const int32 invA = 255 - sa;
					for (int32 k = 0; k < 3; ++k)
						d[o + k] = (uint8)(((int32)s2[o + k] * sa + (int32)d[o + k] * invA + 127) / 255);
					const int32 a2 = (int32)d[o + 3] + sa - ((int32)d[o + 3] * sa + 127) / 255;
					d[o + 3] = (uint8)(a2 > 255 ? 255 : a2);
				}
			}
		}

		/// @brief Flou gaussien d'une image RGBA, en PREMULTIPLIE. Flouter des canaux non
		/// premultiplies fait baver la couleur des pixels transparents dans les
		/// voisins (une frange noire autour de tout objet floute) : le premultiplie
		/// est la seule facon d'obtenir un bord propre.
		void BlurRGBA(NkImage &img, float32 sigmaX, float32 sigmaY) noexcept {
			if (sigmaX < 0.05f && sigmaY < 0.05f)
				return;
			const int32 W = img.Width(), H = img.Height();
			uint8 *px = img.Pixels();
			if (!px || W <= 0 || H <= 0)
				return;
			const usize n = (usize)W * (usize)H;
			uint8 *channel = (uint8 *)NkAlloc(n);
			if (!channel)
				return;
			// premultiplier
			for (usize i = 0; i < n; ++i) {
				const int32 a = px[i * 4u + 3u];
				for (int32 k = 0; k < 3; ++k)
					px[i * 4u + (usize)k] = (uint8)(((int32)px[i * 4u + (usize)k] * a + 127) / 255);
			}
			for (int32 k = 0; k < 4; ++k) {
				for (usize i = 0; i < n; ++i)
					channel[i] = px[i * 4u + (usize)k];
				GaussianBlurXY(channel, W, H, sigmaX, sigmaY);
				for (usize i = 0; i < n; ++i)
					px[i * 4u + (usize)k] = channel[i];
			}
			// demultiplier
			for (usize i = 0; i < n; ++i) {
				const int32 a = px[i * 4u + 3u];
				if (a == 0) {
					px[i * 4u] = px[i * 4u + 1u] = px[i * 4u + 2u] = 0;
					continue;
				}
				for (int32 k = 0; k < 3; ++k) {
					int32 v = ((int32)px[i * 4u + (usize)k] * 255 + a / 2) / a;
					px[i * 4u + (usize)k] = (uint8)(v > 255 ? 255 : v);
				}
			}
			NkFree(channel);
		}

		// ═════════════════════════════════════════════════════════════════════════════
		// L'EVALUATION DU GRAPHE : chaque primitive lit des images nommees, en produit une
		// ═════════════════════════════════════════════════════════════════════════════
		struct NkFilterResult {
				char name[32] = {0};
				NkImage img;

				NkFilterResult() = default;
				NkFilterResult(NkFilterResult &&) noexcept = default;
				NkFilterResult &operator=(NkFilterResult &&) noexcept = default;
				NkFilterResult(const NkFilterResult &) = delete;
				NkFilterResult &operator=(const NkFilterResult &) = delete;
		};

		/// @brief Copie profonde d'une image RGBA (les primitives ne modifient jamais leur
		/// entree : une meme image nommee peut etre lue par plusieurs primitives).
		NkImage CopyImage(const NkImage &src) noexcept {
			NkImage d = NkImage::Alloc(src.Width(), src.Height(), NkImagePixelFormat::NK_ImagePixelFormat_RGBA32);
			if (d.IsValid() && src.Pixels() && d.Pixels())
				// std::memcpy(d.Pixels(), src.Pixels(), (usize)src.Width() * (usize)src.Height() * 4u); // avant le
				// 25/12/2026 (lot 1)
				NkMemCopy(d.Pixels(), src.Pixels(), (usize)src.Width() * (usize)src.Height() * 4u);
			return d;
		}

		/// @brief `SourceAlpha` : la source, dont il ne reste que l'alpha (noir opaque la ou
		/// il y avait quelque chose). C'est l'entree de toute ombre portee.
		NkImage AlphaOnly(const NkImage &src) noexcept {
			NkImage d = CopyImage(src);
			if (!d.IsValid())
				return d;
			uint8 *p = d.Pixels();
			const usize n = (usize)d.Width() * (usize)d.Height();
			for (usize i = 0; i < n; ++i) {
				p[i * 4u] = 0;
				p[i * 4u + 1u] = 0;
				p[i * 4u + 2u] = 0;
			}
			return d;
		}

		/// @brief Compose `a` SUR `b` selon un operateur de Porter-Duff, dans `sortie`.
		void Compose(const NkImage &a, const NkImage &b, NkOpComposite op, float32 k1, float32 k2, float32 k3, float32 k4,
					 NkImage &output) noexcept {
			const int32 W = output.Width(), H = output.Height();
			uint8 *d = output.Pixels();
			const uint8 *pa = a.Pixels();
			const uint8 *pb = b.Pixels();
			if (!d || !pa || !pb)
				return;
			const usize n = (usize)W * (usize)H;
			for (usize i = 0; i < n; ++i) {
				float32 A[4], B[4];
				for (int32 k = 0; k < 4; ++k) {
					A[k] = (float32)pa[i * 4u + (usize)k] / 255.f;
					B[k] = (float32)pb[i * 4u + (usize)k] / 255.f;
				}
				// les operateurs travaillent en PREMULTIPLIE (c'est leur definition)
				for (int32 k = 0; k < 3; ++k) {
					A[k] *= A[3];
					B[k] *= B[3];
				}
				float32 O[4];
				switch (op) {
					case NkOpComposite::NK_OpComposite_In:
						for (int32 k = 0; k < 4; ++k)
							O[k] = A[k] * B[3];
						break;
					case NkOpComposite::NK_OpComposite_Out:
						for (int32 k = 0; k < 4; ++k)
							O[k] = A[k] * (1.f - B[3]);
						break;
					case NkOpComposite::NK_OpComposite_Atop:
						for (int32 k = 0; k < 4; ++k)
							O[k] = A[k] * B[3] + B[k] * (1.f - A[3]);
						break;
					case NkOpComposite::NK_OpComposite_Xor:
						for (int32 k = 0; k < 4; ++k)
							O[k] = A[k] * (1.f - B[3]) + B[k] * (1.f - A[3]);
						break;
					case NkOpComposite::NK_OpComposite_Arithmetic:
						for (int32 k = 0; k < 4; ++k)
							O[k] = k1 * A[k] * B[k] + k2 * A[k] + k3 * B[k] + k4;
						break;
					default: // Over
						for (int32 k = 0; k < 4; ++k)
							O[k] = A[k] + B[k] * (1.f - A[3]);
						break;
				}
				for (int32 k = 0; k < 4; ++k) {
					if (O[k] < 0.f)
						O[k] = 0.f;
					if (O[k] > 1.f)
						O[k] = 1.f;
				}
				// retour en alpha droit
				if (O[3] > 0.f)
					for (int32 k = 0; k < 3; ++k)
						O[k] = O[k] / O[3] > 1.f ? 1.f : O[k] / O[3];
				else
					O[0] = O[1] = O[2] = 0.f;
				for (int32 k = 0; k < 4; ++k)
					d[i * 4u + (usize)k] = (uint8)(O[k] * 255.f + 0.5f);
			}
		}

		/// @brief feBlend : `a` sur `b` avec un mode de fusion.
		void Merge(const NkImage &a, const NkImage &b, NkOpBlend mode, NkImage &output) noexcept {
			const usize n = (usize)output.Width() * (usize)output.Height();
			uint8 *d = output.Pixels();
			const uint8 *pa = a.Pixels();
			const uint8 *pb = b.Pixels();
			if (!d || !pa || !pb)
				return;
			for (usize i = 0; i < n; ++i) {
				const float32 sa = (float32)pa[i * 4u + 3u] / 255.f;
				const float32 da = (float32)pb[i * 4u + 3u] / 255.f;
				const float32 oa = sa + da * (1.f - sa);
				for (int32 k = 0; k < 3; ++k) {
					const float32 cs = (float32)pa[i * 4u + (usize)k] / 255.f;
					const float32 cb = (float32)pb[i * 4u + (usize)k] / 255.f;
					float32 B = cs;
					switch (mode) {
						case NkOpBlend::NK_OpBlend_Multiply:
							B = cs * cb;
							break;
						case NkOpBlend::NK_OpBlend_Screen:
							B = cs + cb - cs * cb;
							break;
						case NkOpBlend::NK_OpBlend_Darken:
							B = cs < cb ? cs : cb;
							break;
						case NkOpBlend::NK_OpBlend_Lighten:
							B = cs > cb ? cs : cb;
							break;
						default:
							break;
					}
					const float32 cr = (1.f - da) * cs + da * B;
					float32 v = (oa > 0.f) ? (cr * sa + cb * da * (1.f - sa)) / oa : 0.f;
					if (v < 0.f)
						v = 0.f;
					if (v > 1.f)
						v = 1.f;
					d[i * 4u + (usize)k] = (uint8)(v * 255.f + 0.5f);
				}
				d[i * 4u + 3u] = (uint8)(oa * 255.f + 0.5f);
			}
		}

		/// @brief Evalue le graphe d'un filtre. @p source = le groupe deja peint.
		/// @return l'image filtree (invalide si rien a faire).
		NkImage EvaluateFilter(const NkFilter &f, const NkImage &source, float32 scaleX, float32 scaleY) noexcept {
			const int32 W = source.Width(), H = source.Height();
			NkVector<NkFilterResult> named;
			NkImage previous = CopyImage(source);
			if (!previous.IsValid())
				return NkImage();

			auto find = [&](const char *name) -> const NkImage * {
				if (!name || !name[0])
					return nullptr;
				if (SvgStrCmp(name, "SourceGraphic") == 0)
					return &source;
				for (uint32 i = 0; i < named.Size(); ++i)
					if (SvgStrCmp(named[i].name, name) == 0)
						return &named[i].img;
				return nullptr;
			};

			NkImage sourceAlpha; // fabriquee a la demande : la plupart des filtres l'utilisent
			for (uint32 ip = 0; ip < f.prims.Size(); ++ip) {
				const NkPrimitive &p = f.prims[ip];
				// ── l'entree : nommee, ou la sortie de la primitive precedente ──
				NkImage input;
				const NkImage *ref = find(p.in);
				if (!ref && p.in[0] && SvgStrCmp(p.in, "SourceAlpha") == 0) {
					if (!sourceAlpha.IsValid())
						sourceAlpha = AlphaOnly(source);
					ref = &sourceAlpha;
				}
				input = ref ? CopyImage(*ref) : CopyImage(previous);
				if (!input.IsValid())
					break;

				NkImage output;
				switch (p.type) {
					case NkPrimType::NK_PrimType_Blur: {
						output = traits::NkMove(input);
						BlurRGBA(output, p.gapX * scaleX, p.gapY * scaleY);
						break;
					}
					case NkPrimType::NK_PrimType_Offset: {
						output = NkImage::Alloc(W, H, NkImagePixelFormat::NK_ImagePixelFormat_RGBA32);
						if (!output.IsValid())
							break;
						const int32 idx = (int32)(p.dx * scaleX + (p.dx >= 0.f ? 0.5f : -0.5f));
						const int32 idy = (int32)(p.dy * scaleY + (p.dy >= 0.f ? 0.5f : -0.5f));
						uint8 *d = output.Pixels();
						const uint8 *sp = input.Pixels();
						for (int32 y = 0; y < H; ++y)
							for (int32 x = 0; x < W; ++x) {
								const int32 sx = x - idx, sy = y - idy;
								if (sx < 0 || sy < 0 || sx >= W || sy >= H)
									continue;
								for (int32 k = 0; k < 4; ++k)
									d[((usize)y * (usize)W + (usize)x) * 4u + (usize)k] =
										sp[((usize)sy * (usize)W + (usize)sx) * 4u + (usize)k];
							}
						break;
					}
					case NkPrimType::NK_PrimType_Flood: {
						output = NkImage::Alloc(W, H, NkImagePixelFormat::NK_ImagePixelFormat_RGBA32);
						if (!output.IsValid())
							break;
						uint8 *d = output.Pixels();
						const usize n = (usize)W * (usize)H;
						for (usize i = 0; i < n; ++i) {
							d[i * 4u] = p.color.r;
							d[i * 4u + 1u] = p.color.g;
							d[i * 4u + 2u] = p.color.b;
							d[i * 4u + 3u] = p.color.a;
						}
						break;
					}
					case NkPrimType::NK_PrimType_Color_Matrix: {
						output = traits::NkMove(input);
						uint8 *d = output.Pixels();
						const usize n = (usize)W * (usize)H;
						for (usize i = 0; i < n; ++i) {
							const float32 r = (float32)d[i * 4u] / 255.f, g = (float32)d[i * 4u + 1u] / 255.f;
							const float32 b = (float32)d[i * 4u + 2u] / 255.f, a = (float32)d[i * 4u + 3u] / 255.f;
							float32 o[4];
							for (int32 k = 0; k < 4; ++k)
								o[k] = p.mat[k * 5 + 0] * r + p.mat[k * 5 + 1] * g + p.mat[k * 5 + 2] * b +
									   p.mat[k * 5 + 3] * a + p.mat[k * 5 + 4];
							for (int32 k = 0; k < 4; ++k) {
								if (o[k] < 0.f)
									o[k] = 0.f;
								if (o[k] > 1.f)
									o[k] = 1.f;
								d[i * 4u + (usize)k] = (uint8)(o[k] * 255.f + 0.5f);
							}
						}
						break;
					}
					case NkPrimType::NK_PrimType_Composite:
					case NkPrimType::NK_PrimType_Blend: {
						const NkImage *b2 = find(p.in2);
						NkImage two;
						if (!b2 && p.in2[0] && SvgStrCmp(p.in2, "SourceAlpha") == 0) {
							if (!sourceAlpha.IsValid())
								sourceAlpha = AlphaOnly(source);
							b2 = &sourceAlpha;
						}
						if (!b2)
							b2 = &source;
						output = NkImage::Alloc(W, H, NkImagePixelFormat::NK_ImagePixelFormat_RGBA32);
						if (!output.IsValid())
							break;
						if (p.type == NkPrimType::NK_PrimType_Composite)
							Compose(input, *b2, p.op, p.k1, p.k2, p.k3, p.k4, output);
						else
							Merge(input, *b2, p.fusion, output);
						break;
					}
					case NkPrimType::NK_PrimType_Merge: {
						output = NkImage::Alloc(W, H, NkImagePixelFormat::NK_ImagePixelFormat_RGBA32);
						if (!output.IsValid())
							break;
						// feMerge empile ses entrees dans l'ordre : la premiere DESSOUS.
						for (int32 m = 0; m < p.nMerges; ++m) {
							const NkImage *src2 = find(p.merges[m]);
							if (!src2 && p.merges[m][0] && SvgStrCmp(p.merges[m], "SourceAlpha") == 0) {
								if (!sourceAlpha.IsValid())
									sourceAlpha = AlphaOnly(source);
								src2 = &sourceAlpha;
							}
							if (!src2)
								src2 = &previous;
							ComposeLayer(output, *src2);
						}
						break;
					}
					case NkPrimType::NK_PrimType_Drop_Shadow: {
						// LE RACCOURCI, exprime avec les memes briques : l'alpha de
						// l'entree, floute, decale, teinte, puis l'entree PAR-DESSUS.
						NkImage shadow = AlphaOnly(input);
						if (!shadow.IsValid())
							break;
						BlurRGBA(shadow, p.gapX * scaleX, p.gapY * scaleY);
						uint8 *d = shadow.Pixels();
						const usize n = (usize)W * (usize)H;
						for (usize i = 0; i < n; ++i) {
							d[i * 4u] = p.color.r;
							d[i * 4u + 1u] = p.color.g;
							d[i * 4u + 2u] = p.color.b;
							d[i * 4u + 3u] = (uint8)(((int32)d[i * 4u + 3u] * (int32)p.color.a + 127) / 255);
						}
						output = NkImage::Alloc(W, H, NkImagePixelFormat::NK_ImagePixelFormat_RGBA32);
						if (!output.IsValid())
							break;
						const int32 idx = (int32)(p.dx * scaleX + (p.dx >= 0.f ? 0.5f : -0.5f));
						const int32 idy = (int32)(p.dy * scaleY + (p.dy >= 0.f ? 0.5f : -0.5f));
						uint8 *od = output.Pixels();
						const uint8 *op2 = shadow.Pixels();
						for (int32 y = 0; y < H; ++y)
							for (int32 x = 0; x < W; ++x) {
								const int32 sx = x - idx, sy = y - idy;
								if (sx < 0 || sy < 0 || sx >= W || sy >= H)
									continue;
								for (int32 k = 0; k < 4; ++k)
									od[((usize)y * (usize)W + (usize)x) * 4u + (usize)k] =
										op2[((usize)sy * (usize)W + (usize)sx) * 4u + (usize)k];
							}
						ComposeLayer(output, input); // la forme PAR-DESSUS son ombre
						break;
					}
					default: // Inconnue : l'entree passe telle quelle, le chainage tient
						output = traits::NkMove(input);
						break;
				}
				if (!output.IsValid())
					continue;
				if (p.result[0] && named.Size() < 16u) {
					NkFilterResult r;
					SvgStrNCpy(r.name, p.result, sizeof(r.name) - 1);
					r.img = CopyImage(output);
					named.PushBack(traits::NkMove(r));
				}
				previous = traits::NkMove(output);
			}
			return previous;
		}

