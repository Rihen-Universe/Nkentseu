/**
 * @file NkMaterialSystem.cpp
 * @brief NKRenderer v4.0
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NkMaterialSystem.h"

// Les numeros de binding du set materiau, cites AUSSI par le banc qui lit le
// shader sur le disque : voir NkMaterialBindings.h pour le defaut mesure qui a
// rendu ce partage necessaire (un descripteur ecrit sur un binding ABSENT du
// layout ne provoque RIEN -- ni erreur, ni journal, ni difference d image).
#include "NKRenderer/Materials/NkMaterialBindings.h"
#include "NKLogger/NkLog.h"
#include "NKMemory/NkAllocator.h"
#include "NKPlatform/NkEnv.h" // (20/11/2026) NK_CANAUX_TEMOIN

namespace nkentseu {
	namespace renderer {

		// (15/12/2026) LA CONTRE-EPREUVE du deplacement du masque des couches (binding 9 -> 25, voir
		// NK_MATBIND_LAYER_MASK dans NkMaterialBindings.h). NK_MUTATION_MASQUE_T9=1 remet l'ancien binding 9 dans le
		// layout du set materiau ET dans son ecriture : sous DX11 le masque 2D de chaque instance ecrase de nouveau le
		// prefiltre (t9) du set global. Ne sert qu'au banc ; sans la variable, le binding est la constante, au bit.
		// Sous la variable un LayeredV1 ne trouve plus son masque (son nuanceur dit 25) : c'est un mutant, pas un mode.
		static uint32 LayerMaskBinding() {
			static int32 sBinding = -1;
			if (sBinding < 0) {
				const char *v = env::GetEnvVar("NK_MUTATION_MASQUE_T9");
				sBinding = (v && v[0] == '1') ? 9 : (int32)NK_MATBIND_LAYER_MASK;
				if (sBinding == 9)
					logger.Warnf(
						"[NkMaterialSystem] MUTANT NK_MUTATION_MASQUE_T9=1 : masque des couches sur le binding 9 "
						"(l'ancien, en collision avec le prefiltre t9 sous DX11)\n");
			}
			return (uint32)sBinding;
		}

		NkMaterialSystem::~NkMaterialSystem() {
			Shutdown();
		}

		bool NkMaterialSystem::Init(NkIDevice *device, NkTextureLibrary *texLib, NkShaderLibrary *shaderLib,
									NkGraphicsApi api) {
			mDevice = device;
			mTexLib = texLib;
			mShaderLib = shaderLib;
			mApi = api;

			// Per-instance descriptor layout:
			//   binding 1 = PBR uniform buffer
			//   binding 3 = albedo sampled texture
			//   binding 4 = normal sampled texture
			//   binding 5 = orm sampled texture
			//   binding 6 = emissive sampled texture
			// NK_SLStage_All_Graphics est dans ::nkentseu::NkShaderStage (RHI), pas dans
			// renderer::NkShaderStage. Qualification explicite pour eviter l'ambiguite.
			using RHIStage = ::nkentseu::NkShaderStage;
			// Binding 8 pour l'UBO materiau : binding=4 collide avec texNormal
			// (COMBINED_IMAGE_SAMPLER au binding=4) dans le tableau descriptor GL
			// le second Add(4,SAMPLER) ecrasait le premier Add(4,UBO).
			// Bindings libres : 0=Camera, 1=Object, 2=Lights, 3=Shadow UBO ;
			//                   3=albedo, 4=normal, 5=ORM, 6=emissive texture.
			// → binding=8 est libre dans les deux namespaces (UBO et texture).
			NkDescriptorSetLayoutDesc instLayout;
			instLayout
				.Add(NK_MATBIND_UBO, NkDescriptorType::NK_DescriptorType_Uniform_Buffer,
					 RHIStage::NK_SLStage_All_Graphics)
				.Add(NK_MATBIND_ALBEDO, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					 RHIStage::NK_SLStage_All_Graphics)
				.Add(NK_MATBIND_NORMAL_OR_MATCAP, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					 RHIStage::NK_SLStage_All_Graphics)
				.Add(NK_MATBIND_ORM, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					 RHIStage::NK_SLStage_All_Graphics)
				.Add(NK_MATBIND_EMISSIVE, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					 RHIStage::NK_SLStage_All_Graphics)
				// binding 7 : carte de HAUTEUR du parallax (etape 3, 10 aout).
				.Add(NK_MATBIND_HEIGHT, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					 RHIStage::NK_SLStage_All_Graphics)
				// binding 9 : carte de MASQUE des couches (22 aout, LayeredV1).
				//
				// ⚠️ CE LAYOUT EST UNIQUE ET PARTAGE PAR TOUS LES ARCHETYPES. Ce
				// binding-la ne sert qu'a LayeredV1, mais il s'ajoute au set de
				// TOUTES les instances, y compris les 16 autres gabarits qui n'ont
				// rien demande. C'est le seul endroit du fichier ou un ajout local
				// a une portee globale : d'ou le temoin de non-regression
				// Demo4..Demo8 (scripts/matgraph_temoin_demos.sh) passe AVANT et
				// APRES ce changement, avec cinq signatures identiques.
				//
				// 8 est deja pris par l'UBO materiau ; on saute donc a 9.
				// (15/12/2026) LayerMaskBinding() = NK_MATBIND_LAYER_MASK (25), 9 sous le mutant
				.Add(LayerMaskBinding(), NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					 RHIStage::NK_SLStage_All_Graphics)
				// (09/11/2026) binding 31 : la carte de DETAIL (micro-relief tuile), OPT-IN :
				// toute instance la recoit (la normale plate 1x1 par defaut), seul le PBR la
				// lit, et seulement quand le dessin en demande (uObj.wetParams.w > 0).
				// Temoin d'identite : tests/temoin_detail_identite.py (NKCraft, PV3DE, Nogee,
				// NkAnimaEditor au pixel pres, avant et apres).
				.Add(NK_MATBIND_DETAIL, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					 RHIStage::NK_SLStage_All_Graphics);
			mInstDescLayout = mDevice->CreateDescriptorSetLayout(instLayout);

			// (09/12/2026) NK_ANISOTROPIE=<2 a 16> : le filtrage anisotrope des cartes de matiere. En trilineaire, un
			// sol vu au ras prend le niveau de mip de son axe le plus ecrase : les veines d'un parquet s'effacent a
			// trois metres. Sans la variable : le filtrage d'avant, au bit. (PERIME depuis le 19/12 : voir ci-dessous,
			// 16 par defaut.) (19/12/2026) L'ANISOTROPIE 16 PAR DEFAUT (ordre de Rodolf du 16/12, « anisotropie 16 »
			// dans le socle) : sans la variable, k = 16 ; NK_ANISOTROPIE=<k> la regle encore (1 : le filtrage d'avant,
			// au bit) ; k est borne par la capacite de la carte (Vulkan sans samplerAnisotropy, OpenGL ES ou WebGL sans
			// l'extension : 1). NK_ANISOTROPIE_AVANT=1 : la regle d'avant (sans la variable, pas d'anisotropie), la
			// contre-epreuve. Le code d'avant, garde pour memoire :
			//   if (const char *va = env::GetEnvVar("NK_ANISOTROPIE")) { k = chiffres de va ; if (k >= 2u)
			//       sdMat.maxAnisotropy = (float32)(k > 16u ? 16u : k); }
			NkSamplerDesc sdMat = NkSamplerDesc::Linear();
			{
				uint32 k = env::GetEnvVar("NK_ANISOTROPIE_AVANT") != nullptr ? 1u : 16u;
				if (const char *va = env::GetEnvVar("NK_ANISOTROPIE")) {
					k = 0u;
					for (const char *c = va; *c >= '0' && *c <= '9'; ++c)
						k = k * 10u + (uint32)(*c - '0');
				}
				if (k > 16u)
					k = 16u;
				const uint32 kMap = mDevice->GetCaps().maxSamplerAnisotropy;
				if (k > kMap)
					k = kMap;
				if (k >= 2u)
					sdMat.maxAnisotropy = (float32)k;
			}
			mLinearSampler = mDevice->CreateSampler(sdMat);

			RegisterBuiltins();
			return true;
		}

		void NkMaterialSystem::Shutdown() {
			ReleaseOverlayPipelines();
			for (auto *inst : mInstances) {
				ReleaseSkin(inst);
				if (inst->mUBO.IsValid())
					mDevice->DestroyBuffer(inst->mUBO);
				if (inst->mDescSet.IsValid())
					mDevice->FreeDescriptorSet(inst->mDescSet);
				memory::NkGetDefaultAllocator().Delete(inst);
			}
			mInstances.Clear();
			for (auto &pair : mTemplates) {
				TemplateEntry &e = pair.Second;
				if (e.pipeline.IsValid())
					mDevice->DestroyPipeline(e.pipeline);
				// les passes de l'eau, compilees a la demande
				for (int32 p = 0; p < 2; ++p)
					if (e.waterPipeline[p].IsValid())
						mDevice->DestroyPipeline(e.waterPipeline[p]);
			}
			mTemplates.Clear();
			// Destruction differee des pipelines orphelins par UpdateRenderPass.
			for (auto &p : mPendingDestroy) {
				if (p.IsValid())
					mDevice->DestroyPipeline(p);
			}
			mPendingDestroy.Clear();
			if (mInstDescLayout.IsValid())
				mDevice->DestroyDescriptorSetLayout(mInstDescLayout);
			if (mLinearSampler.IsValid())
				mDevice->DestroySampler(mLinearSampler);
		}

		// ── Enregistrement ───────────────────────────────────────────────────────
		NkMatHandle NkMaterialSystem::RegisterTemplate(const NkMaterialTemplateDesc &desc) {
			TemplateEntry e;
			e.desc = desc;
			e.compiled = false;
			NkMatHandle h{mNextId++};
			mTemplates.Insert(h.id, e);
			return h;
		}

		NkMatHandle NkMaterialSystem::FindTemplate(const NkString &name) const {
			for (auto &pair : mTemplates) {
				if (pair.Second.desc.name == name)
					return NkMatHandle{pair.First};
			}
			return NkMatHandle::Null();
		}

		// ── Built-ins ─────────────────────────────────────────────────────────────
		// Chaque template built-in est associe a son shader GLSL VK via
		// NkShaderLibrary::LoadOrCompileVF(shaderDirName, fallbackVS, fallbackFS).
		// La convention de chemin est :
		//   Resources/NKRenderer/Shaders/<shaderDir>/VK/<shaderdir>.vert.vk.glsl
		//   Resources/NKRenderer/Shaders/<shaderDir>/VK/<shaderdir>.frag.vk.glsl
		// Si le fichier est absent, le fallback embedded (source vide ici) laisse
		// le shader invalide : c'est intentionnel : les templates sans shader sur
		// disque ne rendent pas de pipeline jusqu'a ce que le fichier soit cree.
		void NkMaterialSystem::RegisterBuiltins() {
			// Enregistrement PUR (sans compilation shader).
			// Le chargement du shader et la compilation du pipeline sont
			// deferes a CompilePipeline(), appelee au premier BindInstance().
			// Cela evite : collision de noms avec NkRender3D ("PBR" enregistre
			// au step 6 vs step 9), et echec d'init si GlslToGlsl echoue.
			auto reg = [this](NkMaterialType t, const char *name, const char *shaderDir,
							  NkRenderQueue q = NkRenderQueue::NK_RenderQueue_Opaque,
							  // NK_NONE par défaut : la passe miroir applique mirror_matrix
							  // (det=-1) qui inverse le winding des triangles. Avec BACK cull,
							  // les sphères miroir disparaissent. NoCull permet la double-passe
							  // sans état de cull dynamique. Coût négligeable sur scènes
							  // raisonnables, à raffiner avec un toggle CB plus tard si besoin.
							  NkCullMode cull = NkCullMode::NK_CullMode_None,
							  NkFillMode fill = NkFillMode::NK_FillMode_Solid) -> NkMatHandle {
				NkMaterialTemplateDesc d;
				d.type = t;
				d.name = name;
				d.queue = q;
				d.cullMode = cull;
				d.fillMode = fill;
				// shaderDir stocke dans vertSrcGL comme "hint" de chemin.
				// CompilePipeline() le lira pour LoadOrCompileVF("MatSys_<dir>", ...).
				d.vertSrcGL = shaderDir ? shaderDir : "";
				return RegisterTemplate(d);
			};

			mTmplPBR = reg(NkMaterialType::NK_MaterialType_PBR_Metallic, "Default_PBR", "PBR");
			mTmplToon = reg(NkMaterialType::NK_MaterialType_Toon, "Default_Toon", "Toon");
			// Toon ENCRE et EMISSIF : leurs shaders existaient, le registre les
			// oubliait : Create() retombait sur Toon/PBR (constate par Rihen).
			mTmplToonInk = reg(NkMaterialType::NK_MaterialType_Toon_Ink, "Default_ToonInk", "ToonInk");
			mTmplEmissive = reg(NkMaterialType::NK_MaterialType_Emissive, "Default_Emissive", "Emissive");
			mTmplUnlit = reg(NkMaterialType::NK_MaterialType_Unlit, "Default_Unlit", "Unlit");
			mTmplWire = reg(NkMaterialType::NK_MaterialType_Wireframe_Mat, "Default_Wireframe", "PBR",
							NkRenderQueue::NK_RenderQueue_Opaque, NkCullMode::NK_CullMode_None,
							NkFillMode::NK_FillMode_Wireframe);
			mTmplSkin = reg(NkMaterialType::NK_MaterialType_Skin, "Default_Skin", "Skin");
			mTmplHair = reg(NkMaterialType::NK_MaterialType_Hair, "Default_Hair", "Hair",
							NkRenderQueue::NK_RenderQueue_Alpha_Test);
			mTmplAnime = reg(NkMaterialType::NK_MaterialType_Anime, "Default_Anime", "Anime");
			// Famille REALISTE (11 aout) : leurs shaders existaient depuis
			// toujours mais aucun gabarit ne les nommait : Create() retombait
			// sur PBR et les types etaient indiscernables. Chacun a desormais
			// sa paire NkSL moderne (MaterialUBO set=2 binding=8).
			// Le VERRE va dans la file TRANSPARENTE : une vitre opaque n'est
			// pas une vitre.
			mTmplGlass = reg(NkMaterialType::NK_MaterialType_Glass, "Default_Glass", "Glass",
							 NkRenderQueue::NK_RenderQueue_Transparent);
			mTmplCloth = reg(NkMaterialType::NK_MaterialType_Cloth, "Default_Cloth", "Cloth");
			mTmplCarPaint = reg(NkMaterialType::NK_MaterialType_Car_Paint, "Default_CarPaint", "CarPaint");
			// Le FEUILLAGE decoupe son alpha : file ALPHA_TEST, sans cull (une
			// feuille se voit des deux cotes).
			mTmplFoliage = reg(NkMaterialType::NK_MaterialType_Foliage, "Default_Foliage", "Foliage",
							   NkRenderQueue::NK_RenderQueue_Alpha_Test);
			mTmplArchviz = reg(NkMaterialType::NK_MaterialType_Archiviz, "Default_Archviz", "PBR");
			mTmplReflFloor = reg(NkMaterialType::NK_MaterialType_Refl_Floor, "Default_ReflFloor", "ReflFloor");
			// M.1 v0 : Layered material (2 layers PBR + masque vertex-color).
			// Shader Resources/.../Shaders/Layered/NkSL/layered.{vert,frag}.nksl
			// (VRAI dialecte NkSL → generateur HLSL DIRECT pour DX11/DX12, evite
			// le chemin GLSL→SPIRV→SPIRV-Cross→HLSL "Invalid SPIRV"). LoadOrCompileVF
			// prefere automatiquement le .nksl s'il existe, fallback .vk.glsl sinon.
			// L'instance Layered ecrit un NkLayeredParams (208B) dans son UBO
			// au lieu du NkPBRParams (96B) standard : cf. BindInstance branch.
			mTmplLayered = reg(NkMaterialType::NK_MaterialType_Layered, "Default_Layered", "Layered");
			// M.1 v1 : 8 layers PBR simplifies (albedo+metallic+roughness) avec
			// masks parametriques. Shader Resources/.../Shaders/LayeredV1/VK/.
			// L'instance ecrit NkLayeredV1Params (~336B) au lieu du PBR (96B).
			mTmplLayeredV1 = reg(NkMaterialType::NK_MaterialType_Layered_V1, "Default_LayeredV1", "LayeredV1");
			// (20/11/2026) LE BANC DE LA LISTE DES CANAUX (NK_CANAUX_TEMOIN=1, une fois au demarrage) : une
			// instance PBR de passage recoit « detail » (connu : aucun bandeau attendu) puis « canal_banc_inconnu » (le
			// bandeau attendu) par la VRAIE porte SetTexture ; le journal tranche. Sans la variable : rien.
			if (env::GetEnvVar("NK_CANAUX_TEMOIN")) {
				if (NkMaterialInstance *control = CreateInstance(mTmplPBR)) {
					control->SetTexture("detail", NkTexHandle{});
					control->SetTexture("canal_banc_inconnu", NkTexHandle{});
					DestroyInstance(control);
				}
				logger.Info("[NkMaterialSystem] temoin des canaux : « detail » puis « canal_banc_inconnu » poses\n");
			}
		}

		// ── Contexte partagé (NkRender3D → NkMaterialSystem) ──────────────────────
		void NkMaterialSystem::SetSharedContext(NkDescSetHandle globalLayout, NkDescSetHandle objectLayout,
												const NkVertexLayout &vertexLayout, NkRenderPassHandle rp) {
			mSharedGlobalLayout = globalLayout;
			mSharedObjectLayout = objectLayout;
			(void)vertexLayout; // layout reconstruit dans CompilePipeline, evite copy NkVector
			mCurrentRP = rp;
			// Invalide les pipelines existants pour les recompiler avec le bon layout.
			for (auto &pair : mTemplates) {
				TemplateEntry &e = pair.Second;
				if (e.compiled && e.pipeline.IsValid()) {
					mDevice->DestroyPipeline(e.pipeline);
					e.pipeline = {};
				}
				e.compiled = false;
			}
		}

		// (02/12/2026) voir la declaration : les reflets dans l'ecran allumes ou eteints en cours de route
		void NkMaterialSystem::ResetPipelines() {
			if (!mDevice)
				return;
			ReleaseOverlayPipelines();
			for (auto &pair : mTemplates) {
				TemplateEntry &e = pair.Second;
				if (e.pipeline.IsValid())
					mDevice->DestroyPipeline(e.pipeline);
				if (e.pipelineWire.IsValid())
					mDevice->DestroyPipeline(e.pipelineWire);
				// les passes de l'eau suivent leur gabarit
				for (int32 p = 0; p < 2; ++p) {
					if (e.waterPipeline[p].IsValid())
						mDevice->DestroyPipeline(e.waterPipeline[p]);
					e.waterPipeline[p] = {};
					e.waterTried[p] = false;
				}
				e.pipeline = {};
				e.pipelineWire = {};
				e.compiled = false;
				// le nuanceur designe par un indice (vertSrcGL seul, cas 2 de CompilePipeline) se relit : sa variante a
				// pu changer ; un nuanceur explicite ou en ligne reste
				const bool byIndex = !e.desc.vertSrcGL.Empty() && e.desc.fragSrcGL.Empty();
				if (byIndex)
					e.shaderHandle = {};
			}
		}

		void NkMaterialSystem::UpdateRenderPass(NkRenderPassHandle rp) {
			// Stocke uniquement le RP pour la PROCHAINE compilation lazy. Ne pas
			// invalider les pipelines deja compiles : Vulkan accepte un pipeline
			// pour tout RP *compatible* (memes formats d'attachment). Le projet
			// garantit que tous les RPs utilises partagent HDR R16G16B16A16
			// + D32_FLOAT (Geometry pass HDR et tout RT planar reflection HDR).
			// Cela elimine 2 recompiles par frame quand Demo4 alterne passe
			// miroir (rt_rp) et passe principale (Geometry_rp) -> regression
			// FPS observee precedemment.
			mCurrentRP = rp;
		}

		// ── Accès instance / pipeline ─────────────────────────────────────────────
		NkMaterialInstance *NkMaterialSystem::GetInstance(NkMatInstHandle h) const {
			auto *p = mInstanceMap.Find(h.id);
			return p ? *p : nullptr;
		}

		NkPipelineHandle NkMaterialSystem::GetPipeline(NkMatHandle tmpl, NkRenderPassHandle currentRP) {
			if (currentRP.IsValid() && currentRP != mCurrentRP)
				UpdateRenderPass(currentRP);
			auto *e = mTemplates.Find(tmpl.id);
			if (!e)
				return {};
			if (!e->compiled) {
				e->pipeline = CompilePipeline(*e);
				e->compiled = true;
			}
			return e->pipeline;
		}

		// ── Instance ─────────────────────────────────────────────────────────────
		NkMaterialInstance *NkMaterialSystem::CreateInstance(NkMatHandle tmpl) {
			auto *inst = memory::NkGetDefaultAllocator().New<NkMaterialInstance>();
			inst->mHandle = NkMatInstHandle{mNextInstId++};
			inst->mTemplate = tmpl;
			inst->mDirty = true;
			inst->mPBR.albedo = {1, 1, 1, 1};
			inst->mPBR.metallic = 0.f;
			inst->mPBR.roughness = 0.5f;
			inst->mPBR.ao = 1.f;

			// Per-instance GPU UBO. Taille selon type :
			//   NK_MaterialType_Layered    -> sizeof(NkLayeredParams)   (~208 B, 2 PBR + mask)
			//   NK_MaterialType_Layered_V1 -> sizeof(NkLayeredV1Params) (~336 B, 8 PBRLayer + masks)
			//   autres        -> sizeof(NkPBRParams)       (96 B, suffit Toon/Anime aussi)
			const NkMaterialType matType = GetTemplateType(tmpl);
			uint64 uboBytes = sizeof(NkPBRParams);
			if (matType == NkMaterialType::NK_MaterialType_Layered)
				uboBytes = sizeof(NkLayeredParams);
			else if (matType == NkMaterialType::NK_MaterialType_Layered_V1)
				uboBytes = sizeof(NkLayeredV1Params);
			// (07/12/2026) NkToonParams passe a 256 octets (palette, encre,
			// decoupe) : le UBO des types Toon suit, sinon l'ecriture et la plage de 256
			// deborderaient un tampon de 96. Ancien commentaire : « 96 B, suffit Toon/Anime aussi ».
			else if (matType == NkMaterialType::NK_MaterialType_Toon ||
					 matType == NkMaterialType::NK_MaterialType_Toon_Ink ||
					 matType == NkMaterialType::NK_MaterialType_Anime)
				uboBytes = sizeof(NkToonParams);
			inst->mUBO = mDevice->CreateBuffer(NkBufferDesc::Uniform(uboBytes));

			// Allocate descriptor set
			if (mInstDescLayout.IsValid())
				inst->mDescSet = mDevice->AllocateDescriptorSet(mInstDescLayout);

			mInstances.PushBack(inst);
			mInstanceMap.Insert(inst->mHandle.id, inst);
			return inst;
		}

		void NkMaterialSystem::DestroyInstance(NkMaterialInstance *&inst) {
			if (!inst)
				return;
			// M.4 : detache du parent (retire de mChildren) et orpheline les enfants
			// en promouvant leurs valeurs locales (deja copiees -> rien a faire).
			if (inst->mParent) {
				auto &siblings = inst->mParent->mChildren;
				for (uint32 i = 0; i < (uint32)siblings.Size(); ++i) {
					if (siblings[i] == inst) {
						siblings.RemoveAt(i);
						break;
					}
				}
				inst->mParent = nullptr;
			}
			for (auto *child : inst->mChildren) {
				if (child)
					child->mParent = nullptr;
			}
			inst->mChildren.Clear();

			mInstanceMap.Remove(inst->mHandle.id);
			for (uint32 i = 0; i < (uint32)mInstances.Size(); i++) {
				if (mInstances[i] == inst) {
					ReleaseSkin(inst);
					if (inst->mUBO.IsValid())
						mDevice->DestroyBuffer(inst->mUBO);
					if (inst->mDescSet.IsValid())
						mDevice->FreeDescriptorSet(inst->mDescSet);
					memory::NkGetDefaultAllocator().Delete(inst);
					mInstances.RemoveAt(i);
					break;
				}
			}
			inst = nullptr;
		}

		// ── M.4 Hierarchical Instances ───────────────────────────────────────────
		NkMaterialInstance *NkMaterialSystem::CreateChildInstance(NkMaterialInstance *parent) {
			if (!parent)
				return nullptr;
			auto *child = CreateInstance(parent->mTemplate);
			if (!child)
				return nullptr;

			// Copie initiale des params depuis le parent (full snapshot)
			child->mPBR = parent->mPBR;
			child->mToon = parent->mToon;
			child->mLayered = parent->mLayered;
			child->mParams = parent->mParams;
			child->mDirty = true;

			// Tous les masks restent a 0 : l'enfant herite de tout
			child->mPBROverrideMask = 0;
			child->mToonOverrideMask = 0;
			child->mLayeredOverridden = false;
			child->mOverrideParamNames.Clear();

			// Etablit le lien parent->enfant
			child->mParent = parent;
			parent->mChildren.PushBack(child);
			return child;
		}

		// ── M.4 : Propagation des changements aux enfants ────────────────────────
		// Copie un champ PBR depuis ce parent vers tous les enfants non-overrides
		// pour ce bit (recursivement). Idempotent ; safe a appeler quand pas d'enfants.
		void NkMaterialInstance::PropagatePBRField(uint32 bit) {
			for (auto *child : mChildren) {
				if (!child)
					continue;
				if (child->mPBROverrideMask & bit)
					continue; // override -> skip

				// Copie le champ corresp depuis ce parent
				switch (bit) {
					case NK_PBROverrideBit_Albedo:
						child->mPBR.albedo = mPBR.albedo;
						break;
					case NK_PBROverrideBit_Emissive:
						child->mPBR.emissive = mPBR.emissive;
						child->mPBR.emissiveStrength = mPBR.emissiveStrength;
						break;
					case NK_PBROverrideBit_Metallic:
						child->mPBR.metallic = mPBR.metallic;
						break;
					case NK_PBROverrideBit_Roughness:
						child->mPBR.roughness = mPBR.roughness;
						break;
					case NK_PBROverrideBit_AO:
						child->mPBR.ao = mPBR.ao;
						break;
					case NK_PBROverrideBit_Normal_Str:
						child->mPBR.normalStrength = mPBR.normalStrength;
						break;
					case NK_PBROverrideBit_Clearcoat:
						child->mPBR.clearcoat = mPBR.clearcoat;
						child->mPBR.clearcoatRough = mPBR.clearcoatRough;
						break;
					case NK_PBROverrideBit_Subsurface:
						child->mPBR.subsurface = mPBR.subsurface;
						child->mPBR.subsurfaceColor = mPBR.subsurfaceColor;
						break;
					case NK_PBROverrideBit_Anisotropy:
						child->mPBR.anisotropy = mPBR.anisotropy;
						break;
					case NK_PBROverrideBit_Sheen:
						child->mPBR.sheen = mPBR.sheen;
						break;
					case NK_PBROverrideBit_Refl_Floor:
						child->mPBR.reflFloorFaceMode = mPBR.reflFloorFaceMode;
						child->mPBR.reflBlend = mPBR.reflBlend;
						break;
					default:
						break;
				}
				child->mDirty = true;
				child->PropagatePBRField(bit); // recurse aux petits-enfants
			}
		}

		void NkMaterialInstance::PropagateToonField(uint32 bit) {
			for (auto *child : mChildren) {
				if (!child)
					continue;
				if (child->mToonOverrideMask & bit)
					continue;

				switch (bit) {
					case NK_ToonOverrideBit_Albedo:
						child->mToon.albedoColor = mToon.albedoColor;
						break;
					case NK_ToonOverrideBit_Shadow_Th:
						child->mToon.shadowThreshold = mToon.shadowThreshold;
						break;
					case NK_ToonOverrideBit_Shadow_Smooth:
						child->mToon.shadowSmooth = mToon.shadowSmooth;
						break;
					case NK_ToonOverrideBit_Shadow_Color:
						child->mToon.shadowColor = mToon.shadowColor;
						break;
					case NK_ToonOverrideBit_Outline:
						child->mToon.outlineWidth = mToon.outlineWidth;
						child->mToon.outlineColor = mToon.outlineColor;
						child->mOutlineRequested = mOutlineRequested;
						break;
					case NK_ToonOverrideBit_Rim:
						child->mToon.rimIntensity = mToon.rimIntensity;
						child->mToon.rimColor = mToon.rimColor;
						break;
					case NK_ToonOverrideBit_Spec:
						child->mToon.specHardness = mToon.specHardness;
						break;
					case NK_ToonOverrideBit_Matcap:
						child->mToon.matcapStrength = mToon.matcapStrength;
						break;
					case NK_ToonOverrideBit_Bands:
						child->mToon.bands = mToon.bands;
						break;
					case NK_ToonOverrideBit_Dessin: // (07/12/2026)
						child->mToon.drawing = mToon.drawing;
						child->mToon.ink = mToon.ink;
						for (uint32 k = 0; k < 8u; ++k)
							child->mToon.palette[k] = mToon.palette[k];
						break;
					case NK_ToonOverrideBit_Indirect: // (26/12/2026) la lumiere indirecte des aplats
						child->mToon.indirect = mToon.indirect;
						break;
					default:
						break;
				}
				child->mDirty = true;
				child->PropagateToonField(bit);
			}
		}

		void NkMaterialInstance::PropagateLayered() {
			for (auto *child : mChildren) {
				if (!child)
					continue;
				if (child->mLayeredOverridden)
					continue;
				child->mLayered = mLayered;
				child->mDirty = true;
				child->PropagateLayered();
			}
		}

		void NkMaterialInstance::PropagateNamedParam(const NkString &name) {
			for (auto *child : mChildren) {
				if (!child)
					continue;
				if (child->IsNamedOverridden(name))
					continue;
				child->CopyNamedFromParent(name);
				child->mDirty = true;
				child->PropagateNamedParam(name);
			}
		}

		bool NkMaterialInstance::IsNamedOverridden(const NkString &name) const {
			for (auto &n : mOverrideParamNames) {
				if (n == name)
					return true;
			}
			return false;
		}

		void NkMaterialInstance::AddNamedOverride(const NkString &name) {
			if (!IsNamedOverridden(name))
				mOverrideParamNames.PushBack(name);
		}

		// Copie un param nomme depuis mParent vers ce->mParams (insert si absent).
		void NkMaterialInstance::CopyNamedFromParent(const NkString &name) {
			if (!mParent)
				return;
			// Recherche dans le parent
			for (auto &p : mParent->mParams) {
				if (p.name == name) {
					// Cherche dans this->mParams, remplace si trouve, sinon push
					bool found = false;
					for (auto &q : mParams) {
						if (q.name == name && q.kind == p.kind) {
							q = p; // copy struct (kind+union+tex)
							found = true;
							break;
						}
					}
					if (!found)
						mParams.PushBack(p);
					return;
				}
			}
		}

		void NkMaterialInstance::MarkPBRChanged(uint32 bit) {
			mDirty = true;
			if (mParent)
				mPBROverrideMask |= bit;
			PropagatePBRField(bit);
		}

		void NkMaterialInstance::MarkToonChanged(uint32 bit) {
			mDirty = true;
			if (mParent)
				mToonOverrideMask |= bit;
			PropagateToonField(bit);
		}

		void NkMaterialInstance::MarkLayeredChanged() {
			mDirty = true;
			if (mParent)
				mLayeredOverridden = true;
			PropagateLayered();
		}

		void NkMaterialInstance::MarkNamedChanged(const NkString &name) {
			mDirty = true;
			if (mParent)
				AddNamedOverride(name);
			PropagateNamedParam(name);
		}

		// ── M.4 : Reset overrides (re-link au parent pour un champ) ──────────────
		NkMaterialInstance *NkMaterialInstance::ResetPBROverride(NkPBROverrideBit bit) {
			if (!mParent)
				return this;
			if (mPBROverrideMask & (uint32)bit) {
				mPBROverrideMask &= ~(uint32)bit;
				// Resync ce champ depuis le parent puis propage aux petits-enfants
				mParent->PropagatePBRField((uint32)bit);
			}
			return this;
		}

		NkMaterialInstance *NkMaterialInstance::ResetToonOverride(NkToonOverrideBit bit) {
			if (!mParent)
				return this;
			if (mToonOverrideMask & (uint32)bit) {
				mToonOverrideMask &= ~(uint32)bit;
				mParent->PropagateToonField((uint32)bit);
			}
			return this;
		}

		NkMaterialInstance *NkMaterialInstance::ResetNamedOverride(const NkString &name) {
			if (!mParent)
				return this;
			for (uint32 i = 0; i < (uint32)mOverrideParamNames.Size(); ++i) {
				if (mOverrideParamNames[i] == name) {
					mOverrideParamNames.RemoveAt(i);
					mParent->PropagateNamedParam(name);
					return this;
				}
			}
			return this;
		}

		// ── Bind ─────────────────────────────────────────────────────────────────
		// Upload des descriptors/UBO d'une instance SI dirty : extrait de
		// BindInstance pour les chemins qui bindent le set SANS le pipeline
		// materiau (ex. passe G-buffer du DEFERRED : un seul pipeline pour tous
		// les materiaux, mais chaque set d'instance doit etre a jour, sinon les
		// textures ne sont jamais ecrites -> albedo blanc).
		void NkMaterialSystem::UpdateInstanceDescriptors(NkMaterialInstance *inst) {
			NkTextureLibrary *texLib = mTexLib;
			if (!inst || !texLib)
				return;
			if (inst->mDirty && inst->mDescSet.IsValid()) {
				inst->mSkinDirty = inst->mHasSkin; // les textures de la passe de la peau suivent
				// Choisit les paramètres à envoyer selon le type de matériau.
				//   NK_MaterialType_Layered     -> NkLayeredParams   (2 couches physiques + masque).
				//   NK_MaterialType_Layered_V1  -> NkLayeredV1Params (8 couches physiques + masques).
				//   NK_MaterialType_Toon / NK_MaterialType_Toon_Ink / NK_MaterialType_Anime -> NkToonParams.
				//   autres -> NkPBRParams (defaut).
				if (inst->mUBO.IsValid()) {
					NkMaterialType matType = GetTemplateType(inst->mTemplate);
					if (matType == NkMaterialType::NK_MaterialType_Layered) {
						mDevice->WriteBuffer(inst->mUBO, &inst->mLayered, sizeof(NkLayeredParams));
					} else if (matType == NkMaterialType::NK_MaterialType_Layered_V1) {
						mDevice->WriteBuffer(inst->mUBO, &inst->mLayeredV1, sizeof(NkLayeredV1Params));
					} else if (matType == NkMaterialType::NK_MaterialType_Toon ||
							   matType == NkMaterialType::NK_MaterialType_Toon_Ink ||
							   matType == NkMaterialType::NK_MaterialType_Anime) {
						mDevice->WriteBuffer(inst->mUBO, &inst->mToon, sizeof(NkToonParams));
					} else {
						mDevice->WriteBuffer(inst->mUBO, &inst->mPBR, sizeof(NkPBRParams));
					}
				}

				// Handle RHI d'une texture du materiau. LE REPLI DEPEND DU SLOT, et
				// c'est tout l'objet de ce decoupage en deux lambdas.
				//
				// Le blanc est le neutre des slots MULTIPLIES (albedo, ORM, emissive).
				// Il ne l'est PAS pour une normal map : le neutre d'une normale en
				// espace tangent est (0.5, 0.5, 1), qui redonne nTs = (0,0,1) dans le
				// shader, donc N = geomN -- la normale geometrique, inchangee.
				//
				// Avec du blanc, le shader lit nTs = (1,1,1)*2-1 = (1,1,1) et calcule
				// N = normalize(T + B + geomN) : une normale inclinee de 54,7 degres,
				// dont le sens change d'une face a l'autre selon sa base tangente.
				// TOUT objet sans normal map explicite etait touche, car il retombe
				// sur Default_PBR et que normalStrength vaut alors 1.
				//
				// Symptomes (Rihen) : avec un soleil dirige vers le bas, trois faces
				// d'un cube restaient eclairees, et une ponctuelle placee en haut
				// eclairait aussi le dessous. Mesure decisive en vue NORMAL : chaque
				// canal ne prenait plus que DEUX valeurs (~0.21 et ~0.79) -- signature
				// de composantes toutes egales a +-0,577, soit exactement
				// normalize(+-T +-B +-geomN).
				auto GetTexOr = [&](const NkString &name, NkTexHandle fallback) -> NkTextureHandle {
					for (auto &p : inst->mParams)
						if (p.kind == NkMaterialInstance::Param::Kind::NK_Param_Tex && p.name == name)
							return texLib->GetRHIHandle(p.tex);
					return texLib->GetRHIHandle(fallback);
				};
				auto GetTex = [&](const NkString &name) -> NkTextureHandle {
					return GetTexOr(name, texLib->GetWhite1x1());
				};

				NkTextureHandle albedoTex = GetTex("albedo");
				// -- CE QUI EST REELLEMENT LIE, DIT UNE FOIS (26/09/2026) ---------
				// Une contradiction a ete relevee : un binaire ecrivant dans
				// `SetTexture("albedo_map", ...)` aurait montre une texture, alors
				// que cette ligne-ci ne lit que « albedo ». On ne tranche pas par la
				// lecture du code -- c'est elle qui est en cause. On fait donc dire
				// au moteur ce qu'il lie : la texture demandee, ou le blanc 1x1 de
				// repli. Un seul releve suffit.
				{
					static bool sAlbedoReported = false;
					if (!sAlbedoReported) {
						sAlbedoReported = true;
						const NkTextureHandle white = texLib->GetRHIHandle(texLib->GetWhite1x1());
						logger.Info("[NkMaterialSystem] canal albedo lie : id={0} (blanc 1x1 = id={1}) "
									"-> {2}\n",
									albedoTex.id, white.id,
									(albedoTex.id == white.id) ? "REPLI BLANC : rien n'a ete pose sur « albedo »"
															   : "une texture est bien posee sur « albedo »");
					}
				}
				// Binding 4 : matcap si present (Toon/Anime), sinon normal map (PBR).
				// GetTex cherche "matcap" d'abord, retombe sur "normal".
				NkTextureHandle slot4Tex;
				{
					bool found = false;
					for (auto &p : inst->mParams)
						if (p.kind == NkMaterialInstance::Param::Kind::NK_Param_Tex && p.name == "matcap") {
							slot4Tex = texLib->GetRHIHandle(p.tex);
							found = true;
							break;
						}
					if (!found)
						slot4Tex = GetTexOr("normal", texLib->GetNormal1x1());
				}
				NkTextureHandle ormTex = GetTex("orm");
				NkTextureHandle emissiveTex = GetTex("emissive");
				// Hauteur du parallax : blanc = surface au plus haut partout, et
				// l'echelle a zero (defaut) court-circuite la boucle cote shader.
				NkTextureHandle heightTex = GetTex("height");
				// Masque des couches : blanc = masque plein. Voir le commentaire de
				// NK_LayerMaskSource_Tex_R sur le choix de ce repli.
				NkTextureHandle maskTex = GetTex("mask");
				// (09/11/2026) la carte de DETAIL : la normale plate 1x1 sans carte (jamais un
				// emplacement vide : le liant DX11 saute un SRV nul et laisserait la texture
				// du dessin d'avant, defaut ouvert du 09/11)
				NkTextureHandle detailTex = GetTexOr("detail", texLib->GetNormal1x1());

				NkDescriptorWrite writes[8] = {};
				// binding 8: material UBO (binding=4 est pris par texNormal SAMPLER en GL).
				// bufferRange depend du type material (sizeof exact).
				{
					NkMaterialType matType = GetTemplateType(inst->mTemplate);
					uint64 uboRange = sizeof(NkPBRParams);
					if (matType == NkMaterialType::NK_MaterialType_Layered)
						uboRange = sizeof(NkLayeredParams);
					else if (matType == NkMaterialType::NK_MaterialType_Layered_V1)
						uboRange = sizeof(NkLayeredV1Params);
					else if (matType == NkMaterialType::NK_MaterialType_Toon ||
							 matType == NkMaterialType::NK_MaterialType_Toon_Ink ||
							 matType == NkMaterialType::NK_MaterialType_Anime)
						uboRange = sizeof(NkToonParams);
					writes[0].set = inst->mDescSet;
					writes[0].binding = NK_MATBIND_UBO;
					writes[0].type = NkDescriptorType::NK_DescriptorType_Uniform_Buffer;
					writes[0].buffer = inst->mUBO;
					writes[0].bufferRange = uboRange;
				}
				// binding 3-6: textures
				auto fillTex = [&](uint32 idx, uint32 binding, NkTextureHandle tex) {
					writes[idx].set = inst->mDescSet;
					writes[idx].binding = binding;
					writes[idx].type = NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler;
					writes[idx].texture = tex;
					writes[idx].sampler = mLinearSampler;
				};
				fillTex(1, NK_MATBIND_ALBEDO, albedoTex);
				fillTex(2, NK_MATBIND_NORMAL_OR_MATCAP, slot4Tex);
				fillTex(3, NK_MATBIND_ORM, ormTex);
				fillTex(4, NK_MATBIND_EMISSIVE, emissiveTex);
				fillTex(5, NK_MATBIND_HEIGHT, heightTex);
				fillTex(6, LayerMaskBinding(),
						maskTex); // (15/12/2026) etait NK_MATBIND_LAYER_MASK : la meme, sauf mutant
				fillTex(7, NK_MATBIND_DETAIL, detailTex);
				mDevice->UpdateDescriptorSets(writes, 8);
				inst->MarkClean();
			}
		}

		bool NkMaterialSystem::BindInstanceSetOnly(NkICommandBuffer *cmd, NkMaterialInstance *inst) {
			if (!cmd || !inst)
				return false;
			UpdateInstanceDescriptors(inst);
			if (!inst->GetDescSet().IsValid())
				return false;
			cmd->BindDescriptorSet(inst->GetDescSet(), 2);
			return true;
		}

		// Le gabarit de cette instance demande-t-il la file TRANSPARENTE ?
		// Un materiau comme le VERRE porte sa propre fusion alpha dans son
		// pipeline : le rendu des transparents doit alors binder CE pipeline,
		// sinon le verre etait dessine par le shader PBR et n'avait plus rien
		// d'un verre (constate le 11 aout).
		bool NkMaterialSystem::InstanceWantsOwnBlend(NkMaterialInstance *inst) {
			if (!inst)
				return false;
			auto *tmplEntry = mTemplates.Find(inst->mTemplate.id);
			return tmplEntry && tmplEntry->desc.queue == NkRenderQueue::NK_RenderQueue_Transparent;
		}

		// (06/12/2026) L'EAU EN DEUX PASSES : voir la declaration (NkMaterialSystem.h).
		bool NkMaterialSystem::InstanceWaterTwoPasses(NkMaterialInstance *inst) {
			return inst && inst->mWaterTwoPasses && InstanceWantsOwnBlend(inst);
		}

		bool NkMaterialSystem::BindWaterPass(NkICommandBuffer *cmd, NkMaterialInstance *inst, int32 passe) {
			if (!cmd || !inst || passe < 0 || passe > 1)
				return false;
			auto *tmplEntry = mTemplates.Find(inst->mTemplate.id);
			if (!tmplEntry)
				return false;
			if (!tmplEntry->waterPipeline[passe].IsValid() && !tmplEntry->waterTried[passe]) {
				tmplEntry->waterTried[passe] = true;
				tmplEntry->waterPipeline[passe] = CompilePipeline(*tmplEntry, false, passe);
				if (!tmplEntry->waterPipeline[passe].IsValid())
					logger.Errorf("[NkMaterialSystem] passe %d de l'eau : pipeline invalide, dessin d'avant\n",
								  (int)passe);
			}
			if (!tmplEntry->waterPipeline[passe].IsValid())
				return false;
			cmd->BindGraphicsPipeline(tmplEntry->waterPipeline[passe]);
			UpdateInstanceDescriptors(inst);
			if (inst->mDescSet.IsValid())
				cmd->BindDescriptorSet(inst->mDescSet, 2);
			return true;
		}

		// (01/01/2027) LA PASSE DE LA PEAU : voir les déclarations (NkMaterialSystem.h)
		float32 NkPackSkinExit(float32 thicknessMm, const NkVec3f &exit) {
			if (!(thicknessMm > 0.f))
				return 0.f;
			auto level = [](float32 unit, float32 last) {
				const float32 bounded = unit < 0.f ? 0.f : (unit > 1.f ? 1.f : unit);
				return math::NkFloor(bounded * last + 0.5f);
			};
			const float32 thickness = 1.f + level(math::NkLog(thicknessMm / 0.25f) / math::NkLog(160.f), 126.f);
			// la direction sur l'octaèdre déplié
			const float32 length = math::NkSqrt(exit.x * exit.x + exit.y * exit.y + exit.z * exit.z);
			const float32 sum = math::NkFabs(exit.x) + math::NkFabs(exit.y) + math::NkFabs(exit.z);
			float32 a = sum > 0.f ? exit.x / sum : 0.f, b = sum > 0.f ? exit.y / sum : 0.f;
			if (exit.z < 0.f) {
				const float32 folded = (1.f - math::NkFabs(b)) * (a < 0.f ? -1.f : 1.f);
				b = (1.f - math::NkFabs(a)) * (b < 0.f ? -1.f : 1.f);
				a = folded;
			}
			return ((thickness * 64.f + level(a * 0.5f + 0.5f, 63.f)) * 64.f + level(b * 0.5f + 0.5f, 63.f)) * 32.f + level(length, 31.f);
		}

		NkMaterialInstance *NkMaterialInstance::SetSkinTransmission(const NkSkinTransmission *table) {
			mHasSkin = table != nullptr;
			if (table)
				mSkin = *table;
			mSkinDirty = mHasSkin;
			return this;
		}

		void NkMaterialSystem::ReleaseSkin(NkMaterialInstance *inst) {
			if (inst->mSkinUBO.IsValid())
				mDevice->DestroyBuffer(inst->mSkinUBO);
			if (inst->mSkinDescSet.IsValid())
				mDevice->FreeDescriptorSet(inst->mSkinDescSet);
			inst->mSkinUBO = {};
			inst->mSkinDescSet = {};
			if (inst->mEyeUBO.IsValid())
				mDevice->DestroyBuffer(inst->mEyeUBO);
			if (inst->mEyeDescSet.IsValid())
				mDevice->FreeDescriptorSet(inst->mEyeDescSet);
			inst->mEyeUBO = {};
			inst->mEyeDescSet = {};
			if (inst->mHairUBO.IsValid())
				mDevice->DestroyBuffer(inst->mHairUBO);
			if (inst->mHairDescSet.IsValid())
				mDevice->FreeDescriptorSet(inst->mHairDescSet);
			inst->mHairUBO = {};
			inst->mHairDescSet = {};
		}

		void NkMaterialSystem::ReleaseOverlayPipelines() {
			if (mSkinPipeline.IsValid())
				mDevice->DestroyPipeline(mSkinPipeline);
			mSkinPipeline = {};
			mSkinTried = false;
			if (mEyePipeline.IsValid())
				mDevice->DestroyPipeline(mEyePipeline);
			mEyePipeline = {};
			mEyeTried = false;
			if (mHairPipeline.IsValid())
				mDevice->DestroyPipeline(mHairPipeline);
			mHairPipeline = {};
			mHairTried = false;
		}

		NkPipelineHandle NkMaterialSystem::CompileOverlayPipeline(const char *shader, NkBlendFactor background) {
			if (!mShaderLib)
				return {};
			NkGraphicsPipelineDesc pd;
			pd.debugName = shader;
			pd.shader = mShaderLib->GetRHIHandle(mShaderLib->LoadOrCompileVF(shader, "", ""));
			if (!pd.shader.IsValid())
				return {};
			pd.rasterizer = NkRasterizerDesc::NoCull();
			// par-dessus le dessin déjà fait, à la même profondeur, sans la toucher
			pd.depthStencil = NkDepthStencilDesc::Default();
			pd.depthStencil.depthCompareOp = NkCompareOp::NK_CompareOp_Less_Equal;
			pd.depthStencil.depthWriteEnable = false;
			// l'alpha de la cible reste
			NkBlendAttachment b;
			b.blendEnable = true;
			b.srcColor = NkBlendFactor::NK_BlendFactor_One;
			b.dstColor = background;
			b.srcAlpha = NkBlendFactor::NK_BlendFactor_Zero;
			b.dstAlpha = NkBlendFactor::NK_BlendFactor_One;
			pd.blend = NkBlendDesc{};
			pd.blend.attachments[0] = b;
			if (mSharedGlobalLayout.IsValid())
				pd.descriptorSetLayouts.PushBack(mSharedGlobalLayout);
			if (mSharedObjectLayout.IsValid())
				pd.descriptorSetLayouts.PushBack(mSharedObjectLayout);
			if (mInstDescLayout.IsValid())
				pd.descriptorSetLayouts.PushBack(mInstDescLayout);
			// NkVertex3D, comme CompilePipeline
			pd.vertexLayout.AddBinding(0, sizeof(NkVertex3D), false)
				.AddAttribute(0, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 0, "POSITION", 0)
				.AddAttribute(1, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 12, "NORMAL", 0)
				.AddAttribute(2, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 24, "TANGENT", 0)
				.AddAttribute(3, 0, NkVertexFormat::NK_GPUFormat_RG32_Float, 36, "TEXCOORD", 0)
				.AddAttribute(4, 0, NkVertexFormat::NK_GPUFormat_RG32_Float, 44, "TEXCOORD", 1)
				.AddAttribute(5, 0, NkVertexFormat::NK_GPUFormat_RGBA8_Unorm, 52, "COLOR", 0);
			pd.renderPass = mCurrentRP;
			return mDevice->CreateGraphicsPipeline(pd);
		}

		bool NkMaterialSystem::UpdateSkinDescriptors(NkMaterialInstance *inst) {
			if (!mTexLib || !mInstDescLayout.IsValid())
				return false;
			if (!inst->mSkinUBO.IsValid())
				inst->mSkinUBO = mDevice->CreateBuffer(NkBufferDesc::Uniform(sizeof(NkSkinTransmission)));
			if (!inst->mSkinDescSet.IsValid())
				inst->mSkinDescSet = mDevice->AllocateDescriptorSet(mInstDescLayout);
			if (!inst->mSkinUBO.IsValid() || !inst->mSkinDescSet.IsValid())
				return false;
			if (!inst->mSkinDirty)
				return true;
			inst->mSkin.normalStrength = inst->mPBR.normalStrength;
			mDevice->WriteBuffer(inst->mSkinUBO, &inst->mSkin, sizeof(NkSkinTransmission));
			auto find = [&](const char *name, NkTexHandle fallback) -> NkTextureHandle {
				for (const auto &p : inst->mParams)
					if (p.kind == NkMaterialInstance::Param::Kind::NK_Param_Tex && p.name == name)
						return mTexLib->GetRHIHandle(p.tex);
				return mTexLib->GetRHIHandle(fallback);
			};
			const NkTexHandle white = mTexLib->GetWhite1x1();
			const NkTexHandle flat = mTexLib->GetNormal1x1();
			// toutes les liaisons du jeu : une place vide garderait la texture du dessin d'avant sous DX11
			const uint32 places[7] = {NK_MATBIND_ALBEDO, NK_MATBIND_NORMAL_OR_MATCAP, NK_MATBIND_ORM, NK_MATBIND_EMISSIVE,
									  NK_MATBIND_HEIGHT, LayerMaskBinding(),		  NK_MATBIND_DETAIL};
			const NkTextureHandle textures[7] = {find("albedo", white),	  find("normal", flat), find("orm", white),
												 find("emissive", white), find("height", white), find("mask", white),
												 find("detail", flat)};
			NkDescriptorWrite writes[8] = {};
			writes[0].set = inst->mSkinDescSet;
			writes[0].binding = NK_MATBIND_UBO;
			writes[0].type = NkDescriptorType::NK_DescriptorType_Uniform_Buffer;
			writes[0].buffer = inst->mSkinUBO;
			writes[0].bufferRange = sizeof(NkSkinTransmission);
			for (uint32 i = 0; i < 7u; ++i) {
				writes[i + 1u].set = inst->mSkinDescSet;
				writes[i + 1u].binding = places[i];
				writes[i + 1u].type = NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler;
				writes[i + 1u].texture = textures[i];
				writes[i + 1u].sampler = mLinearSampler;
			}
			mDevice->UpdateDescriptorSets(writes, 8);
			inst->mSkinDirty = false;
			return true;
		}

		bool NkMaterialSystem::BindSkinPass(NkICommandBuffer *cmd, NkMaterialInstance *inst) {
			if (!cmd || !inst || !inst->mHasSkin || mWireframe)
				return false;
			if (!mSkinPipeline.IsValid() && !mSkinTried) {
				mSkinTried = true;
				mSkinPipeline = CompileOverlayPipeline("SkinTransmission", NkBlendFactor::NK_BlendFactor_One);
				logger.Info("[NkMaterialSystem] passe de la peau : pipeline {0}\n",
							mSkinPipeline.IsValid() ? "pret" : "INVALIDE, le dessin d'avant reste");
			}
			if (!mSkinPipeline.IsValid() || !UpdateSkinDescriptors(inst))
				return false;
			cmd->BindGraphicsPipeline(mSkinPipeline);
			cmd->BindDescriptorSet(inst->mSkinDescSet, 2);
			return true;
		}

		NkMaterialInstance *NkMaterialInstance::SetEyeSurface(const NkEyeSurface *eye, NkTexHandle iris, NkTexHandle light,
															  NkTexHandle sclera) {
			mHasEye = eye != nullptr;
			if (eye)
				mEye = *eye;
			mEyeTextures[0] = iris;
			mEyeTextures[1] = light;
			mEyeTextures[2] = sclera;
			mEyeDirty = mHasEye;
			return this;
		}

		bool NkMaterialSystem::UpdateEyeDescriptors(NkMaterialInstance *inst) {
			if (!mTexLib || !mInstDescLayout.IsValid())
				return false;
			if (!inst->mEyeUBO.IsValid())
				inst->mEyeUBO = mDevice->CreateBuffer(NkBufferDesc::Uniform(sizeof(NkEyeSurface)));
			if (!inst->mEyeDescSet.IsValid())
				inst->mEyeDescSet = mDevice->AllocateDescriptorSet(mInstDescLayout);
			if (!inst->mEyeUBO.IsValid() || !inst->mEyeDescSet.IsValid())
				return false;
			if (!inst->mEyeDirty)
				return true;
			mDevice->WriteBuffer(inst->mEyeUBO, &inst->mEye, sizeof(NkEyeSurface));
			// toutes les liaisons du jeu, comme la passe de la peau ; les trois premières portent l'œil
			const NkTexHandle white = mTexLib->GetWhite1x1();
			const uint32 places[7] = {NK_MATBIND_ALBEDO, NK_MATBIND_NORMAL_OR_MATCAP, NK_MATBIND_ORM,	NK_MATBIND_EMISSIVE,
									  NK_MATBIND_HEIGHT, LayerMaskBinding(),		  NK_MATBIND_DETAIL};
			NkDescriptorWrite writes[8] = {};
			writes[0].set = inst->mEyeDescSet;
			writes[0].binding = NK_MATBIND_UBO;
			writes[0].type = NkDescriptorType::NK_DescriptorType_Uniform_Buffer;
			writes[0].buffer = inst->mEyeUBO;
			writes[0].bufferRange = sizeof(NkEyeSurface);
			for (uint32 i = 0; i < 7u; ++i) {
				const bool ours = i < 3u && inst->mEyeTextures[i].IsValid();
				writes[i + 1u].set = inst->mEyeDescSet;
				writes[i + 1u].binding = places[i];
				writes[i + 1u].type = NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler;
				writes[i + 1u].texture = mTexLib->GetRHIHandle(ours ? inst->mEyeTextures[i] : white);
				writes[i + 1u].sampler = mLinearSampler;
			}
			mDevice->UpdateDescriptorSets(writes, 8);
			inst->mEyeDirty = false;
			return true;
		}

		bool NkMaterialSystem::BindEyePass(NkICommandBuffer *cmd, NkMaterialInstance *inst) {
			if (!cmd || !inst || !inst->mHasEye || mWireframe)
				return false;
			if (!mEyePipeline.IsValid() && !mEyeTried) {
				mEyeTried = true;
				mEyePipeline = CompileOverlayPipeline("EyeSurface", NkBlendFactor::NK_BlendFactor_Zero);
				logger.Info("[NkMaterialSystem] passe de l'oeil : pipeline {0}\n",
							mEyePipeline.IsValid() ? "pret" : "INVALIDE, le dessin d'avant reste");
			}
			if (!mEyePipeline.IsValid() || !UpdateEyeDescriptors(inst))
				return false;
			cmd->BindGraphicsPipeline(mEyePipeline);
			cmd->BindDescriptorSet(inst->mEyeDescSet, 2);
			return true;
		}

		NkMaterialInstance *NkMaterialInstance::SetHairStrands(const NkHairStrands *hair) {
			mHasHair = hair != nullptr;
			if (hair)
				mHair = *hair;
			mHairDirty = mHasHair;
			return this;
		}

		bool NkMaterialSystem::UpdateHairDescriptors(NkMaterialInstance *inst) {
			if (!mTexLib || !mInstDescLayout.IsValid())
				return false;
			if (!inst->mHairUBO.IsValid())
				inst->mHairUBO = mDevice->CreateBuffer(NkBufferDesc::Uniform(sizeof(NkHairStrands)));
			if (!inst->mHairDescSet.IsValid())
				inst->mHairDescSet = mDevice->AllocateDescriptorSet(mInstDescLayout);
			if (!inst->mHairUBO.IsValid() || !inst->mHairDescSet.IsValid())
				return false;
			if (!inst->mHairDirty)
				return true;
			mDevice->WriteBuffer(inst->mHairUBO, &inst->mHair, sizeof(NkHairStrands));
			// toutes les liaisons du jeu, comme les deux autres passes : une place vide garderait la texture d'avant sous DX11
			const uint32 places[7] = {NK_MATBIND_ALBEDO, NK_MATBIND_NORMAL_OR_MATCAP, NK_MATBIND_ORM,	NK_MATBIND_EMISSIVE,
									  NK_MATBIND_HEIGHT, LayerMaskBinding(),		  NK_MATBIND_DETAIL};
			NkDescriptorWrite writes[8] = {};
			writes[0].set = inst->mHairDescSet;
			writes[0].binding = NK_MATBIND_UBO;
			writes[0].type = NkDescriptorType::NK_DescriptorType_Uniform_Buffer;
			writes[0].buffer = inst->mHairUBO;
			writes[0].bufferRange = sizeof(NkHairStrands);
			for (uint32 i = 0; i < 7u; ++i) {
				writes[i + 1u].set = inst->mHairDescSet;
				writes[i + 1u].binding = places[i];
				writes[i + 1u].type = NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler;
				writes[i + 1u].texture = mTexLib->GetRHIHandle(mTexLib->GetWhite1x1());
				writes[i + 1u].sampler = mLinearSampler;
			}
			mDevice->UpdateDescriptorSets(writes, 8);
			inst->mHairDirty = false;
			return true;
		}

		bool NkMaterialSystem::BindHairPass(NkICommandBuffer *cmd, NkMaterialInstance *inst) {
			if (!cmd || !inst || !inst->mHasHair || mWireframe)
				return false;
			if (!mHairPipeline.IsValid() && !mHairTried) {
				mHairTried = true;
				mHairPipeline = CompileOverlayPipeline("HairStrands", NkBlendFactor::NK_BlendFactor_One_Minus_Src_Alpha);
				logger.Info("[NkMaterialSystem] passe des poils : pipeline {0}\n",
							mHairPipeline.IsValid() ? "pret" : "INVALIDE, le dessin d'avant reste");
			}
			if (!mHairPipeline.IsValid() || !UpdateHairDescriptors(inst))
				return false;
			cmd->BindGraphicsPipeline(mHairPipeline);
			cmd->BindDescriptorSet(inst->mHairDescSet, 2);
			return true;
		}

		float32 NkMaterialSystem::InstanceOutlineWidth(NkMaterialInstance *inst) {
			if (!inst)
				return 0.f;
			auto *t = mTemplates.Find(inst->mTemplate.id);
			if (!t)
				return 0.f;
			(void)t;
			// LA COQUE (FlushToonOutline) NE SE TRACE QUE SUR DEMANDE EXPLICITE
			// (14/10/2026) : SetHullOutline() appele sur l'instance, quel que
			// soit le materiau -- Toon d'un style cartoon, PBR d'un style
			// « Rihen » (matiere realiste, silhouette dessinee). SetOutline seul
			// ne l'arme pas : NKCraft et NkMaterialLibrary l'appellent sur leurs
			// Toon, qui gardent ainsi leur seul contour d'ecran (fwidth de N,
			// toon.frag), sans trait double ni changement d'image.
			if (!inst->mOutlineRequested)
				return 0.f;
			const float32 w = inst->GetToon().outlineWidth;
			return w > 0.f ? w : 0.f;
		}

		NkVec3f NkMaterialSystem::InstanceOutlineColor(NkMaterialInstance *inst) {
			if (!inst)
				return {0.f, 0.f, 0.f};
			const NkVec4f c = inst->GetToon().outlineColor;
			return {c.x, c.y, c.z};
		}

		float32 NkMaterialSystem::InstanceInkPx(NkMaterialInstance *inst) {
			if (!inst || GetTemplateType(inst->mTemplate) != NkMaterialType::NK_MaterialType_Toon)
				return 0.f;
			const float32 w = inst->GetToon().drawing.z;
			return w > 0.f ? w : 0.f;
		}

		bool NkMaterialSystem::BindInstance(NkICommandBuffer *cmd, NkMaterialInstance *inst) {
			NkTextureLibrary *texLib = mTexLib;
			if (!inst)
				return false;
			auto *tmplEntry = mTemplates.Find(inst->mTemplate.id);
			if (!tmplEntry)
				return false;

			if (!tmplEntry->compiled) {
				tmplEntry->pipeline = CompilePipeline(*tmplEntry);
				tmplEntry->compiled = true;
			}
			// Mode WIREFRAME : binde la variante fil-de-fer (compilée à la demande) au
			// lieu du pipeline plein. Même shader/layout -> descriptors compatibles.
			NkPipelineHandle usePipe = tmplEntry->pipeline;
			if (mWireframe) {
				if (!tmplEntry->pipelineWire.IsValid())
					tmplEntry->pipelineWire = CompilePipeline(*tmplEntry, /*forceWireframe*/ true);
				if (tmplEntry->pipelineWire.IsValid())
					usePipe = tmplEntry->pipelineWire;
			}
			if (usePipe.IsValid())
				cmd->BindGraphicsPipeline(usePipe);

			UpdateInstanceDescriptors(inst);

			if (inst->mDescSet.IsValid())
				cmd->BindDescriptorSet(inst->mDescSet, 2);

			return true;
		}

		NkPipelineHandle NkMaterialSystem::CompilePipeline(TemplateEntry &t, bool forceWireframe, int32 waterPass) {
			// Chargement lazy du shader au premier CompilePipeline().
			// Priority :
			//   1. shaderHandle deja valide (custom material ou appel precedent)
			//   2. shaderDir hint dans vertSrcGL → LoadOrCompileVF depuis disque
			//      (nom prefixe "MatSys_<dir>" pour eviter collision avec NkRender3D)
			//   3. sources inline vertSrcVK/fragSrcVK (cas NK_CUSTOM)
			//   4. skip → template param-only, aucun rendu direct
			::nkentseu::NkShaderHandle sh = t.shaderHandle;
			// (06/12/2026) UNE PASSE DE L'EAU : son propre nuanceur (Resources/NKRenderer/Shaders/
			// EauTransmission ou EauSurface), jamais celui du gabarit, qui reste tel quel (t.shaderHandle n'est pas
			// touche)
			if (waterPass >= 0) {
				sh = {};
				if (mShaderLib) {
					auto waterProgram =
						mShaderLib->LoadOrCompileVF(waterPass == 0 ? "EauTransmission" : "EauSurface", "", "");
					sh = mShaderLib->GetRHIHandle(waterProgram);
				}
				if (!sh.IsValid())
					return {};
			}

			if (!sh.IsValid() && mShaderLib) {
				// Cas 2 : hint de chemin stocke dans vertSrcGL par RegisterBuiltins
				const NkString &shaderDirHint = t.desc.vertSrcGL;
				const bool isHint = !shaderDirHint.Empty() && t.desc.fragSrcGL.Empty(); // hint = vertSrcGL seul
				if (isHint) {
					NkString matSysName = NkString("MatSys_") + shaderDirHint;
					auto prog = mShaderLib->LoadOrCompileVF(shaderDirHint, "", "");
					// On reuse le handle existant si deja compile (mByName["PBR"]).
					// Pour le pipeline MatSys on prend directement le RHI handle.
					sh = mShaderLib->GetRHIHandle(prog);
					t.shaderHandle = sh;
				}

				// Cas 3 : sources inline (NK_CUSTOM ou override explicite)
				if (!sh.IsValid()) {
					const bool hasVK = !t.desc.vertSrcVK.Empty() && !t.desc.fragSrcVK.Empty();
					const bool hasGL = !t.desc.fragSrcGL.Empty(); // vrai inline (pas hint)
					if (hasVK || hasGL) {
						const NkString &vs = hasVK ? t.desc.vertSrcVK : t.desc.vertSrcGL;
						const NkString &fs = hasVK ? t.desc.fragSrcVK : t.desc.fragSrcGL;
						auto prog = mShaderLib->CompileVF(vs, fs, t.desc.name);
						sh = mShaderLib->GetRHIHandle(prog);
						t.shaderHandle = sh;
					}
				}
			}

			if (!sh.IsValid()) {
				logger.Info("[NkMaterialSystem] '{0}': no shader available, "
							"skip pipeline compile\n",
							t.desc.name);
				return {};
			}

			NkGraphicsPipelineDesc pd;
			pd.debugName = t.desc.name.CStr();
			pd.shader = sh;

			// Rasterizer
			// D.1 : NoCull par defaut, meme raison que PBR pipeline (NkRender3D::EnsurePBRPipeline) :
			// les meshes primitifs (icosphere, etc.) n'ont pas de winding CCW garanti.
			pd.rasterizer = NkRasterizerDesc::NoCull();
			if (t.desc.cullMode == NkCullMode::NK_CullMode_Back)
				pd.rasterizer.cullMode = nkentseu::NkCullMode::NK_CullMode_Back;
			else if (t.desc.cullMode == NkCullMode::NK_CullMode_Front)
				pd.rasterizer.cullMode = nkentseu::NkCullMode::NK_CullMode_Front;
			if (t.desc.fillMode == NkFillMode::NK_FillMode_Wireframe || forceWireframe)
				pd.rasterizer.fillMode = nkentseu::NkFillMode::NK_FillMode_Wireframe;

			// Depth
			if (!t.desc.depthTest) {
				pd.depthStencil = NkDepthStencilDesc::NoDepth();
			} else {
				pd.depthStencil = NkDepthStencilDesc::Default();
				pd.depthStencil.depthWriteEnable = t.desc.depthWrite;
			}

			// Blend
			// LA FILE DECIDE AUSSI. Un gabarit en file TRANSPARENTE dont le
			// blendMode restait au defaut (OPAQUE) compilait un pipeline SANS
			// fusion : le Verre etait bien route vers les transparents, bindait
			// bien son propre pipeline... qui ecrasait le fond au lieu de s'y
			// melanger. D'ou un verre parfaitement opaque malgre un alpha
			// Fresnel correct (« est-ce que le verre peut etre transparent ? »,
			// Rihen, 12 aout). Declarer la file suffit desormais.
			const bool queueTrans = (t.desc.queue == NkRenderQueue::NK_RenderQueue_Transparent);
			switch (t.desc.blendMode) {
				case NkBlendMode::NK_BlendMode_Alpha:
					pd.blend = NkBlendDesc::Alpha();
					break;
				case NkBlendMode::NK_BlendMode_Additive:
					pd.blend = NkBlendDesc::Additive();
					break;
				default:
					pd.blend = queueTrans ? NkBlendDesc::Alpha() : NkBlendDesc::Opaque();
					// (20/11/2026) LA CIBLE DES REFLETS DANS L'ECRAN (SetSsrMrt) : un gabarit opaque dessine par
					// le nuanceur PBR (sa variante PBRSsrP y sort normale, rugosite, poids) la declare ecrite ; les
					// autres pipelines de la passe la gardent sans ecriture (le dorsal complete).
					if (mSsrMrt && !queueTrans && !forceWireframe &&
						(t.desc.type == NkMaterialType::NK_MaterialType_PBR_Metallic ||
						 t.desc.type == NkMaterialType::NK_MaterialType_Archiviz))
						pd.blend.attachments.PushBack(NkBlendAttachment::Opaque());
					break;
			}
			// FACES ARRIERE ELIMINEES pour une famille transparente. Le
			// NoCull par defaut laissait l'ORDRE DU BUFFER D'INDICES decider
			// quelle paroi gagne : selon l'angle, le meme cube de verre
			// montrait tantot son interieur (volume correct), tantot un simple
			// quadrilatere PLAT : deux images pour un seul reglage (captures de
			// Rihen, 12 aout 10h49). Ne garder que les faces AVANT donne un
			// resultat STABLE quel que soit le point de vue ; c'est aussi ce
			// que fait EEVEE, dont le mode fondu elimine les faces arriere par
			// defaut. Le volume interne reviendra avec la double passe
			// arriere/avant, comme PBR_Blend : mais elle demande DEUX pipelines
			// par gabarit, chantier a part.
			if (queueTrans)
				pd.rasterizer.cullMode = nkentseu::NkCullMode::NK_CullMode_Back;
			// (06/12/2026) LES DEUX PASSES DE L'EAU (BindWaterPass ; rien ne change sinon) :
			//   0 EauTransmission : fond x T par canal (source x 0 + destination x couleur source), l'alpha de la
			//     cible garde ; la profondeur testee et ecrite comme le Verre ;
			//   1 EauSurface : + F x ciel + soleil (un + un), l'alpha garde ; profondeur testee en « inferieur ou
			//     egal » (la meme surface que la passe 0, memes sommets) et non ecrite.
			if (waterPass >= 0) {
				NkBlendAttachment b;
				b.blendEnable = true;
				b.srcColor = waterPass == 0 ? NkBlendFactor::NK_BlendFactor_Zero : NkBlendFactor::NK_BlendFactor_One;
				// (08/12/2026, decision du coordinateur) passe 1 : destination x (1 - alpha source) au
				// lieu de x 1. Neutre au bit tant que EauSurface ecrit alpha 0 (ce qu'elle fait) ; ouvre a la surface
				// le droit de doser le dessous (E-1 : reflets masques par la houle qui rentrent dans l'eau). Ligne
				// d'avant : b.dstColor = waterPass == 0 ? NkBlendFactor::NK_BlendFactor_Src_Color :
				// NkBlendFactor::NK_BlendFactor_One;
				b.dstColor = waterPass == 0 ? NkBlendFactor::NK_BlendFactor_Src_Color
										   : NkBlendFactor::NK_BlendFactor_One_Minus_Src_Alpha;
				b.srcAlpha = NkBlendFactor::NK_BlendFactor_Zero;
				b.dstAlpha = NkBlendFactor::NK_BlendFactor_One;
				pd.blend = NkBlendDesc{};
				pd.blend.attachments[0] = b;
				if (waterPass == 1) {
					pd.depthStencil.depthCompareOp = NkCompareOp::NK_CompareOp_Less_Equal;
					pd.depthStencil.depthWriteEnable = false;
				}
			}
			// (28/11/2026) la couverture alpha du feuillage (SetFoliageCoverage, NkMaterialSystem.h)
			if (mFoliageCoverage && t.desc.type == NkMaterialType::NK_MaterialType_Foliage && !queueTrans &&
				!forceWireframe)
				pd.blend.alphaToCoverage = true;

			// LA PROFONDEUR RESTE ECRITE, meme en file transparente. Couper
			// l'ecriture semblait juste (ne pas masquer ce qui est derriere)
			// mais ce pipeline sert AUSSI aux objets opaques de la famille
			// un verre a opacite 1 ne s'inscrivait alors pas dans le tampon, et
			// les axes du plan se voyaient AU TRAVERS (Rihen, 12 aout). Un
			// pipeline est un etat FIGE : il ne peut pas decider au cas par cas.
			// Les transparents generiques, eux, passent par PBR_Blend, qui est
			// deja en profondeur LECTURE SEULE.

			// Dispositions des jeux de liaisons (doivent correspondre à NkRender3D) :
			//   set 0 = global (caméra, lampes, ombres, éclairage par image) : fourni par SetSharedContext
			//   set 1 = par objet (matrice modèle, os) : fourni par SetSharedContext
			//   set 2 = par instance (bloc de paramètres et textures) : propre à NkMaterialSystem
			if (mSharedGlobalLayout.IsValid())
				pd.descriptorSetLayouts.PushBack(mSharedGlobalLayout);
			if (mSharedObjectLayout.IsValid())
				pd.descriptorSetLayouts.PushBack(mSharedObjectLayout);
			if (mInstDescLayout.IsValid())
				pd.descriptorSetLayouts.PushBack(mInstDescLayout);

			// Vertex layout NkVertex3D : identical au layout de NkRender3D.
			// Reconstruit ici car stocker un NkVertexLayout (qui contient un NkVector)
			// comme membre crashe lors de l'operator= (allocateur null au moment de
			// SetSharedContext). La structure NkVertex3D est {pos12,normal12,tangent12,
			// uv8,uv28,color4} = 56 bytes, offsets 0/12/24/36/44/52.
			pd.vertexLayout.AddBinding(0, sizeof(NkVertex3D), false)
				.AddAttribute(0, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 0, "POSITION", 0)
				.AddAttribute(1, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 12, "NORMAL", 0)
				.AddAttribute(2, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 24, "TANGENT", 0)
				.AddAttribute(3, 0, NkVertexFormat::NK_GPUFormat_RG32_Float, 36, "TEXCOORD", 0)
				.AddAttribute(4, 0, NkVertexFormat::NK_GPUFormat_RG32_Float, 44, "TEXCOORD", 1)
				.AddAttribute(5, 0, NkVertexFormat::NK_GPUFormat_RGBA8_Unorm, 52, "COLOR", 0);

			// Render pass (Vulkan exige la compat RP a la creation du pipeline).
			// Sur OpenGL mCurrentRP est invalide, le backend GL ignore ce champ.
			pd.renderPass = mCurrentRP;

			return mDevice->CreateGraphicsPipeline(pd);
		}

		const NkString *NkMaterialSystem::GetTemplateName(NkMatHandle h) const {
			auto *e = mTemplates.Find(h.id);
			return e ? &e->desc.name : nullptr;
		}

		NkMaterialType NkMaterialSystem::GetTemplateType(NkMatHandle h) const {
			auto *e = mTemplates.Find(h.id);
			return e ? e->desc.type : NkMaterialType::NK_MaterialType_PBR_Metallic;
		}

		void NkMaterialSystem::FlushCompilations() {
			for (auto &pair : mTemplates) {
				TemplateEntry &e = pair.Second;
				if (!e.compiled) {
					e.pipeline = CompilePipeline(e);
					e.compiled = true;
				}
			}
		}

		// ── NkMaterialInstance setters ────────────────────────────────────────────
		// M.4 : chaque setter marque overridé (si enfant) + propage aux enfants
		// via MarkPBRChanged / MarkToonChanged.
		NkMaterialInstance *NkMaterialInstance::SetAlbedo(NkVec3f c, float32 a) {
			mPBR.albedo = {c.x, c.y, c.z, a};
			mToon.albedoColor = {c.x, c.y, c.z, a};
			MarkPBRChanged(NK_PBROverrideBit_Albedo);
			MarkToonChanged(NK_ToonOverrideBit_Albedo);
			return this;
		}

		NkMaterialInstance *NkMaterialInstance::SetMetallic(float32 v) {
			mPBR.metallic = v;
			mToon.metallic = v; // teinte spec Toon/Anime : 0=blanc, 1=albedo
			MarkPBRChanged(NK_PBROverrideBit_Metallic);
			// Pas de bit Toon dédié pour metallic (partage de la valeur : accept
			// que le metallic Toon suit le PBR via le meme setter, override
			// groupe sur le bit PBR_METALLIC seul).
			return this;
		}

		NkMaterialInstance *NkMaterialInstance::SetRoughness(float32 v) {
			mPBR.roughness = v;
			MarkPBRChanged(NK_PBROverrideBit_Roughness);
			return this;
		}

		NkMaterialInstance *NkMaterialInstance::SetEmissive(NkVec3f c, float32 str) {
			mPBR.emissive = {c.x, c.y, c.z, 1};
			mPBR.emissiveStrength = str;
			MarkPBRChanged(NK_PBROverrideBit_Emissive);
			return this;
		}

		NkMaterialInstance *NkMaterialInstance::SetSubsurface(float32 v, NkVec3f c) {
			mPBR.subsurface = v;
			mPBR.subsurfaceColor = {c.x, c.y, c.z, 1};
			MarkPBRChanged(NK_PBROverrideBit_Subsurface);
			return this;
		}

		// Anisotropie et sheen : les CHAMPS et les drapeaux existaient depuis le
		// debut, seuls les setters manquaient (exposition du panneau materiau
		// complet, 11 aout : demande de Rihen : « tout ce qui est public »).
		NkMaterialInstance *NkMaterialInstance::SetAnisotropy(float32 v) {
			mPBR.anisotropy = v;
			MarkPBRChanged(NK_PBROverrideBit_Anisotropy);
			return this;
		}

		NkMaterialInstance *NkMaterialInstance::SetSheen(float32 v) {
			mPBR.sheen = v;
			MarkPBRChanged(NK_PBROverrideBit_Sheen);
			return this;
		}

		NkMaterialInstance *NkMaterialInstance::SetClearcoat(float32 v, float32 r) {
			mPBR.clearcoat = v;
			mPBR.clearcoatRough = r;
			MarkPBRChanged(NK_PBROverrideBit_Clearcoat);
			return this;
		}

		NkMaterialInstance *NkMaterialInstance::SetToonThreshold(float32 v) {
			mToon.shadowThreshold = v;
			MarkToonChanged(NK_ToonOverrideBit_Shadow_Th);
			return this;
		}

		NkMaterialInstance *NkMaterialInstance::SetToonSmooth(float32 v) {
			mToon.shadowSmooth = v;
			MarkToonChanged(NK_ToonOverrideBit_Shadow_Smooth);
			return this;
		}

		NkMaterialInstance *NkMaterialInstance::SetToonShadowColor(NkVec3f c) {
			mToon.shadowColor = {c.x, c.y, c.z, 1};
			MarkToonChanged(NK_ToonOverrideBit_Shadow_Color);
			return this;
		}

		NkMaterialInstance *NkMaterialInstance::SetOutline(float32 w, NkVec3f c) {
			mToon.outlineWidth = w;
			mToon.outlineColor = {c.x, c.y, c.z, 1};
			MarkToonChanged(NK_ToonOverrideBit_Outline);
			return this;
		}

		NkMaterialInstance *NkMaterialInstance::SetHullOutline(float32 w, NkVec3f c) {
			SetOutline(w, c);
			mOutlineRequested = w > 0.f;
			return this;
		}

		// (06/12/2026) voir la declaration (NkMaterialSystem.h)
		NkMaterialInstance *NkMaterialInstance::SetWaterTwoPasses(bool b) {
			mWaterTwoPasses = b;
			return this;
		}

		NkMaterialInstance *NkMaterialInstance::SetRim(float32 intensity, NkVec3f c) {
			mToon.rimIntensity = intensity;
			mToon.rimColor = {c.x, c.y, c.z, 1};
			MarkToonChanged(NK_ToonOverrideBit_Rim);
			return this;
		}

		NkMaterialInstance *NkMaterialInstance::SetSpecHardness(float32 v) {
			mToon.specHardness = v;
			MarkToonChanged(NK_ToonOverrideBit_Spec);
			return this;
		}

		NkMaterialInstance *NkMaterialInstance::SetMatcapMap(NkTexHandle t) {
			return SetTexture("matcap", t);
		}

		NkMaterialInstance *NkMaterialInstance::SetMatcapStrength(float32 v) {
			mToon.matcapStrength = v;
			MarkToonChanged(NK_ToonOverrideBit_Matcap);
			return this;
		}

		NkMaterialInstance *NkMaterialInstance::SetToonBands(float32 n) {
			// Borne : moins de 2 tons n'a pas de sens (2 = l'ancien cel) ; au-dela
			// de 8 les paliers ne se distinguent plus d'un degrade.
			mToon.bands = n < 2.f ? 2.f : (n > 8.f ? 8.f : n);
			MarkToonChanged(NK_ToonOverrideBit_Bands);
			return this;
		}

		// ── RENDU DESSINE (07/12/2026) ─────────────────────
		NkMaterialInstance *NkMaterialInstance::SetToonPalette(const float32 *seuils, const NkVec3f *colors, uint32 n) {
			if (!seuils || !colors)
				n = 0;
			if (n > 8u)
				n = 8u;
			for (uint32 k = 0; k < 8u; ++k) {
				if (k < n)
					mToon.palette[k] = {colors[k].x, colors[k].y, colors[k].z, seuils[k]};
				else
					mToon.palette[k] = {0.f, 0.f, 0.f, 2.f}; // seuil hors d'atteinte : jamais choisie
			}
			mToon.drawing.x = (float32)n;
			MarkToonChanged(NK_ToonOverrideBit_Dessin);
			return this;
		}

		NkMaterialInstance *NkMaterialInstance::SetInk(float32 widthPx, NkVec3f color, float32 innerPx) {
			mToon.drawing.z = widthPx > 0.f ? widthPx : 0.f;
			mToon.drawing.w = (widthPx > 0.f && innerPx > 0.f) ? innerPx : 0.f;
			// (07/12/2026) encre.a porte l'option « couleurs exactes » (SetExactColors) : gardee.
			mToon.ink = {color.x, color.y, color.z, mToon.ink.w};
			MarkToonChanged(NK_ToonOverrideBit_Dessin);
			return this;
		}

		NkMaterialInstance *NkMaterialInstance::SetExactColors(bool enabled) {
			mToon.ink.w = enabled ? 2.f : 1.f;
			MarkToonChanged(NK_ToonOverrideBit_Dessin);
			return this;
		}

		// (26/12/2026) LUMIERE INDIRECTE DES APLATS : lue par toon.frag dans la seule branche a palette.
		// Mode 0 remet tout a zero : le bloc redevient celui d'un materiau qui n'a jamais appele ceci.
		NkMaterialInstance *NkMaterialInstance::SetToonIndirect(int32 mode, float32 gainProbes, float32 constantLevel) {
			if (mode < 1 || mode > 2) {
				mToon.indirect = {0.f, 0.f, 0.f, 0.f};
			} else {
				mToon.indirect = {(float32)mode, gainProbes > 0.f ? gainProbes : 0.f,
								  constantLevel > 0.f ? constantLevel : 0.f, 0.f};
			}
			MarkToonChanged(NK_ToonOverrideBit_Indirect);
			return this;
		}

		NkMaterialInstance *NkMaterialInstance::SetAlphaCutout(float32 threshold) {
			mToon.drawing.y = threshold > 0.f ? (threshold < 1.f ? threshold : 1.f) : 0.f;
			MarkToonChanged(NK_ToonOverrideBit_Dessin);
			return this;
		}

		NkMaterialInstance *NkMaterialInstance::SetReflFloorFaceMode(int32 mode) {
			mPBR.reflFloorFaceMode = (float32)mode;
			MarkPBRChanged(NK_PBROverrideBit_Refl_Floor);
			return this;
		}

		NkMaterialInstance *NkMaterialInstance::SetReflFloorBlend(float32 blend) {
			mPBR.reflBlend = blend;
			MarkPBRChanged(NK_PBROverrideBit_Refl_Floor);
			return this;
		}

		// ── M.1 v0 : Layered material setters ───────────────────────────────────
		// Layered est traite en bloc (un seul bit mLayeredOverridden).
		NkMaterialInstance *NkMaterialInstance::SetLayerBase(const NkPBRParams &p) {
			mLayered.base = p;
			MarkLayeredChanged();
			return this;
		}

		NkMaterialInstance *NkMaterialInstance::SetLayerTop(const NkPBRParams &p) {
			mLayered.top = p;
			MarkLayeredChanged();
			return this;
		}

		NkMaterialInstance *NkMaterialInstance::SetLayerMaskSource(int32 src) {
			mLayered.maskSource = src;
			MarkLayeredChanged();
			return this;
		}

		NkMaterialInstance *NkMaterialInstance::SetLayered(const NkLayeredParams &l) {
			mLayered = l;
			MarkLayeredChanged();
			return this;
		}

		// ── M.1 v1 : N=8 layers setters ─────────────────────────────────────────
		NkMaterialInstance *NkMaterialInstance::SetLayeredV1(const NkLayeredV1Params &l) {
			mLayeredV1 = l;
			mDirty = true;
			// Pas de propagation M.4 fine sur LayeredV1 v0 : copie en bloc.
			return this;
		}

		NkMaterialInstance *NkMaterialInstance::SetLayerV1(int32 idx, const NkPBRLayer &layer) {
			if (idx < 0 || idx >= 8)
				return this;
			mLayeredV1.layers[idx] = layer;
			mDirty = true;
			return this;
		}

		NkMaterialInstance *NkMaterialInstance::SetLayerV1Mask(int32 idx, NkLayerMaskSource src, float32 k) {
			if (idx < 0 || idx >= 8)
				return this;
			if (idx < 4)
				mLayeredV1.maskSources0[idx] = (int32)src;
			else
				mLayeredV1.maskSources1[idx - 4] = (int32)src;
			if (idx < 4)
				mLayeredV1.maskConstants0[idx] = k;
			else
				mLayeredV1.maskConstants1[idx - 4] = k;
			mDirty = true;
			return this;
		}

		NkMaterialInstance *NkMaterialInstance::SetLayerV1Count(int32 n) {
			mLayeredV1.numLayers = (n < 1) ? 1 : (n > 8 ? 8 : n);
			mDirty = true;
			return this;
		}

		NkMaterialInstance *NkMaterialInstance::SetLayerV1MaskMap(NkTexHandle t) {
			return SetTexture("mask", t);
		}

		NkMaterialInstance *NkMaterialInstance::SetTexture(const NkString &n, NkTexHandle t) {
			// -- UN CANAL INCONNU SE DIT, IL NE S'EFFACE PAS (26/09/2026) --------
			// Un nom hors de cette liste est accepte, stocke, et JAMAIS LU par la
			// liaison : le materiau retombe sur le blanc 1x1 et rend un objet blanc
			// plausible. C'est la meme famille que l'AABB inversee -- on echoue
			// FERME ET MUET, et le silence ressemble a un resultat. Mesure : 4
			// sites du depot ecrivaient « albedo_map », que rien ne lit, dont
			// l'EXEMPLE de l'en-tete de NkMaterial.h.
			//
			// ON AVERTIT, ON NE REFUSE PAS : un gabarit personnalise a le droit
			// d'avoir ses propres parametres, et un refus dur casserait ce qui
			// marche aujourd'hui. Une fois par nom suffit a se faire entendre.
			{
				// (20/11/2026) + « detail » : lu par la liaison (GetTexOr("detail"), le micro-relief de la peau)
				// -- le bandeau qu'il levait etait une fausse alarme (constat de l'agent NKAvatar)
				static const char *const kKnown[] = {"albedo", "normal", "orm",	   "emissive",
													 "height", "mask",	 "matcap", "detail"};
				bool known = false;
				for (uint32 i = 0; i < (uint32)(sizeof(kKnown) / sizeof(kKnown[0])); ++i)
					if (n == kKnown[i]) {
						known = true;
						break;
					}
				if (!known) {
					static NkVector<NkString> sAlready;
					bool reported = false;
					for (uint32 i = 0; i < (uint32)sAlready.Size(); ++i)
						if (sAlready[i] == n) {
							reported = true;
							break;
						}
					if (!reported) {
						sAlready.PushBack(n);
						logger.Warn("[NkMaterialSystem] canal de texture INCONNU : « {0} ». Il sera "
									"stocke mais JAMAIS LU -- le materiau retombera sur le blanc 1x1. "
									"Canaux lus : albedo, normal, orm, emissive, height, mask, matcap, detail. "
									"Preferer les portes typees (SetAlbedoMap, SetNormalMap...).\n",
									n.CStr());
					}
				}
			}
			for (auto &p : mParams)
				if (p.name == n && p.kind == Param::Kind::NK_Param_Tex) {
					p.tex = t;
					MarkNamedChanged(n);
					return this;
				}
			Param p;
			p.name = n;
			p.kind = Param::Kind::NK_Param_Tex;
			p.tex = t;
			mParams.PushBack(p);
			MarkNamedChanged(n);
			return this;
		}

		NkMaterialInstance *NkMaterialInstance::SetAlbedoMap(NkTexHandle t) {
			return SetTexture("albedo", t);
		}

		NkMaterialInstance *NkMaterialInstance::SetNormalMap(NkTexHandle t, float32 s) {
			mPBR.normalStrength = s;
			MarkPBRChanged(NK_PBROverrideBit_Normal_Str);
			return SetTexture("normal", t);
		}

		NkMaterialInstance *NkMaterialInstance::SetORMMap(NkTexHandle t) {
			return SetTexture("orm", t);
		}

		NkMaterialInstance *NkMaterialInstance::SetEmissiveMap(NkTexHandle t) {
			return SetTexture("emissive", t);
		}

		NkMaterialInstance *NkMaterialInstance::SetAOMap(NkTexHandle t) {
			return SetTexture("ao", t);
		}

		// Helper interne membre : dedup + assign d'un Param non-tex par
		// (name, kind). Retourne true si le Param existait deja.
		bool NkMaterialInstance::DedupNamedParam(const Param &src) {
			for (auto &p : mParams) {
				if (p.name == src.name && p.kind == src.kind) {
					p = src;
					return true;
				}
			}
			mParams.PushBack(src);
			return false;
		}

		NkMaterialInstance *NkMaterialInstance::SetFloat(const NkString &n, float32 v) {
			Param p;
			p.name = n;
			p.kind = Param::Kind::NK_Param_F;
			p.f = v;
			DedupNamedParam(p);
			MarkNamedChanged(n);
			return this;
		}

		NkMaterialInstance *NkMaterialInstance::SetVec3(const NkString &n, NkVec3f v) {
			Param p;
			p.name = n;
			p.kind = Param::Kind::NK_Param_V3;
			p.v3 = v;
			DedupNamedParam(p);
			MarkNamedChanged(n);
			return this;
		}

		NkMaterialInstance *NkMaterialInstance::SetVec4(const NkString &n, NkVec4f v) {
			Param p;
			p.name = n;
			p.kind = Param::Kind::NK_Param_V4;
			p.v4 = v;
			DedupNamedParam(p);
			MarkNamedChanged(n);
			return this;
		}

		NkMaterialInstance *NkMaterialInstance::SetVec2(const NkString &n, NkVec2f v) {
			Param p;
			p.name = n;
			p.kind = Param::Kind::NK_Param_V2;
			p.v2 = v;
			DedupNamedParam(p);
			MarkNamedChanged(n);
			return this;
		}

		NkMaterialInstance *NkMaterialInstance::SetInt(const NkString &n, int32 v) {
			Param p;
			p.name = n;
			p.kind = Param::Kind::NK_Param_I;
			p.i = v;
			DedupNamedParam(p);
			MarkNamedChanged(n);
			return this;
		}

		NkMaterialInstance *NkMaterialInstance::SetBool(const NkString &n, bool v) {
			Param p;
			p.name = n;
			p.kind = Param::Kind::NK_Param_B;
			p.b = v;
			DedupNamedParam(p);
			MarkNamedChanged(n);
			return this;
		}

		NkMaterialInstance *NkMaterialInstance::SetColor(const NkString &n, NkVec4f c) {
			return SetVec4(n, c);
		}

		NkRenderQueue NkMaterialInstance::GetQueue() const {
			return NkRenderQueue::NK_RenderQueue_Opaque;
		}

	} // namespace renderer
} // namespace nkentseu
