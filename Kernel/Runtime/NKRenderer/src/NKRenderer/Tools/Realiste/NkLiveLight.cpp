// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    NkLiveLight.cpp — (21/12/2026) voir NkLiveLight.h
// -----------------------------------------------------------------------------
#include "NKRenderer/Tools/Realiste/NkLiveLight.h"
#include "NKRenderer/Core/NkLightLaw.h"

#include "NKContainers/String/NkString.h"
#include "NKCore/Text/NkOutput.h"
#include "NKMath/NkFunctions.h"
#include "NKPlatform/NkEnv.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"
#include "NKRenderer/Tools/VoxelAO/NkVoxelAOSystem.h"
#include "NKTime/NkChrono.h"

namespace nkentseu {
	namespace renderer {
		namespace {
			// ce qu'une image monte au plus, dans chacune des deux textures : une copie de moins d'une
			// demi-milliseconde
			constexpr usize kBytesPerImage = 1024u * 1024u;
			// une lampe qui clignote ne relance pas une cuisson sans fin ; la derniere demande est toujours servie (la
			// comparaison se refait a chaque image)
			constexpr float64 kEntreCuissons = 0.5;

			bool Proches(float32 a, float32 b) {
				return math::NkAbs(a - b) <= 1e-4f;
			}

			bool Proches3(const math::NkVec3f &a, const math::NkVec3f &b) {
				return Proches(a.x, b.x) && Proches(a.y, b.y) && Proches(a.z, b.z);
			}

			bool SameSky(const NkSkyParams &a, const NkSkyParams &b) {
				return a.model == b.model && a.clouds == b.clouds && Proches3(a.skyTop, b.skyTop) &&
					   Proches3(a.horizon, b.horizon) && Proches3(a.ground, b.ground) &&
					   Proches3(a.sunDirection, b.sunDirection) && Proches(a.turbidity, b.turbidity) &&
					   math::NkAbs(a.sunIntensity - b.sunIntensity) <=
						   1e-3f * math::NkMax(1.f, math::NkAbs(a.sunIntensity));
			}

			float64 Seconds() {
				return NkChrono::Now().ToMilliseconds() * 1e-3;
			}

			uint32 TranchesParImage(usize sliceBytes) {
				const usize n = sliceBytes > 0u ? kBytesPerImage / sliceBytes : 1u;
				return n > 0u ? (uint32)n : 1u;
			}
		} // namespace

		// ── UNE CUISSON EN DEUX TEMPS ── (deplace de NkRrSondesDeGrille : les memes nombres)
		bool NkRrSondesDemander(NkRenderer *r, const NkRrGrid &g, const float32 *bmn, const float32 *bmx,
								const NkVector<NkLightDesc> &lumieres, NkRrProbesRequest &d) {
			const char *choice = env::GetEnvVar("NK_SONDES_GRILLE");
			if (!r || !r->GetVoxelAO() || !g.active || (choice && choice[0] == '0'))
				return false;
			const float32 vs = (g.mx[0] - g.mn[0]) / (float32)(g.res[0] > 0u ? g.res[0] : 1u);
			// une sonde pour deux cases au plus serre : en deca, deux sondes voisines liraient les memes faces
			if (!NkRrPlacerGrilleSondes(bmn, bmx, math::NkMax(0.40f, 2.f * vs), kNkLaBudgetSondes, d.place))
				return false;
			d.grille = lumieres;
			NkLightsAddLuminaires(g.luminaires, d.grille);
			d.sondes = d.grille;
			for (usize k = 0; k < d.sondes.Size(); ++k)
				d.sondes[k].intensity *= g.intensite;
			d.settings = NkVxSettings{};
			d.settings.radianceUnique = choice && NkString(choice) == "unique";
			// (22/12/2026) NK_SONDES_REFLET_VIVES=0 : pas de sondes de reflet (le chemin d'avant, la contre-epreuve)
			const char *reflets = env::GetEnvVar("NK_SONDES_REFLET_VIVES");
			// if (reflets && reflets[0] == '0')
			//	d.reglages.reflets = 0;
			// « n » ou « n:m » : n sondes placees (0 : aucune), m reservees (les vides au-dela ; la preuve qu'elles ne
			// se voient pas)
			if (reflets && reflets[0] >= '0' && reflets[0] <= '9') {
				int32 n = 0, m = 0, k = 0;
				for (; reflets[k] >= '0' && reflets[k] <= '9'; ++k)
					n = n * 10 + (reflets[k] - '0');
				if (reflets[k] == ':')
					for (++k; reflets[k] >= '0' && reflets[k] <= '9'; ++k)
						m = m * 10 + (reflets[k] - '0');
				d.settings.reflets = n;
				d.settings.refletsReserve = m;
			}
			const char *blur =
				env::GetEnvVar("NK_SONDES_REFLET_FLOU"); // « plein » : le flou entier (la preuve du flou par seaux)
			d.settings.reflectionBlurBuckets = !(blur && NkString(blur) == "plein");
			// (22/12/2026) NK_SONDES_COUVERTURE=quarts : la couverture des faces au quart de case d'avant (la
			// contre-epreuve, au bit) ; sans : au huitieme (NkVoxelSondes.h, Face::couverture)
			const char *coverage = env::GetEnvVar("NK_SONDES_COUVERTURE");
			d.settings.quarterCoverage = coverage && NkString(coverage) == "quarts";
			// LE CIEL : celui de l'image, par direction, dans les unites ou le nuanceur l'emploie (cube x force x
			// teinte de l'IBL). `g.ciel` est la constante des cones, environ le tiers du vrai ciel : elle ne sert que
			// faute de mieux.
			d.ciel = NkVxSky{};
			d.ciel.constante = {g.ciel[0] * g.intensite, g.ciel[1] * g.intensite, g.ciel[2] * g.intensite};
			const NkRender3D *r3 = r->GetRender3D();
			d.cielImage = r3 && r3->GetIBLUseEnv() && r3->GetIBLStrength() > 0.f &&
						  r3->GetSkyParams().model == NkSkyModel::NK_SkyModel_Hosek;
			if (d.cielImage) {
				d.image = r3->GetSkyParams();
				const math::NkVec3f t = r3->GetIBLColor();
				const float32 k = r3->GetIBLStrength() * g.intensite;
				d.teinte = {t.x * k, t.y * k, t.z * k};
			}
			return true;
		}

		bool NkRrProbesBake(const NkVoxelAOSystem &v, NkRrProbesRequest &d, NkSdVolume &volume, NkVxSummary &b) {
			if (d.cielImage) {
				NkVxSky &c = d.ciel;
				c.l = 128;
				c.h = 64;
				NkHosekCielTable(d.image, 1.f, c.l, c.h, c.table);
				for (int32 j = 0; j < c.h; ++j)
					for (int32 i = 0; i < c.l; ++i) {
						const float32 th = 3.14159265f * ((float32)j + 0.5f) / (float32)c.h,
									  ph = 6.28318531f * ((float32)i + 0.5f) / (float32)c.l;
						float32 *t = c.table.Data() + ((usize)j * (usize)c.l + (usize)i) * 3u;
						const math::NkVec3f x =
							NkSkyNuages({t[0], t[1], t[2]}, math::NkSin(th) * math::NkCos(ph), math::NkCos(th),
										math::NkSin(th) * math::NkSin(ph), d.image);
						t[0] = x.x * d.teinte.x;
						t[1] = x.y * d.teinte.y;
						t[2] = x.z * d.teinte.z;
					}
			}
			return NkVxProbesBake(v, d.sondes, d.ciel, d.place, d.settings, volume, &b);
		}

		// ── LE SUIVI ──
		bool NkRrLiveLight::Vaut(const NkVector<NkLightDesc> &origine, const NkVector<NkLightDesc> &lumieres) {
			for (usize i = 0; i < origine.Size(); ++i) {
				bool la = false;
				for (usize k = 0; k < lumieres.Size() && !la; ++k)
					la = NkVoxelAOSystem::SameLight(origine[i], lumieres[k]);
				if (!la)
					return false;
			}
			return true;
		}

		void NkRrLiveLight::PlaceLuminaire(usize k, float32 factor) {
			if (k < mGrille.luminaires.Size() && k < mLuminaires.Size())
				mGrille.luminaires[k].intensity = mLuminaires[k].intensity * factor;
		}

		// (22/12/2026) les luminaires allumes, en vraie lumiere (NkLightLaw.h, NkLumiereDeLuminaire) : le meme
		// appel dans NKCraft (NkRealisteSuivreLumiere) et dans Noge (NkRenduNogeSuivreLumiere), juste apres ParImage
		uint32 NkRrLiveLight::AddDirectLuminaires(NkVector<NkLightDesc> &lumieres) const {
			static int32 sCut = -1;
			if (sCut < 0) {
				const char *v = env::GetEnvVar("NK_LUMINAIRES_DIRECTS");
				sCut = (v && v[0] == '0') ? 1 : 0;
			}
			if (!mArmee || sCut == 1)
				return 0u;
			uint32 n = 0;
			for (usize k = 0; k < mGrille.luminaires.Size() && lumieres.Size() < 32u; ++k)
				if (mGrille.luminaires[k].intensity > 0.f) {
					lumieres.PushBack(NkLumiereDeLuminaire(mGrille.luminaires[k]));
					++n;
				}
			return n;
		}

		NkRrLiveLight::~NkRrLiveLight() {
			Wait(); // rien de plus : a la fin du programme, le rendu n'est plus la (les textures partent avec lui)
			delete mGroup;
		}

		uint32 NkRrLiveLight::BakeThreads(uint32 coeurs) {
			const char *n = env::GetEnvVar("NK_CUISSON_FILS"); // l'instrument de l'a-coup : le nombre de fils, impose
			if (n && n[0] >= '1' && n[0] <= '9')
				return math::NkMin((uint32)(n[0] - '0'), coeurs > 0u ? coeurs : 1u);
			return coeurs > 3u ? math::NkMin(coeurs / 2u, coeurs - 2u) : 1u;
		}

		usize NkRrLiveLight::MomentA(float64 ms) const {
			usize k = 0;
			for (usize i = 0; i < (usize)Moment::NK_Moment_Count; ++i)
				k = mSummary.moments[i] > 0.0 && ms >= mSummary.moments[i] ? i : k;
			return k;
		}

		void NkRrLiveLight::DireACoups(const char *name, const NkVector<float32> &durees, const NkVector<float64> &ends,
									   float32 repos) const {
			static const char *const kNames[(usize)Moment::NK_Moment_Count] = {
				"attente", "lancer", "injection", "ciel", "faces", "rebonds", "sondes", "finie", "montee", "montree"};
			constexpr usize kN = (usize)Moment::NK_Moment_Count;
			uint32 images[kN] = {0u}, lentes[kN] = {0u};
			float32 worst[kN] = {0.f};
			for (usize i = 0; i < durees.Size() && i < ends.Size(); ++i) {
				// le Moment ou l'image a passe le plus de temps : celui de son milieu
				const float64 begin = ends[i] - (float64)durees[i];
				const usize k = MomentA(0.5 * (begin + ends[i]));
				++images[k];
				worst[k] = math::NkMax(worst[k], durees[i]);
				if (durees[i] <= repos + 5.f)
					continue;
				++lentes[k];
				NkPrintfOutput("[a-coup] %s : image %u, %.2f ms, %.1f ms apres le changement ; %s -> %s\n", name,
							   (unsigned)i, (double)durees[i], begin - (ends[0] - (float64)durees[0]),
							   kNames[MomentA(begin)], kNames[MomentA(ends[i])]);
			}
			const char *low = env::GetEnvVar("NK_CUISSON_PRIORITE");
			const bool under = low && NkString(low) == "basse";
			for (usize k = 0; k < kN; ++k)
				if (images[k] > 0u) {
					float64 end = 0.0; // le debut du Moment suivant
					for (usize s = k + 1u; s < kN && end <= 0.0; ++s)
						end = mSummary.moments[s];
					NkPrintfOutput("[a-coup] %s : %s, %.0f ms, %u image(s) dont %u lente(s), pire %.2f ms ; %u fil(s), "
								   "priorite %s\n",
								   name, kNames[k], end > 0.0 ? end - mSummary.moments[k] : 0.0, (unsigned)images[k],
								   (unsigned)lentes[k], (double)worst[k],
								   mGroup ? (unsigned)mGroup->GetNumWorkers() : 0u, under ? "basse" : "normale");
				}
			NkFflush(NkStdStream::NK_StdStream_Output);
		}

		bool NkRrLiveLight::DoitLancer(bool juste, bool repos, float64 sinceS) {
			return !juste && repos && sinceS >= kEntreCuissons;
		}

		bool NkRrLiveLight::Armer(NkRenderer *r, const NkRrGrid &g, const float32 *bmn, const float32 *bmx,
								  const NkVector<NkLightDesc> &lumieres, NkRrPrecomputeApplied *precalcul,
								  const NkVector<NkLightDesc> &origine) {
			Desarmer();
			const char *choice = env::GetEnvVar("NK_LUMIERE_VIVE");
			if (!r || !r->GetVoxelAO() || !r->GetRender3D() || !g.active || (choice && choice[0] == '0'))
				return false;
			mRender = r;
			mGrille = g;
			for (int32 q = 0; q < 3; ++q) {
				mMn[q] = bmn[q];
				mMx[q] = bmx[q];
			}
			mLuminaires = g.luminaires;
			mApplied = precalcul;
			mPrecalcul = precalcul != nullptr && !precalcul->volume.texels.Empty() && precalcul->gpu.tex.IsValid();
			mPrecalculMontre = mPrecalcul && Vaut(origine, lumieres);
			Relever(mOrigine, origine);
			mCielOrigine = !mPrecalculMontre; // sinon a la premiere image : le ciel suit alors le meme soleil
			Relever(mMontree, lumieres);
			mLanceeA = -1e9;
			mSummary = Summary{};
			mAnnonce = 0u;
			mRefused = State{};
			mUpToDate = mJuste = true;
			mArmee = true;
			// LES FILS ET LES DEUX TEXTURES NAISSENT ICI, au chargement : creer une texture 3D au milieu du jeu
			// arretait l'image (2,6 ms, et 10,5 au pire le 21/12). NK_LUMIERE_VIVE=tard : a la premiere cuisson, comme
			// avant (la contre-epreuve).
			mTard = choice && NkString(choice) == "tard";
			if (!mGroup)
				mGroup = new threading::NkThreadPool(BakeThreads(threading::NkThreadPool::GetGlobal().GetNumWorkers()));
			// l'instrument de l'a-coup : NK_CUISSON_PRIORITE=basse, les fils du groupe sous celui de l'image (normale
			// sans elle)
			const char *low = env::GetEnvVar("NK_CUISSON_PRIORITE");
			mGroup->SetWorkerPriority(low && NkString(low) == "basse" ? -2 : 0);
			if (!mTard && NkRrSondesDemander(r, mGrille, mMn, mMx, lumieres, mRequest)) {
				NkSdVolume v;
				NkSdDimensions(mRequest.place, v);
				// (22/12/2026) et les sondes de reflet, toujours au complet (NkSrSettings::completer) : sans elles dans
				// la taille, la premiere cuisson recreait la texture sur le fil de l'image (5,9 ms)
				if (mRequest.settings.reflets > 0)
					v.D += 2 * math::NkMin(math::NkMax(mRequest.settings.reflets, mRequest.settings.refletsReserve),
										   kSrMax);
				(void)(NkRrOpenProbes(r, v, mGpu[0]) && NkRrOpenProbes(r, v, mGpu[1]));
			}
			r->GetVoxelAO()->SetPending(&NkRrLiveLight::WaitFromGrid, this);
			return true;
		}

		void NkRrLiveLight::Desarmer() {
			Wait();
			if (mArmee && mRender && mRender->GetVoxelAO())
				mRender->GetVoxelAO()->SetPending(nullptr, nullptr);
			// les textures : celle qui est montree n'est detruite qu'une fois deliee
			NkIDevice *dev = mRender ? mRender->GetDevice() : nullptr;
			if (dev && (mGpu[0].tex.IsValid() || mGpu[1].tex.IsValid())) {
				if (mArmee && !mPrecalculMontre && mSummary.posees > 0u)
					NkRrRemovePrecompute(mRender, nullptr);
				for (int32 k = 0; k < 2; ++k) {
					if (mGpu[k].tex.IsValid())
						dev->DestroyTexture(mGpu[k].tex);
					if (mGpu[k].samp.IsValid())
						dev->DestroySampler(mGpu[k].samp);
					mGpu[k] = NkRrGpuProbes{};
				}
			}
			mEtape = Stage::NK_Stage_Idle;
			mArmee = false;
			mApplied = nullptr;
			mRender = nullptr;
		}

		void NkRrLiveLight::Compter(Cost c, float64 &t) {
			const float64 n = Seconds();
			float32 &p = mSummary.worstStep[(usize)c];
			p = math::NkMax(p, (float32)((n - t) * 1e3));
			t = n;
		}

		void NkRrLiveLight::Wait() {
			if (mFil.Joinable())
				mFil.Join();
		}

		void NkRrLiveLight::WaitFromGrid(void *moi) {
			static_cast<NkRrLiveLight *>(moi)->Wait();
		}

		void NkRrLiveLight::Relever(State &e, const NkVector<NkLightDesc> &lumieres) const {
			const NkRender3D *r3 = mRender->GetRender3D();
			e.lumieres = lumieres;
			e.luminaires = mGrille.luminaires;
			e.ciel = r3->GetSkyParams();
			e.teinte = r3->GetIBLColor();
			e.force = r3->GetIBLUseEnv() ? r3->GetIBLStrength() : 0.f;
			e.known = true;
		}

		bool NkRrLiveLight::SameOnes(const State &e, const NkVector<NkLightDesc> &lumieres) const {
			return SameBackground(e) && NkVoxelAOSystem::SameLights(e.lumieres, lumieres);
		}

		bool NkRrLiveLight::SameBackground(const State &e) const {
			const NkRender3D *r3 = mRender->GetRender3D();
			return e.known && NkVoxelAOSystem::SameLights(e.luminaires, mGrille.luminaires) &&
				   SameSky(e.ciel, r3->GetSkyParams()) && Proches3(e.teinte, r3->GetIBLColor()) &&
				   Proches(e.force, r3->GetIBLUseEnv() ? r3->GetIBLStrength() : 0.f);
		}

		bool NkRrLiveLight::Juste(bool origine, const NkVector<NkLightDesc> &lumieres) const {
			if (origine != mPrecalculMontre ||
				mEtape == Stage::NK_Stage_Rise) // pendant la montee, la grille est a moitie changee
				return false;
			if (!origine)
				return SameOnes(mMontree, lumieres);
			// la lumiere precalculee est montree : reste la grille des cones, que le ciel de l'image ne nourrit pas
			return NkVoxelAOSystem::SameLights(mMontree.lumieres, lumieres) &&
				   NkVoxelAOSystem::SameLights(mMontree.luminaires, mGrille.luminaires);
		}

		void NkRrLiveLight::ParImage(const NkVector<NkLightDesc> &lumieres) {
			if (!mArmee)
				return;
			const float64 t0 = Seconds();
			if (!mCielOrigine) {
				const NkRender3D *r3 = mRender->GetRender3D();
				mOrigine.ciel = r3->GetSkyParams();
				mOrigine.teinte = r3->GetIBLColor();
				mOrigine.force = r3->GetIBLUseEnv() ? r3->GetIBLStrength() : 0.f;
				mCielOrigine = true;
			}
			const bool origine = mPrecalcul && SameBackground(mOrigine) && Vaut(mOrigine.lumieres, lumieres);
			if (!Juste(origine, lumieres) && mJuste)
				Marquer(Moment::NK_Moment_Vu, mVuA = t0); // le changement vient d'etre vu
			float64 t = t0;
			Compter(Cost::NK_Cost_Compare, t);
			if (mEtape == Stage::NK_Stage_Bake && mFinished.Load() != 0) {
				Wait();
				mEtape = Stage::NK_Stage_Idle;
				if (!mGrilleOk || !mSondesOk)
					mRefused = mEnCours; // ne pas la redemander
				else if (!Juste(origine, lumieres) && (mSeuleGrille || !origine)) {
					mEtape = Stage::NK_Stage_Rise;
					mGridSlice = mProbeSlice = 0u;
					mSummary.imagesMontee = 0u;
					Marquer(Moment::NK_Moment_Montee, Seconds());
				}
				// sinon la lumiere est revenue pendant le calcul : ce resultat ne se monte pas (une lampe qui clignote
				// finissait allumee)
				Compter(Cost::NK_Cost_Join, t);
			}
			if (mEtape == Stage::NK_Stage_Rise && Monter()) {
				mEtape = Stage::NK_Stage_Idle;
				mMontree = mEnCours;
				++mSummary.posees;
			}
			if (origine && !mPrecalculMontre && mEtape != Stage::NK_Stage_Rise) {
				// la lumiere d'origine est revenue : sa texture est toujours la, il suffit de la lier ; la grille des
				// cones suit en fond
				NkRrBindProbes(mRender, mApplied->volume.grille, mApplied->volume, mApplied->mode, mApplied->gpu);
				mPrecalculMontre = true;
				++mSummary.readbacks;
			}
			mJuste = Juste(origine, lumieres);
			if (DoitLancer(mJuste, mEtape == Stage::NK_Stage_Idle && !SameOnes(mRefused, lumieres), t0 - mLanceeA)) {
				t = Seconds();
				Lancer(lumieres, origine);
				Compter(Cost::NK_Cost_Launch, t);
			}
			mSummary.worstMs = math::NkMax(mSummary.worstMs, (float32)((Seconds() - t0) * 1e3));
			if (mJuste && !mUpToDate &&
				mSummary.posees + mSummary.readbacks != mAnnonce) { // une fois par lumiere montree
				mAnnonce = mSummary.posees + mSummary.readbacks;
				mSummary.delaiS = (float32)(Seconds() - mVuA);
				Marquer(Moment::NK_Moment_Montree, Seconds());
				NkPrintfOutput("[lumiere-vive] LA LUMIERE EST JUSTE : %.2f s apres le changement (cuisson %.2f s, "
							   "montee %u image(s)) ; "
							   "pire cout sur le fil de l'image %.2f ms (comparer %.2f, joindre %.2f, grille %.2f, "
							   "ouvrir %.2f, sondes %.2f, "
							   "lier %.2f, lancer %.2f) ; %s\n",
							   (double)mSummary.delaiS, (double)mSummary.bakeSeconds, (unsigned)mSummary.imagesMontee,
							   (double)mSummary.worstMs, (double)mSummary.worstStep[0], (double)mSummary.worstStep[1],
							   (double)mSummary.worstStep[2], (double)mSummary.worstStep[3],
							   (double)mSummary.worstStep[4], (double)mSummary.worstStep[5],
							   (double)mSummary.worstStep[6],
							   mPrecalculMontre ? "la lumiere precalculee" : "les sondes de la grille");
			}
			mUpToDate = mJuste;
		}

		void NkRrLiveLight::Lancer(const NkVector<NkLightDesc> &lumieres, bool seuleGrille) {
			mSeuleGrille = seuleGrille;
			mLanceeA = Seconds();
			for (usize i = (usize)Moment::NK_Moment_Lancer; i < (usize)Moment::NK_Moment_Count; ++i)
				mSummary.moments[i] = 0.0;
			Marquer(Moment::NK_Moment_Lancer, mLanceeA);
			Relever(mEnCours, lumieres);
			if (!NkRrSondesDemander(mRender, mGrille, mMn, mMx, lumieres, mRequest)) {
				mRefused = mEnCours;
				return;
			}
			mFinished.Store(0);
			mEtape = Stage::NK_Stage_Bake;
			++mSummary.cuissons;
			mFil = threading::NkThread([this](void *) {
				// La cuisson tourne dans son fil.
				Bake();
			});
			mFil.SetPriority(-1);
		}

		void NkRrLiveLight::Bake() {
			const float64 t0 = Seconds();
			Marquer(Moment::NK_Moment_Injection, t0);
			NkVoxelAOSystem *v = mRender->GetVoxelAO();
			mRequest.settings.group = mGroup;
			v->SetGroup(mGroup);
			mGrilleOk = v->InjecterCalcul(mRequest.grille);
			v->SetGroup(nullptr);
			mSummaryVx = NkVxSummary{};
			Marquer(Moment::NK_Moment_Ciel, Seconds());
			mSondesOk = mSeuleGrille || NkRrProbesBake(*v, mRequest, mVolume, mSummaryVx);
			const float64 t1 = Seconds();
			mSummary.bakeSeconds = (float32)(t1 - t0);
			// les durees du calcul, a rebours depuis sa fin
			// const float64 sondes = t1 - (float64)mSummaryVx.msSondes * 1e-3, rebonds = sondes -
			// (float64)mSummaryVx.msRebonds * 1e-3; (22/12/2026) l'etape « sondes » porte aussi les sondes de reflet,
			// cuites a sa suite
			const float64 sondes = t1 - (mSummaryVx.msSondes + mSummaryVx.msReflets) * 1e-3,
						  rebonds = sondes - (float64)mSummaryVx.msRebonds * 1e-3;
			if (!mSeuleGrille) {
				Marquer(Moment::NK_Moment_Faces, rebonds - (float64)mSummaryVx.msFaces * 1e-3);
				Marquer(Moment::NK_Moment_Rebonds, rebonds);
				Marquer(Moment::NK_Moment_Sondes, sondes);
			}
			Marquer(Moment::NK_Moment_Finie, t1);
			mFinished.Store(1);
		}

		bool NkRrLiveLight::Monter() {
			NkVoxelAOSystem *v = mRender->GetVoxelAO();
			NkIDevice *dev = mRender->GetDevice();
			++mSummary.imagesMontee;
			float64 t = Seconds();
			// 1. la grille des cones, dans sa texture
			if (mGridSlice < v->GetConfig().resZ) {
				const uint32 n = TranchesParImage(v->SliceBytes());
				if (!v->TeleverserTranches(mGridSlice, n))
					mGridSlice = v->GetConfig().resZ;
				mGridSlice += n;
				Compter(Cost::NK_Cost_Grid, t);
				return mSeuleGrille && mGridSlice >= v->GetConfig().resZ;
			}
			// 2. les sondes, dans la texture qui n'est pas montree
			NkRrGpuProbes &g = mGpu[1 - mMontre];
			if (mProbeSlice == 0u && !NkRrOpenProbes(mRender, mVolume, g))
				return true;
			Compter(Cost::NK_Cost_Open, t);
			if (mProbeSlice < (uint32)mVolume.D) {
				const usize perSlice = (usize)mVolume.W * (usize)mVolume.H * 4u; // des demi-flottants
				uint32 n = TranchesParImage(perSlice * 2u);
				n = math::NkMin(n, (uint32)mVolume.D - mProbeSlice);
				(void)dev->WriteTextureRegionAsync(g.tex, mVolume.texels.Data() + (usize)mProbeSlice * perSlice, 0, 0,
												   mProbeSlice, (uint32)mVolume.W, (uint32)mVolume.H, n, 0, 0, 0);
				mProbeSlice += n;
				Compter(Cost::NK_Cost_Probes, t);
				if (mProbeSlice < (uint32)mVolume.D)
					return false;
			}
			// 3. tout est monte : les sondes changent d'un coup
			NkRrBindProbes(mRender, mVolume.grille, mVolume, NkRrModeDesSondes(), g);
			Compter(Cost::NK_Cost_Link, t);
			mMontre = 1 - mMontre;
			mPrecalculMontre = false;
			return true;
		}
	} // namespace renderer
} // namespace nkentseu
