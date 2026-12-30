/**
 * @file NkSoftwareDeviceShaders.inl
 * @brief Les shaders du périphérique logiciel : fonctions CPU fournies par l'application, ou source NKSL compilée
 *        pour la machine virtuelle de NKSL, puis leur destruction.
 * @note Morceau de NkSoftwareDevice.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms
 *       nkentseu ; il ne se compile pas seul et ne s'inclut nulle part ailleurs. Les déclarations restent dans
 *       NkSoftwareDevice.h.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

	// =============================================================================
	// Shaders
	// =============================================================================
	NkShaderHandle NkSoftwareDevice::CreateShader(const NkShaderDesc &desc) {
		threading::NkScopedLockMutex lock(mMutex);
		NkSWShader sh;

		for (uint32 i = 0; i < (uint32)desc.stages.Size(); i++) {
			const auto &s = desc.stages[i];

			// ── Cas SkSL (fonctions déjà compilées, stockées par valeur) ──────────
			// if (s.hasSwFn) {
			//     if (s.stage == NkShaderStage::NK_SLStage_Vertex   && s.swVertFn) sh.vertFn = s.swVertFn;
			//     if (s.stage == NkShaderStage::NK_SLStage_Fragment && s.swFragFn) sh.fragFn = s.swFragFn;
			//     continue;
			// }

			// ── Cas AddSWFn (ancien API via pointeur heap) ────────────────────────
			if (s.cpuFn == nullptr)
				continue;

			if (s.stage == NkShaderStage::NK_SLStage_Vertex) {
				sh.vertFn = *static_cast<const NkVertexShaderSoftware *>(s.cpuFn);
				nkentseu::memory::NkGetDefaultAllocator().Delete(
					const_cast<NkVertexShaderSoftware *>(static_cast<const NkVertexShaderSoftware *>(s.cpuFn)));
			} else if (s.stage == NkShaderStage::NK_SLStage_Fragment) {
				sh.fragFn = *static_cast<const NkPixelShaderSoftware *>(s.cpuFn);
				nkentseu::memory::NkGetDefaultAllocator().Delete(
					const_cast<NkPixelShaderSoftware *>(static_cast<const NkPixelShaderSoftware *>(s.cpuFn)));
			} else if (s.stage == NkShaderStage::NK_SLStage_Compute) {
				sh.isCompute = true;
				sh.computeFn = *static_cast<const NkComputeShaderSoftware *>(s.cpuFn);
				nkentseu::memory::NkGetDefaultAllocator().Delete(
					const_cast<NkComputeShaderSoftware *>(static_cast<const NkComputeShaderSoftware *>(s.cpuFn)));
			}
		}

		// ── v5 Phase A : VM bytecode NkSL (opt-in NK_SW_VM) — exécute le VRAI shader ──
		// Compile swSource → NK_SLTarget_Bytecode → NkSLVM. STOPGAP mono-UBO (env.uniforms = set0,b0) ;
		// le multi-UBO (Camera/Object/Lights) = Phase B. Si la VM installe vertFn/fragFn, le
		// fixed-function ci-dessous est court-circuité (garde !sh.vertFn).
		{
			const char *vSw = nullptr;
			const char *fSw = nullptr;
			bool hasCpu = false;
			for (uint32 i = 0; i < (uint32)desc.stages.Size(); ++i) {
				const auto &s = desc.stages[i];
				if (s.cpuFn)
					hasCpu = true;
				if (s.stage == NkShaderStage::NK_SLStage_Vertex && s.swSource)
					vSw = s.swSource;
				if (s.stage == NkShaderStage::NK_SLStage_Fragment && s.swSource)
					fSw = s.swSource;
			}
			const char *vmEnv = std::getenv("NK_SW_VM");
			if (vmEnv && vmEnv[0] == '1' && !hasCpu && vSw && fSw) {
				NkSLCompiler &comp = nksl::GetCompiler();
				NkSLCompileOptions o;
				o.optimize = false;
				o.debugInfo = false;
				auto vr = comp.CompileWithReflection(NkString(vSw), NkSLStage::NK_SLStage_Vertex,
													 NkSLTarget::NK_SLTarget_Bytecode, o, "sw.vert");
				auto fr = comp.CompileWithReflection(NkString(fSw), NkSLStage::NK_SLStage_Fragment,
													 NkSLTarget::NK_SLTarget_Bytecode, o, "sw.frag");
				if (!vr.result.success)
					for (auto &e : vr.result.errors)
						NK_SW_LOG("VM vert L%u: %s\n", e.line, e.message.CStr());
				if (!fr.result.success)
					for (auto &e : fr.result.errors)
						NK_SW_LOG("VM frag L%u: %s\n", e.line, e.message.CStr());
				if (vr.result.success && fr.result.success) {
					auto &alloc = nkentseu::memory::NkGetDefaultAllocator();
					NkSLByteProgram *vp = alloc.New<NkSLByteProgram>();
					NkSLByteProgram *fp = alloc.New<NkSLByteProgram>();
					bool dv = NkSLByteCodeDeserialize(vr.result.bytecode.Data(), vr.result.bytecode.Size(), *vp);
					bool df = NkSLByteCodeDeserialize(fr.result.bytecode.Data(), fr.result.bytecode.Size(), *fp);
					if (dv && df && vp->IsValid() && fp->IsValid()) {
						sh.vmVert = vp;
						sh.vmFrag = fp;
						NkSoftwareDevice *dev = this;
						sh.vertFn = [dev, vp](const void *vdata, uint32 idx, const void *) -> NkVertexSoftware {
							NkVertexSoftware out{};
							float outBuf[64] = {0};
							uint32 stride = dev->SwCurStride();
							if (stride == 0)
								stride = 68u;
							NkSLVMEnv env;
							env.inputs = (const float *)((const uint8 *)vdata + (usize)idx * stride);
							env.outputs = outBuf;
							env.vertexID = (int)idx; // gl_VertexID (instanceID = 0 pour l'instant)
							for (uint32 ub = 0; ub < (uint32)vp->uboBlocks.Size() && ub < 8; ++ub) // multi-UBO + push
								env.uboBlobs[ub] =
									(vp->uboBlocks[ub].set == 0xFFFFu)
										? dev->SwPushData()
										: dev->SwGetUBOBytes(vp->uboBlocks[ub].set, vp->uboBlocks[ub].binding);
							env.uniforms = env.uboBlobs[0]; // fallback bloc 0
							NkSLVM::Execute(*vp, env);
							out.position = {outBuf[0], outBuf[1], outBuf[2], outBuf[3]};
							const uint32 nv = vp->outputFloats > 4 ? vp->outputFloats - 4 : 0;
							for (uint32 k = 0; k < nv && k < 16; ++k)
								out.attrs[k] = outBuf[4 + k];
							out.attrCount = nv;
							return out;
						};
						sh.fragFn = [dev, fp](const NkVertexSoftware &frag, const void *,
											  const void *) -> math::NkVec4 {
							float outBuf[8] = {0};
							NkSLVMEnv env;
							env.inputs = frag.attrs;
							env.outputs = outBuf;
							for (uint32 ub = 0; ub < (uint32)fp->uboBlocks.Size() && ub < 8; ++ub) // multi-UBO + push
								env.uboBlobs[ub] =
									(fp->uboBlocks[ub].set == 0xFFFFu)
										? dev->SwPushData()
										: dev->SwGetUBOBytes(fp->uboBlocks[ub].set, fp->uboBlocks[ub].binding);
							env.uniforms = env.uboBlobs[0]; // fallback bloc 0
							env.ctx = dev;
							env.sampleTex = [](void *c, int s, float u, float v, float, float o[4]) {
								auto *d = (NkSoftwareDevice *)c;
								const NkSWTexture *t = d->SwGetTexAt(2, (uint32)s); // set material d'abord
								if (!t)
									t = d->SwGetTexAt(0, (uint32)s); // puis frame
								if (t) {
									auto col = t->Sample(u, v, 0);
									o[0] = col.x;
									o[1] = col.y;
									o[2] = col.z;
									o[3] = col.w;
								} else {
									o[0] = o[1] = o[2] = o[3] = 1.f;
								}
							};
							env.texSize = [](void *, int, float o[2]) {
								// Sans texture : taille d'un texel.
								o[0] = o[1] = 1.f;
							};
							NkSLVM::Execute(*fp, env);
							return {outBuf[0], outBuf[1], outBuf[2], outBuf[3]};
						};
						NK_SW_LOG("VM NkSL bytecode installe (vert outF=%u frag inF=%u samplers=%u).\n",
								  vp->outputFloats, fp->inputFloats, (uint32)fp->samplers.Size());
					} else {
						alloc.Delete(vp);
						alloc.Delete(fp);
						NK_SW_LOG("VM NkSL : deserialize KO -> fallback fixed-function.\n");
					}
				}
			}
		}

		// ── v4 Phase 5 (A) : shaders NkSL de NKRenderer (source, sans cpuFn) ──────────
		// On installe un shader fixed-function TAILLÉ sur les conventions NKRenderer :
		//   vertex  : viewProj(set0,b0 @128) × model(set1,b1 @0) × aPos ; format 6 attributs.
		//   fragment: Lambert (lumière directionnelle) × albedo(set2,b1) × tint(set1,b1 @128) × couleur.
		// Le shader interroge le device par (set,binding) au shade-time (multi-descriptor-set).
		{
			bool hasSource = false, hasCpuFn = false;
			for (uint32 i = 0; i < (uint32)desc.stages.Size(); ++i) {
				const auto &s = desc.stages[i];
				if (s.cpuFn)
					hasCpuFn = true;
				if (s.glslSource || s.swSource || !s.spirvBinary.Empty())
					hasSource = true;
			}

			// ── v4 Phase 5 (A) : passes PLEIN-ÉCRAN (post-process) ────────────────────────
			// Tonemap/Bloom/FXAA/SSAO dessinent un triangle plein-écran (NkVertex3D, aPos@0
			// déjà en NDC, aUV@36) et échantillonnent leur RT d'entrée au binding 0. Elles ne
			// doivent PAS subir viewProj×model (sinon triangle déformé -> écran noir). On leur
			// installe un fixed-function PASS-THROUGH : position brute + sample input, + tonemap
			// ACES basique pour la passe Tonemap. Détecté via debugName ('PP_*').
			bool isFullscreen = false, isTonemap = false, isSSAO = false, isSkippablePP = false;
			if (desc.debugName && desc.debugName[0]) {
				const char *dn = desc.debugName;
				if (std::strncmp(dn, "PP_", 3) == 0)
					isFullscreen = true;
				if (std::strstr(dn, "Tonemap"))
					isTonemap = true;
				if (std::strstr(dn, "SSAO"))
					isSSAO = true; // SSAO brut (pas SSAOBlur -> copie)
				if (std::strstr(dn, "SSAOBlur"))
					isSSAO = false;
				// PERF : SSAO/SSAOBlur/Bloom sont INUTILISÉS par notre tonemap (qui n'échantillonne
				// que le HDR au binding 0). Ces ~14 passes plein-écran coûtent cher pour rien en
				// software → on les SKIP (rasterisation coupée). On garde Tonemap + FXAA (image finale).
				if (std::strstr(dn, "SSAO") || std::strstr(dn, "Bloom"))
					isSkippablePP = true;
			}
			if (isSkippablePP && hasSource && !hasCpuFn && !sh.vertFn && !sh.fragFn) {
				sh.genVertsFromID = true;
				sh.vertFn = [](const void *, uint32, const void *) -> NkVertexSoftware {
					NkVertexSoftware out{};
					out.position = {0.f, 0.f, 0.f, -1.f}; // clippé -> pas de rasterisation
					return out;
				};
				sh.fragFn = [](const NkVertexSoftware &, const void *, const void *) -> math::NkVec4 {
					return {0, 0, 0, 0};
				};
				NK_SW_LOG("Shader NkSL plein-ecran '%s' -> SKIP (inutilise en software, gain perf).\n",
						  desc.debugName ? desc.debugName : "?");
			}
			if (isFullscreen && !isSkippablePP && hasSource && !hasCpuFn && !sh.vertFn && !sh.fragFn) {
				sh.genVertsFromID = true; // triangle plein-écran synthétisé (tolère vdata==nullptr)
				NkSoftwareDevice *dev = this;
				auto rf = [](const uint8 *p, uint32 o) {
					float f;
					memcpy(&f, p + o, 4);
					return f;
				};
				sh.vertFn = [dev](const void *vdata, uint32 idx, const void *) -> NkVertexSoftware {
					float px, py, uu, vv;
					if (!vdata) {
						// Vertexless (gl_VertexID) : grand triangle couvrant l'écran.
						// idx 0->(uv 0,0) 1->(2,0) 2->(0,2) ; pos = uv*2-1 -> (-1,-1),(3,-1),(-1,3)
						uu = (idx == 1u) ? 2.f : 0.f;
						vv = (idx == 2u) ? 2.f : 0.f;
						px = uu * 2.f - 1.f;
						py = vv * 2.f - 1.f;
					} else {
						uint32 stride = dev->SwCurStride();
						if (stride == 0)
							stride = 56u; // NkVertex3D
						const uint8 *v = (const uint8 *)vdata + (uint64)idx * stride;
						auto g = [&](uint32 o, float def) -> float {
							if (o + 4u > stride)
								return def;
							float f;
							memcpy(&f, v + o, 4);
							return f;
						};
						px = g(0, 0.f);
						py = g(4, 0.f); // aPos.xy déjà en NDC
						uu = g(36, 0.f);
						vv = g(40, 0.f); // aUV (location 3, offset 36)
					}
					NkVertexSoftware out{};
					out.position = {px, py, 0.f, 1.f}; // pass-through (pas de transform)
					out.normal = {0.f, 0.f, 1.f};
					out.uv = {uu, vv};
					out.color = {1.f, 1.f, 1.f, 1.f};
					return out;
				};
				sh.fragFn = [dev, rf, isTonemap, isSSAO](const NkVertexSoftware &f, const void *,
														 const void *) -> math::NkVec4 {
					if (isSSAO)
						return {1.f, 1.f, 1.f, 1.f};				// facteur AO neutre (pas d'occlusion)
					const NkSWTexture *src = dev->SwGetTexAt(0, 0); // RT d'entrée au binding 0 (modèle aplati)
					if (!src)
						return {0.f, 0.f, 0.f, 1.f};
					// PERF : passe plein-écran 1:1 -> NEAREST (1 lecture) au lieu de Sample bilinéaire
					// (4 lectures + lerp). Tonemap/FXAA copient la RT à l'identique -> nearest exact.
					const uint32 sw = src->Width(0), shh = src->Height(0);
					int tx = (int)(f.uv.x * sw), ty = (int)(f.uv.y * shh);
					if (tx < 0)
						tx = 0;
					if (tx >= (int)sw)
						tx = (int)sw - 1;
					if (ty < 0)
						ty = 0;
					if (ty >= (int)shh)
						ty = (int)shh - 1;
					NkSWColor c = src->Read((uint32)tx, (uint32)ty, 0);
					if (!isTonemap)
						return {c.r, c.g, c.b, c.a}; // FXAA/Bloom : copie directe
					// ── BLOOM (approximation 1-passe, auto-contenu). La chaîne Dual-Kawase (12 passes)
					// est skippée en software ; à la place on échantillonne le HDR autour du pixel sur
					// 2 anneaux (16 taps nearest), on extrait la partie brillante (luma > seuil) et on
					// l'ajoute au HDR AVANT l'ACES → halo autour des point lights / hautes lumières.
					// N'a d'effet que grâce au RT float HDR (valeurs > 1). Toggle NK_SW_NOBLOOM=1.
					static const bool s_noBloom = []() {
						const char *e = std::getenv("NK_SW_NOBLOOM");
						return e && e[0] == '1';
					}();
					if (!s_noBloom) {
						auto readUV = [&](float u, float v) -> NkSWColor {
							int x = (int)(u * sw), y = (int)(v * shh);
							if (x < 0)
								x = 0;
							if (x >= (int)sw)
								x = (int)sw - 1;
							if (y < 0)
								y = 0;
							if (y >= (int)shh)
								y = (int)shh - 1;
							return src->Read((uint32)x, (uint32)y, 0);
						};
						const float TH = 2.2f; // seuil bright-pass (ne blooomer que les vraies hautes lumières)
						const float radii[2] = {0.006f, 0.014f};
						const float rw[2] = {1.0f, 0.5f};
						float br = 0.f, bg = 0.f, bb = 0.f, wsum = 0.f;
						for (int ri = 0; ri < 2; ++ri) {
							for (int i = 0; i < 8; ++i) {
								const float ang = ((float)i + (ri ? 0.5f : 0.f)) * 0.7853981634f;
								NkSWColor bc =
									readUV(f.uv.x + std::cos(ang) * radii[ri], f.uv.y + std::sin(ang) * radii[ri]);
								const float lum = bc.r * 0.299f + bc.g * 0.587f + bc.b * 0.114f;
								if (lum > TH) {
									const float k = (lum - TH) * rw[ri];
									br += bc.r * k;
									bg += bc.g * k;
									bb += bc.b * k;
									wsum += rw[ri];
								}
							}
						}
						if (wsum > 0.f) {
							const float inv = 1.f / wsum, strength = 0.45f;
							c.r += br * inv * strength;
							c.g += bg * inv * strength;
							c.b += bb * inv * strength;
						}
					}
					// Tonemap : ACES + exposure/gamma depuis les push constants PC[0]=(exposure,gamma,..).
					// Bornés à des plages saines : des push constants absentes/garbage sur-exposaient
					// le fond (clear sombre {0.05} -> lavande).
					float exposure = 1.f, gamma = 2.2f;
					if (const uint8 *pc = dev->SwPushData()) {
						exposure = rf(pc, 0);
						gamma = rf(pc, 4);
					}
					if (!(exposure > 0.05f && exposure < 8.f))
						exposure = 1.f;
					if (!(gamma > 1.0f && gamma < 3.0f))
						gamma = 2.2f;
					auto aces = [](float x) {
						const float a = 2.51f, b = 0.03f, c2 = 2.43f, d = 0.59f, e = 0.14f;
						float y = (x * (a * x + b)) / (x * (c2 * x + d) + e);
						return y < 0.f ? 0.f : (y > 1.f ? 1.f : y);
					};
					float r = aces(c.r * exposure), g = aces(c.g * exposure), b = aces(c.b * exposure);
					if (gamma > 0.001f) {
						const float ig = 1.f / gamma;
						r = std::pow(r, ig);
						g = std::pow(g, ig);
						b = std::pow(b, ig);
					}
					return {r, g, b, 1.f};
				};
				NK_SW_LOG("Shader NkSL plein-ecran '%s' -> fixed-function pass-through (sample input @b0%s).\n",
						  desc.debugName ? desc.debugName : "?", isTonemap ? " + tonemap ACES" : "");
			}

			// ── v4 Phase 5 (B) : SKYBOX ───────────────────────────────────────────────────
			// La skybox est un triangle plein-écran (gl_VertexID) rendu au FAR plane avec depth
			// LEQUAL + depthWrite=false : elle ne remplit QUE le fond (là où depth==1). Le
			// fixed-function 3D lui donnait une profondeur proche -> elle occultait la scène
			// (grand plan sombre). On force donc depth=1 (position z=w) + un ciel dégradé neutre.
			const bool isSkybox = (desc.debugName && std::strstr(desc.debugName, "Skybox"));
			if (isSkybox && hasSource && !hasCpuFn && !sh.vertFn && !sh.fragFn) {
				sh.genVertsFromID = true;
				NkSoftwareDevice *dev = this;
				sh.vertFn = [dev](const void *vdata, uint32 idx, const void *) -> NkVertexSoftware {
					float px, py, uu, vv;
					if (!vdata) {
						uu = (idx == 1u) ? 2.f : 0.f;
						vv = (idx == 2u) ? 2.f : 0.f;
						px = uu * 2.f - 1.f;
						py = vv * 2.f - 1.f;
					} else {
						uint32 st = dev->SwCurStride();
						if (st == 0)
							st = 56u;
						const uint8 *v = (const uint8 *)vdata + (uint64)idx * st;
						auto g = [&](uint32 o, float d) {
							if (o + 4u > st)
								return d;
							float f;
							memcpy(&f, v + o, 4);
							return f;
						};
						px = g(0, 0.f);
						py = g(4, 0.f);
						uu = g(36, 0.f);
						vv = g(40, 0.f);
					}
					NkVertexSoftware out{};
					out.position = {px, py, 1.f, 1.f}; // z=w -> depth=1 (far plane) : n'occulte rien
					out.normal = {0.f, 0.f, 1.f};
					out.uv = {uu, vv};
					out.color = {1.f, 1.f, 1.f, 1.f};
					return out;
				};
				sh.fragFn = [](const NkVertexSoftware &f, const void *, const void *) -> math::NkVec4 {
					// Ciel dégradé neutre (gris-bleu clair). uv.y : 0=bas/horizon, 1=haut/zénith.
					// Volontairement quasi-neutre (peu sensible au swap R/B en attendant son fix).
					float t = f.uv.y;
					if (t < 0.f)
						t = 0.f;
					if (t > 1.f)
						t = 1.f;
					float top = 0.62f, hor = 0.86f;
					float g = hor + (top - hor) * t;
					return {g * 0.92f, g * 0.96f, g, 1.f};
				};
				NK_SW_LOG("Shader NkSL 'Skybox' -> fixed-function ciel far-plane (non-occultant).\n");
			}

			// ── InfiniteGrid : grille de sol infinie. Triangle plein-écran + reconstruction de
			// rayon par pixel : on intersecte le rayon caméra avec le plan y=planeY et on dessine
			// cellules + lignes + axes. Rendu au far plane (depth=1) -> correctement occulté par
			// les objets opaques (depthTest LEQUAL). Push constants = GridPC (6 vec4).
			const bool isGrid = (desc.debugName && std::strstr(desc.debugName, "InfiniteGrid"));
			if (isGrid && hasSource && !hasCpuFn && !sh.vertFn && !sh.fragFn) {
				sh.genVertsFromID = true;
				sh.fragDepth = true; // depth = point d'intersection sol (coplanaire au sol)
				NkSoftwareDevice *dev = this;
				sh.vertFn = [dev](const void *vdata, uint32 idx, const void *) -> NkVertexSoftware {
					float px, py, uu, vv;
					if (!vdata) {
						uu = (idx == 1u) ? 2.f : 0.f;
						vv = (idx == 2u) ? 2.f : 0.f;
						px = uu * 2.f - 1.f;
						py = vv * 2.f - 1.f;
					} else {
						uint32 st = dev->SwCurStride();
						if (st == 0)
							st = 56u;
						const uint8 *v = (const uint8 *)vdata + (uint64)idx * st;
						auto g = [&](uint32 o, float d) {
							if (o + 4u > st)
								return d;
							float f;
							memcpy(&f, v + o, 4);
							return f;
						};
						px = g(0, 0.f);
						py = g(4, 0.f);
						uu = g(36, 0.f);
						vv = g(40, 0.f);
					}
					NkVertexSoftware out{};
					out.position = {px, py, 1.f, 1.f}; // far plane (depth=1) -> occulté par les objets
					out.normal = {0.f, 0.f, 1.f};
					out.uv = {uu, vv};
					out.color = {1.f, 1.f, 1.f, 1.f};
					return out;
				};
				sh.fragFn = [dev](const NkVertexSoftware &f, const void *, const void *) -> math::NkVec4 {
					static const bool s_nogrid = []() {
						const char *e = std::getenv("NK_SW_NOGRID");
						return e && e[0] == '1';
					}();
					if (s_nogrid)
						return {0.f, 0.f, 0.f, 0.f};			 // A/B perf : coût de la grille
					const uint8 *cam = dev->SwGetUBOBytes(0, 0); // CameraUBO
					const uint8 *pc = dev->SwPushData();		 // GridPC
					if (!cam)
						return {0.f, 0.f, 0.f, 0.f};
					auto rf = [](const uint8 *p, uint32 o) {
						float v;
						memcpy(&v, p + o, 4);
						return v;
					};
					// NDC du pixel (uv 0..1 -> NDC -1..1 ; uv.y=0 en haut).
					// NDC du pixel. Le rasterizer software mappe NDC y=+1 -> HAUT de l'écran, et
					// pour ce triangle plein-écran uv.y=1 est en haut -> ndcy = uv.y*2-1 (et NON
					// 1-uv.y*2, qui inversait le rayon en Y => grille vue « d'en dessous »).
					float ndcx = f.uv.x * 2.f - 1.f, ndcy = f.uv.y * 2.f - 1.f;
					// Rayon monde : origine = camPos (@256), direction via le point far reconstruit
					// (invViewProj @192, ndc z=+1). Robuste vis-à-vis de la convention NDC z.
					const float *ivp = (const float *)(cam + 192);
					const float *cpos = (const float *)(cam + 256);
					float pf[4];
					for (int i = 0; i < 4; ++i)
						pf[i] =
							ivp[0 * 4 + i] * ndcx + ivp[1 * 4 + i] * ndcy + ivp[2 * 4 + i] * 1.f + ivp[3 * 4 + i] * 1.f;
					if (fabsf(pf[3]) < 1e-9f)
						return {0, 0, 0, 0};
					float ox = cpos[0], oy = cpos[1], oz = cpos[2];
					float fx = pf[0] / pf[3], fy = pf[1] / pf[3], fz = pf[2] / pf[3];
					float dx = fx - ox, dy = fy - oy, dz = fz - oz;
					const float planeY = pc ? rf(pc, 80) : 0.f; // extra.x
					if (fabsf(dy) < 1e-6f)
						return {0, 0, 0, 0};
					float t = (planeY - oy) / dy;
					if (t <= 0.f)
						return {0, 0, 0, 0};				  // plan derrière / au-dessus -> ciel
					float wx = ox + dx * t, wz = oz + dz * t; // point d'intersection sol
					// Profondeur du point d'intersection (viewProj @128) -> depth [0,1] pour le
					// depth-test : la grille devient coplanaire au sol et est occultée par les objets.
					{
						const float *vp = (const float *)(cam + 128);
						float cz = vp[0 * 4 + 2] * wx + vp[1 * 4 + 2] * planeY + vp[2 * 4 + 2] * wz + vp[3 * 4 + 2];
						float cw = vp[0 * 4 + 3] * wx + vp[1 * 4 + 3] * planeY + vp[2 * 4 + 3] * wz + vp[3 * 4 + 3];
						if (fabsf(cw) > 1e-9f) {
							float d = (cz / cw) * 0.5f + 0.5f - 0.0015f; // biais vers la caméra (anti z-fight sol)
							swraster::tl_fragDepth = d < 0.f ? 0.f : (d > 1.f ? 1.f : d);
							swraster::tl_fragDepthSet = true;
						}
					}
					// Paramètres grille (défauts raisonnables si pas de push const).
					float cellSize = pc ? rf(pc, 64) : 1.f;
					float majorEvery = pc ? rf(pc, 68) : 10.f;
					float fadeEnd = pc ? rf(pc, 76) : 60.f;
					if (cellSize < 1e-3f)
						cellSize = 1.f;
					if (majorEvery < 1.f)
						majorEvery = 10.f;
					math::NkVec4 lineCol = pc ? math::NkVec4{rf(pc, 0), rf(pc, 4), rf(pc, 8), rf(pc, 12)}
											  : math::NkVec4{0.8f, 0.8f, 0.8f, 1.f};
					math::NkVec4 cellCol = pc ? math::NkVec4{rf(pc, 16), rf(pc, 20), rf(pc, 24), rf(pc, 28)}
											  : math::NkVec4{0.55f, 0.55f, 0.58f, 0.6f};
					math::NkVec4 axXCol = pc ? math::NkVec4{rf(pc, 32), rf(pc, 36), rf(pc, 40), rf(pc, 44)}
											 : math::NkVec4{0.85f, 0.25f, 0.25f, 1.f};
					math::NkVec4 axZCol = pc ? math::NkVec4{rf(pc, 48), rf(pc, 52), rf(pc, 56), rf(pc, 60)}
											 : math::NkVec4{0.25f, 0.4f, 0.85f, 1.f};
					// Distance à la ligne la plus proche (largeur world proportionnelle à la distance
					// pour garder ~une largeur écran constante ; pas de dérivées en software).
					float dist = t;
					if (dist < 0.f)
						dist = 0.f;
					float lw = 0.02f * dist * cellSize / 20.f;
					if (lw < 0.008f * cellSize)
						lw = 0.008f * cellSize;
					auto lineFactor = [&](float cs) -> float {
						float ax = fabsf(wx / cs - math::NkFloor(wx / cs + 0.5f)) * cs;
						float az = fabsf(wz / cs - math::NkFloor(wz / cs + 0.5f)) * cs;
						float d = ax < az ? ax : az;
						return 1.f - math::NkClamp(d / lw, 0.f, 1.f);
					};
					float minorL = lineFactor(cellSize);
					float majorL = lineFactor(cellSize * majorEvery);
					// Fade distance.
					float fade = 1.f - math::NkClamp(dist / fadeEnd, 0.f, 1.f);
					if (fade <= 0.f)
						return {0, 0, 0, 0};
					// Composition : cellule (fond) -> lignes mineures -> majeures -> axes.
					math::NkVec4 col = cellCol;
					if (minorL > 0.01f)
						col = {lineCol.x, lineCol.y, lineCol.z, math::NkMax(col.w, lineCol.w * minorL)};
					if (majorL > 0.01f)
						col = {lineCol.x, lineCol.y, lineCol.z, math::NkMax(col.w, lineCol.w * majorL)};
					float axw = lw * 1.5f;
					if (fabsf(wx) < axw)
						col = {axZCol.x, axZCol.y, axZCol.z, math::NkMax(col.w, axZCol.w)}; // axe Z (x=0)
					if (fabsf(wz) < axw)
						col = {axXCol.x, axXCol.y, axXCol.z, math::NkMax(col.w, axXCol.w)}; // axe X (z=0)
					col.w *= fade;
					return col;
				};
				NK_SW_LOG("Shader NkSL 'InfiniteGrid' -> fixed-function grille sol (ray-plane).\n");
			}

			// ── DebugLine / DebugLineOverlay : géométrie de debug (axes, gizmo) au format LIGNE
			// (pos vec3 @0 + couleur vec4 @12, stride 28). Le rasterizer software ne gère pas la
			// topologie LINE : il remplissait les « lignes » en gros triangles pleins (les axes
			// X rouge / Z bleu devenaient d'énormes bandes occultant la scène — d'abord magenta
			// via le fixed-function 3D). En attendant une vraie rasterisation de lignes, on NE
			// dessine PAS le debug en software (sommet clippé). La scène reste dégagée.
			// ── Passe SHADOW (rendu depth des casters dans le shadow atlas VSM). Maintenant que le
			// rasterizer software gère le VIEWPORT (chaque slot rasterise dans son tileRect au lieu
			// de tout l'atlas 4096²) ET que le fragment géométrie échantillonne l'atlas (ombres
			// portées), on RÉTABLIT ce rendu. Le FBO est depth-only (colorBuf=null) : le rasterizer
			// écrit seulement la depth, sans appeler le fragFn (chemin `depthOnly`). Sommet :
			// clip = lightVP(push const @0) · model(ObjUBO set1,b1 @0) · localPos. depthRemap=1 en
			// software (renderMatrix en [-1,1]) → Project mappe *0.5+0.5, cohérent avec le sampling.
			//
			// Le shader INSTANCIÉ ("ShadowInstanced") reste SKIP : l'instancing n'est pas géré en
			// software (le vertFn ne reçoit pas gl_InstanceID), donc les N cubes se rendraient tous à
			// l'origine (model=identité, offset par instance ignoré) → un blob d'ombre parasite. On
			// le clippe. Les casters NON-instanciés (sphères, colonnes, cube central) passent par
			// "Shadow_DepthOnly" (RenderShadowPass itère mShadowCasters avec un ObjUBO par caster).
			const bool isShadowInst = (desc.debugName && std::strstr(desc.debugName, "ShadowInstanced"));
			const bool isShadowPass = (desc.debugName && std::strstr(desc.debugName, "Shadow"));
			if (isShadowPass && hasSource && !hasCpuFn && !sh.vertFn && !sh.fragFn) {
				if (isShadowInst) {
					// Ombres des casters INSTANCIÉS (cubes) : le pass shadow instancié rend n instances
					// en 1 draw. model par instance = InstanceUBO(set1,b4) @ instIdx*64 (mat4 col-major) ;
					// l'ObjectUBO(1,1) est l'identité (le VS GPU fait uObj.model·inst[id]·pos). On indexe
					// via SwCurInstance() ; ExecuteDraw*Fast re-génère les sommets par instance grâce à
					// usesInstancing=true. clip = lightVP(pushConst@0) · instModel · localPos.
					NkSoftwareDevice *dev = this;
					sh.usesInstancing = true;
					sh.vertFn = [dev](const void *vdata, uint32 idx, const void *) -> NkVertexSoftware {
						uint32 stride = dev->SwCurStride();
						if (stride == 0)
							stride = 12u;
						const uint8 *v = (const uint8 *)vdata + (uint64)idx * stride;
						float px = 0.f, py = 0.f, pz = 0.f;
						if (stride >= 12u) {
							memcpy(&px, v, 4);
							memcpy(&py, v + 4, 4);
							memcpy(&pz, v + 8, 4);
						}
						float wx = px, wy = py, wz = pz, ww = 1.f;
						if (const uint8 *inst = dev->SwGetUBOBytes(1, 4)) { // InstanceUBO
							const float *m = (const float *)(inst + (uint64)dev->SwCurInstance() * 64u);
							wx = m[0] * px + m[4] * py + m[8] * pz + m[12];
							wy = m[1] * px + m[5] * py + m[9] * pz + m[13];
							wz = m[2] * px + m[6] * py + m[10] * pz + m[14];
							ww = m[3] * px + m[7] * py + m[11] * pz + m[15];
						}
						float cx = wx, cy = wy, cz = wz, cw = ww;
						if (const uint8 *pc = dev->SwPushData()) { // lightVP
							const float *L = (const float *)pc;
							cx = L[0] * wx + L[4] * wy + L[8] * wz + L[12] * ww;
							cy = L[1] * wx + L[5] * wy + L[9] * wz + L[13] * ww;
							cz = L[2] * wx + L[6] * wy + L[10] * wz + L[14] * ww;
							cw = L[3] * wx + L[7] * wy + L[11] * wz + L[15] * ww;
						}
						NkVertexSoftware out{};
						out.position = {cx, cy, cz, cw};
						return out;
					};
					sh.fragFn = [](const NkVertexSoftware &, const void *, const void *) -> math::NkVec4 {
						return {0, 0, 0, 1};
					};
					NK_SW_LOG("Shader NkSL '%s' -> fixed-function depth-only INSTANCIE (ombres cubes).\n",
							  desc.debugName ? desc.debugName : "ShadowInstanced");
				} else {
					NkSoftwareDevice *dev = this;
					sh.vertFn = [dev](const void *vdata, uint32 idx, const void *) -> NkVertexSoftware {
						uint32 stride = dev->SwCurStride();
						if (stride == 0)
							stride = 12u;
						const uint8 *v = (const uint8 *)vdata + (uint64)idx * stride;
						float px = 0.f, py = 0.f, pz = 0.f;
						if (stride >= 12u) {
							memcpy(&px, v, 4);
							memcpy(&py, v + 4, 4);
							memcpy(&pz, v + 8, 4);
						}
						// model (ObjUBO set1,b1 @0) : localPos -> worldPos
						float wx = px, wy = py, wz = pz, ww = 1.f;
						if (const uint8 *obj = dev->SwGetUBOBytes(1, 1)) {
							const float *m = (const float *)obj;
							wx = m[0] * px + m[4] * py + m[8] * pz + m[12];
							wy = m[1] * px + m[5] * py + m[9] * pz + m[13];
							wz = m[2] * px + m[6] * py + m[10] * pz + m[14];
							ww = m[3] * px + m[7] * py + m[11] * pz + m[15];
						}
						// lightVP (push const @0) : worldPos -> clip lumière
						float cx = wx, cy = wy, cz = wz, cw = ww;
						if (const uint8 *pc = dev->SwPushData()) {
							const float *L = (const float *)pc;
							cx = L[0] * wx + L[4] * wy + L[8] * wz + L[12] * ww;
							cy = L[1] * wx + L[5] * wy + L[9] * wz + L[13] * ww;
							cz = L[2] * wx + L[6] * wy + L[10] * wz + L[14] * ww;
							cw = L[3] * wx + L[7] * wy + L[11] * wz + L[15] * ww;
						}
						NkVertexSoftware out{};
						out.position = {cx, cy, cz, cw};
						return out;
					};
					sh.fragFn = [](const NkVertexSoftware &, const void *, const void *) -> math::NkVec4 {
						return {0, 0, 0, 1};
					};
					NK_SW_LOG("Shader NkSL '%s' -> fixed-function depth-only (rendu atlas d'ombre VSM).\n",
							  desc.debugName ? desc.debugName : "Shadow");
				}
			}

			const bool isDebugLine = (desc.debugName && std::strstr(desc.debugName, "DebugLine"));
			if (isDebugLine && hasSource && !hasCpuFn && !sh.vertFn && !sh.fragFn) {
				sh.vertFn = [](const void *, uint32, const void *) -> NkVertexSoftware {
					NkVertexSoftware out{};
					out.position = {0.f, 0.f, 0.f, -1.f}; // w<0 -> clippé
					return out;
				};
				sh.fragFn = [](const NkVertexSoftware &, const void *, const void *) -> math::NkVec4 {
					return {0.f, 0.f, 0.f, 0.f};
				};
				NK_SW_LOG("Shader NkSL '%s' -> non dessine en software (lignes debug, topologie LINE non geree).\n",
						  desc.debugName ? desc.debugName : "DebugLine");
			}

			// ── Render2D / overlay / texte : quads 2D. Format aPos(vec2@0) aUV(vec2@8)
			// aColor(uint@16, RGBA packé) aFlags(uint@20), stride 24. gl_Position = ortho(push
			// const mat4 @0) × pos. FS : flag2=texturé (atlas @binding0), flag1=texte (couverture
			// = atlas.a × couleur), sinon quad plein = couleur. Sans ce handler, l'overlay/HUD
			// était rendu par le fixed-function 3D (format incompatible) -> cassé.
			const bool isR2D =
				(desc.debugName && (std::strstr(desc.debugName, "Render2D") || std::strstr(desc.debugName, "Overlay")));
			if (isR2D && hasSource && !hasCpuFn && !sh.vertFn && !sh.fragFn) {
				NkSoftwareDevice *dev = this;
				sh.vertFn = [dev](const void *vdata, uint32 idx, const void *) -> NkVertexSoftware {
					uint32 stride = dev->SwCurStride();
					if (stride == 0)
						stride = 24u;
					const uint8 *v = (const uint8 *)vdata + (uint64)idx * stride;
					auto gf = [&](uint32 o, float d) {
						if (o + 4u > stride)
							return d;
						float f;
						memcpy(&f, v + o, 4);
						return f;
					};
					float px = gf(0, 0.f), py = gf(4, 0.f), uu = gf(8, 0.f), vv = gf(12, 0.f);
					uint32 col = 0, flg = 0;
					if (16u + 4u <= stride)
						memcpy(&col, v + 16, 4);
					if (20u + 4u <= stride)
						memcpy(&flg, v + 20, 4);
					float cr = (col & 0xFFu) / 255.f, cg = ((col >> 8) & 0xFFu) / 255.f,
						  cb = ((col >> 16) & 0xFFu) / 255.f, ca = ((col >> 24) & 0xFFu) / 255.f;
					// ortho (mat4 column-major) dans les push constants @0.
					float clip[4] = {px, py, 0.f, 1.f};
					if (const uint8 *pc = dev->SwPushData()) {
						const float *m = (const float *)pc;
						clip[0] = m[0] * px + m[4] * py + m[12];
						clip[1] = m[1] * px + m[5] * py + m[13];
						clip[2] = m[2] * px + m[6] * py + m[14];
						clip[3] = m[3] * px + m[7] * py + m[15];
					}
					NkVertexSoftware out{};
					out.position = {clip[0], clip[1], clip[2], clip[3]};
					out.uv = {uu, vv};
					out.color = {cr, cg, cb, ca};
					out.attrs[0] = (float)flg;
					out.attrCount = 1; // flags (flat)
					return out;
				};
				sh.fragFn = [dev](const NkVertexSoftware &f, const void *, const void *) -> math::NkVec4 {
					const uint32 flg = (uint32)(f.attrs[0] + 0.5f);
					float r = f.color.r, g = f.color.g, b = f.color.b, a = f.color.a;
					if (flg & 2u) { // texturé (atlas @binding0)
						const NkSWTexture *at = dev->SwGetTexAt(0, 0);
						if (at && !at->mips.Empty()) {
							NkSWColor t = at->Sample(f.uv.x, f.uv.y);
							if (flg & 1u) {
								a *= t.a;
							} // texte : couverture = alpha atlas
							else {
								r *= t.r;
								g *= t.g;
								b *= t.b;
								a *= t.a;
							} // quad texturé
						}
					}
					if (a < 0.01f)
						return {0.f, 0.f, 0.f, 0.f}; // discard (alpha 0 -> blend no-op)
					return {r, g, b, a};
				};
				NK_SW_LOG("Shader NkSL '%s' -> fixed-function 2D (overlay/texte, ortho+atlas).\n",
						  desc.debugName ? desc.debugName : "Render2D");
			}

			if (hasSource && !hasCpuFn && !sh.vertFn && !sh.fragFn) {
				NkSoftwareDevice *dev = this;
				auto rf = [](const uint8 *p, uint32 o) {
					float f;
					memcpy(&f, p + o, 4);
					return f;
				};
				auto mulCM = [](const float *m, float x, float y, float z, float w, float *o) {
					o[0] = m[0] * x + m[4] * y + m[8] * z + m[12] * w;
					o[1] = m[1] * x + m[5] * y + m[9] * z + m[13] * w;
					o[2] = m[2] * x + m[6] * y + m[10] * z + m[14] * w;
					o[3] = m[3] * x + m[7] * y + m[11] * z + m[15] * w;
				};
				sh.vertFn = [dev, rf, mulCM](const void *vdata, uint32 idx, const void *) -> NkVertexSoftware {
					uint32 stride = dev->SwCurStride();
					if (stride == 0)
						stride = 12u;
					const uint8 *v = (const uint8 *)vdata + (uint64)idx * stride;
					// Lecture BORNÉE par le stride réel (évite tout OOB). Layout NKRenderer :
					// aPos@0 aNormal@12 aTangent@24 aUV@36 aUV2@44 aColor@52.
					auto g = [&](uint32 o, float def) -> float {
						// Lit un flottant, ou la valeur par défaut hors du sommet.
						return (o + 4u <= stride) ? rf(v, o) : def;
					};
					const float px = g(0, 0.f), py = g(4, 0.f), pz = g(8, 0.f);
					const float nx = g(12, 0.f), ny = g(16, 0.f), nz = g(20, 1.f);
					const float uu = g(36, 0.f), vv = g(40, 0.f);
					// Couleur : NkVertex3D (stride 56) la stocke PACKÉE en uint RGBA @52 (4 octets),
					// PAS en vec4 float. La lire comme float donnait un bitpattern d'uint interprété
					// en float = NaN (ex. blanc 0xFFFFFFFF) -> albédo NaN -> canal rouge tué (sol/objets
					// cyan). On la DÉPAQUÈTE. (Le format 68 o à vec4 float n'est pas utilisé ici.)
					float cr = 1.f, cg = 1.f, cb = 1.f, ca = 1.f;
					if (52u + 4u <= stride) {
						uint32 col;
						memcpy(&col, v + 52, 4);
						cr = (col & 0xFFu) / 255.f;
						cg = ((col >> 8) & 0xFFu) / 255.f;
						cb = ((col >> 16) & 0xFFu) / 255.f;
						ca = ((col >> 24) & 0xFFu) / 255.f;
					}

					const uint8 *cam = dev->SwGetUBOBytes(0, 0); // CameraUBO (set0,binding0)
					const uint8 *obj =
						dev->SwGetUBOBytes(1, 1); // ObjectUBO (set1,binding1 : NKRenderer BindUniformBuffer(os,1,...))
					float world[4] = {px, py, pz, 1.f};
					float wnx = nx, wny = ny, wnz = nz;
					if (obj) {
						const float *model = (const float *)(obj + 0);
						mulCM(model, px, py, pz, 1.f, world);
						wnx = model[0] * nx + model[4] * ny + model[8] * nz;
						wny = model[1] * nx + model[5] * ny + model[9] * nz;
						wnz = model[2] * nx + model[6] * ny + model[10] * nz;
					}
					float clip[4] = {world[0], world[1], world[2], 1.f};
					if (cam) {
						const float *vp = (const float *)(cam + 128);
						mulCM(vp, world[0], world[1], world[2], world[3], clip);
					}

					NkVertexSoftware out{};
					out.position = {clip[0], clip[1], clip[2], clip[3]};
					out.normal = {wnx, wny, wnz};
					out.uv = {uu, vv};
					out.color = {cr, cg, cb, ca};
					out.attrs[0] = world[0];
					out.attrs[1] = world[1];
					out.attrs[2] = world[2];
					out.attrCount = 3; // pos monde -> vue (spéculaire)
					return out;
				};
				sh.fragFn = [dev, rf](const NkVertexSoftware &f, const void *, const void *) -> math::NkVec4 {
					// PERF : résout les bindings UNE FOIS PAR DRAW (pas par pixel). Les pointeurs UBO/texture
					// sont constants pendant la rasterisation d'un draw ; SwBindGen() n'est incrémenté qu'au
					// changement de descriptor set (donc ~1×/objet). Sur le grand sol (~900k px) on passait
					// ~6 lookups (map/scan) PAR PIXEL → désormais 1 comparaison de génération par pixel.
					struct FragBind {
							uint64 gen;
							const uint8 *obj, *cam, *lu, *su;
							const NkSWTexture *alb, *atlas;
					};
					static thread_local FragBind fb{~0ull, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr};
					const uint64 bgen = dev->SwBindGen();
					if (fb.gen != bgen) {
						fb.gen = bgen;
						fb.obj = dev->SwGetUBOBytes(1, 1);	// ObjectUBO (model/tint/metal/rough)
						fb.cam = dev->SwGetUBOBytes(0, 0);	// CameraUBO (camPos @256)
						fb.lu = dev->SwGetUBOBytes(0, 2);	// LightsUBO
						fb.su = dev->SwGetUBOBytes(0, 3);	// ShadowSlots UBO
						fb.alb = dev->SwFindTexInSet(2, 1); // albedo
						fb.atlas = dev->SwFindTexInSet(0, 11);
						if (!fb.atlas)
							fb.atlas = dev->SwFindTexInSet(0, 12);
					}
					float nx = f.normal.x, ny = f.normal.y, nz = f.normal.z;
					const float len = std::sqrt(nx * nx + ny * ny + nz * nz);
					if (len > 1e-6f) {
						nx /= len;
						ny /= len;
						nz /= len;
					}
					// ── Albédo = vertex color × tint (+ texture) ; matériau metallic/roughness ──
					float cr = f.color.r, cg = f.color.g, cb = f.color.b, ca = f.color.a;
					float metal = 0.f, rough = 0.5f;
					if (const uint8 *obj = fb.obj) { // tint @128, metallic @144, roughness @148
						cr *= rf(obj, 128);
						cg *= rf(obj, 132);
						cb *= rf(obj, 136);
						ca *= rf(obj, 140);
						metal = rf(obj, 144);
						rough = rf(obj, 148);
						if (!(metal >= 0.f && metal <= 1.f))
							metal = 0.f;
						if (!(rough > 0.f && rough <= 1.f))
							rough = 0.5f;
					}
					if (const NkSWTexture *alb = fb.alb) { // albedo (match exact set2,b1)
						if (!alb->mips.Empty()) {
							const uint32 w = alb->Width(0), h = alb->Height(0), bpp = alb->Bpp();
							float su = f.uv.x - std::floor(f.uv.x), sv = f.uv.y - std::floor(f.uv.y);
							int tx = (int)(su * w), ty = (int)(sv * h);
							if (tx < 0)
								tx = 0;
							if (tx >= (int)w)
								tx = (int)w - 1;
							if (ty < 0)
								ty = 0;
							if (ty >= (int)h)
								ty = (int)h - 1;
							const uint8 *tp = alb->mips[0].Data() + ((uint32)ty * w + (uint32)tx) * bpp;
							if (bpp >= 3) {
								cr *= tp[0] / 255.f;
								cg *= tp[1] / 255.f;
								cb *= tp[2] / 255.f;
							}
						}
					}
					// Direction de vue (depuis camPos @256).
					float vx = 0.f, vy = 0.f, vz = 1.f;
					if (const uint8 *cam = fb.cam) {
						const float *cp = (const float *)(cam + 256);
						vx = cp[0] - f.attrs[0];
						vy = cp[1] - f.attrs[1];
						vz = cp[2] - f.attrs[2];
						float vl = std::sqrt(vx * vx + vy * vy + vz * vz);
						if (vl > 1e-6f) {
							vx /= vl;
							vy /= vl;
							vz /= vl;
						}
					}
					const float kd = 1.f - 0.7f * metal;
					const float f0 = 0.04f;
					const float shin = 4.f + 180.f * (1.f - rough) * (1.f - rough);
					// ── Éclairage : VRAIES lumières du LightsUBO (set0,binding2). Layout :
					//    pos[32]@0 {xyz,type}, color[32]@512 {rgb,intensity}, dir[32]@1024 {xyz,range},
					//    angles[32]@1536 {cosInner,cosOuter,shadow,cookie}, count@2048.
					//    directionnelle(type0) L=-dir ; point(1)/spot(2) L=pos-worldPos + atténuation.
					// Ambiant HÉMISPHÉRIQUE (approx IBL) : ciel (normale vers le haut) légèrement
					// bleuté, sol (vers le bas) sombre et chaud — plus naturel que le plat 0.20.
					const float up = ny * 0.5f + 0.5f; // world normal.y -> [0,1]
					const float ambR = 0.10f + (0.30f - 0.10f) * up;
					const float ambG = 0.10f + (0.34f - 0.10f) * up;
					const float ambB = 0.09f + (0.42f - 0.09f) * up;
					float litR = cr * ambR, litG = cg * ambG, litB = cb * ambB;
					// ── Ombres portées VSM : slots UBO @(0,3), atlas depth D32 @(0,11). Le fragment
					// se projette dans le(s) slot(s) de la lumière via shadowMatrix (==renderMatrix),
					// échantillonne l'atlas et compare la profondeur (PCF 3×3). depthRemap=1 en
					// software → fragD = ndcz*0.5+0.5 (idem Project côté rasterizer). Retourne un
					// facteur [0,1] (1=éclairé, 0=ombre). Voir NkVirtualShadowMaps (layout std140).
					const uint8 *su = fb.su;
					const NkSWTexture *atlas = fb.atlas;
					static const bool s_noShadow = []() {
						const char *e = std::getenv("NK_SW_NOSHADOW");
						return e && e[0] == '1';
					}(); // diag perf
					const bool hasShadows = !s_noShadow && su && atlas && !atlas->mips.Empty();
					// ndl = N·L de la lumière (pour le slope bias). Parité GPU : biais normal (offset
					// le long de N, côté récepteur) + biais de profondeur slope-scaled (÷ N·L).
					auto sampleShadow = [&](int lightIdx, float ndl) -> float {
						if (!hasShadows || lightIdx < 0 || lightIdx >= 32)
							return 1.f;
						const float *gcfg = (const float *)(su + 28928u);	// .x=numSlots .z=depthRemap
						const float *biasP = (const float *)(su + 28944u);	// .x=shadowBias .y=normalBias
						const float *firstA = (const float *)(su + 28672u); // firstSlotPerLight (packé vec4)
						const float *countA = (const float *)(su + 28800u); // slotCountPerLight
						const int numSlots = (int)gcfg[0];
						if (numSlots <= 0)
							return 1.f;
						const float depthRemap = gcfg[2];
						const int first = (int)firstA[lightIdx];
						const int count = (int)countA[lightIdx];
						if (first < 0 || count <= 0)
							return 1.f;
						// Biais de profondeur SLOPE-SCALED : plus la surface est rasante (N·L faible),
						// plus l'écart de profondeur par texel est grand → biais ∝ 1/(N·L), borné.
						const float shBias0 = (biasP[0] > 0.f) ? biasP[0] : 0.0005f;
						const float invNdl = 1.f / (ndl > 0.15f ? ndl : 0.15f); // borné (anti sur-biais rasant)
						const float sbias = shBias0 * invNdl;
						// Biais NORMAL en TEXELS du tile (parité GPU, cf. NkShadowTexelWorld
						// dans NkShadowAtlas.glsli) : converti en unités monde PAR SLOT,
						// via la taille réelle du texel. L'ancienne constante monde était
						// juste pour la cascade lointaine et 10-100x trop grande pour la
						// proche — l'ombre ne touchait plus le pied des objets.
						const float nBiasTexels = (biasP[1] > 0.f) ? biasP[1] : 0.f;
						const uint32 aw = atlas->Width(0), ah = atlas->Height(0);
						const float *ad = (const float *)atlas->mips[0].Data();
						for (int s = 0; s < count; ++s) {
							const int slot = first + s;
							if (slot < 0 || slot >= numSlots)
								continue;
							const float *sm = (const float *)(su + (uint32)slot * 112u); // shadowMatrix @0
							const float *tuv =
								(const float *)(su + (uint32)slot * 112u + 64u); // tileUV @64 (minU,minV,maxU,maxV)
							// Taille monde du texel de CE slot : ligne 0 (clip.x) → sa norme
							// vaut 2/largeur monde du tile ; ligne 3 (clip.w) → 1 en ortho,
							// profondeur lumière en perspective (le texel y grandit avec la
							// distance). Calculée sur le point NON biaisé.
							const float sxr = std::sqrt(sm[0] * sm[0] + sm[4] * sm[4] + sm[8] * sm[8]);
							float wr = sm[3] * f.attrs[0] + sm[7] * f.attrs[1] + sm[11] * f.attrs[2] + sm[15];
							if (wr < 0.f)
								wr = -wr;
							float tilePx = (tuv[2] - tuv[0]) * (float)aw;
							if (tilePx < 1.f)
								tilePx = 1.f;
							const float texelW =
								2.f * (wr > 1e-4f ? wr : 1e-4f) / ((sxr > 1e-6f ? sxr : 1e-6f) * tilePx);
							const float nBias = nBiasTexels * texelW;
							const float wpx = f.attrs[0] + nx * nBias, wpy = f.attrs[1] + ny * nBias,
										wpz = f.attrs[2] + nz * nBias;
							float qx = sm[0] * wpx + sm[4] * wpy + sm[8] * wpz + sm[12];
							float qy = sm[1] * wpx + sm[5] * wpy + sm[9] * wpz + sm[13];
							float qz = sm[2] * wpx + sm[6] * wpy + sm[10] * wpz + sm[14];
							float qw = sm[3] * wpx + sm[7] * wpy + sm[11] * wpz + sm[15];
							if (qw <= 1e-6f)
								continue;
							const float ndcx = qx / qw, ndcy = qy / qw, ndcz = qz / qw;
							if (ndcx < -1.f || ndcx > 1.f || ndcy < -1.f || ndcy > 1.f)
								continue; // hors de ce slot -> cascade suivante
							float fragD = (depthRemap > 0.5f) ? (ndcz * 0.5f + 0.5f) : ndcz;
							if (fragD < 0.f || fragD > 1.f)
								continue;
							const float u = tuv[0] + (ndcx * 0.5f + 0.5f) * (tuv[2] - tuv[0]);
							const float vv =
								tuv[1] + (ndcy * 0.5f + 0.5f) * (tuv[3] - tuv[1]); // software : pas de Y-flip
							// PCF. Défaut = 3×3 (9 taps, pénombre douce). Mesuré : le nombre de taps
							// n'est PAS le goulot (3×3 ~283ms vs 2×2 ~309ms = bruit de mesure ±40ms ;
							// le coût par pixel est dominé par le fragment 3D d'éclairage, pas par le
							// sampling d'ombre). On garde donc le 3×3 (meilleure qualité, perf neutre).
							// Toggle : NK_SW_PCF=2 sélectionne un 2×2 bilinéaire (4 taps, plus dur).
							auto tap = [&](int ax, int ay) -> float {
								if (ax < 0 || ay < 0 || ax >= (int)aw || ay >= (int)ah)
									return 1.f; // hors tuile => éclairé
								return (fragD - sbias > ad[(uint32)ay * aw + (uint32)ax]) ? 0.f : 1.f;
							};
							static const bool s_pcf2 = []() {
								const char *e = std::getenv("NK_SW_PCF");
								return e && e[0] == '2';
							}();
							if (s_pcf2) { // 2×2 bilinéaire (expérimental, bords plus durs)
								const float fx = u * (float)aw - 0.5f, fy = vv * (float)ah - 0.5f;
								const int x0 = (int)std::floor(fx), y0 = (int)std::floor(fy);
								const float wx = fx - (float)x0, wy = fy - (float)y0;
								const float s00 = tap(x0, y0), s10 = tap(x0 + 1, y0);
								const float s01 = tap(x0, y0 + 1), s11 = tap(x0 + 1, y0 + 1);
								return (s00 * (1.f - wx) + s10 * wx) * (1.f - wy) + (s01 * (1.f - wx) + s11 * wx) * wy;
							}
							const int cx = (int)(u * (float)aw), cy = (int)(vv * (float)ah); // 3×3 (défaut)
							float acc = 0.f;
							for (int dy = -1; dy <= 1; ++dy)
								for (int dx = -1; dx <= 1; ++dx)
									acc += tap(cx + dx, cy + dy);
							return acc * (1.f / 9.f);
						}
						return 1.f; // aucun slot ne couvre ce fragment -> éclairé
					};
					const uint8 *lu = fb.lu;
					int lcount = lu ? *(const int *)(lu + 2048) : 0;
					if (lcount < 0)
						lcount = 0;
					if (lcount > 8)
						lcount = 8;
					for (int i = 0; i < lcount; ++i) {
						const float *P = (const float *)(lu + (uint32)i * 16u);
						const float *C = (const float *)(lu + 512u + (uint32)i * 16u);
						const float *D = (const float *)(lu + 1024u + (uint32)i * 16u);
						const int type = (int)P[3];
						float Lx, Ly, Lz, att = 1.f;
						if (type == 0) {
							Lx = -D[0];
							Ly = -D[1];
							Lz = -D[2];
						} else {
							Lx = P[0] - f.attrs[0];
							Ly = P[1] - f.attrs[1];
							Lz = P[2] - f.attrs[2];
							float dist = std::sqrt(Lx * Lx + Ly * Ly + Lz * Lz);
							if (dist > 1e-4f) {
								Lx /= dist;
								Ly /= dist;
								Lz /= dist;
							}
							float range = D[3];
							if (range < 1e-3f)
								range = 25.f;
							att = 1.f - dist / range;
							if (att < 0.f)
								att = 0.f;
							att *= att;
							if (type == 2) {
								const float *A = (const float *)(lu + 1536u + (uint32)i * 16u);
								float th = Lx * (-D[0]) + Ly * (-D[1]) + Lz * (-D[2]);
								float k = (th - A[1]) / (A[0] - A[1] + 1e-4f);
								if (k < 0)
									k = 0;
								if (k > 1)
									k = 1;
								att *= k;
							}
						}
						{
							float ll = std::sqrt(Lx * Lx + Ly * Ly + Lz * Lz);
							if (ll > 1e-6f) {
								Lx /= ll;
								Ly /= ll;
								Lz /= ll;
							}
						}
						float ndl = nx * Lx + ny * Ly + nz * Lz;
						if (ndl < 0.f)
							ndl = 0.f;
						float inten = C[3];
						if (!(inten > 0.f))
							inten = 1.f;
						// Ombre portée : atténue la contribution DIRECTE (diffus+spéc), pas l'ambiant.
						// PERF : n'échantillonne l'atlas (PCF) que pour les fragments FACE à la lumière
						// (ndl>0) — sinon la contribution directe est nulle et l'ombre n'a aucun effet.
						// Diag : NK_SW_SHADOW_NODIR=1 coupe l'ombre de la directionnelle (isole point/spot).
						static const bool s_noDirSh = []() {
							const char *e = std::getenv("NK_SW_SHADOW_NODIR");
							return e && e[0] == '1';
						}();
						if (ndl > 0.f && !(s_noDirSh && type == 0))
							inten *= sampleShadow(i, ndl);
						float lr = C[0] * inten * att, lg = C[1] * inten * att, lb = C[2] * inten * att;
						// diffus
						litR += cr * ndl * lr * kd;
						litG += cg * ndl * lg * kd;
						litB += cb * ndl * lb * kd;
						// spéculaire Blinn-Phong (teinté albédo pour les métaux)
						float hx = Lx + vx, hy = Ly + vy, hz = Lz + vz;
						float hl = std::sqrt(hx * hx + hy * hy + hz * hz);
						if (hl > 1e-6f) {
							hx /= hl;
							hy /= hl;
							hz /= hl;
						}
						float ndh = nx * hx + ny * hy + nz * hz;
						if (ndh < 0.f)
							ndh = 0.f;
						float s = std::pow(ndh, shin) * ndl;
						litR += s * ((1.f - metal) * f0 + metal * cr) * lr;
						litG += s * ((1.f - metal) * f0 + metal * cg) * lg;
						litB += s * ((1.f - metal) * f0 + metal * cb) * lb;
					}
					if (lcount == 0) { // fallback : pas de LightsUBO -> lumière fixe approx
						const float lx = 0.4f, ly = 0.82f, lz = 0.41f;
						float ndl = nx * lx + ny * ly + nz * lz;
						if (ndl < 0.f)
							ndl = 0.f;
						float d = 0.28f + 0.72f * ndl;
						litR = cr * d;
						litG = cg * d;
						litB = cb * d;
					}
					return {litR, litG, litB, ca};
				};
				NK_SW_LOG("Shader NkSL sans cpuFn -> fixed-function NKRenderer installe (viewProj x model + vraies "
						  "lumieres + spec).\n");
			}
		}

		uint64 hid = NextId();
		mShaders[hid] = traits::NkMove(sh);
		NkShaderHandle h;
		h.id = hid;
		return h;
	}

	void NkSoftwareDevice::DestroyShader(NkShaderHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		if (auto *s = mShaders.Find(h.id)) { // v5 Phase A : libérer les programmes VM heap
			auto &alloc = nkentseu::memory::NkGetDefaultAllocator();
			if (s->vmVert)
				alloc.Delete(s->vmVert);
			if (s->vmFrag)
				alloc.Delete(s->vmFrag);
			if (s->vmCompute)
				alloc.Delete(s->vmCompute);
		}
		mShaders.Erase(h.id);
		h.id = 0;
	}

