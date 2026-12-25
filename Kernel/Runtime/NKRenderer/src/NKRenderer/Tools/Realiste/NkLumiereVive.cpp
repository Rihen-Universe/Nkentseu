// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    NkLumiereVive.cpp — (21/12/2026, rendu-tr-socle-23) voir NkLumiereVive.h
// -----------------------------------------------------------------------------
#include "NKRenderer/Tools/Realiste/NkLumiereVive.h"
#include "NKRenderer/Core/NkLoiLumiere.h"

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
			// ce qu'une image monte au plus, dans chacune des deux textures : une copie de moins d'une demi-milliseconde
			constexpr usize kOctetsParImage = 1024u * 1024u;
			// une lampe qui clignote ne relance pas une cuisson sans fin ; la derniere demande est toujours servie (la
			// comparaison se refait a chaque image)
			constexpr float64 kEntreCuissons = 0.5;

			bool Proches(float32 a, float32 b) {
				return math::NkAbs(a - b) <= 1e-4f;
			}
			bool Proches3(const math::NkVec3f &a, const math::NkVec3f &b) {
				return Proches(a.x, b.x) && Proches(a.y, b.y) && Proches(a.z, b.z);
			}
			bool MemeCiel(const NkSkyParams &a, const NkSkyParams &b) {
				return a.model == b.model && a.clouds == b.clouds && Proches3(a.skyTop, b.skyTop) && Proches3(a.horizon, b.horizon) &&
					   Proches3(a.ground, b.ground) && Proches3(a.sunDirection, b.sunDirection) && Proches(a.turbidity, b.turbidity) &&
					   math::NkAbs(a.sunIntensity - b.sunIntensity) <= 1e-3f * math::NkMax(1.f, math::NkAbs(a.sunIntensity));
			}
			float64 Secondes() {
				return NkChrono::Now().ToMilliseconds() * 1e-3;
			}
			uint32 TranchesParImage(usize octetsTranche) {
				const usize n = octetsTranche > 0u ? kOctetsParImage / octetsTranche : 1u;
				return n > 0u ? (uint32)n : 1u;
			}
		} // namespace

		// ── UNE CUISSON EN DEUX TEMPS ── (deplace de NkRrSondesDeGrille : les memes nombres)
		bool NkRrSondesDemander(NkRenderer *r, const NkRrGrille &g, const float32 *bmn, const float32 *bmx,
								const NkVector<NkLightDesc> &lumieres, NkRrSondesDemande &d) {
			const char *choix = env::GetEnvVar("NK_SONDES_GRILLE");
			if (!r || !r->GetVoxelAO() || !g.active || (choix && choix[0] == '0'))
				return false;
			const float32 vs = (g.mx[0] - g.mn[0]) / (float32)(g.res[0] > 0u ? g.res[0] : 1u);
			// une sonde pour deux cases au plus serre : en deca, deux sondes voisines liraient les memes faces
			if (!NkRrPlacerGrilleSondes(bmn, bmx, math::NkMax(0.40f, 2.f * vs), kNkLaBudgetSondes, d.place))
				return false;
			d.grille = lumieres;
			NkLumieresAjouterLuminaires(g.luminaires, d.grille);
			d.sondes = d.grille;
			for (usize k = 0; k < d.sondes.Size(); ++k)
				d.sondes[k].intensity *= g.intensite;
			d.reglages = NkVxReglages{};
			d.reglages.radianceUnique = choix && NkString(choix) == "unique";
			// (22/12/2026, rendu-tr-socle-27) NK_SONDES_REFLET_VIVES=0 : pas de sondes de reflet (le chemin d'avant, la contre-epreuve)
			const char *reflets = env::GetEnvVar("NK_SONDES_REFLET_VIVES");
			// if (reflets && reflets[0] == '0')
			//	d.reglages.reflets = 0;
			// « n » ou « n:m » : n sondes placees (0 : aucune), m reservees (les vides au-dela ; la preuve qu'elles ne se voient pas)
			if (reflets && reflets[0] >= '0' && reflets[0] <= '9') {
				int32 n = 0, m = 0, k = 0;
				for (; reflets[k] >= '0' && reflets[k] <= '9'; ++k)
					n = n * 10 + (reflets[k] - '0');
				if (reflets[k] == ':')
					for (++k; reflets[k] >= '0' && reflets[k] <= '9'; ++k)
						m = m * 10 + (reflets[k] - '0');
				d.reglages.reflets = n;
				d.reglages.refletsReserve = m;
			}
			const char *flou = env::GetEnvVar("NK_SONDES_REFLET_FLOU"); // « plein » : le flou entier (la preuve du flou par seaux)
			d.reglages.refletsFlouSeaux = !(flou && NkString(flou) == "plein");
			// (22/12/2026, rendu-tr-socle-28) NK_SONDES_COUVERTURE=quarts : la couverture des faces au quart de case d'avant (la
			// contre-epreuve, au bit) ; sans : au huitieme (NkVoxelSondes.h, Face::couverture)
			const char *couverture = env::GetEnvVar("NK_SONDES_COUVERTURE");
			d.reglages.couvertureQuarts = couverture && NkString(couverture) == "quarts";
			// LE CIEL : celui de l'image, par direction, dans les unites ou le nuanceur l'emploie (cube x force x teinte de l'IBL).
			// `g.ciel` est la constante des cones, environ le tiers du vrai ciel : elle ne sert que faute de mieux.
			d.ciel = NkVxCiel{};
			d.ciel.constante = {g.ciel[0] * g.intensite, g.ciel[1] * g.intensite, g.ciel[2] * g.intensite};
			const NkRender3D *r3 = r->GetRender3D();
			d.cielImage = r3 && r3->GetIBLUseEnv() && r3->GetIBLStrength() > 0.f && r3->GetSkyParams().model == NkSkyModel::NK_SkyModel_Hosek;
			if (d.cielImage) {
				d.image = r3->GetSkyParams();
				const math::NkVec3f t = r3->GetIBLColor();
				const float32 k = r3->GetIBLStrength() * g.intensite;
				d.teinte = {t.x * k, t.y * k, t.z * k};
			}
			return true;
		}

		bool NkRrSondesCuire(const NkVoxelAOSystem &v, NkRrSondesDemande &d, NkSdVolume &volume, NkVxBilan &b) {
			if (d.cielImage) {
				NkVxCiel &c = d.ciel;
				c.l = 128;
				c.h = 64;
				NkHosekCielTable(d.image, 1.f, c.l, c.h, c.table);
				for (int32 j = 0; j < c.h; ++j)
					for (int32 i = 0; i < c.l; ++i) {
						const float32 th = 3.14159265f * ((float32)j + 0.5f) / (float32)c.h, ph = 6.28318531f * ((float32)i + 0.5f) / (float32)c.l;
						float32 *t = c.table.Data() + ((usize)j * (usize)c.l + (usize)i) * 3u;
						const math::NkVec3f x = NkSkyNuages({t[0], t[1], t[2]}, math::NkSin(th) * math::NkCos(ph), math::NkCos(th),
															math::NkSin(th) * math::NkSin(ph), d.image);
						t[0] = x.x * d.teinte.x;
						t[1] = x.y * d.teinte.y;
						t[2] = x.z * d.teinte.z;
					}
			}
			return NkVxSondesCuire(v, d.sondes, d.ciel, d.place, d.reglages, volume, &b);
		}

		// ── LE SUIVI ──
		bool NkRrLumiereVive::Vaut(const NkVector<NkLightDesc> &origine, const NkVector<NkLightDesc> &lumieres) {
			for (usize i = 0; i < origine.Size(); ++i) {
				bool la = false;
				for (usize k = 0; k < lumieres.Size() && !la; ++k)
					la = NkVoxelAOSystem::MemeLumiere(origine[i], lumieres[k]);
				if (!la)
					return false;
			}
			return true;
		}
		void NkRrLumiereVive::PoserLuminaire(usize k, float32 facteur) {
			if (k < mGrille.luminaires.Size() && k < mLuminaires.Size())
				mGrille.luminaires[k].intensity = mLuminaires[k].intensity * facteur;
		}
		// (22/12/2026, rendu-tr-socle-30) les luminaires allumes, en vraie lumiere (NkLoiLumiere.h, NkLumiereDeLuminaire) : le meme
		// appel dans NKCraft (NkRealisteSuivreLumiere) et dans Noge (NkRenduNogeSuivreLumiere), juste apres ParImage
		uint32 NkRrLumiereVive::AjouterLuminairesDirects(NkVector<NkLightDesc> &lumieres) const {
			static int32 sCoupe = -1;
			if (sCoupe < 0) {
				const char *v = env::GetEnvVar("NK_LUMINAIRES_DIRECTS");
				sCoupe = (v && v[0] == '0') ? 1 : 0;
			}
			if (!mArmee || sCoupe == 1)
				return 0u;
			uint32 n = 0;
			for (usize k = 0; k < mGrille.luminaires.Size() && lumieres.Size() < 32u; ++k)
				if (mGrille.luminaires[k].intensity > 0.f) {
					lumieres.PushBack(NkLumiereDeLuminaire(mGrille.luminaires[k]));
					++n;
				}
			return n;
		}

		NkRrLumiereVive::~NkRrLumiereVive() {
			Attendre(); // rien de plus : a la fin du programme, le rendu n'est plus la (les textures partent avec lui)
			delete mGroupe;
		}

		uint32 NkRrLumiereVive::FilsDeCuisson(uint32 coeurs) {
			const char *n = env::GetEnvVar("NK_CUISSON_FILS"); // l'instrument de l'a-coup : le nombre de fils, impose
			if (n && n[0] >= '1' && n[0] <= '9')
				return math::NkMin((uint32)(n[0] - '0'), coeurs > 0u ? coeurs : 1u);
			return coeurs > 3u ? math::NkMin(coeurs / 2u, coeurs - 2u) : 1u;
		}
		usize NkRrLumiereVive::MomentA(float64 ms) const {
			usize k = 0;
			for (usize i = 0; i < (usize)Moment::NK_Moment_Nombre; ++i)
				k = mBilan.moments[i] > 0.0 && ms >= mBilan.moments[i] ? i : k;
			return k;
		}
		void NkRrLumiereVive::DireACoups(const char *nom, const NkVector<float32> &durees, const NkVector<float64> &fins, float32 repos) const {
			static const char *const kNoms[(usize)Moment::NK_Moment_Nombre] = {"attente", "lancer", "injection", "ciel",	 "faces",
																	 "rebonds", "sondes", "finie",	   "montee", "montree"};
			constexpr usize kN = (usize)Moment::NK_Moment_Nombre;
			uint32 images[kN] = {0u}, lentes[kN] = {0u};
			float32 pire[kN] = {0.f};
			for (usize i = 0; i < durees.Size() && i < fins.Size(); ++i) {
				// le Moment ou l'image a passe le plus de temps : celui de son milieu
				const float64 debut = fins[i] - (float64)durees[i];
				const usize k = MomentA(0.5 * (debut + fins[i]));
				++images[k];
				pire[k] = math::NkMax(pire[k], durees[i]);
				if (durees[i] <= repos + 5.f)
					continue;
				++lentes[k];
				NkPrintfOutput("[a-coup] %s : image %u, %.2f ms, %.1f ms apres le changement ; %s -> %s\n", nom, (unsigned)i, (double)durees[i],
							   debut - (fins[0] - (float64)durees[0]), kNoms[MomentA(debut)], kNoms[MomentA(fins[i])]);
			}
			const char *basse = env::GetEnvVar("NK_CUISSON_PRIORITE");
			const bool sous = basse && NkString(basse) == "basse";
			for (usize k = 0; k < kN; ++k)
				if (images[k] > 0u) {
					float64 fin = 0.0; // le debut du Moment suivant
					for (usize s = k + 1u; s < kN && fin <= 0.0; ++s)
						fin = mBilan.moments[s];
					NkPrintfOutput("[a-coup] %s : %s, %.0f ms, %u image(s) dont %u lente(s), pire %.2f ms ; %u fil(s), priorite %s\n", nom, kNoms[k],
								   fin > 0.0 ? fin - mBilan.moments[k] : 0.0, (unsigned)images[k], (unsigned)lentes[k], (double)pire[k],
								   mGroupe ? (unsigned)mGroupe->GetNumWorkers() : 0u, sous ? "basse" : "normale");
				}
			NkFflush(NkStdStream::NK_StdStream_Output);
		}
		bool NkRrLumiereVive::DoitLancer(bool juste, bool repos, float64 depuisS) {
			return !juste && repos && depuisS >= kEntreCuissons;
		}

		bool NkRrLumiereVive::Armer(NkRenderer *r, const NkRrGrille &g, const float32 *bmn, const float32 *bmx,
									const NkVector<NkLightDesc> &lumieres, NkRrPrecalculApplique *precalcul,
									const NkVector<NkLightDesc> &origine) {
			Desarmer();
			const char *choix = env::GetEnvVar("NK_LUMIERE_VIVE");
			if (!r || !r->GetVoxelAO() || !r->GetRender3D() || !g.active || (choix && choix[0] == '0'))
				return false;
			mRendu = r;
			mGrille = g;
			for (int32 q = 0; q < 3; ++q) {
				mMn[q] = bmn[q];
				mMx[q] = bmx[q];
			}
			mLuminaires = g.luminaires;
			mApplique = precalcul;
			mPrecalcul = precalcul != nullptr && !precalcul->volume.texels.Empty() && precalcul->gpu.tex.IsValid();
			mPrecalculMontre = mPrecalcul && Vaut(origine, lumieres);
			Relever(mOrigine, origine);
			mCielOrigine = !mPrecalculMontre; // sinon a la premiere image : le ciel suit alors le meme soleil
			Relever(mMontree, lumieres);
			mLanceeA = -1e9;
			mBilan = Bilan{};
			mAnnonce = 0u;
			mRefusee = Etat{};
			mAJour = mJuste = true;
			mArmee = true;
			// (rendu-tr-socle-24) LES FILS ET LES DEUX TEXTURES NAISSENT ICI, au chargement : creer une texture 3D au milieu du jeu arretait
			// l'image (2,6 ms, et 10,5 au pire le 21/12). NK_LUMIERE_VIVE=tard : a la premiere cuisson, comme avant (la contre-epreuve).
			mTard = choix && NkString(choix) == "tard";
			if (!mGroupe)
				mGroupe = new threading::NkThreadPool(FilsDeCuisson(threading::NkThreadPool::GetGlobal().GetNumWorkers()));
			// l'instrument de l'a-coup : NK_CUISSON_PRIORITE=basse, les fils du groupe sous celui de l'image (normale sans elle)
			const char *basse = env::GetEnvVar("NK_CUISSON_PRIORITE");
			mGroupe->SetWorkerPriority(basse && NkString(basse) == "basse" ? -2 : 0);
			if (!mTard && NkRrSondesDemander(r, mGrille, mMn, mMx, lumieres, mDemande)) {
				NkSdVolume v;
				NkSdDimensions(mDemande.place, v);
				// (22/12/2026, rendu-tr-socle-27) et les sondes de reflet, toujours au complet (NkSrReglages::completer) : sans elles dans
				// la taille, la premiere cuisson recreait la texture sur le fil de l'image (5,9 ms)
				if (mDemande.reglages.reflets > 0)
					v.D += 2 * math::NkMin(math::NkMax(mDemande.reglages.reflets, mDemande.reglages.refletsReserve), kSrMax);
				(void)(NkRrOuvrirSondes(r, v, mGpu[0]) && NkRrOuvrirSondes(r, v, mGpu[1]));
			}
			r->GetVoxelAO()->PoserAttente(&NkRrLumiereVive::AttendreDepuisLaGrille, this);
			return true;
		}

		void NkRrLumiereVive::Desarmer() {
			Attendre();
			if (mArmee && mRendu && mRendu->GetVoxelAO())
				mRendu->GetVoxelAO()->PoserAttente(nullptr, nullptr);
			// les textures : celle qui est montree n'est detruite qu'une fois deliee
			NkIDevice *dev = mRendu ? mRendu->GetDevice() : nullptr;
			if (dev && (mGpu[0].tex.IsValid() || mGpu[1].tex.IsValid())) {
				if (mArmee && !mPrecalculMontre && mBilan.posees > 0u)
					NkRrRetirerPrecalcul(mRendu, nullptr);
				for (int32 k = 0; k < 2; ++k) {
					if (mGpu[k].tex.IsValid())
						dev->DestroyTexture(mGpu[k].tex);
					if (mGpu[k].samp.IsValid())
						dev->DestroySampler(mGpu[k].samp);
					mGpu[k] = NkRrSondesGPU{};
				}
			}
			mEtape = Etape::NK_Etape_Repos;
			mArmee = false;
			mApplique = nullptr;
			mRendu = nullptr;
		}

		void NkRrLumiereVive::Compter(Cout c, float64 &t) {
			const float64 n = Secondes();
			float32 &p = mBilan.pireEtape[(usize)c];
			p = math::NkMax(p, (float32)((n - t) * 1e3));
			t = n;
		}
		void NkRrLumiereVive::Attendre() {
			if (mFil.Joinable())
				mFil.Join();
		}
		void NkRrLumiereVive::AttendreDepuisLaGrille(void *moi) {
			static_cast<NkRrLumiereVive *>(moi)->Attendre();
		}

		void NkRrLumiereVive::Relever(Etat &e, const NkVector<NkLightDesc> &lumieres) const {
			const NkRender3D *r3 = mRendu->GetRender3D();
			e.lumieres = lumieres;
			e.luminaires = mGrille.luminaires;
			e.ciel = r3->GetSkyParams();
			e.teinte = r3->GetIBLColor();
			e.force = r3->GetIBLUseEnv() ? r3->GetIBLStrength() : 0.f;
			e.connu = true;
		}
		bool NkRrLumiereVive::Memes(const Etat &e, const NkVector<NkLightDesc> &lumieres) const {
			return MemeFond(e) && NkVoxelAOSystem::MemesLumieres(e.lumieres, lumieres);
		}
		bool NkRrLumiereVive::MemeFond(const Etat &e) const {
			const NkRender3D *r3 = mRendu->GetRender3D();
			return e.connu && NkVoxelAOSystem::MemesLumieres(e.luminaires, mGrille.luminaires) && MemeCiel(e.ciel, r3->GetSkyParams()) &&
				   Proches3(e.teinte, r3->GetIBLColor()) && Proches(e.force, r3->GetIBLUseEnv() ? r3->GetIBLStrength() : 0.f);
		}

		bool NkRrLumiereVive::Juste(bool origine, const NkVector<NkLightDesc> &lumieres) const {
			if (origine != mPrecalculMontre || mEtape == Etape::NK_Etape_Montee) // pendant la montee, la grille est a moitie changee
				return false;
			if (!origine)
				return Memes(mMontree, lumieres);
			// la lumiere precalculee est montree : reste la grille des cones, que le ciel de l'image ne nourrit pas
			return NkVoxelAOSystem::MemesLumieres(mMontree.lumieres, lumieres) &&
				   NkVoxelAOSystem::MemesLumieres(mMontree.luminaires, mGrille.luminaires);
		}

		void NkRrLumiereVive::ParImage(const NkVector<NkLightDesc> &lumieres) {
			if (!mArmee)
				return;
			const float64 t0 = Secondes();
			if (!mCielOrigine) {
				const NkRender3D *r3 = mRendu->GetRender3D();
				mOrigine.ciel = r3->GetSkyParams();
				mOrigine.teinte = r3->GetIBLColor();
				mOrigine.force = r3->GetIBLUseEnv() ? r3->GetIBLStrength() : 0.f;
				mCielOrigine = true;
			}
			const bool origine = mPrecalcul && MemeFond(mOrigine) && Vaut(mOrigine.lumieres, lumieres);
			if (!Juste(origine, lumieres) && mJuste)
				Marquer(Moment::NK_Moment_Vu, mVuA = t0); // le changement vient d'etre vu
			float64 t = t0;
			Compter(Cout::NK_Cout_Comparer, t);
			if (mEtape == Etape::NK_Etape_Cuisson && mFini.Load() != 0) {
				Attendre();
				mEtape = Etape::NK_Etape_Repos;
				if (!mGrilleOk || !mSondesOk)
					mRefusee = mEnCours; // ne pas la redemander
				else if (!Juste(origine, lumieres) && (mSeuleGrille || !origine)) {
					mEtape = Etape::NK_Etape_Montee;
					mTrancheGrille = mTrancheSondes = 0u;
					mBilan.imagesMontee = 0u;
					Marquer(Moment::NK_Moment_Montee, Secondes());
				}
				// sinon la lumiere est revenue pendant le calcul : ce resultat ne se monte pas (une lampe qui clignote finissait allumee)
				Compter(Cout::NK_Cout_Joindre, t);
			}
			if (mEtape == Etape::NK_Etape_Montee && Monter()) {
				mEtape = Etape::NK_Etape_Repos;
				mMontree = mEnCours;
				++mBilan.posees;
			}
			if (origine && !mPrecalculMontre && mEtape != Etape::NK_Etape_Montee) {
				// la lumiere d'origine est revenue : sa texture est toujours la, il suffit de la lier ; la grille des cones suit en fond
				NkRrLierSondes(mRendu, mApplique->volume.grille, mApplique->volume, mApplique->mode, mApplique->gpu);
				mPrecalculMontre = true;
				++mBilan.retours;
			}
			mJuste = Juste(origine, lumieres);
			if (DoitLancer(mJuste, mEtape == Etape::NK_Etape_Repos && !Memes(mRefusee, lumieres), t0 - mLanceeA)) {
				t = Secondes();
				Lancer(lumieres, origine);
				Compter(Cout::NK_Cout_Lancer, t);
			}
			mBilan.pireMs = math::NkMax(mBilan.pireMs, (float32)((Secondes() - t0) * 1e3));
			if (mJuste && !mAJour && mBilan.posees + mBilan.retours != mAnnonce) { // une fois par lumiere montree
				mAnnonce = mBilan.posees + mBilan.retours;
				mBilan.delaiS = (float32)(Secondes() - mVuA);
				Marquer(Moment::NK_Moment_Montree, Secondes());
				NkPrintfOutput("[lumiere-vive] LA LUMIERE EST JUSTE : %.2f s apres le changement (cuisson %.2f s, montee %u image(s)) ; "
							   "pire cout sur le fil de l'image %.2f ms (comparer %.2f, joindre %.2f, grille %.2f, ouvrir %.2f, sondes %.2f, "
							   "lier %.2f, lancer %.2f) ; %s\n",
							   (double)mBilan.delaiS, (double)mBilan.cuissonS, (unsigned)mBilan.imagesMontee, (double)mBilan.pireMs,
							   (double)mBilan.pireEtape[0], (double)mBilan.pireEtape[1], (double)mBilan.pireEtape[2], (double)mBilan.pireEtape[3],
							   (double)mBilan.pireEtape[4], (double)mBilan.pireEtape[5], (double)mBilan.pireEtape[6],
							   mPrecalculMontre ? "la lumiere precalculee" : "les sondes de la grille");
			}
			mAJour = mJuste;
		}

		void NkRrLumiereVive::Lancer(const NkVector<NkLightDesc> &lumieres, bool seuleGrille) {
			mSeuleGrille = seuleGrille;
			mLanceeA = Secondes();
			for (usize i = (usize)Moment::NK_Moment_Lancer; i < (usize)Moment::NK_Moment_Nombre; ++i)
				mBilan.moments[i] = 0.0;
			Marquer(Moment::NK_Moment_Lancer, mLanceeA);
			Relever(mEnCours, lumieres);
			if (!NkRrSondesDemander(mRendu, mGrille, mMn, mMx, lumieres, mDemande)) {
				mRefusee = mEnCours;
				return;
			}
			mFini.Store(0);
			mEtape = Etape::NK_Etape_Cuisson;
			++mBilan.cuissons;
			mFil = threading::NkThread([this](void *) { Cuire(); });
			mFil.SetPriority(-1);
		}

		void NkRrLumiereVive::Cuire() {
			const float64 t0 = Secondes();
			Marquer(Moment::NK_Moment_Injection, t0);
			NkVoxelAOSystem *v = mRendu->GetVoxelAO();
			mDemande.reglages.groupe = mGroupe;
			v->SetGroupe(mGroupe);
			mGrilleOk = v->InjecterCalcul(mDemande.grille);
			v->SetGroupe(nullptr);
			mBilanVx = NkVxBilan{};
			Marquer(Moment::NK_Moment_Ciel, Secondes());
			mSondesOk = mSeuleGrille || NkRrSondesCuire(*v, mDemande, mVolume, mBilanVx);
			const float64 t1 = Secondes();
			mBilan.cuissonS = (float32)(t1 - t0);
			// les durees du calcul, a rebours depuis sa fin
			// const float64 sondes = t1 - (float64)mBilanVx.msSondes * 1e-3, rebonds = sondes - (float64)mBilanVx.msRebonds * 1e-3;
			// (22/12/2026, rendu-tr-socle-27) l'etape « sondes » porte aussi les sondes de reflet, cuites a sa suite
			const float64 sondes = t1 - (mBilanVx.msSondes + mBilanVx.msReflets) * 1e-3, rebonds = sondes - (float64)mBilanVx.msRebonds * 1e-3;
			if (!mSeuleGrille) {
				Marquer(Moment::NK_Moment_Faces, rebonds - (float64)mBilanVx.msFaces * 1e-3);
				Marquer(Moment::NK_Moment_Rebonds, rebonds);
				Marquer(Moment::NK_Moment_Sondes, sondes);
			}
			Marquer(Moment::NK_Moment_Finie, t1);
			mFini.Store(1);
		}

		bool NkRrLumiereVive::Monter() {
			NkVoxelAOSystem *v = mRendu->GetVoxelAO();
			NkIDevice *dev = mRendu->GetDevice();
			++mBilan.imagesMontee;
			float64 t = Secondes();
			// 1. la grille des cones, dans sa texture
			if (mTrancheGrille < v->GetConfig().resZ) {
				const uint32 n = TranchesParImage(v->OctetsTranche());
				if (!v->TeleverserTranches(mTrancheGrille, n))
					mTrancheGrille = v->GetConfig().resZ;
				mTrancheGrille += n;
				Compter(Cout::NK_Cout_Grille, t);
				return mSeuleGrille && mTrancheGrille >= v->GetConfig().resZ;
			}
			// 2. les sondes, dans la texture qui n'est pas montree
			NkRrSondesGPU &g = mGpu[1 - mMontre];
			if (mTrancheSondes == 0u && !NkRrOuvrirSondes(mRendu, mVolume, g))
				return true;
			Compter(Cout::NK_Cout_Ouvrir, t);
			if (mTrancheSondes < (uint32)mVolume.D) {
				const usize parTranche = (usize)mVolume.W * (usize)mVolume.H * 4u; // des demi-flottants
				uint32 n = TranchesParImage(parTranche * 2u);
				n = math::NkMin(n, (uint32)mVolume.D - mTrancheSondes);
				(void)dev->WriteTextureRegionAsync(g.tex, mVolume.texels.Data() + (usize)mTrancheSondes * parTranche, 0, 0, mTrancheSondes,
												   (uint32)mVolume.W, (uint32)mVolume.H, n, 0, 0, 0);
				mTrancheSondes += n;
				Compter(Cout::NK_Cout_Sondes, t);
				if (mTrancheSondes < (uint32)mVolume.D)
					return false;
			}
			// 3. tout est monte : les sondes changent d'un coup
			NkRrLierSondes(mRendu, mVolume.grille, mVolume, NkRrModeDesSondes(), g);
			Compter(Cout::NK_Cout_Lier, t);
			mMontre = 1 - mMontre;
			mPrecalculMontre = false;
			return true;
		}
	} // namespace renderer
} // namespace nkentseu
