/**
 * @file NkDirectX12DeviceShaders.inl
 * @brief Les shaders du périphérique DirectX 12 : compilation HLSL vers DXIL par la DXC chargée à la demande
 *        (repli sur FXC), puis création et destruction des shaders.
 * @note Morceau de NkDirectX12Device.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms
 *       nkentseu ; il ne se compile pas seul et ne s'inclut nulle part ailleurs. Les déclarations restent dans
 *       NkDirectX12Device.h.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

// =============================================================================
#ifdef NK_HAS_DXC
	// =============================================================================
	// Compilation HLSL -> DXIL via DXC (vrai compilateur Shader Model 6 de DX12).
	// dxcompiler.dll est chargé dynamiquement (1re fois) -> pas de dépendance lien.
	// CLSIDs hardcodés (stables) pour ne pas avoir besoin de dxcompiler.lib.
	// Retourne false si dxc indisponible (le device retombe alors sur fxc).
	// =============================================================================
	namespace {
		// CLSIDs + IIDs DXC hardcodés : clang-mingw ignore __declspec(uuid()) donc
		// __uuidof/IID_PPV_ARGS ne marchent pas pour ces interfaces -> on passe les
		// IID explicitement (valeurs canoniques tirées de dxcapi.h).
		static const CLSID kCLSID_DxcCompiler = {
			0x73e22d93, 0xe6ce, 0x47f3, {0xb5, 0xbf, 0xf0, 0x66, 0x4f, 0x39, 0xc1, 0xb0}};
		static const IID kIID_IDxcCompiler3 = {
			0x228B4687, 0x5A6A, 0x4730, {0x90, 0x0C, 0x97, 0x02, 0xB2, 0x20, 0x3F, 0x54}};
		static const IID kIID_IDxcResult = {
			0x58346CDA, 0xDDE7, 0x4497, {0x94, 0x61, 0x6F, 0x87, 0xAF, 0x5E, 0x06, 0x59}};
		static const IID kIID_IDxcBlob = {0x8BA5FB08, 0x5195, 0x40e2, {0xAC, 0x58, 0x0D, 0x98, 0x9C, 0x3A, 0x01, 0x02}};
		static const IID kIID_IDxcBlobUtf8 = {
			0x3DA636C9, 0xBA71, 0x4024, {0xA3, 0x01, 0x30, 0xCB, 0xF1, 0x25, 0x30, 0x5B}};
		typedef HRESULT(__stdcall *NkDxcCreateInstanceFn)(REFCLSID, REFIID, LPVOID *);

		template <typename T> static void **NkPpv(ComPtr<T> &p) {
			return reinterpret_cast<void **>(p.GetAddressOf());
		}

		// (02/12/2026, 03 h 25) LE CHARGEMENT DE DXC, une fois par processus, sorti de NkDxcCompileHLSL pour que
		// NkDirectX12Device::Initialize refuse TOT le device sans elle (NkDxcAvailable) : le premier jet laissait FXC
		// tenter chaque nuanceur, 4 minutes avant l'echec (banc dx12_refus.sh, 03 h 11). Rend DxcCreateInstance, ou
		// nullptr.
		static NkDxcCreateInstanceFn NkDxcCharger() {
			static NkDxcCreateInstanceFn createInstance = nullptr;
			static bool tried = false;
			if (!tried) {
				tried = true;
				// (02/12/2026) SEULE LA DLL A COTE DE L'EXECUTABLE est chargee, par son chemin complet : celle
				// que la construction y copie apres en avoir verifie l'empreinte (config/modules.jenga, postbuild
				// Windows ; Tools/Dxc/copier_dxc.py ; la release Microsoft v1.9.2609, Tools/Dxc/recuperer_dxc.ps1).
				// Plus de recherche par le PATH (LoadLibraryA("dxcompiler.dll") la faisait), plus de NK_DXCOMPILER ni
				// de %VULKAN_SDK%\Bin : ceux-ci chargeaient une DLL que personne n'avait verifiee (celle du SDK Vulkan
				// est une 1.9.0 signee LunarG). Arbitrage du coordinateur, 02/12. Sans la DLL : le message DXC
				// INTROUVABLE (une fois), puis l'ancien repli FXC, qui refuse les nuanceurs PBR (X4510, 16
				// echantillonneurs au plus). Banc :
				// Tests/agents_14-10/temps-reel-realiste-21_mesures/outils/dx12_refus.sh.
				// Ce qui etait la (02/12/2026), garde pour memoire :
				//   HMODULE dll = LoadLibraryA("dxcompiler.dll");
				//   si echec : NK_DXCOMPILER=<chemin complet>, puis %VULKAN_SDK%\Bin\dxcompiler.dll (LoadLibraryExA,
				//   LOAD_WITH_ALTERED_SEARCH_PATH) ; sans eux, FXC.
				HMODULE dll = nullptr;
				char dxcPath[MAX_PATH];
				dxcPath[0] = '\0';
				const DWORD n = GetModuleFileNameA(nullptr, dxcPath, (DWORD)sizeof(dxcPath));
				DWORD folder = 0; // longueur du dossier de l'exe, separateur compris
				if (n > 0 && n < (DWORD)sizeof(dxcPath)) {
					for (DWORD i = 0; i < n; ++i)
						if (dxcPath[i] == '\\' || dxcPath[i] == '/')
							folder = i + 1;
				}
				const char *dllName = "dxcompiler.dll";
				DWORD k = 0;
				while (dllName[k] != '\0')
					++k;
				if (folder > 0 && folder + k < (DWORD)sizeof(dxcPath)) {
					for (DWORD i = 0; i <= k; ++i)
						dxcPath[folder + i] = dllName[i];
					// LOAD_WITH_ALTERED_SEARCH_PATH : les dependances de la DLL se cherchent d'abord dans SON dossier.
					dll = LoadLibraryExA(dxcPath, nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
				} else {
					dxcPath[0] = '\0';
				}
				if (dll)
					createInstance = (NkDxcCreateInstanceFn)GetProcAddress(dll, "DxcCreateInstance");
				if (!createInstance)
					NK_DX12_ERR(
						"DXC INTROUVABLE : %s absente, illisible ou sans DxcCreateInstance. DX12 retombe sur FXC "
						"(Shader Model 5.1, 16 echantillonneurs au plus) : les nuanceurs PBR ne compileront pas. A "
						"FAIRE : recuperer la release Microsoft verifiee (Tools\\Dxc\\recuperer_dxc.ps1, hors du "
						"depot), puis reconstruire l'application avec Jenga : son postbuild copie dxcompiler.dll, "
						"dxil.dll et leurs licences a cote de l'executable (Tools\\Dxc\\copier_dxc.py). Ou lancer "
						"avec --backend=vulkan.\n",
						dxcPath[0] ? dxcPath : "dxcompiler.dll (dossier de l'executable inconnu)");
			}
			return createInstance;
		}

		// vrai si la DXC a cote de l'executable se charge (le message DXC INTROUVABLE, sinon, une fois)
		bool NkDxcAvailable() {
			return NkDxcCharger() != nullptr;
		}

		// (02/12/2026, 03 h 45) LE CACHE EMPOISONNE. Le repli FXC rangeait son DXBC (Shader Model 5.1) sous la
		// cle « dxil_<entree> » ; une course suivante, AVEC DXC, le rechargeait pour certains etages et du DXIL pour
		// d'autres : CreateGraphicsPipelineState E_INVALIDARG, la scene ne se peint pas (NogeDemo DX12 dans Build,
		// cache du 02/12 00 h 07 : 69 blobs FXC ; banc des stries, 03 h 39). Vrai si le blob est un conteneur DXBC qui
		// porte une partie « DXIL » (ce que DXC produit) ; faux pour le DXBC de FXC (parties SHEX / SHDR) ou un blob
		// illisible.
		bool NkBlobIsDxil(const uint8 *p, usize n) {
			if (!p || n < 32u || p[0] != 'D' || p[1] != 'X' || p[2] != 'B' || p[3] != 'C')
				return false;
			const uint32 parts = (uint32)p[28] | ((uint32)p[29] << 8) | ((uint32)p[30] << 16) | ((uint32)p[31] << 24);
			for (uint32 i = 0; i < parts; ++i) {
				const usize o = 32u + 4u * (usize)i;
				if (o + 4u > n)
					break;
				const usize off =
					(usize)p[o] | ((usize)p[o + 1] << 8) | ((usize)p[o + 2] << 16) | ((usize)p[o + 3] << 24);
				if (off + 4u <= n && p[off] == 'D' && p[off + 1] == 'X' && p[off + 2] == 'I' && p[off + 3] == 'L')
					return true;
			}
			return false;
		}

		static bool NkDxcCompileHLSL(const char *src, const wchar_t *profile, const char *entryUtf8,
									 NkVector<uint8> &out, NkString &errOut) {
			// Switch diagnostic : NK_DISABLE_DXC=1 force le fallback fxc.
			if (getenv("NK_DISABLE_DXC")) {
				errOut = "dxc desactive (NK_DISABLE_DXC)";
				return false;
			}
			const NkDxcCreateInstanceFn createInstance = NkDxcCharger();
			if (!createInstance) {
				errOut = "dxcompiler.dll indisponible (voir DXC INTROUVABLE)";
				return false;
			}

			ComPtr<IDxcCompiler3> compiler;
			if (FAILED(createInstance(kCLSID_DxcCompiler, kIID_IDxcCompiler3, NkPpv(compiler))) || !compiler) {
				errOut = "DxcCreateInstance(compiler) a echoue";
				return false;
			}

			DxcBuffer buf{};
			buf.Ptr = src;
			buf.Size = strlen(src);
			buf.Encoding = DXC_CP_UTF8;

			// Entree : convertir l'UTF-8 (s.entryPoint, ex "VSMain") en wchar pour dxc.
			// Bug historique : "-E main" code en dur -> "missing entry point definition"
			// quand le generateur NkSL nomme l'entree VSMain/PSMain.
			wchar_t entryW[128];
			{
				const char *e = (entryUtf8 && *entryUtf8) ? entryUtf8 : "main";
				usize n = 0;
				for (; e[n] && n < 127; ++n)
					entryW[n] = (wchar_t)(unsigned char)e[n];
				entryW[n] = L'\0';
			}
			const wchar_t *args[] = {L"-T", profile, L"-E", entryW};
			ComPtr<IDxcResult> result;
			HRESULT hr = compiler->Compile(&buf, args, (UINT32)(sizeof(args) / sizeof(args[0])), nullptr,
										   kIID_IDxcResult, NkPpv(result));
			if (FAILED(hr) || !result) {
				errOut = "IDxcCompiler3::Compile a echoue";
				return false;
			}

			HRESULT status = E_FAIL;
			result->GetStatus(&status);
			if (FAILED(status)) {
				ComPtr<IDxcBlobUtf8> errs;
				result->GetOutput(DXC_OUT_ERRORS, kIID_IDxcBlobUtf8, NkPpv(errs), nullptr);
				if (errs && errs->GetStringLength())
					errOut = NkString((const char *)errs->GetStringPointer());
				else
					errOut = "dxc: erreur de compilation";
				return false;
			}
			ComPtr<IDxcBlob> obj;
			result->GetOutput(DXC_OUT_OBJECT, kIID_IDxcBlob, NkPpv(obj), nullptr);
			if (!obj || obj->GetBufferSize() == 0) {
				errOut = "dxc: DXIL vide";
				return false;
			}
			out.Assign((const uint8 *)obj->GetBufferPointer(), (usize)obj->GetBufferSize());
			return true;
		}
	} // namespace
#endif // NK_HAS_DXC

	// Shaders (DXBC/DXIL via DXC en priorité, sinon D3DCompile, ou pré-compilés)
	// =============================================================================
	NkShaderHandle NkDirectX12Device::CreateShader(const NkShaderDesc &desc) {
		threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);
		NkDX12Shader sh;
		bool compiledAtLeastOneStage = false;

		for (uint32 i = 0; i < desc.stages.Size(); i++) {
			auto &s = desc.stages[i];

			// Priorité : bytecode précompilé > HLSL source
			NkVector<uint8> *target = nullptr;
			const char *hlslTarget = nullptr;
			bool stageCompiled = false;

			switch (s.stage) {
				case NkShaderStage::NK_SLStage_Vertex:
					target = &sh.vs.bytecode;
					hlslTarget = "vs_5_1";
					break;
				case NkShaderStage::NK_SLStage_Fragment:
					target = &sh.ps.bytecode;
					hlslTarget = "ps_5_1";
					break;
				case NkShaderStage::NK_SLStage_Compute:
					target = &sh.cs.bytecode;
					hlslTarget = "cs_5_1";
					break;
				case NkShaderStage::NK_SLStage_Geometry:
					target = &sh.gs.bytecode;
					hlslTarget = "gs_5_1";
					break;
				default:
					continue;
			}

			if (s.spirvBinary.Data() && s.spirvBinary.Size() > 0) {
				// DXIL pré-compilé
				target->Assign(static_cast<const uint8 *>(s.spirvBinary.Data()),
							   static_cast<usize>(s.spirvBinary.Size()));
				stageCompiled = true;
			} else if (s.hlslSource) {
				const char *entry = s.entryPoint ? s.entryPoint : "main";
				// Diag : NK_DX12_DUMPHLSL=1 logge le HLSL que le device compile
				// (utile pour comparer NkSL vs SPIRV-Cross sur un PSO qui echoue).
				if (getenv("NK_DX12_DUMPHLSL"))
					NK_DX12_LOG("[DUMPHLSL stage %u]\n%s\n", (unsigned)s.stage, s.hlslSource);

				// ── CACHE DXIL/DXBC (perf démarrage) ──────────────────────────────────
				// dxc (HLSL SM6 -> DXIL) recompilait ~50 shaders À CHAQUE run (lent), alors
				// que VK recharge son SPIR-V caché et DX11 son DXBC caché. On cache ici le
				// bytecode DXIL/DXBC compilé (clé = hash HLSL + entry + profil) pour ne
				// compiler qu'une fois ; les runs suivants rechargent instantanément.
				// Clé incluant l'entry point (un même HLSL peut avoir des entries différents).
				const NkString dxCacheFmt = NkString("dxil_") + entry; // ex. dxil_VSMain
				const uint64 dxCacheKey = NkShaderCache::ComputeKey(NkString(s.hlslSource), s.stage, dxCacheFmt);
				// (02/12/2026) le DXBC de FXC se range sous SA cle (« dxbc_<entree> »), jamais sous celle du
				// DXIL
				const uint64 dxbcCacheKey =
					NkShaderCache::ComputeKey(NkString(s.hlslSource), s.stage, NkString("dxbc_") + entry);
				bool parFxc = false;
				{
					auto cached = NkShaderCache::Global().Load(dxCacheKey);
					if (cached.success && !cached.binary.IsEmpty()) {
#ifdef NK_HAS_DXC
						// un DXBC de FXC range sous la cle du DXIL par un exe d'avant le 02/12 : ignore,
						// recompile par DXC et reecrit (le cache se guerit seul). Sans DXC (NK_DISABLE_DXC), l'ancien
						// chemin.
						static uint32 sIgnores = 0;
						if (NkDxcAvailable() &&
							!NkBlobIsDxil((const uint8 *)cached.binary.Data(), (usize)cached.binary.Size())) {
							if (sIgnores++ == 0)
								NK_DX12_ERR("cache des nuanceurs : un DXBC de FXC sous la cle du DXIL (exe d'avant le "
											"02/12/2026) ; ignore, recompile par DXC et reecrit.\n");
						} else
#endif
						{
							target->Assign(cached.binary.Data(), (usize)cached.binary.Size());
							stageCompiled = true;
						}
					}
				}
				if (stageCompiled) {
					// Hit cache : pas de recompilation. (vsBlob non nécessaire : il ne sert
					// qu'au fallback fxc pour l'input layout DX11-style, non utilisé en DX12.)
				} else {
#ifdef NK_HAS_DXC
					// 1) Vrai compilateur DX12 : dxc -> DXIL (Shader Model 6.0).
					const wchar_t *dxcProfile = s.stage == NkShaderStage::NK_SLStage_Vertex		? L"vs_6_0"
												: s.stage == NkShaderStage::NK_SLStage_Fragment ? L"ps_6_0"
												: s.stage == NkShaderStage::NK_SLStage_Compute	? L"cs_6_0"
												: s.stage == NkShaderStage::NK_SLStage_Geometry ? L"gs_6_0"
																								: nullptr;
					NkString dxcErr;
					bool dxcOk = dxcProfile && NkDxcCompileHLSL(s.hlslSource, dxcProfile, entry, *target, dxcErr);
					if (dxcOk) {
						stageCompiled = true;
					} else {
						if (dxcProfile && !dxcErr.Empty())
							NK_DX12_ERR("dxc stage %u indispo/echec -> fallback fxc: %s\n", (unsigned)s.stage,
										dxcErr.CStr());
#endif
						// 2) Fallback : fxc (D3DCompile) -> DXBC SM5.1.
						UINT flags = D3DCOMPILE_ENABLE_STRICTNESS;
#ifdef _DEBUG
						flags |= D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION;
#endif
						ComPtr<ID3DBlob> code, err;
						HRESULT hr =
							D3DCompile(s.hlslSource, strlen(s.hlslSource), nullptr, nullptr,
									   D3D_COMPILE_STANDARD_FILE_INCLUDE, entry, hlslTarget, flags, 0, &code, &err);
						if (FAILED(hr)) {
							if (err)
								NK_DX12_ERR("Shader: %s\n", (char *)err->GetBufferPointer());
							NK_DX12_ERR("Shader compile failed for stage %u (hr=0x%X)\n", (unsigned)s.stage,
										(unsigned)hr);
							return {};
						}
						target->Assign(static_cast<const uint8 *>(code->GetBufferPointer()),
									   static_cast<usize>(code->GetBufferSize()));
						if (s.stage == NkShaderStage::NK_SLStage_Vertex)
							sh.vsBlob = code;
						stageCompiled = true;
						parFxc = true; // du DXBC : sa propre cle
#ifdef NK_HAS_DXC
					}
#endif
					// Sauver le DXIL/DXBC compilé (réutilisé aux prochains runs).
					// le DXBC de FXC sous « dxbc_ », que la lecture du DXIL ne voit pas ; avant : toujours
					// dxCacheKey.
					if (stageCompiled && !target->empty()) {
						NkShaderConvertResult toCache;
						toCache.success = true;
						toCache.binary.Assign(target->Data(), (uint32)target->Size());
						NkShaderCache::Global().Save(parFxc ? dxbcCacheKey : dxCacheKey, toCache);
					}
				} // fin else (cache miss -> compile + save)
			}

			if (!stageCompiled || target->empty()) {
				NK_DX12_ERR("Shader stage missing/empty for stage %u\n", (unsigned)s.stage);
				return {};
			}
			compiledAtLeastOneStage = true;
		}

		if (!compiledAtLeastOneStage) {
			NK_DX12_ERR("Shader desc has no compilable stage\n");
			return {};
		}

		uint64 hid = NextId();
		mShaders[hid] = std::move(sh);
		NkShaderHandle h;
		h.id = hid;
		return h;
	}

	void NkDirectX12Device::DestroyShader(NkShaderHandle &h) {
		threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);
		mShaders.Erase(h.id);
		h.id = 0;
	}

