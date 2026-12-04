// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkTraceurGPU.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// Le traceur de chemins en nuanceur de calcul (voir l'en-tete). Le chemin de
// compilation par dorsal est celui de NkGpuAtomicWitness (NkSL -> GLSL Vulkan ->
// HLSL / SPIR-V / MSL ; GLSL OpenGL). Aucune bibliotheque standard.

#include "NKRenderer/Tools/PathTracer/NkTraceurGPU.h"
#include "NKRHI/Core/NkIDevice.h"
#include "NKRHI/Core/NkGraphicsApi.h"
#include "NKRHI/Commands/NkICommandBuffer.h"
#include "NKSL/Compiler/NkSLCompiler.h"
#include "NKSL/Compiler/NkGLSLCompiler.h" // (13/11, plan RTX etape 3) SPIR-V 1.5 pour rayQuery
#include "NKSL/ShaderConvert/NkShaderConvert.h"
#include "NKRHI/Core/NkDeviceFactory.h" // (13/11, plan RTX etape 3) le dispositif Vulkan du lancer de rayons materiel
#include "NKCore/Text/NkSortie.h"
#include "NKFileSystem/NkFile.h"
#include "NKMath/NkFunctions.h"
#include "NKTime/NkChrono.h"
#include "NKPlatform/NkEnv.h" // (15/11/2026) NK_TRACEUR_GARDER : la preparation gardee d'une vue a l'autre
#include "NKMemory/NkUtils.h" // (19/11/2026, trr10) NkMemCompare : le temoin des seules lumieres

namespace nkentseu {
	namespace renderer {

		namespace {
			// LE NUANCEUR : la meme physique que NkTraceurChemins.cpp, ligne pour ligne autant que
			// le langage le permet (Surf, EvalBsdf, PdfBsdf, TirerBsdf, Ciel, Directe, Chemin).
			// LE NUANCEUR vit dans Resources (comme tous les nuanceurs du moteur) : lu au lancement, depuis
			// la racine Nkentseu ou demarrent les applications.
			const char *kCheminNuanceur = "Resources/NKRenderer/Shaders/PathTracer/NkSL/traceur_chemins.comp.nksl";

			struct Params {
					float32 oeil[4], fw[4], rt[4], up[4];
					float32 p0[4], p1[4];
					float32 sol[4], solE[4], zen[4], hor[4];
					float32 drap[4];
					float32 off0[4], off1[4];
					float32 cartes[16][4]; // (10/11) 16 classes (tissu, velours, placage)
			};

			void Pose(float32 *v, float32 a, float32 b, float32 c, float32 d) {
				v[0] = a;
				v[1] = b;
				v[2] = c;
				v[3] = d;
			}

			// Compile le nuanceur pour le dorsal du device (le chemin de NkGpuAtomicWitness).
			// (13/11/2026, plan RTX etape 3) `rtx` : le MEME fichier, NK_RTX defini (la traversee par rayQuery), en
			// SPIR-V 1.5 (rayQuery demande 1.4 ; le dispositif RTX est en Vulkan 1.2)
			// (20/11/2026, temps-reel-realiste-17) `portails` : NK_PORTAILS defini (le ciel tire par les vitres ; la table du
			// paquet, NkTcPaquet::nPortails) ; NK_TRACEUR_PORTAILS_MUTATION=1 y ajoute NK_PORTAILS_MUTATION (la contre-epreuve :
			// le ciel du rebond sans son poids, compte deux fois)
			// (03/12/2026, video-rapide-1) `compte` : NK_COMPTE_RAYONS defini (le nuanceur compte ses rayons dans une cinquieme
			// section de la sortie, O[4N + pix].x) ; NK_TRACEUR_COMPTE_MUTATION=1 y ajoute NK_COMPTE_RAYONS_MUTATION (la
			// contre-epreuve du banc : les rayons d'ombre ne sont plus comptes)
			::nkentseu::NkShaderHandle Compiler(NkIDevice *device, bool rtx = false, bool portails = false, bool compte = false) {
				const NkString lu = NkFile::ReadAllText(kCheminNuanceur);
				if (lu.Empty()) {
					NkPrintfSortie("[traceur-gpu] nuanceur introuvable : %s (lancer depuis la racine Nkentseu)\n", kCheminNuanceur);
					return ::nkentseu::NkShaderHandle{};
				}
				NkString src = rtx ? NkString("#define NK_RTX 1\n") + lu : lu;
				if (compte) {
					src = NkString("#define NK_COMPTE_RAYONS 1\n") + src;
					if (env::GetEnvVar("NK_TRACEUR_COMPTE_MUTATION"))
						src = NkString("#define NK_COMPTE_RAYONS_MUTATION 1\n") + src;
				}
				// (03/12/2026, archviz-photos-24) la contre-epreuve du banc de l'absorption (NK_ABSORPTION_MUTATION=1) : l'entree
				// et la sortie des dielectriques absorbants retournees, comme MutationAbsorption de NkTraceurChemins.cpp
				if (env::GetEnvVar("NK_ABSORPTION_MUTATION"))
					src = NkString("#define NK_ABSORPTION_MUTATION 1\n") + src;
				// (03/12/2026, video-rapide-2) LA GRAINE ANCREE AU MONDE (option, eteinte par defaut ; contre le scintillement des
				// films) : NK_TRACEUR_GRAINE_MONDE=1, la case du monde vaut la moitie de l'empreinte d'un pixel ; =2, deux
				// empreintes (Chemin, dans le nuanceur)
				const char *gmo = env::GetEnvVar("NK_TRACEUR_GRAINE_MONDE");
				if (gmo && (gmo[0] == '1' || gmo[0] == '2')) {
					src = NkString("#define NK_GRAINE_MONDE 1\n") + src;
					if (gmo[0] == '2')
						src = NkString("#define NK_GRAINE_MONDE_GRANDE 1\n") + src;
				}
				// (03/12/2026, video-rapide-2) LE RAYON OPAQUE D'ABORD (voie materielle seule ; ALLUME par defaut, mesure au bit
				// sur la cour A et la maison P2a, P8a ; maison -5 a -13 % de temps, cour +5 %) : une requete tout opaque, puis la
				// requete d'avant si la reponse n'est pas sure (Tracer, TransmissionSurfaces). NK_TRACEUR_RAYON_OPAQUE=0 : la voie
				// d'avant. NK_TRACEUR_RAYON_OPAQUE_MUTATION=1 : la contre-epreuve (une vitre trouvee d'abord arrete le rayon).
				const char *ro = env::GetEnvVar("NK_TRACEUR_RAYON_OPAQUE");
				if (rtx && !(ro && ro[0] == '0')) {
					src = NkString("#define NK_RTX_RAYON_OPAQUE 1\n") + src;
					if (env::GetEnvVar("NK_TRACEUR_RAYON_OPAQUE_MUTATION"))
						src = NkString("#define NK_RTX_RAYON_OPAQUE_MUTATION 1\n") + src;
				}
				if (portails) {
					src = NkString("#define NK_PORTAILS 1\n") + src;
					if (env::GetEnvVar("NK_TRACEUR_PORTAILS_MUTATION"))
						src = NkString("#define NK_PORTAILS_MUTATION 1\n") + src;
				}
				NkSLCompiler slc;
				if (rtx) {
					const NkSLCompileResult glr = slc.Compile(src, NkSLStage::NK_COMPUTE, NkSLTarget::NK_GLSL_VULKAN);
					if (!glr.success) {
						for (uint32 i = 0; i < glr.errors.Size() && i < 5; ++i)
							NkPrintfSortie("[traceur-rtx] NkSL, ligne %u : %s\n", (unsigned)glr.errors[i].line, glr.errors[i].message.CStr());
						return ::nkentseu::NkShaderHandle{};
					}
					const NkGLSLCompileResult spv = NkGLSLToSPIRV(NkSLStage::NK_COMPUTE, glr.source.CStr(), "main", 105u);
					if (!spv.success) {
						NkPrintfSortie("[traceur-rtx] GLSL -> SPIR-V refuse : %s\n", spv.errorLog ? spv.errorLog : "?");
						return ::nkentseu::NkShaderHandle{};
					}
					NkShaderDesc sdr;
					sdr.debugName = "traceur_chemins_rtx";
					sdr.AddSPIRV(NkShaderStage::NK_COMPUTE, spv.spirv.Data(), (uint64)spv.spirv.Size() * 4u);
					return device->CreateShader(sdr);
				}
				NkSLCompileResult gl = slc.Compile(src, NkSLStage::NK_COMPUTE, NkSLTarget::NK_GLSL_VULKAN);
				if (!gl.success) {
					for (uint32 i = 0; i < gl.errors.Size() && i < 5; ++i)
						NkPrintfSortie("[traceur-gpu] NkSL, ligne %u : %s\n", (unsigned)gl.errors[i].line, gl.errors[i].message.CStr());
					return ::nkentseu::NkShaderHandle{};
				}
				NkShaderDesc sd;
				sd.debugName = "traceur_chemins";
				NkShaderConvertResult hl, sp, ms;
				NkSLCompileResult glo;
				const NkGraphicsApi api = device->GetApi();
				if (api == NkGraphicsApi::NK_GFX_API_DX11 || api == NkGraphicsApi::NK_GFX_API_DX12) {
					hl = NkShaderConverter::GlslToHlsl(gl.source, NkSLStage::NK_COMPUTE, 50u, "traceur_chemins");
					if (!hl.success) {
						NkPrintfSortie("[traceur-gpu] GLSL -> HLSL refuse : %s\n", hl.errors.CStr());
						return ::nkentseu::NkShaderHandle{};
					}
					sd.AddHLSL(NkShaderStage::NK_COMPUTE, hl.source.CStr(), "main");
				} else if (api == NkGraphicsApi::NK_GFX_API_VULKAN) {
					sp = NkShaderConverter::GlslToSpirv(gl.source, NkSLStage::NK_COMPUTE, "traceur_chemins");
					if (!sp.success)
						return ::nkentseu::NkShaderHandle{};
					sd.AddSPIRV(NkShaderStage::NK_COMPUTE, sp.binary.Data(), (uint64)sp.binary.Size());
				} else if (api == NkGraphicsApi::NK_GFX_API_METAL) {
					ms = NkShaderConverter::GlslToMsl(gl.source, NkSLStage::NK_COMPUTE, "traceur_chemins");
					if (!ms.success)
						return ::nkentseu::NkShaderHandle{};
					sd.AddMSL(NkShaderStage::NK_COMPUTE, ms.source.CStr(), "main");
				} else if (api == NkGraphicsApi::NK_GFX_API_OPENGL) {
					glo = slc.Compile(src, NkSLStage::NK_COMPUTE, NkSLTarget::NK_GLSL);
					if (!glo.success)
						return ::nkentseu::NkShaderHandle{};
					sd.AddGLSL(NkShaderStage::NK_COMPUTE, glo.source.CStr(), "main");
				} else
					return ::nkentseu::NkShaderHandle{};
				return device->CreateShader(sd);
			}

			// (13/11/2026, plan RTX etape 3) le dispositif du lancer de rayons materiel : Vulkan SANS fenetre, structures
			// d'acceleration demandees ; nullptr (et la raison au journal) si la machine ne les a pas
			NkIDevice *DispositifRTX() {
				NkDeviceInitInfo init;
				init.api = NkGraphicsApi::NK_GFX_API_VULKAN;
				init.context.api = NkGraphicsApi::NK_GFX_API_VULKAN;
				init.context.vulkan.rayTracing = true;
				init.width = 64;
				init.height = 64;
				NkIDevice *d = NkDeviceFactory::CreateForApi(NkGraphicsApi::NK_GFX_API_VULKAN, init);
				if (!d || !d->IsValid()) {
					NkPrintfSortie("[traceur-rtx] REPLI SUR LE CALCUL : pas de dispositif Vulkan sans fenetre\n");
					if (d)
						NkDeviceFactory::Destroy(d);
					return nullptr;
				}
				if (!d->GetCaps().rayQuery) {
					NkPrintfSortie("[traceur-rtx] REPLI SUR LE CALCUL : la carte n'a ni structures d'acceleration ni rayQuery\n");
					NkDeviceFactory::Destroy(d);
					return nullptr;
				}
				return d;
			}
			// le dispositif RTX se detruit a la sortie de NkTcRendreGPU, quel que soit le chemin (ses ressources avec lui)
			struct FinRTX {
					NkIDevice *d = nullptr;
					~FinRTX() {
						if (d)
							NkDeviceFactory::Destroy(d);
					}
			};

			// (15/11/2026, archviz, film v3) LA PREPARATION GARDEE D'UNE VUE A L'AUTRE. Avec NK_TRACEUR_GARDER=1, deux appels
			// de suite sur la MEME scene preparee, a la meme taille et sur le meme dispositif, gardent le nuanceur compile, la
			// chaine de calcul, les tampons (scene, cartes, sortie, parametres), le dispositif RTX et ses structures
			// d'acceleration. Mesure du 15/11 (sejour, 1920 x 1080, 7,3 millions de triangles) : 8 a 10 s de preparation a
			// CHAQUE vue en materiel pour 0,7 s de rendu a 16 ech./pixel ; une visite de milliers d'images les payait toutes.
			// Sans la variable : le chemin d'avant, tout se detruit a la fin de l'appel. Le cache tombe par NkTcLibererGPU (fin
			// de liste, nouvelle scene : l'appelant le dit), ou des que la taille, le dispositif, le materiel ou le milieu
			// participant change (le milieu s'ajoute a la scene televersee : jamais garde).
			struct CacheGPU {
					bool valide = false;
					NkIDevice *device = nullptr; // le dispositif des ressources ; le RTX est POSSEDE par le cache
					bool rtx = false, rtxDemande = false;
					bool compte = false; // (03/12/2026, video-rapide-1) le nuanceur compte ses rayons (la sortie a 5 sections)
					int32 L = 0, H = 0;
					NkTcPaquet pq; // les decalages, le ciel, les cartes : scene et cartes videes apres le televersement
					::nkentseu::NkShaderHandle sh;
					NkDescSetHandle layout, set;
					NkPipelineHandle pipe;
					NkBufferHandle bScene, bCartes, bSortie, bUbo;
					NkAccelStructHandle blas, tlas;
					NkAccelStructHandle blas2; // (03/12/2026, video-rapide-2) la BLAS non opaque, quand la BLAS opaque est en deux
					uint32 images = 0;
			};
			CacheGPU &Cache() {
				static CacheGPU c;
				return c;
			}
			void Liberer(CacheGPU &c) {
				if (!c.valide)
					return;
				NkIDevice *d = c.device;
				d->FreeDescriptorSet(c.set);
				d->DestroyBuffer(c.bScene);
				d->DestroyBuffer(c.bCartes);
				d->DestroyBuffer(c.bSortie);
				d->DestroyBuffer(c.bUbo);
				d->DestroyPipeline(c.pipe);
				d->DestroyShader(c.sh);
				d->DestroyDescriptorSetLayout(c.layout);
				if (c.rtx) {
					d->DestroyAccelStruct(c.tlas); // la TLAS d'abord : elle reference la BLAS
					d->DestroyAccelStruct(c.blas);
					d->DestroyAccelStruct(c.blas2); // (video-rapide-2) invalide sans la BLAS en deux : rien a faire
					NkDeviceFactory::Destroy(d);
				}
				NkPrintfSortie("[traceur-gpu] PREPARATION GARDEE LIBEREE apres %u image(s)\n", (unsigned)c.images);
				c.valide = false;
				c.device = nullptr;
				c.rtx = c.rtxDemande = false;
				c.L = c.H = 0;
				c.images = 0;
			}
		} // namespace

		void NkTcLibererGPU() {
			Liberer(Cache());
		}

		// (17/11/2026, rendu-realiste-2) le corps commun de NkTcRendreGPU (image finie, `png`) et de NkTcSommesGPU (les
		// SOMMES brutes dans `sommes`, sans fin ni journal par appel : la vue « Realiste » de NKCraft en demande plusieurs
		// par seconde et les ajoute elle-meme)
		static bool RendreInterne(NkIDevice *device, const NkTcCamera &cam, const NkTcReglages &r, const char *png, NkTcStats *stats,
								  bool mutation, NkVector<float32> *sommes, int32 *sppFait) {
			// (13/11/2026, plan RTX etape 3) NkTcReglages.rtx : le lancer de rayons MATERIEL, sur son propre dispositif Vulkan ;
			// sans lui, le calcul sur `device` (le repli est dit au journal)
			// (15/11/2026) la preparation gardee (CacheGPU) : reprise si la variable le demande et si rien n'a change
			// (17/11/2026) ... ou si les reglages la demandent (NkTcReglages.garderPreparation : la vue progressive)
			const char *gv = env::GetEnvVar("NK_TRACEUR_GARDER");
			const bool garder = (gv && gv[0] == '1') || r.garderPreparation;
			const bool bavard = sommes == nullptr;
			CacheGPU &C = Cache();
			float32 mn[3], mx[3], sag[3];
			NkTcPoserMilieu(r);
			const bool milieu = NkTcMilieuBoite(mn, mx, sag);
			// (03/12/2026, video-rapide-1) LE COMPTE DES RAYONS : une image ecrite (pas la vue progressive, ni les sondes) ;
			// NK_TRACEUR_COMPTE=0 l'eteint (le nuanceur et la sortie d'avant). Le journal disait « 0.0 Mrayons/s » : la
			// carte passait 0 rayon a NkTcFinaliserSommes.
			const char *cv = env::GetEnvVar("NK_TRACEUR_COMPTE");
			const bool compte = bavard && !(cv && cv[0] == '0');
			const uint64 sections = compte ? 5u : 4u; // vec4 par pixel dans la sortie
			const bool reprise = garder && !milieu && C.valide && C.rtxDemande == r.rtx && C.L == cam.L && C.H == cam.H &&
								 (C.rtx || C.device == device) && C.compte == compte;
			if (!reprise)
				Liberer(C); // un cache d'une autre scene, d'une autre taille, d'un autre dispositif (rien s'il n'y en a pas)
			FinRTX finRtx;
			if (reprise)
				device = C.device;
			else if (r.rtx) {
				finRtx.d = DispositifRTX();
				if (finRtx.d)
					device = finRtx.d;
			}
			const bool rtx = reprise ? C.rtx : finRtx.d != nullptr;
			if (!device || !device->GetCaps().computeShaders) {
				NkPrintfSortie("[traceur-gpu] pas de nuanceur de calcul sur ce device : rendu GPU impossible\n");
				return false;
			}
			const NkElapsedTime t0 = NkChrono::Now();
			NkTcPaquet pqLocal;
			NkTcPaquet &pq = reprise ? C.pq : pqLocal;
			if (!reprise && !NkTcEmpaqueter(pq)) {
				NkPrintfSortie("[traceur-gpu] scene non preparee\n");
				return false;
			}
			// (13/11) LE MILIEU PARTICIPANT (NkTcReglages.vol*) : trois vec4 a la suite de la scene -- (extinction,
			// albedo, phase, -), (boite min, -), (boite max, -) -- lus par cartes[5].w (0 : aucun, l'image d'avant)
			int32 offMilieu = 0;
			if (milieu) {
				while (pq.scene.Size() % 16u != 0u)
					pq.scene.PushBack(0.f);
				offMilieu = (int32)(pq.scene.Size() / 4u);
				const float32 v[12] = {sag[0], sag[1], sag[2], 0.f, mn[0], mn[1], mn[2], 0.f, mx[0], mx[1], mx[2], 0.f};
				for (int32 k = 0; k < 12; ++k)
					pq.scene.PushBack(v[k]);
			}
			const usize n = (usize)cam.L * (usize)cam.H;
			::nkentseu::NkShaderHandle sh;
			NkDescSetHandle layout, set;
			NkPipelineHandle pipe;
			NkBufferHandle bScene, bCartes, bSortie, bUbo;
			NkAccelStructHandle blas, tlas;
			NkAccelStructHandle blas2; // (03/12/2026, video-rapide-2) la BLAS non opaque de la BLAS en deux
			bool zeroSurCarte = false;	// (03/12/2026, video-rapide-3) la sortie remise a zero par la carte (echauffement)
			if (reprise) {
				sh = C.sh;
				layout = C.layout;
				set = C.set;
				pipe = C.pipe;
				bScene = C.bScene;
				bCartes = C.bCartes;
				bSortie = C.bSortie;
				bUbo = C.bUbo;
				blas = C.blas;
				tlas = C.tlas;
				blas2 = C.blas2;
				// la sortie accumule les sommes : remise a zero (le chemin d'avant la creait a zero).
				// NK_TRACEUR_GARDER_MUTATION=1 : la CONTRE-EPREUVE du banc (outils\banc_traceur_garde.py de l'archviz) --
				// la sortie n'est pas remise a zero, l'image suivante herite des sommes de la precedente
				const char *gm = env::GetEnvVar("NK_TRACEUR_GARDER_MUTATION");
				// (03/12/2026, video-rapide-3) LA REMISE A ZERO SUR LA CARTE : en Vulkan, la sortie (n x 16 x sections
				// octets : 166 Mo en 1920x1080 avec le compte) est remplie de zeros par la carte (ClearBuffer, soit
				// vkCmdFillBuffer) au debut du tampon de commandes de l'echauffement, plus bas. Avant : un tableau de zeros
				// rempli par le processeur puis envoye, 159 a 176 ms par image en 1920x1080 (mesure de video-rapide-2).
				// Les autres API gardent l'envoi : le ClearBuffer de base ne fait rien, et ceux de DX11/DX12 n'ont pas ete
				// eprouves ici. NK_TRACEUR_ZERO_PROCESSEUR=1 garde l'envoi en Vulkan (le temps d'avant, au meme exe ; et le
				// repli si un pilote se trompait).
				const char *zp = env::GetEnvVar("NK_TRACEUR_ZERO_PROCESSEUR");
				if (gm && gm[0] == '1')
					NkPrintfSortie("[traceur-gpu] PREPARATION GARDEE -- MUTATION : la sortie n'est pas remise a zero\n");
				else if (device->GetApi() == NkGraphicsApi::NK_GFX_API_VULKAN && !(zp && zp[0] == '1'))
					zeroSurCarte = true;
				else {
					// l'envoi d'avant, garde tel quel (les autres API, et NK_TRACEUR_ZERO_PROCESSEUR=1)
					NkVector<float32> zeros;
					zeros.Resize(n * 4 * (usize)sections); // (03/12/2026, video-rapide-1) 5 sections avec le compte (avant : n * 16)
					for (usize i = 0; i < zeros.Size(); ++i)
						zeros[i] = 0.f;
					if (!device->WriteBuffer(bSortie, zeros.Data(), (uint64)n * 16u * sections, 0)) {
						NkPrintfSortie("[traceur-gpu] PREPARATION GARDEE : remise a zero de la sortie refusee\n");
						return false;
					}
				}
			} else {
				sh = Compiler(device, rtx, pq.nPortails > 0, compte); // (trr17) NK_PORTAILS si le paquet a des portails
				if (!sh.IsValid()) {
					NkPrintfSortie("[traceur-gpu] nuanceur refuse\n");
					return false;
				}
				NkDescriptorSetLayoutDesc ld;
				ld.Add(0, NkDescriptorType::NK_STORAGE_BUFFER, NkShaderStage::NK_COMPUTE);
				ld.Add(1, NkDescriptorType::NK_STORAGE_BUFFER, NkShaderStage::NK_COMPUTE);
				ld.Add(2, NkDescriptorType::NK_STORAGE_BUFFER, NkShaderStage::NK_COMPUTE);
				ld.Add(3, NkDescriptorType::NK_UNIFORM_BUFFER, NkShaderStage::NK_COMPUTE);
				if (rtx)
					ld.Add(4, NkDescriptorType::NK_ACCELERATION_STRUCTURE, NkShaderStage::NK_COMPUTE); // (13/11) la TLAS
				layout = device->CreateDescriptorSetLayout(ld);
				NkComputePipelineDesc cpd;
				cpd.shader = sh;
				cpd.debugName = "traceur_chemins";
				cpd.descriptorSetLayouts.PushBack(layout);
				pipe = device->CreateComputePipeline(cpd);
				if (!pipe.IsValid()) {
					NkPrintfSortie("[traceur-gpu] pipeline de calcul refuse\n");
					return false;
				}
				NkBufferDesc bs = NkBufferDesc::Storage((uint64)pq.scene.Size() * 4u, false);
				bs.initialData = pq.scene.Data();
				bs.debugName = "traceur_scene";
				bScene = device->CreateBuffer(bs);
				NkBufferDesc bc = NkBufferDesc::Storage((uint64)pq.cartes.Size() * 4u, false);
				bc.initialData = pq.cartes.Data();
				bc.debugName = "traceur_cartes";
				bCartes = device->CreateBuffer(bc);
				NkVector<float32> zeros;
				zeros.Resize(n * 4 * (usize)sections); // (03/12/2026, video-rapide-1) 5 sections avec le compte (avant : n * 16)
				for (usize i = 0; i < zeros.Size(); ++i)
					zeros[i] = 0.f;
				// PAS « lisible par le processeur » : sous DX11 un tampon de relecture est un tampon de
				// TRANSIT, qu'aucune vue UAV ne peut lier -- le nuanceur ecrivait dans le vide, l'image
				// sortait noire (mesure du 10/11 : 0,0 partout). ReadBuffer fait sa propre copie de transit.
				NkBufferDesc bo = NkBufferDesc::Storage((uint64)n * 16u * sections, false);
				bo.initialData = zeros.Data();
				bo.debugName = "traceur_sortie";
				bSortie = device->CreateBuffer(bo);
				bUbo = device->CreateBuffer(NkBufferDesc::Uniform(sizeof(Params)));
				if (!bScene.IsValid() || !bCartes.IsValid() || !bSortie.IsValid() || !bUbo.IsValid()) {
					NkPrintfSortie("[traceur-gpu] tampons refuses\n");
					return false;
				}
				set = device->AllocateDescriptorSet(layout);
				{
					NkDescriptorWrite w[3]{};
					const NkBufferHandle b[3] = {bScene, bCartes, bSortie};
					for (uint32 i = 0; i < 3; ++i) {
						w[i].set = set;
						w[i].binding = i;
						w[i].type = NkDescriptorType::NK_STORAGE_BUFFER;
						w[i].buffer = b[i];
					}
					device->UpdateDescriptorSets(w, 3);
				}
				device->BindUniformBuffer(set, 3, bUbo);
				// (13/11/2026, plan RTX etape 3) LES STRUCTURES D'ACCELERATION : une BLAS de tous les triangles DANS L'ORDRE du
				// paquet (l'indice de primitive = l'indice du bloc des triangles), non opaque (le masque des feuilles est lu par
				// le nuanceur), et une TLAS d'une instance identite ; liee au binding 4
				if (rtx) {
					const NkElapsedTime ta = NkChrono::Now();
					NkVector<float32> pos;
					if (!NkTcTrianglesOrdonnes(pos)) {
						NkPrintfSortie("[traceur-rtx] triangles de la scene absents\n");
						return false;
					}
					const uint32 nv = (uint32)(pos.Size() / 3u);
					NkVector<uint32> idx;
					idx.Resize(nv);
					for (uint32 i = 0; i < nv; ++i)
						idx[i] = i;
					// (03/12/2026, video-rapide-2) LA BLAS OPAQUE (NK_TRACEUR_BLAS_OPAQUE=1) : un triangle sans masque (la table
					// des cartes d'objet, lue comme AlphaPasse) ni vitre (transmission > 0,5, lue comme TransmissionSurfaces) est
					// OPAQUE : le materiel le retient sans passer par la boucle du nuanceur. Deux BLAS des MEMES triangles dans le
					// MEME ordre (l'indice de primitive reste l'indice du bloc des triangles) : l'une opaque, l'autre non opaque ;
					// dans chacune, les triangles de l'autre sont INACTIFS (x = NaN : la regle de Vulkan, jamais touches). Deux
					// instances identite dans la TLAS. Tous opaques : une seule BLAS opaque ; aucun : la BLAS d'avant.
					// MESURE (03/12, 22:18) : REJETEE, gardee eteinte pour memoire. Maison P2a 9,4 -> 11,8 s, P8a 11,4 -> 14,0 s
					// (deux BVH de toute la scene, l'une sur l'autre : chaque rayon traverse les deux) ; et l'image CHANGE (P2a :
					// biais -0,64 %, la tache de soleil du canape plus sombre ; cause non trouvee, le classement est le bon : le
					// rayon opaque d'abord, qui lit les memes tables, rend la meme image au bit). Employer NK_TRACEUR_RAYON_OPAQUE.
					const char *bo = env::GetEnvVar("NK_TRACEUR_BLAS_OPAQUE");
					const bool blasOpaque = bo && bo[0] == '1';
					const uint32 nt = nv / 3u;
					uint32 nOpaques = 0;
					NkVector<uint8> opq;
					if (blasOpaque) {
						opq.Resize(nt);
						for (uint32 i = 0; i < nt; ++i) {
							const usize k = (usize)pq.offTris + 4u * (usize)i;
							const int32 mat = (int32)pq.scene[k * 4u + 3u];
							bool masque = false;
							if (pq.offObjet > 0) {
								const usize e = ((usize)pq.offObjet + 1u + (usize)mat) * 4u;
								masque = !(pq.scene[e] < 0.f || pq.scene[e + 1u] <= 0.f);
							}
							const bool vitre = pq.scene[((usize)pq.offMats + 4u * (usize)mat + 1u) * 4u + 1u] > 0.5f;
							opq[i] = (!masque && !vitre) ? (uint8)1 : (uint8)0;
							nOpaques += opq[i];
						}
					}
					const bool enDeux = blasOpaque && nOpaques > 0u && nOpaques < nt;
					NkVector<float32> posN;
					if (enDeux) {
						const float32 nan = NkTcBits((int32)0x7FC00000);
						posN.Resize(pos.Size());
						for (usize j = 0; j < pos.Size(); ++j)
							posN[j] = pos[j];
						for (uint32 i = 0; i < nt; ++i) {
							NkVector<float32> &inactif = opq[i] ? posN : pos; // le triangle s'eteint dans l'AUTRE BLAS
							inactif[(usize)i * 9u] = nan;
							inactif[(usize)i * 9u + 3u] = nan;
							inactif[(usize)i * 9u + 6u] = nan;
						}
					}
					NkBlasDesc bd;
					bd.positions = pos.Data();
					bd.vertexCount = nv;
					bd.indices = idx.Data();
					bd.indexCount = nv;
					bd.opaque = blasOpaque && nOpaques > 0u; // (video-rapide-2) d'avant : false
					bd.debugName = "traceur_blas";
					blas = device->CreateBottomLevelAS(bd);
					if (enDeux) {
						NkBlasDesc bn = bd;
						bn.positions = posN.Data();
						bn.opaque = false;
						bn.debugName = "traceur_blas_non_opaque";
						blas2 = device->CreateBottomLevelAS(bn);
					}
					NkTlasInstance inst[2];
					inst[0].blas = blas;
					inst[1].blas = blas2;
					NkTlasDesc td;
					td.instances = inst;
					td.instanceCount = enDeux ? 2u : 1u;
					td.debugName = "traceur_tlas";
					tlas = blas.IsValid() && (!enDeux || blas2.IsValid()) ? device->CreateTopLevelAS(td) : NkAccelStructHandle::Null();
					if (blasOpaque)
						NkPrintfSortie("[traceur-rtx] BLAS OPAQUE (NK_TRACEUR_BLAS_OPAQUE=1) : %u triangles opaques sur %u%s\n",
									   (unsigned)nOpaques, (unsigned)nt, enDeux ? " ; deux BLAS" : "");
					if (!tlas.IsValid()) {
						NkPrintfSortie("[traceur-rtx] structures d'acceleration refusees (%u triangles)\n", (unsigned)(nv / 3u));
						return false;
					}
					NkDescriptorWrite wa{};
					wa.set = set;
					wa.binding = 4;
					wa.type = NkDescriptorType::NK_ACCELERATION_STRUCTURE;
					wa.accelStruct = tlas;
					device->UpdateDescriptorSets(&wa, 1);
					NkPrintfSortie("[traceur-rtx] MATERIEL : BLAS de %u triangles (%.1f Mo), TLAS (%.1f Ko), construites en %.0f ms\n",
								   (unsigned)(nv / 3u), (float64)device->GetAccelStructSize(blas) / 1048576.0,
								   (float64)device->GetAccelStructSize(tlas) / 1024.0, (NkChrono::Now() - ta).ToMilliseconds());
				}
			}
			// les parametres fixes
			Params pr{};
			const float32 fw0[3] = {cam.cible[0] - cam.oeil[0], cam.cible[1] - cam.oeil[1], cam.cible[2] - cam.oeil[2]};
			const float32 fl = math::NkSqrt(fw0[0] * fw0[0] + fw0[1] * fw0[1] + fw0[2] * fw0[2]);
			const float32 fw[3] = {fw0[0] / fl, fw0[1] / fl, fw0[2] / fl};
			float32 rt[3] = {-fw[2], 0.f, fw[0]}; // cross(fw, (0,1,0))
			const float32 rl = math::NkSqrt(rt[0] * rt[0] + rt[2] * rt[2]);
			rt[0] /= (rl > 1e-12f ? rl : 1e-12f);
			rt[2] /= (rl > 1e-12f ? rl : 1e-12f);
			const float32 up[3] = {rt[1] * fw[2] - rt[2] * fw[1], rt[2] * fw[0] - rt[0] * fw[2], rt[0] * fw[1] - rt[1] * fw[0]};
			const float32 th = 18.f / (cam.focaleMM > 1.f ? cam.focaleMM : 1.f);
			Pose(pr.oeil, cam.oeil[0], cam.oeil[1], cam.oeil[2], th);
			Pose(pr.fw, fw[0], fw[1], fw[2], (float32)cam.L / (float32)cam.H);
			Pose(pr.rt, rt[0], rt[1], rt[2], (float32)cam.L);
			Pose(pr.up, up[0], up[1], up[2], (float32)cam.H);
			Pose(pr.sol, pq.soleilDir[0], pq.soleilDir[1], pq.soleilDir[2], pq.cosSoleil); // (03/12/2026) le type de ciel ; avant 0.99998918f
			// (10/11/2026) le ciel en table : solE.w = hauteur, hor.w = largeur, off1.w = decalage (0 : degrade)
			Pose(pr.solE, pq.soleilE[0], pq.soleilE[1], pq.soleilE[2], (float32)pq.cielH);
			Pose(pr.zen, pq.zenith[0], pq.zenith[1], pq.zenith[2], pq.cielIntensite);
			Pose(pr.hor, pq.horizon[0], pq.horizon[1], pq.horizon[2], (float32)pq.cielW);
			Pose(pr.drap, r.sansSoleil ? 1.f : 0.f, r.sansCiel ? 1.f : 0.f, r.sansSources ? 1.f : 0.f, r.sansCartes ? 1.f : 0.f);
			// (13/11) les decalages AU BIT PRES (NkTcBits, relus par floatBitsToInt) : au-dela de 2^24 vec4, un flottant les arrondissait
			Pose(pr.off0, NkTcBits(pq.offNoeuds), NkTcBits(pq.offTris), NkTcBits(pq.offSommets), NkTcBits(pq.offMats));
			Pose(pr.off1, NkTcBits(pq.offSources), (float32)pq.nSources, pq.puissanceTotale, NkTcBits(pq.offCiel));
			// cartes[12].w (libre) : (10/11) la regularisation contre les lucioles (NkTcReglages.regulariser) ;
			// cartes[13].w : (10/11) le decalage du vernis et des paillettes (0 : aucun, ou `sansVernis`)
			for (int32 c = 0; c < 16; ++c) {
				float32 w = 0.f;
				if (c == 12 && r.regulariser)
					w = 1.f;
				if (c == 13 && !r.sansVernis)
					w = NkTcBits(pq.offVernis);
				if (c == 14 && r.argile)
					w = 1.f; // (10/11) cartes[14].w : le mode argile (0 dans les executables d'avant)
				if (c == 15)
					w = NkTcBits(pq.offObjet); // (11/11) cartes[15].w : cartes d'objet, masque, feuille mince (0 : aucun)
				// (20/11/2026, trr17) cartes[0].w : la table des portails ; cartes[1].w : leur nombre (0 : aucun, l'image d'avant)
				if (c == 0 && pq.nPortails > 0)
					w = NkTcBits(pq.offPortails);
				if (c == 1 && pq.nPortails > 0)
					w = (float32)pq.nPortails;
				// (13/11) cartes[10].w : le rayon de la lentille (m ; 0 : le stenope d'avant) ; cartes[11].w : la
				// distance nette le long de l'axe (m) -- NkTcCamera.ouverture et miseAuPoint, comme Passe du processeur
				// (13/11) cartes[6].w : les candidates de l'echantillonnage des lampes (0 : 8, l'image d'avant)
				if (c == 5 && offMilieu > 0) // (13/11) cartes[5].w : le milieu participant (au bit pres)
					w = NkTcBits(offMilieu);
				// (03/12/2026, archviz-photos-24) cartes[2].w : la table de l'absorption en volume (au bit pres ; 0 : aucune)
				if (c == 2 && pq.offAbsorption > 0)
					w = NkTcBits(pq.offAbsorption);
				if (c == 6 && r.risCandidats != 8)
					w = (float32)r.risCandidats;
				if (c == 10 && cam.ouverture > 0.f)
					w = (cam.focaleMM * 1e-3f) / (2.f * cam.ouverture);
				if (c == 11 && cam.ouverture > 0.f)
					w = cam.miseAuPoint > 0.f ? cam.miseAuPoint : fl;
				Pose(pr.cartes[c], (float32)pq.carteOff[c], (float32)pq.carteW[c], (float32)pq.carteH[c], w);
			}
			const float64 msPrep = (NkChrono::Now() - t0).ToMilliseconds();
			// LES PASSES : 1 echantillon par pixel et par bande de 200 lignes par envoi (un envoi
			// trop long declencherait la remise a zero du pilote, TDR ~2 s sous Windows)
			const NkElapsedTime t1 = NkChrono::Now();
			// (13/11) LES ENVOIS SOUS 0,5 s (le 13/11 a 05 h, 20 reinitialisations du pilote nvlddmkm 153 : un envoi qui
			// depasse ~2 s est tue par Windows, et l'image sort noire) : la bande part a 64 lignes, double tant que l'envoi
			// reste sous 40 ms (200 au plus), se divise par deux des qu'il depasse 150 ms (8 au moins ; la nuit aux 579 lampes : 382 ms avec 60 et 250) ; l'envoi le plus
			// long est ecrit dans le journal
			int32 bande = 64, bandeMin = 64, bandeMax = 64;
			float64 envoiMax = 0.0, envoiPremier = -1.0;
			int32 fait = 0;
			// (13/11) L'ECHANTILLONNAGE ADAPTATIF (NkTcReglages.adaptSeuil) : apres `adaptMin` passes, le plancher de
			// luminance (une fraction de la moyenne de l'image) est pose, le nuanceur saute les pixels convergés ;
			// toutes les 8 passes, on relit les sommes et on s'arrete quand moins de 0,2 % des pixels restent actifs
			float32 plancher = 0.f;
			NkVector<float32> s0, s3;
			int32 actifsFin = -1;
			// (13/11) un envoi d'ECHAUFFEMENT (une ligne, 0 echantillon : il n'ajoute que des zeros) : la mise en memoire des
			// tampons se paie sur un envoi qui ne calcule rien, pas sur une vraie bande
			{
				const NkElapsedTime tw = NkChrono::Now();
				Pose(pr.p0, 0.f, 0.f, (float32)r.rebonds, r.ecretage);
				Pose(pr.p1, 0.f, 1.f, mutation ? 1.f : 0.f, r.unRebond ? 1.f : 0.f);
				device->WriteBuffer(bUbo, &pr, sizeof(Params));
				NkICommandBuffer *cmd = device->CreateCommandBuffer(NkCommandBufferType::NK_COMPUTE);
				cmd->Begin();
				if (zeroSurCarte) {
					// (03/12/2026, video-rapide-3) la sortie remise a zero par la carte, AVANT le premier envoi qui la lit
					// puis y ajoute. La barriere : le remplissage (transfert, ecriture) acheve et visible avant le nuanceur
					// de calcul ; l'etat d'arrivee NK_COMMON donne MEMORY_READ | MEMORY_WRITE (le nuanceur lit ET ecrit).
					// NK_TRACEUR_ZERO_CARTE_MUTATION=1 : la CONTRE-EPREUVE -- la carte n'efface que la premiere moitie des
					// octets ; la sortie est rangee PAR SECTIONS (n vec4 chacune) : les sections du bout, pour TOUS les
					// pixels, heritent des sommes de l'image precedente (le banc doit sortir rouge : q_seq_mut, 03/12 23:10).
					const char *zm = env::GetEnvVar("NK_TRACEUR_ZERO_CARTE_MUTATION");
					const bool moitie = zm && zm[0] == '1';
					const uint64 octets = (uint64)n * 16u * sections;
					cmd->ClearBuffer(bSortie, 0u, 0u, moitie ? ((octets / 2u) & ~(uint64)3u) : octets);
					NkBufferBarrier bz{bSortie, NkResourceState::NK_TRANSFER_DST, NkResourceState::NK_COMMON,
									   NkPipelineStage::NK_TRANSFER, NkPipelineStage::NK_COMPUTE_SHADER};
					cmd->Barrier(&bz, 1, nullptr, 0);
					if (bavard)
						NkPrintfSortie("[traceur-gpu] PREPARATION GARDEE : sortie remise a zero PAR LA CARTE (%.1f Mo)%s\n",
									   (float64)octets / 1048576.0, moitie ? " -- MUTATION : la moitie seulement" : "");
				}
				cmd->BindComputePipeline(pipe);
				cmd->BindDescriptorSet(set, 0);
				cmd->Dispatch(((uint32)cam.L + 7u) / 8u, 1u, 1);
				cmd->UAVBarrier(bSortie);
				cmd->End();
				device->Submit(&cmd, 1);
				device->WaitIdle();
				device->DestroyCommandBuffer(cmd);
				if (bavard)
					NkPrintfSortie("[traceur-gpu] echauffement : %.1f ms\n", (NkChrono::Now() - tw).ToMilliseconds());
			}
			for (int32 s = 0; s < r.spp; ++s) {
				if (r.adaptSeuil > 0.f && plancher > 0.f) {
					pr.cartes[9][3] = r.adaptSeuil;
					pr.cartes[8][3] = (float32)r.adaptMin;
					pr.cartes[7][3] = plancher;
				}
				for (int32 y0 = 0; y0 < cam.H;) {
					const NkElapsedTime te0 = NkChrono::Now();
					// (17/11/2026) p0.y ne sert qu'a la graine : le numero de l'image dans la suite la decale (0 : la
					// graine d'avant, la meme suite par pixel d'une image a l'autre ; 1031 > les echantillons d'une image)
					Pose(pr.p0, 1.f, (float32)(s + r.graineImage * 1031), (float32)r.rebonds, r.ecretage);
					Pose(pr.p1, (float32)y0, (float32)bande, mutation ? 1.f : 0.f, r.unRebond ? 1.f : 0.f);
					device->WriteBuffer(bUbo, &pr, sizeof(Params));
					NkICommandBuffer *cmd = device->CreateCommandBuffer(NkCommandBufferType::NK_COMPUTE);
					cmd->Begin();
					cmd->BindComputePipeline(pipe);
					cmd->BindDescriptorSet(set, 0);
					cmd->Dispatch(((uint32)cam.L + 7u) / 8u, ((uint32)bande + 7u) / 8u, 1);
					cmd->UAVBarrier(bSortie);
					cmd->End();
					device->Submit(&cmd, 1);
					device->WaitIdle();
					device->DestroyCommandBuffer(cmd);
					y0 += bande;
					const float64 dt = (NkChrono::Now() - te0).ToMilliseconds();
					// le PREMIER envoi a part : il paie la mise en memoire des tampons (900 ms sur 305 Mo, mesure du 13/11)
					if (envoiPremier < 0.0)
						envoiPremier = dt;
					else
						envoiMax = dt > envoiMax ? dt : envoiMax;
					if (dt > 150.0 && bande > 8)
						bande = bande / 2 > 8 ? bande / 2 : 8;
					else if (dt < 40.0 && bande < 200)
						bande = bande * 2 < 200 ? bande * 2 : 200;
					bandeMin = bande < bandeMin ? bande : bandeMin;
					bandeMax = bande > bandeMax ? bande : bandeMax;
				}
				++fait;
				if (r.secondesMax > 0.f && (NkChrono::Now() - t1).ToMilliseconds() > (float64)r.secondesMax * 1000.0)
					break;
				if (r.adaptSeuil > 0.f && fait >= r.adaptMin && (fait - r.adaptMin) % 8 == 0) {
					s0.Resize(n * 4);
					s3.Resize(n * 4);
					device->ReadBuffer(bSortie, s0.Data(), (uint64)n * 16u, 0);
					device->ReadBuffer(bSortie, s3.Data(), (uint64)n * 16u, (uint64)n * 48u);
					auto lum = [](const float32 *c) { return 0.2126f * c[0] + 0.7152f * c[1] + 0.0722f * c[2]; };
					if (plancher <= 0.f) {
						float64 sm = 0.0;
						for (usize i = 0; i < n; ++i)
							sm += (float64)lum(&s0[i * 4]) / (float64)(s3[i * 4 + 2] > 0.f ? s3[i * 4 + 2] : 1.f);
						plancher = (float32)(sm / (float64)n) * r.adaptPlancherRel;
						plancher = plancher > 1e-6f ? plancher : 1e-6f;
					}
					int32 actifs = 0;
					for (usize i = 0; i < n; ++i) {
						const float32 nb = s3[i * 4 + 2];
						if (nb < (float32)r.adaptMin || nb <= 0.f) {
							++actifs;
							continue;
						}
						const float32 m = lum(&s0[i * 4]) / nb;
						const float32 vv = s3[i * 4 + 1] / nb - m * m;
						const float32 v = (vv > 0.f ? vv : 0.f) / nb;
						if (math::NkSqrt(v) > r.adaptSeuil * (m > plancher ? m : plancher))
							++actifs;
					}
					actifsFin = actifs;
					if ((float64)actifs < 0.002 * (float64)n)
						break;
				}
			}
			if (actifsFin >= 0)
				NkPrintfSortie("[traceur-gpu] ADAPTATIF : seuil %.3f, minimum %d, plancher %.5f ; %d passe(s), %d pixel(s) encore actifs "
							   "(%.2f %%)\n",
							   (double)r.adaptSeuil, (int)r.adaptMin, (double)plancher, (int)fait, (int)actifsFin,
							   100.0 * (float64)actifsFin / (float64)n);
			const float64 msRendu = (NkChrono::Now() - t1).ToMilliseconds();
			NkVector<float32> o4;
			o4.Resize(n * 16);
			device->ReadBuffer(bSortie, o4.Data(), (uint64)n * 64u, 0);
			// (03/12/2026, video-rapide-1) LES RAYONS : la cinquieme section (un entier exact par pixel en flottant : moins de
			// 2^24 rayons par pixel et par image), sommee ici ; sans le compte, 0 comme avant
			uint64 rayons = 0;
			if (compte) {
				NkVector<float32> s4;
				s4.Resize(n * 4);
				device->ReadBuffer(bSortie, s4.Data(), (uint64)n * 16u, (uint64)n * 64u);
				for (usize i = 0; i < n; ++i)
					rayons += (uint64)s4[i * 4];
			}
			if (bavard)
				NkPrintfSortie("[traceur-gpu] %dx%d, %d ech./pixel : preparation %.0f ms (compilation, tampons %.1f + %.1f Mo), rendu %.2f s "
						   "(%.1f Mech./s)%s%s\n",
						   (int)cam.L, (int)cam.H, (int)fait, msPrep, (float64)pq.scene.Size() * 4.0 / 1048576.0,
						   (float64)pq.cartes.Size() * 4.0 / 1048576.0, msRendu / 1000.0,
						   msRendu > 0.0 ? (float64)n * (float64)fait / msRendu / 1000.0 : 0.0,
						   mutation ? " -- MUTATION (rayons d'ombre coupes : pas d'ombre)" : "",
						   rtx ? " -- MATERIEL (rayQuery, plan RTX etape 3)" : "");
			if (bavard)
				NkPrintfSortie("[traceur-gpu] ENVOI LE PLUS LONG : %.1f ms, le premier %.1f ms (bandes de %d a %d lignes ; borne visee "
							   "500 ms, le pilote coupe vers 2 s)%s\n",
							   envoiMax, envoiPremier, (int)bandeMin, (int)bandeMax,
							   (envoiMax > 500.0 || envoiPremier > 500.0) ? " -- AU-DELA DE 500 ms" : "");
			bool ok = true;
			if (sommes) {
				// (17/11/2026) les sommes brutes a l'appelant (la vue progressive les ajoute et finit elle-meme)
				sommes->Swap(o4);
				if (sppFait)
					*sppFait = fait;
			} else
				ok = NkTcFinaliserSommes(cam, r, png, o4.Data(), fait, msRendu, rayons, stats);
			if (garder && !milieu) {
				// (15/11/2026) LA PREPARATION EST GARDEE pour la vue suivante (CacheGPU) ; le paquet ne garde que ses
				// decalages : la scene et les cartes vivent desormais sur la carte graphique
				if (!reprise) {
					C.valide = true;
					C.device = device;
					C.rtx = rtx;
					C.rtxDemande = r.rtx;
					C.compte = compte; // (03/12/2026, video-rapide-1)
					C.L = cam.L;
					C.H = cam.H;
					C.sh = sh;
					C.layout = layout;
					C.set = set;
					C.pipe = pipe;
					C.bScene = bScene;
					C.bCartes = bCartes;
					C.bSortie = bSortie;
					C.bUbo = bUbo;
					C.blas = blas;
					C.tlas = tlas;
					C.blas2 = blas2;
					NkVector<float32> grosS; // les gros tableaux sortent du paquet AVANT la copie de ses decalages
					NkVector<uint32> grosC;
					pq.scene.Swap(grosS);
					pq.cartes.Swap(grosC);
					C.pq = pq;
					finRtx.d = nullptr; // le dispositif RTX appartient desormais au cache
				}
				++C.images;
				if (bavard || !reprise)
					NkPrintfSortie("[traceur-gpu] PREPARATION GARDEE (NK_TRACEUR_GARDER=1) : image %u sur la meme preparation%s\n",
								   (unsigned)C.images, reprise ? " (reprise)" : " (premiere)");
			} else {
				device->FreeDescriptorSet(set);
				device->DestroyBuffer(bScene);
				device->DestroyBuffer(bCartes);
				device->DestroyBuffer(bSortie);
				device->DestroyBuffer(bUbo);
				device->DestroyPipeline(pipe);
				device->DestroyShader(sh);
				if (rtx) {
					device->DestroyAccelStruct(tlas); // la TLAS d'abord : elle reference la BLAS
					device->DestroyAccelStruct(blas);
					device->DestroyAccelStruct(blas2); // (video-rapide-2) invalide sans la BLAS en deux : rien a faire
				}
			}
			NkTcPoserMilieu(NkTcReglages{}); // (13/11) le milieu ne survit pas au rendu
			return ok;
		}

		bool NkTcRendreGPU(NkIDevice *device, const NkTcCamera &cam, const NkTcReglages &r, const char *png, NkTcStats *stats,
						   bool mutation) {
			return RendreInterne(device, cam, r, png, stats, mutation, nullptr, nullptr);
		}

		bool NkTcSommesGPU(NkIDevice *device, const NkTcCamera &cam, const NkTcReglages &r, NkVector<float32> &o4, int32 *spp) {
			return RendreInterne(device, cam, r, nullptr, nullptr, false, &o4, spp);
		}

		// =====================================================================
		// (19/11/2026, temps-reel-realiste-9) ETAPE 5, BRIQUE 3 : LES RAYONS DES SONDES SUR LA CARTE
		// =====================================================================
		namespace {
			const char *kCheminSondes = "Resources/NKRenderer/Shaders/PathTracer/NkSL/traceur_sondes.comp.nksl";

			// LA SOURCE : le traceur tel qu'il est sur le disque (le film le lit : il n'est pas modifie), sans son point
			// d'entree (la fonction reste, jamais appelee), deux lignes posees comme `c.sonde` du processeur (au debut de
			// chaque rebond : ni disque solaire ni emission vue ; pas de milieu), puis le point d'entree des sondes. Une ancre
			// introuvable : rien (la raison), l'appelant retombe sur le processeur.
			bool SourceSondes(NkString &src, const char **raison) {
				const NkString tr = NkFile::ReadAllText(kCheminNuanceur);
				const NkString so = NkFile::ReadAllText(kCheminSondes);
				if (tr.Empty() || so.Empty()) {
					*raison = "nuanceur introuvable (lancer depuis la racine Nkentseu)";
					return false;
				}
				const char *kBoucle = "for (int rebond = 0; rebond <= maxR; ++rebond) {";
				const char *kMilieu = "int offM = floatBitsToInt(P.cartes[5].w);";
				const usize debChemin = tr.Find("vec3 Chemin(");
				const usize boucle = debChemin == NkString::npos ? NkString::npos : tr.Find(kBoucle, debChemin);
				const usize milieu = boucle == NkString::npos ? NkString::npos : tr.Find(kMilieu, boucle);
				const usize entree = tr.RFind("@stage(compute)");
				if (debChemin == NkString::npos || boucle == NkString::npos || milieu == NkString::npos ||
					entree == NkString::npos || entree < milieu) {
					*raison = "ancre du traceur introuvable (traceur_chemins.comp.nksl a change)";
					return false;
				}
				const usize finBoucle = boucle + NkString(kBoucle).Length();
				const usize finMilieu = milieu + NkString(kMilieu).Length();
				src = "#define NK_SONDES 1\n";
				src.Append(tr.SubStr(0, finBoucle));
				src.Append("\n        spec = false; // (trr9) une sonde : ni disque solaire ni emission vue\n");
				src.Append(tr.SubStr(finBoucle, finMilieu - finBoucle));
				src.Append("\n        offM = 0; // (trr9) une sonde : sans milieu participant\n");
				src.Append(tr.SubStr(finMilieu, entree - finMilieu));
				// le point d'entree de l'image devient une fonction ordinaire (« @stage(compute) » et « @entry » retires)
				NkString image = tr.SubStr(entree);
				const usize ent = image.Find("@entry");
				const usize vm = image.Find("void main()");
				if (ent == NkString::npos || vm == NkString::npos || vm < ent) {
					*raison = "point d'entree du traceur introuvable";
					return false;
				}
				src.Append(image.SubStr(vm, 5)); // « void »
				src.Append(" NkTcMainImageNonAppelee()");
				src.Append(image.SubStr(vm + NkString("void main()").Length()));
				src.Append("\n");
				src.Append(so);
				return true;
			}

			// la compilation Vulkan (le dispositif des sondes est toujours Vulkan) : le chemin de Compiler, depuis une source
			::nkentseu::NkShaderHandle CompilerSondes(NkIDevice *device, const NkString &lu, bool rtx) {
				const NkString src = rtx ? NkString("#define NK_RTX 1\n") + lu : lu;
				NkSLCompiler slc;
				const NkSLCompileResult gl = slc.Compile(src, NkSLStage::NK_COMPUTE, NkSLTarget::NK_GLSL_VULKAN);
				if (!gl.success) {
					for (uint32 i = 0; i < gl.errors.Size() && i < 5; ++i)
						NkPrintfSortie("[sondes-gpu] NkSL, ligne %u : %s\n", (unsigned)gl.errors[i].line, gl.errors[i].message.CStr());
					return ::nkentseu::NkShaderHandle{};
				}
				NkShaderDesc sd;
				sd.debugName = rtx ? "traceur_sondes_rtx" : "traceur_sondes";
				if (rtx) {
					const NkGLSLCompileResult spv = NkGLSLToSPIRV(NkSLStage::NK_COMPUTE, gl.source.CStr(), "main", 105u);
					if (!spv.success) {
						NkPrintfSortie("[sondes-gpu] GLSL -> SPIR-V refuse : %s\n", spv.errorLog ? spv.errorLog : "?");
						return ::nkentseu::NkShaderHandle{};
					}
					sd.AddSPIRV(NkShaderStage::NK_COMPUTE, spv.spirv.Data(), (uint64)spv.spirv.Size() * 4u);
					return device->CreateShader(sd);
				}
				const NkShaderConvertResult sp = NkShaderConverter::GlslToSpirv(gl.source, NkSLStage::NK_COMPUTE, "traceur_sondes");
				if (!sp.success) {
					NkPrintfSortie("[sondes-gpu] GLSL -> SPIR-V refuse\n");
					return ::nkentseu::NkShaderHandle{};
				}
				sd.AddSPIRV(NkShaderStage::NK_COMPUTE, sp.binary.Data(), (uint64)sp.binary.Size());
				return device->CreateShader(sd);
			}

			struct SondesGPU {
					NkIDevice *d = nullptr; // POSSEDE (sans fenetre)
					bool essaye = false, rtx = false;
					::nkentseu::NkShaderHandle sh;
					NkDescSetHandle layout, set;
					NkPipelineHandle pipe;
					NkBufferHandle bScene, bCartes, bSortie, bUbo;
					NkAccelStructHandle blas, tlas;
					bool scene = false; // la scene televersee (jusqu'a NkTcSondesGPUFinir)
					usize capacite = 0;	// rayons que bSortie tient
					NkTcPaquet pq;
					const char *raison = nullptr;
					bool dit = false;
					bool lumieresAReprendre = false; // (trr9) la scene gardee d'une cuisson a l'autre : ses lumieres a reecrire
					usize tailleScene = 0u;
					int32 lots = 0; // (trr9) le chrono d'une cuisson, ecrit par NkTcSondesGPUFinir
					float64 msEmballage = 0.0, msEnvoi = 0.0, msCalcul = 0.0, msRelecture = 0.0;
			};
			SondesGPU &SG() {
				static SondesGPU s;
				return s;
			}
			void SondesTomberScene(SondesGPU &g) {
				if (!g.d || !g.scene)
					return;
				g.d->FreeDescriptorSet(g.set);
				g.d->DestroyBuffer(g.bScene);
				g.d->DestroyBuffer(g.bCartes);
				g.d->DestroyBuffer(g.bSortie);
				g.d->DestroyBuffer(g.bUbo);
				if (g.rtx) {
					g.d->DestroyAccelStruct(g.tlas);
					g.d->DestroyAccelStruct(g.blas);
				}
				g.pq = NkTcPaquet{};
				g.scene = false;
				g.capacite = 0;
			}
			// le dispositif, le nuanceur et la chaine (une fois par course)
			bool SondesOuvrir(SondesGPU &g) {
				if (g.essaye)
					return g.d != nullptr && g.pipe.IsValid();
				g.essaye = true;
				NkDeviceInitInfo init;
				init.api = NkGraphicsApi::NK_GFX_API_VULKAN;
				init.context.api = NkGraphicsApi::NK_GFX_API_VULKAN;
				init.context.vulkan.rayTracing = true;
				init.width = 64;
				init.height = 64;
				g.d = NkDeviceFactory::CreateForApi(NkGraphicsApi::NK_GFX_API_VULKAN, init);
				if (!g.d || !g.d->IsValid() || !g.d->GetCaps().computeShaders) {
					if (g.d)
						NkDeviceFactory::Destroy(g.d);
					g.d = nullptr;
					g.raison = "pas de dispositif Vulkan sans fenetre avec calcul";
					return false;
				}
				g.rtx = g.d->GetCaps().rayQuery;
				NkString src;
				if (!SourceSondes(src, &g.raison))
					return false;
				const NkElapsedTime tc = NkChrono::Now();
				g.sh = CompilerSondes(g.d, src, g.rtx);
				if (!g.sh.IsValid() && g.rtx) { // le lancer materiel refuse : le calcul
					g.rtx = false;
					g.sh = CompilerSondes(g.d, src, false);
				}
				if (!g.sh.IsValid()) {
					g.raison = "nuanceur des sondes refuse";
					return false;
				}
				NkDescriptorSetLayoutDesc ld;
				ld.Add(0, NkDescriptorType::NK_STORAGE_BUFFER, NkShaderStage::NK_COMPUTE);
				ld.Add(1, NkDescriptorType::NK_STORAGE_BUFFER, NkShaderStage::NK_COMPUTE);
				ld.Add(2, NkDescriptorType::NK_STORAGE_BUFFER, NkShaderStage::NK_COMPUTE);
				ld.Add(3, NkDescriptorType::NK_UNIFORM_BUFFER, NkShaderStage::NK_COMPUTE);
				if (g.rtx)
					ld.Add(4, NkDescriptorType::NK_ACCELERATION_STRUCTURE, NkShaderStage::NK_COMPUTE);
				g.layout = g.d->CreateDescriptorSetLayout(ld);
				NkComputePipelineDesc cpd;
				cpd.shader = g.sh;
				cpd.debugName = "traceur_sondes";
				cpd.descriptorSetLayouts.PushBack(g.layout);
				g.pipe = g.d->CreateComputePipeline(cpd);
				if (!g.pipe.IsValid()) {
					g.raison = "chaine de calcul des sondes refusee";
					return false;
				}
				NkPrintfSortie("[sondes-gpu] dispositif des sondes : Vulkan sans fenetre, %s ; nuanceur compile en %.0f ms\n",
							   g.rtx ? "lancer MATERIEL (rayQuery)" : "BVH en calcul", (NkChrono::Now() - tc).ToMilliseconds());
				return true;
			}
			// la scene preparee sur la carte (une fois par cuisson) ; la sortie tient `capacite` rayons
			bool SondesScene(SondesGPU &g, usize capacite) {
				if (g.scene && g.capacite >= capacite && !g.lumieresAReprendre)
					return true;
				// (19/11/2026, trr10) LES SEULES LUMIERES A LEUR PLACE : les sources et la table du ciel (NkTcEmpaqueterLumieres)
				// ecrites aux decalages du paquet d'avant, au lieu du paquet entier (225 Mo refaits : ~0,6 s). Memes nombres de
				// sources et meme table, sinon le chemin d'avant. NK_SONDES_CARTE_PAQUET_ENTIER=1 : le chemin d'avant (trr9).
				// Temoin NK_SONDES_CARTE_VERIF_LUMIERES=1 : le tampon relu compare au paquet entier refait ; =2 : la table du
				// ciel n'est pas ecrite (la contre-epreuve : le temoin doit voir la difference).
				static const int32 sEntier = [] {
					const char *v = env::GetEnvVar("NK_SONDES_CARTE_PAQUET_ENTIER");
					return v && v[0] == '1' ? 1 : 0;
				}();
				static const int32 sVerif = [] {
					const char *v = env::GetEnvVar("NK_SONDES_CARTE_VERIF_LUMIERES");
					return v && (v[0] == '1' || v[0] == '2') ? (int32)(v[0] - '0') : 0;
				}();
				if (g.scene && g.capacite >= capacite && g.lumieresAReprendre && !sEntier) {
					const NkElapsedTime tl = NkChrono::Now();
					NkTcPaquet pl;
					if (NkTcEmpaqueterLumieres(pl) && pl.nSources == g.pq.nSources && pl.cielW == g.pq.cielW && pl.cielH == g.pq.cielH &&
						(pl.cielW > 0) == (g.pq.offCiel > 0)) {
						const usize nS = (usize)pl.nSources * 16u; // flottants
						bool ok = true;
						if (nS > 0u)
							ok = g.d->WriteBuffer(g.bScene, pl.scene.Data(), (uint64)nS * 4u, (uint64)g.pq.offSources * 16u);
						if (ok && pl.cielW > 0 && sVerif != 2)
							ok = g.d->WriteBuffer(g.bScene, pl.scene.Data() + nS, (uint64)pl.cielW * (uint64)pl.cielH * 16u,
												  (uint64)g.pq.offCiel * 16u);
						if (ok) {
							for (int32 a = 0; a < 3; ++a) {
								g.pq.soleilDir[a] = pl.soleilDir[a];
								g.pq.soleilE[a] = pl.soleilE[a];
								g.pq.zenith[a] = pl.zenith[a];
								g.pq.horizon[a] = pl.horizon[a];
							}
							g.pq.cielIntensite = pl.cielIntensite;
							g.pq.cosSoleil = pl.cosSoleil; // (03/12/2026, archviz-photos-27) le type de ciel
							g.pq.puissanceTotale = pl.puissanceTotale;
							g.lumieresAReprendre = false;
							NkPrintfSortie("[sondes-gpu] scene gardee : lumieres ecrites a leur place en %.0f ms (%d source(s), ciel %dx%d)\n",
										   (NkChrono::Now() - tl).ToMilliseconds(), (int)pl.nSources, (int)pl.cielW, (int)pl.cielH);
							if (sVerif) {
								NkTcPaquet pc;
								NkVector<float32> lu;
								lu.Resize(g.tailleScene);
								const bool lus = NkTcEmpaqueter(pc) && pc.scene.Size() == g.tailleScene &&
												 g.d->ReadBuffer(g.bScene, lu.Data(), (uint64)g.tailleScene * 4u, 0);
								usize ecarts = 0, premier = 0;
								for (usize i = 0; lus && i < g.tailleScene; ++i)
									if (memory::NkMemCompare(lu.Data() + i, pc.scene.Data() + i, 4u) != 0) {
										if (ecarts == 0)
											premier = i;
										++ecarts;
									}
								bool amb = pc.cielIntensite == g.pq.cielIntensite && pc.puissanceTotale == g.pq.puissanceTotale &&
										   pc.cosSoleil == g.pq.cosSoleil;
								for (int32 a = 0; a < 3; ++a)
									amb = amb && pc.soleilDir[a] == g.pq.soleilDir[a] && pc.soleilE[a] == g.pq.soleilE[a] &&
										  pc.zenith[a] == g.pq.zenith[a] && pc.horizon[a] == g.pq.horizon[a];
								NkPrintfSortie("[sondes-gpu] VERIF LUMIERES SEULES : %s (%llu flottant(s) differents sur %llu, le premier %llu ; "
											   "ambiance %s)%s\n",
											   !lus ? "ILLISIBLE" : (ecarts == 0 && amb ? "IDENTIQUE AU BIT au paquet entier" : "DIFFERENT"),
											   (unsigned long long)ecarts, (unsigned long long)g.tailleScene, (unsigned long long)premier,
											   amb ? "identique" : "DIFFERENTE", sVerif == 2 ? " ; MUTATION : ciel non ecrit" : "");
							}
							return true;
						}
					}
				}
				// (trr9) LES SEULES LUMIERES : la geometrie, les cartes et la BLAS sont celles de la cuisson d'avant (l'appelant
				// l'a dit en n'appelant pas NkTcSondesGPUOublier) ; seul le bloc de la scene (lumieres, ciel) est reecrit
				if (g.scene && g.capacite >= capacite && g.lumieresAReprendre) {
					const NkElapsedTime tl = NkChrono::Now();
					NkTcPaquet pq;
					if (NkTcEmpaqueter(pq) && pq.scene.Size() == g.tailleScene &&
						g.d->WriteBuffer(g.bScene, pq.scene.Data(), (uint64)pq.scene.Size() * 4u, 0)) {
						pq.scene = NkVector<float32>{};
						pq.cartes = NkVector<uint32>{};
						g.pq = pq;
						g.lumieresAReprendre = false;
						NkPrintfSortie("[sondes-gpu] scene gardee : lumieres reecrites en %.0f ms\n", (NkChrono::Now() - tl).ToMilliseconds());
						return true;
					}
				}
				SondesTomberScene(g);
				g.lumieresAReprendre = false;
				const NkElapsedTime ts = NkChrono::Now();
				if (!NkTcEmpaqueter(g.pq)) {
					g.raison = "scene non preparee";
					return false;
				}
				// (19/11/2026, trr12) le detail du televersement (G6 : la premiere cuisson de la maison assemblee, ~10 s, dont
				// ~9 s ici) : l'emballage, les tampons, les triangles ordonnes, les structures d'acceleration
				const NkElapsedTime tsEmb = NkChrono::Now();
				NkElapsedTime tsTampons = tsEmb, tsTris = tsEmb;
				NkBufferDesc bs = NkBufferDesc::Storage((uint64)g.pq.scene.Size() * 4u, false);
				bs.initialData = g.pq.scene.Data();
				bs.debugName = "sondes_scene";
				g.bScene = g.d->CreateBuffer(bs);
				NkBufferDesc bc = NkBufferDesc::Storage((uint64)(g.pq.cartes.Size() > 0u ? g.pq.cartes.Size() : 1u) * 4u, false);
				bc.initialData = g.pq.cartes.Size() > 0u ? (const void *)g.pq.cartes.Data() : nullptr;
				bc.debugName = "sondes_cartes";
				g.bCartes = g.d->CreateBuffer(bc);
				NkBufferDesc bo = NkBufferDesc::Storage((uint64)capacite * 32u, false);
				bo.debugName = "sondes_rayons";
				g.bSortie = g.d->CreateBuffer(bo);
				g.bUbo = g.d->CreateBuffer(NkBufferDesc::Uniform(sizeof(Params)));
				if (!g.bScene.IsValid() || !g.bCartes.IsValid() || !g.bSortie.IsValid() || !g.bUbo.IsValid()) {
					g.raison = "tampons des sondes refuses";
					g.scene = true; // pour les liberer
					SondesTomberScene(g);
					return false;
				}
				g.set = g.d->AllocateDescriptorSet(g.layout);
				NkDescriptorWrite w[3]{};
				const NkBufferHandle b[3] = {g.bScene, g.bCartes, g.bSortie};
				for (uint32 i = 0; i < 3; ++i) {
					w[i].set = g.set;
					w[i].binding = i;
					w[i].type = NkDescriptorType::NK_STORAGE_BUFFER;
					w[i].buffer = b[i];
				}
				g.d->UpdateDescriptorSets(w, 3);
				g.d->BindUniformBuffer(g.set, 3, g.bUbo);
				g.scene = true;
				g.capacite = capacite;
				tsTampons = NkChrono::Now();
				tsTris = tsTampons;
				if (g.rtx) {
					NkVector<float32> pos;
					if (!NkTcTrianglesOrdonnes(pos)) {
						g.raison = "triangles de la scene absents";
						SondesTomberScene(g);
						return false;
					}
					tsTris = NkChrono::Now();
					const uint32 nv = (uint32)(pos.Size() / 3u);
					NkVector<uint32> idx;
					idx.Resize(nv);
					for (uint32 i = 0; i < nv; ++i)
						idx[i] = i;
					NkBlasDesc bd;
					bd.positions = pos.Data();
					bd.vertexCount = nv;
					bd.indices = idx.Data();
					bd.indexCount = nv;
					bd.opaque = false;
					bd.debugName = "sondes_blas";
					g.blas = g.d->CreateBottomLevelAS(bd);
					NkTlasInstance inst;
					inst.blas = g.blas;
					NkTlasDesc td;
					td.instances = &inst;
					td.instanceCount = 1;
					td.debugName = "sondes_tlas";
					g.tlas = g.blas.IsValid() ? g.d->CreateTopLevelAS(td) : NkAccelStructHandle::Null();
					if (!g.tlas.IsValid()) {
						g.raison = "structures d'acceleration des sondes refusees";
						SondesTomberScene(g);
						return false;
					}
					NkDescriptorWrite wa{};
					wa.set = g.set;
					wa.binding = 4;
					wa.type = NkDescriptorType::NK_ACCELERATION_STRUCTURE;
					wa.accelStruct = g.tlas;
					g.d->UpdateDescriptorSets(&wa, 1);
				}
				const NkElapsedTime tsFin = NkChrono::Now();
				NkPrintfSortie("[sondes-gpu] scene televersee en %.0f ms (%.1f + %.1f Mo, %u rayons par lot)%s ; emballage %.0f, tampons %.0f, "
							   "triangles ordonnes %.0f, structures %.0f ms\n",
							   (tsFin - ts).ToMilliseconds(), (float64)g.pq.scene.Size() * 4.0 / 1048576.0,
							   (float64)g.pq.cartes.Size() * 4.0 / 1048576.0, (unsigned)capacite, g.rtx ? " ; BLAS + TLAS" : "",
							   (tsEmb - ts).ToMilliseconds(), (tsTampons - tsEmb).ToMilliseconds(), (tsTris - tsTampons).ToMilliseconds(),
							   (tsFin - tsTris).ToMilliseconds());
				g.tailleScene = g.pq.scene.Size();
				g.pq.scene = NkVector<float32>{}; // (trr9) sur la carte : la copie du processeur ne sert plus (les decalages restent)
				g.pq.cartes = NkVector<uint32>{};
				return true;
			}
			uint64 MelangeSondes(uint64 x) { // splitmix64 : la graine d'un rayon depuis celle de sa sonde
				x += 0x9E3779B97F4A7C15ULL;
				x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
				x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
				return x ^ (x >> 31);
			}
		} // namespace

		bool NkTcSondesGPU(const float32 *orig3, int32 m, const float32 *dirs, int32 n, const uint64 *graines, float32 dmax,
						   const NkTcReglages &r, float32 *rad3, float32 *dist, uint8 *dos, uint64 *rayons) {
			SondesGPU &g = SG();
			if (!orig3 || !dirs || !graines || !rad3 || !dist || !dos || m <= 0 || n <= 0)
				return false;
			const usize total = (usize)m * (usize)n;
			if (!SondesOuvrir(g) || !SondesScene(g, total)) {
				if (!g.dit) {
					g.dit = true;
					NkPrintfSortie("[sondes-gpu] REPLI SUR LE PROCESSEUR : %s\n", g.raison ? g.raison : "?");
				}
				return false;
			}
			// (trr9) NK_SONDES_CARTE_GRAINE=<k> : un autre tirage (le banc mesure le bruit d'une cuisson a l'autre)
			static const uint64 sDecalage = [] {
				const char *v = env::GetEnvVar("NK_SONDES_CARTE_GRAINE");
				uint64 d = 0u;
				if (v)
					for (const char *c = v; *c >= '0' && *c <= '9'; ++c)
						d = d * 10u + (uint64)(*c - '0');
				return d * 0xD1B54A32D192ED03ULL;
			}();
			const NkElapsedTime t0 = NkChrono::Now();
			// l'entree : (origine, dmax), (direction, graine en bits) par rayon, sonde par sonde
			NkVector<float32> io;
			io.Resize(total * 8u);
			for (int32 j = 0; j < m; ++j)
				for (int32 i = 0; i < n; ++i) {
					const usize k = (usize)j * (usize)n + (usize)i;
					float32 *e = io.Data() + k * 8u;
					e[0] = orig3[j * 3];
					e[1] = orig3[j * 3 + 1];
					e[2] = orig3[j * 3 + 2];
					e[3] = dmax;
					e[4] = dirs[k * 3u];
					e[5] = dirs[k * 3u + 1u];
					e[6] = dirs[k * 3u + 2u];
					e[7] = NkTcBits(
						(int32)(uint32)(MelangeSondes((graines[j] + sDecalage) ^ ((uint64)(uint32)i * 0x9E3779B97F4A7C15ULL)) >> 32));
				}
			const NkElapsedTime t1 = NkChrono::Now();
			if (!g.d->WriteBuffer(g.bSortie, io.Data(), (uint64)total * 32u, 0))
				return false;
			const NkElapsedTime t2 = NkChrono::Now();
			// les parametres : ceux de l'image (RendreInterne), sans camera, sans lentille, sans milieu, sans mutation
			const NkTcPaquet &pq = g.pq;
			Params pr{};
			Pose(pr.sol, pq.soleilDir[0], pq.soleilDir[1], pq.soleilDir[2], pq.cosSoleil); // (03/12/2026) le type de ciel ; avant 0.99998918f
			Pose(pr.solE, pq.soleilE[0], pq.soleilE[1], pq.soleilE[2], (float32)pq.cielH);
			Pose(pr.zen, pq.zenith[0], pq.zenith[1], pq.zenith[2], pq.cielIntensite);
			Pose(pr.hor, pq.horizon[0], pq.horizon[1], pq.horizon[2], (float32)pq.cielW);
			Pose(pr.drap, r.sansSoleil ? 1.f : 0.f, r.sansCiel ? 1.f : 0.f, r.sansSources ? 1.f : 0.f, r.sansCartes ? 1.f : 0.f);
			Pose(pr.off0, NkTcBits(pq.offNoeuds), NkTcBits(pq.offTris), NkTcBits(pq.offSommets), NkTcBits(pq.offMats));
			Pose(pr.off1, NkTcBits(pq.offSources), (float32)pq.nSources, pq.puissanceTotale, NkTcBits(pq.offCiel));
			for (int32 c = 0; c < 16; ++c) {
				float32 w = 0.f;
				if (c == 12 && r.regulariser)
					w = 1.f;
				if (c == 13 && !r.sansVernis)
					w = NkTcBits(pq.offVernis);
				if (c == 14 && r.argile)
					w = 1.f;
				if (c == 15)
					w = NkTcBits(pq.offObjet);
				if (c == 6 && r.risCandidats != 8)
					w = (float32)r.risCandidats;
				Pose(pr.cartes[c], (float32)pq.carteOff[c], (float32)pq.carteW[c], (float32)pq.carteH[c], w);
			}
			// les envois : 262 144 rayons au plus chacun (un lot de 256 sondes x 768 = 196 608 : UN envoi ; serie z11 : 6 envois
			// de 32 768 et une attente apres chacun, 44 ms par lot), 256 rayons par ligne
			const uint32 kLigne = 256u, kEnvoi = 262144u;
			for (usize premier = 0; premier < total; premier += kEnvoi) {
				const uint32 nb = (uint32)(total - premier < (usize)kEnvoi ? total - premier : (usize)kEnvoi);
				Pose(pr.p0, 1.f, 0.f, (float32)r.rebonds, r.ecretage);
				Pose(pr.p1, (float32)premier, 0.f, 0.f, r.unRebond ? 1.f : 0.f);
				Pose(pr.rt, 0.f, 0.f, 0.f, (float32)kLigne);
				Pose(pr.up, 0.f, 0.f, 0.f, (float32)nb);
				g.d->WriteBuffer(g.bUbo, &pr, sizeof(Params));
				NkICommandBuffer *cmd = g.d->CreateCommandBuffer(NkCommandBufferType::NK_COMPUTE);
				cmd->Begin();
				cmd->BindComputePipeline(g.pipe);
				cmd->BindDescriptorSet(g.set, 0);
				cmd->Dispatch(kLigne / 8u, ((nb + kLigne - 1u) / kLigne + 7u) / 8u, 1);
				cmd->UAVBarrier(g.bSortie);
				cmd->End();
				g.d->Submit(&cmd, 1);
				g.d->WaitIdle();
				g.d->DestroyCommandBuffer(cmd);
			}
			const NkElapsedTime t3 = NkChrono::Now();
			if (!g.d->ReadBuffer(g.bSortie, io.Data(), (uint64)total * 32u, 0))
				return false;
			const NkElapsedTime t4 = NkChrono::Now();
			g.lots += 1;
			g.msEmballage += (t1 - t0).ToMilliseconds();
			g.msEnvoi += (t2 - t1).ToMilliseconds();
			g.msCalcul += (t3 - t2).ToMilliseconds();
			g.msRelecture += (t4 - t3).ToMilliseconds();
			for (usize k = 0; k < total; ++k) {
				const float32 *e = io.Data() + k * 8u;
				rad3[k * 3u] = e[0];
				rad3[k * 3u + 1u] = e[1];
				rad3[k * 3u + 2u] = e[2];
				dist[k] = e[3];
				dos[k] = (uint8)(e[4] > 1.5f ? 2u : (e[4] > 0.5f ? 1u : 0u));
			}
			if (rayons)
				*rayons += (uint64)total;
			return true;
		}

		// (19/11/2026, temps-reel-realiste-10) BRIQUE 3, SUITE : LE LOT ENTIER SUR LA CARTE. Le tampon de sortie, en vec4 :
		// [0, 2R) les rayons (R = m x n), [bS, bS + 3m) les sondes (origine et dmax ; quaternion ; graine), [bT, bT + 128m)
		// les texels (2 vec4 par texel, 64 texels par sonde). Trois envois : les rayons (mode 1, directions tirees sur la
		// carte), la reduction (mode 2, un groupe de 8 x 8 par sonde) ; on ne relit que les texels (m x 2 Ko).
		bool NkTcSondesLotGPU(const float32 *sonde8, const uint64 *graines, int32 m, int32 n, float32 seuilDos, bool mutation,
							  const NkTcReglages &r, float32 *texels8, uint64 *rayons) {
			SondesGPU &g = SG();
			if (!sonde8 || !graines || !texels8 || m <= 0 || n <= 0)
				return false;
			const usize R = (usize)m * (usize)n;
			const usize bS = 2u * R, bT = bS + 3u * (usize)m, fin = bT + 128u * (usize)m;
			if (!SondesOuvrir(g) || !SondesScene(g, (fin + 1u) / 2u)) {
				if (!g.dit) {
					g.dit = true;
					NkPrintfSortie("[sondes-gpu] REPLI SUR LE PROCESSEUR : %s\n", g.raison ? g.raison : "?");
				}
				return false;
			}
			static const uint64 sDecalage = [] { // NK_SONDES_CARTE_GRAINE=<k> : un autre tirage (comme NkTcSondesGPU)
				const char *v = env::GetEnvVar("NK_SONDES_CARTE_GRAINE");
				uint64 d = 0u;
				if (v)
					for (const char *c = v; *c >= '0' && *c <= '9'; ++c)
						d = d * 10u + (uint64)(*c - '0');
				return d * 0xD1B54A32D192ED03ULL;
			}();
			const NkElapsedTime t0 = NkChrono::Now();
			NkVector<float32> in;
			in.Resize((usize)m * 12u);
			for (int32 j = 0; j < m; ++j) {
				float32 *e = in.Data() + (usize)j * 12u;
				for (int32 q = 0; q < 8; ++q)
					e[q] = sonde8[j * 8 + q];
				e[8] = NkTcBits((int32)(uint32)(MelangeSondes(graines[j] + sDecalage) >> 32));
				e[9] = e[10] = e[11] = 0.f;
			}
			const NkElapsedTime t1 = NkChrono::Now();
			if (!g.d->WriteBuffer(g.bSortie, in.Data(), (uint64)m * 48u, (uint64)bS * 16u))
				return false;
			const NkElapsedTime t2 = NkChrono::Now();
			const NkTcPaquet &pq = g.pq;
			Params pr{};
			Pose(pr.sol, pq.soleilDir[0], pq.soleilDir[1], pq.soleilDir[2], pq.cosSoleil); // (03/12/2026) le type de ciel ; avant 0.99998918f
			Pose(pr.solE, pq.soleilE[0], pq.soleilE[1], pq.soleilE[2], (float32)pq.cielH);
			Pose(pr.zen, pq.zenith[0], pq.zenith[1], pq.zenith[2], pq.cielIntensite);
			Pose(pr.hor, pq.horizon[0], pq.horizon[1], pq.horizon[2], (float32)pq.cielW);
			Pose(pr.drap, r.sansSoleil ? 1.f : 0.f, r.sansCiel ? 1.f : 0.f, r.sansSources ? 1.f : 0.f, r.sansCartes ? 1.f : 0.f);
			Pose(pr.off0, NkTcBits(pq.offNoeuds), NkTcBits(pq.offTris), NkTcBits(pq.offSommets), NkTcBits(pq.offMats));
			Pose(pr.off1, NkTcBits(pq.offSources), (float32)pq.nSources, pq.puissanceTotale, NkTcBits(pq.offCiel));
			for (int32 c = 0; c < 16; ++c) {
				float32 w = 0.f;
				if (c == 12 && r.regulariser)
					w = 1.f;
				if (c == 13 && !r.sansVernis)
					w = NkTcBits(pq.offVernis);
				if (c == 14 && r.argile)
					w = 1.f;
				if (c == 15)
					w = NkTcBits(pq.offObjet);
				if (c == 6 && r.risCandidats != 8)
					w = (float32)r.risCandidats;
				Pose(pr.cartes[c], (float32)pq.carteOff[c], (float32)pq.carteW[c], (float32)pq.carteH[c], w);
			}
			Pose(pr.fw, seuilDos, mutation ? 1.f : 0.f, 0.f, 0.f);
			auto envoyer = [&](uint32 gx, uint32 gy) {
				g.d->WriteBuffer(g.bUbo, &pr, sizeof(Params));
				NkICommandBuffer *cmd = g.d->CreateCommandBuffer(NkCommandBufferType::NK_COMPUTE);
				cmd->Begin();
				cmd->BindComputePipeline(g.pipe);
				cmd->BindDescriptorSet(g.set, 0);
				cmd->Dispatch(gx, gy, 1);
				cmd->UAVBarrier(g.bSortie);
				cmd->End();
				g.d->Submit(&cmd, 1);
				g.d->WaitIdle();
				g.d->DestroyCommandBuffer(cmd);
			};
			// mode 1 : les rayons, 262 144 au plus par envoi, 256 par ligne
			const uint32 kLigne = 256u, kEnvoi = 262144u;
			for (usize premier = 0; premier < R; premier += kEnvoi) {
				const uint32 nb = (uint32)(R - premier < (usize)kEnvoi ? R - premier : (usize)kEnvoi);
				Pose(pr.oeil, (float32)n, (float32)bS, (float32)bT, 1.f);
				Pose(pr.p0, 1.f, 0.f, (float32)r.rebonds, r.ecretage);
				Pose(pr.p1, (float32)premier, 0.f, 0.f, r.unRebond ? 1.f : 0.f);
				Pose(pr.rt, 0.f, 0.f, 0.f, (float32)kLigne);
				Pose(pr.up, 0.f, 0.f, 0.f, (float32)nb);
				envoyer(kLigne / 8u, ((nb + kLigne - 1u) / kLigne + 7u) / 8u);
			}
			// mode 2 : la reduction, un groupe de 8 x 8 (un fil par texel) par sonde
			Pose(pr.oeil, (float32)n, (float32)bS, (float32)bT, 2.f);
			Pose(pr.up, 0.f, 0.f, 0.f, (float32)m);
			envoyer((uint32)m, 1u);
			const NkElapsedTime t3 = NkChrono::Now();
			if (!g.d->ReadBuffer(g.bSortie, texels8, (uint64)m * 128u * 16u, (uint64)bT * 16u))
				return false;
			const NkElapsedTime t4 = NkChrono::Now();
			g.lots += 1;
			g.msEmballage += (t1 - t0).ToMilliseconds();
			g.msEnvoi += (t2 - t1).ToMilliseconds();
			g.msCalcul += (t3 - t2).ToMilliseconds();
			g.msRelecture += (t4 - t3).ToMilliseconds();
			if (rayons)
				*rayons += (uint64)R;
			return true;
		}

		void NkTcSondesGPUFinir() {
			SondesGPU &g = SG();
			if (g.lots > 0)
				NkPrintfSortie("[sondes-gpu] %d lot(s) : emballage %.0f ms, envoi %.0f ms, calcul %.0f ms, relecture %.0f ms\n",
							   (int)g.lots, g.msEmballage, g.msEnvoi, g.msCalcul, g.msRelecture);
			g.lots = 0;
			g.msEmballage = g.msEnvoi = g.msCalcul = g.msRelecture = 0.0;
			g.lumieresAReprendre = g.scene; // la scene reste ; la prochaine cuisson reprend ses lumieres
		}

		void NkTcSondesGPUOublier() {
			SondesGPU &g = SG();
			SondesTomberScene(g);
			g.lumieresAReprendre = false;
		}

	} // namespace renderer
} // namespace nkentseu
