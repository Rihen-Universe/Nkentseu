// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkRigDocument.cpp — le document du rig et son annulation (voir NkRigDocument.h).
// =============================================================================
#include "NKAnima/Rig/NkRigDocument.h"
#include "NKAnima/Rig/NkRigMath.h"
#include "NKPlatform/NkEnv.h" // (08/12/2026, etude-rig-tripo-9) contre-epreuve U3 : env::GetEnvVar

#include <cmath>
#include <cstring>

namespace nkentseu {
	namespace anim {

		using math::NkMat4f;
		using math::NkVec3f;
		using namespace rigm;

		namespace {
			constexpr uint32 kHistoireMax = 128;
		}

		// =====================================================================
		// LE MAILLAGE
		// =====================================================================
		void NkRigDocument::SetMesh(const NkVec3f *pos, uint32 n, const uint32 *idx, uint32 nIdx) {
			mesh = NkSkinMesh();
			mesh.positions.Resize(n);
			for (uint32 i = 0; i < n; ++i) {
				mesh.positions[i] = pos[i];
			}
			mesh.indices.Resize(nIdx);
			for (uint32 i = 0; i < nIdx; ++i) {
				mesh.indices[i] = idx[i] < n ? idx[i] : 0u;
			}
			mesh.BuildTopology();
			mesh.BuildMirror();
			mesh.ComputeNormals();
			shapes.SetBasis(mesh.positions.Data(), n);
			weights.Resize(n);
			ClearHistory();
			Touch(NK_RigPart_Tout);
		}

		// =====================================================================
		// L'ANNULATION
		// =====================================================================
		NkRigDocument::Photo NkRigDocument::Prendre(const char *label, uint32 parts) const {
			Photo p;
			p.label = NkString(label != nullptr ? label : "");
			p.parts = parts;
			if (parts & NK_RigPart_Armature) {
				p.armature = armature;
			}
			if (parts & NK_RigPart_Poids) {
				p.weights = weights;
			}
			if (parts & NK_RigPart_Formes) {
				p.shapes = shapes;
			}
			if (parts & NK_RigPart_Reperes) {
				p.landmarks = landmarks;
				p.rigTemplate = rigTemplate;
			}
			if (parts & NK_RigPart_Controles) {
				p.controls = controls;
			}
			return p;
		}

		void NkRigDocument::Rendre(const Photo &p) {
			if (p.parts & NK_RigPart_Armature) {
				// L'uid suivant ne RECULE jamais : un os cree apres l'annulation ne doit pas
				// reprendre l'identite d'un os annule (ses pistes d'animation la portent).
				const uint32 suivant = armature.nextUid;
				armature = p.armature;
				armature.nextUid = suivant > armature.nextUid ? suivant : armature.nextUid;
			}
			if (p.parts & NK_RigPart_Poids) {
				weights = p.weights;
			}
			if (p.parts & NK_RigPart_Formes) {
				shapes = p.shapes;
			}
			if (p.parts & NK_RigPart_Reperes) {
				landmarks = p.landmarks;
				rigTemplate = p.rigTemplate;
			}
			if (p.parts & NK_RigPart_Controles) {
				controls = p.controls;
			}
		}

		void NkRigDocument::Begin(const char *label, uint32 parts, uint32 fusion) {
			if (fusion != 0 && fusion == mFusion && !mUndo.Empty() && (mUndo[(uint32)mUndo.Size() - 1u].parts & parts) == parts) {
				return; // le geste continue : la photo d'avant son debut suffit
			}
			mUndo.PushBack(Prendre(label, parts));
			mRedo.Clear();
			mFusion = fusion;
			if (mUndo.Size() > kHistoireMax) {
				mUndo.RemoveAt(0);
			}
		}

		void NkRigDocument::Cancel() {
			if (!mUndo.Empty()) {
				mUndo.PopBack();
			}
			mFusion = 0;
		}

		void NkRigDocument::Touch(uint32 parts) {
			++revision;
			changes |= parts;
		}

		bool NkRigDocument::Undo() {
			if (mUndo.Empty() || mTrait) {
				return false;
			}
			const Photo p = mUndo[(uint32)mUndo.Size() - 1u];
			mRedo.PushBack(Prendre(p.label.CStr(), p.parts));
			Rendre(p);
			mUndo.PopBack();
			mFusion = 0;
			Touch(p.parts);
			return true;
		}

		bool NkRigDocument::Redo() {
			if (mRedo.Empty() || mTrait) {
				return false;
			}
			const Photo p = mRedo[(uint32)mRedo.Size() - 1u];
			mUndo.PushBack(Prendre(p.label.CStr(), p.parts));
			Rendre(p);
			mRedo.PopBack();
			mFusion = 0;
			Touch(p.parts);
			return true;
		}

		const char *NkRigDocument::UndoLabel() const {
			return mUndo.Empty() ? "" : mUndo[(uint32)mUndo.Size() - 1u].label.CStr();
		}

		const char *NkRigDocument::RedoLabel() const {
			return mRedo.Empty() ? "" : mRedo[(uint32)mRedo.Size() - 1u].label.CStr();
		}

		// =====================================================================
		// LE MODE EDITION
		// =====================================================================
		int32 NkRigDocument::MirrorBone(uint32 i) const {
			if (i >= armature.Count()) {
				return -1;
			}
			const NkString n = NkArmature::MirrorName(armature.bones[i].name.CStr());
			const int32 j = n.Empty() ? -1 : armature.Find(n.CStr());
			return j == (int32)i ? -1 : j;
		}

		int32 NkRigDocument::AddBone(const char *name, const NkVec3f &head, const NkVec3f &tail, int32 parent, bool connected, uint32 fusion) {
			Begin("Ajouter un os", NK_RigPart_Armature, fusion);
			const int32 i = armature.Add(name, head, tail, parent, connected);
			if (i >= 0 && symetrie && armature.Side((uint32)i) != NkBoneSide::NK_BoneSide_Centre) {
				(void)armature.Symmetrize((uint32)i);
			}
			Touch(NK_RigPart_Armature);
			return i;
		}

		int32 NkRigDocument::ExtrudeBone(uint32 i, const NkVec3f &tail, uint32 fusion) {
			if (i >= armature.Count()) {
				return -1;
			}
			Begin("Extruder un os", NK_RigPart_Armature, fusion);
			const int32 k = armature.Extrude(i, tail);
			if (k >= 0 && symetrie && armature.Side((uint32)k) != NkBoneSide::NK_BoneSide_Centre) {
				(void)armature.Symmetrize((uint32)k);
			}
			Touch(NK_RigPart_Armature);
			return k;
		}

		bool NkRigDocument::SubdivideBone(uint32 i, uint32 cuts) {
			if (i >= armature.Count()) {
				return false;
			}
			Begin("Subdiviser un os", NK_RigPart_Armature);
			const NkString miroir = symetrie && MirrorBone(i) >= 0 ? armature.bones[(uint32)MirrorBone(i)].name : NkString();
			if (!armature.Subdivide(i, cuts)) {
				Cancel();
				return false;
			}
			if (!miroir.Empty()) {
				const int32 m = armature.Find(miroir.CStr());
				if (m >= 0) {
					(void)armature.Subdivide((uint32)m, cuts);
				}
			}
			Touch(NK_RigPart_Armature);
			return true;
		}

		bool NkRigDocument::DeleteBone(uint32 i) {
			if (i >= armature.Count()) {
				return false;
			}
			Begin("Supprimer un os", NK_RigPart_Armature | NK_RigPart_Poids | NK_RigPart_Controles);
			const NkString miroir = symetrie && MirrorBone(i) >= 0 ? armature.bones[(uint32)MirrorBone(i)].name : NkString();
			auto Retirer = [&](uint32 b) {
				NkVector<int32> heritier;
				heritier.Resize(armature.Count(), -1);
				for (uint32 k = 0; k < armature.Count(); ++k) {
					heritier[k] = armature.bones[k].parent;
				}
				NkVector<int32> remap;
				armature.Remove(b, &remap);
				weights.RemapBones(remap, heritier);
				// Les controles : indices remappes, un controle qui perd un os disparait.
				for (uint32 c = 0; c < (uint32)controls.Size();) {
					bool perdu = false;
					for (uint32 k = 0; k < (uint32)controls[c].chain.Size(); ++k) {
						const int32 o = controls[c].chain[k];
						const int32 n = (o >= 0 && (uint32)o < (uint32)remap.Size()) ? remap[(uint32)o] : -1;
						perdu = perdu || n < 0;
						controls[c].chain[k] = n;
					}
					if (perdu) {
						controls.RemoveAt(c);
					} else {
						++c;
					}
				}
			};
			Retirer(i);
			if (!miroir.Empty()) {
				const int32 m = armature.Find(miroir.CStr());
				if (m >= 0) {
					Retirer((uint32)m);
				}
			}
			Touch(NK_RigPart_Armature | NK_RigPart_Poids | NK_RigPart_Controles);
			return true;
		}

		void NkRigDocument::MoveHead(uint32 i, const NkVec3f &p, uint32 fusion) {
			if (i >= armature.Count()) {
				return;
			}
			Begin("Deplacer la tete d'un os", NK_RigPart_Armature, fusion);
			armature.SetHead(i, p);
			const int32 m = symetrie ? MirrorBone(i) : -1;
			if (m >= 0) {
				armature.SetHead((uint32)m, MiroirX(p));
			}
			Touch(NK_RigPart_Armature);
		}

		void NkRigDocument::MoveTail(uint32 i, const NkVec3f &p, uint32 fusion) {
			if (i >= armature.Count()) {
				return;
			}
			Begin("Deplacer la queue d'un os", NK_RigPart_Armature, fusion);
			armature.SetTail(i, p);
			const int32 m = symetrie ? MirrorBone(i) : -1;
			if (m >= 0) {
				armature.SetTail((uint32)m, MiroirX(p));
			}
			Touch(NK_RigPart_Armature);
		}

		void NkRigDocument::TranslateBone(uint32 i, const NkVec3f &d, uint32 fusion) {
			if (i >= armature.Count()) {
				return;
			}
			Begin("Deplacer un os", NK_RigPart_Armature, fusion);
			armature.Translate(i, d);
			const int32 m = symetrie ? MirrorBone(i) : -1;
			if (m >= 0) {
				armature.Translate((uint32)m, MiroirX(d));
			}
			Touch(NK_RigPart_Armature);
		}

		void NkRigDocument::SetRoll(uint32 i, float32 r, uint32 fusion) {
			if (i >= armature.Count()) {
				return;
			}
			Begin("Roulis d'un os", NK_RigPart_Armature, fusion);
			armature.SetRoll(i, r);
			const int32 m = symetrie ? MirrorBone(i) : -1;
			if (m >= 0) {
				armature.SetRoll((uint32)m, -r);
			}
			Touch(NK_RigPart_Armature);
		}

		bool NkRigDocument::SetParent(uint32 i, int32 parent, bool connected) {
			if (i >= armature.Count()) {
				return false;
			}
			Begin("Changer de parent", NK_RigPart_Armature);
			if (!armature.SetParent(i, parent, connected)) {
				Cancel();
				return false;
			}
			const int32 m = symetrie ? MirrorBone(i) : -1;
			if (m >= 0) {
				int32 pm = parent;
				if (parent >= 0) {
					const int32 mp = MirrorBone((uint32)parent);
					pm = mp >= 0 ? mp : parent;
				}
				(void)armature.SetParent((uint32)m, pm, connected);
			}
			Touch(NK_RigPart_Armature);
			return true;
		}

		NkString NkRigDocument::RenameBone(uint32 i, const char *name) {
			if (i >= armature.Count() || name == nullptr || name[0] == '\0') {
				return NkString();
			}
			Begin("Renommer un os", NK_RigPart_Armature);
			const NkString r = armature.Rename(i, name);
			Touch(NK_RigPart_Armature);
			return r;
		}

		void NkRigDocument::SetDeform(uint32 i, bool deform) {
			if (i >= armature.Count() || armature.bones[i].deform == deform) {
				return;
			}
			Begin(deform ? "Os deformant" : "Os de controle", NK_RigPart_Armature);
			armature.bones[i].deform = deform;
			Touch(NK_RigPart_Armature);
		}

		int32 NkRigDocument::SymmetrizeBone(uint32 i) {
			if (i >= armature.Count()) {
				return -1;
			}
			Begin("Symetriser un os", NK_RigPart_Armature);
			const uint32 n = armature.Count();
			const int32 m = armature.Symmetrize(i);
			// Ses descendants de cote suivent (un bras entier, pas seulement l'epaule).
			for (uint32 k = 0; k < n; ++k) {
				if (k != i && armature.IsAncestor(i, k) && armature.Side(k) != NkBoneSide::NK_BoneSide_Centre) {
					(void)armature.Symmetrize(k);
				}
			}
			if (m < 0) {
				Cancel();
				return -1;
			}
			Touch(NK_RigPart_Armature);
			return m;
		}

		uint32 NkRigDocument::SymmetrizeAll() {
			Begin("Symetriser l'armature", NK_RigPart_Armature);
			const uint32 n = armature.Count();
			uint32 faits = 0;
			// Dans l'ordre des parents : le miroir d'un enfant trouve celui de son parent.
			NkVector<uint32> ordre;
			armature.Topo(ordre);
			for (uint32 o = 0; o < (uint32)ordre.Size(); ++o) {
				const uint32 k = ordre[o];
				if (k < n && armature.Side(k) == NkBoneSide::NK_BoneSide_Gauche && armature.Symmetrize(k) >= 0) {
					++faits;
				}
			}
			if (faits == 0) {
				Cancel();
				return 0;
			}
			Touch(NK_RigPart_Armature);
			return faits;
		}

		// =====================================================================
		// LE RIG AUTOMATIQUE
		// =====================================================================
		bool NkRigDocument::DetectLandmarks(NkRigTemplate t, NkAutoRigReport *report) {
			Begin("Detecter les reperes", NK_RigPart_Reperes);
			rigTemplate = t;
			NkAutoRigOptions opt;
			opt.reperesDansLeVolume = reperesDansLeVolume; // (etude-rig-tripo-20) faux par defaut : comme avant
			const bool ok = NkRigDetectLandmarks(mesh, t, opt, landmarks, report);
			Touch(NK_RigPart_Reperes);
			return ok;
		}

		bool NkRigDocument::MoveLandmark(const char *id, const NkVec3f &p, uint32 fusion) {
			if (NkRigFindLandmark(landmarks, id) < 0) {
				return false;
			}
			Begin("Deplacer un repere", NK_RigPart_Reperes, fusion);
			(void)NkRigMoveLandmark(landmarks, id, p, symetrie);
			Touch(NK_RigPart_Reperes);
			return true;
		}

		// (08/12/2026, etude-rig-tripo-9) UN SEUL CHEMIN DES POIDS AUTOMATIQUES (CRITERES_9, U). Ce corps etait
		// celui de NkRigDocument::AutoWeights (etude-rig-tripo-6) ; BuildRig appelait NkAutoWeights directement,
		// les os de torsion entraient alors dans la methode et la passe s(t) n'avait pas lieu. Les deux passent
		// desormais par ici. Ne touche ni a l'annulation (Begin, Cancel, Touch) : c'est l'affaire de l'appelant.
		// (08/12/2026, etude-rig-tripo-21, CRITERES_21 Z2) Avec reperesDansLeVolume seulement : la clavicule (shoulder.X)
		// ne garde que le haut du buste de son cote. Au-dela du milieu (x de la tete de son parent, chest) ou sous
		// ymin = S.y - r (S, tete de upperarm.X ; r, rayon du bras a sa racine : distance moyenne a l'axe du bras des
		// sommets dont le poids du bras est >= 0,5 et dont t est dans [0,25 ; 0,5]), son poids passe a son parent.
		// Sous l'aisselle, c'est le flanc. Appelee AVANT la passe de torsion : le poids du bras est encore entier.
		// (08/12/2026, etude-rig-tripo-23, CRITERES_23 section 6) REGLE D, le parametre dos : derriere le segment de la
		// clavicule (z du sommet sous celui du point du segment a tc borne a [0 ; 1], tc projection sur le segment, 0 sa
		// tete, 1 sa queue ; le personnage regarde +z), elle ne garde que w.tc : rien au milieu du dos (MakeHuman CC0 y
		// donne 0,00 a 0,02 a la clavicule), tout a l'epaule ; le reste va a son parent. Avant :
		// static void BornerClavicules(const NkSkinMesh &mesh, const NkArmature &armature, NkSkinWeights &weights) {
		// (08/12/2026, etude-rig-tripo-24, CRITERES_24 section 1) L'AVANT TIRE DU SQUELETTE, plus d'axe en dur : le cote
		// (lat) est l'horizontale de upperarm.R -> upperarm.L ; l'avant est lat x y (la gauche du personnage a +x et le haut
		// a +y donnent +z). Le haut reste y (le personnage debout). Sans les deux bras : les anciens axes (+x, +z). La
		// variable d'etude NK_RIG24_AXES_FIXES=1 rend les anciens axes (la contre-epreuve sur une copie tournee).
		static void AxesDuPersonnage(const NkArmature &armature, NkVec3f &lat, NkVec3f &avant) {
			lat = NkVec3f{1.f, 0.f, 0.f};
			avant = NkVec3f{0.f, 0.f, 1.f};
			const char *varFixes = env::GetEnvVar("NK_RIG24_AXES_FIXES");
			if (varFixes != nullptr && varFixes[0] == '1') {
				return;
			}
			const int32 g = armature.Find("upperarm.L");
			const int32 dr = armature.Find("upperarm.R");
			if (g < 0 || dr < 0) {
				return;
			}
			const NkVec3f e = Sub(armature.bones[(uint32)g].head, armature.bones[(uint32)dr].head);
			const float32 n = Len(NkVec3f{e.x, 0.f, e.z});
			if (n < 1e-6f) {
				return;
			}
			lat = NkVec3f{e.x / n, 0.f, e.z / n};
			avant = NkVec3f{-lat.z, 0.f, lat.x};
		}

		static void BornerClavicules(const NkSkinMesh &mesh, const NkArmature &armature, NkSkinWeights &weights, bool dos) {
			NkVec3f lat, avant;
			AxesDuPersonnage(armature, lat, avant); // (etude-rig-tripo-24)
			for (uint32 c = 0; c < 2u; ++c) {
				const int32 sh = armature.Find(c == 0u ? "shoulder.L" : "shoulder.R");
				const int32 ua = armature.Find(c == 0u ? "upperarm.L" : "upperarm.R");
				if (sh < 0 || ua < 0) {
					continue;
				}
				const int32 parent = armature.bones[(uint32)sh].parent;
				if (parent < 0) {
					continue;
				}
				const NkVec3f s0 = armature.bones[(uint32)ua].head;
				const NkVec3f d = Sub(armature.bones[(uint32)ua].tail, s0);
				const float32 l2 = Dot(d, d);
				if (l2 < 1e-12f) {
					continue;
				}
				float32 somme = 0.f;
				uint32 n = 0;
				for (uint32 v = 0; v < mesh.VertexCount(); ++v) {
					if (weights.Get(v, ua) < 0.5f) {
						continue;
					}
					const NkVec3f q = Sub(mesh.positions[v], s0);
					const float32 t = Dot(q, d) / l2;
					if (t < 0.25f || t > 0.5f) {
						continue;
					}
					somme += Len(Sub(q, Mul(d, t)));
					++n;
				}
				if (n == 0u) {
					continue;
				}
				const float32 ymin = s0.y - somme / (float32)n;
				// (etude-rig-tripo-24) avant : le milieu en x, const float32 xc = ...head.x ; signe = s0.x - xc >= 0.f ? 1.f : -1.f ;
				// et le test (p.x - xc) * signe < 0.f. Desormais le cote lat du squelette (le meme test si lat vaut +x).
				const NkVec3f pc = armature.bones[(uint32)parent].head;
				const float32 signe = Dot(Sub(s0, pc), lat) >= 0.f ? 1.f : -1.f;
				for (uint32 v = 0; v < mesh.VertexCount(); ++v) {
					const float32 w = weights.Get(v, sh);
					if (w <= 0.f) {
						continue;
					}
					const NkVec3f &p = mesh.positions[v];
					if (Dot(Sub(p, pc), lat) * signe < 0.f || p.y < ymin) {
						weights.Set(v, sh, 0.f);
						weights.Set(v, parent, weights.Get(v, parent) + w);
					}
				}
				if (!dos) {
					continue;
				}
				const NkVec3f a = armature.bones[(uint32)sh].head;
				const NkVec3f dd = Sub(armature.bones[(uint32)sh].tail, a);
				const float32 ld = Dot(dd, dd);
				if (ld < 1e-12f) {
					continue;
				}
				for (uint32 v = 0; v < mesh.VertexCount(); ++v) {
					const float32 w = weights.Get(v, sh);
					if (w <= 0.f) {
						continue;
					}
					const NkVec3f &p = mesh.positions[v];
					float32 u = Dot(Sub(p, a), dd) / ld;
					u = u < 0.f ? 0.f : (u > 1.f ? 1.f : u);
					// (etude-rig-tripo-24) avant : if (p.z >= a.z + dd.z * u) (le personnage regardait +z) ; desormais l'avant
					// du squelette (le meme test si avant vaut +z).
					if (Dot(Sub(p, Add(a, Mul(dd, u))), avant) >= 0.f) {
						continue; // devant le segment : inchange
					}
					weights.Set(v, sh, w * u);
					weights.Set(v, parent, weights.Get(v, parent) + w * (1.f - u));
				}
			}
		}

		// (08/12/2026, etude-rig-tripo-19, D8) un parametre de plus, visibiliteInterieure (l'option du document) :
		// static bool PoserPoidsAuto(const NkSkinMesh &mesh, NkArmature &armature, NkSkinWeights &weights, NkAutoWeightMethod methode,
		//						   NkAutoWeightReport *report) {
		// (08/12/2026, etude-rig-tripo-21) et reperesDansLeVolume (l'option de -20) pour les regles Z1 et Z2 de CRITERES_21 :
		// static bool PoserPoidsAuto(const NkSkinMesh &mesh, NkArmature &armature, NkSkinWeights &weights, NkAutoWeightMethod methode,
		//						   NkAutoWeightReport *report, bool visibiliteInterieure) {
		// (08/12/2026, etude-rig-tripo-27, CRITERES_27 section 1) LE LISSAGE PL, variable d'etude : avec l'option seulement,
		// NK_RIG27_PL=1 l'allume (eteint par defaut : P reste e667b684 au bit). C'est lisser() de forme26.py, porte tel quel :
		// pour chaque bras (upperarm.L, upperarm.R), les sommets a distance de la tete <= 0,9 . longueur du bras ; k
		// iterations de Jacobi M <- 0,5 M + 0,5 (somme des voisins / degre), voisins = aretes uniques des triangles par
		// indice, les voisins hors zone restant fixes ; puis la somme ramenee a 1, les kSlots plus forts gardes. Mesure de
		// -26 (instrument) : F2 et F2b VERTS en T90 et au bras leve. k = 10 ; NK_RIG27_PL_MUT=1 (contre-epreuve) : k = 5.
		// (etude-rig-tripo-30, CRITERES_30 sections 2 et 3) deux parametres de plus, les bornes tenues A CHAQUE iteration :
		// plafondBras (par sommet, la part du bras <= plafond, l'excedent au tronc du cote) et doseTronc (le tronc du sommet
		// >= dose . son tronc avant le lissage). nullptr et 0 : le lissage de -27, au bit. Avant :
		// static void LisserPoidsBras(const NkSkinMesh &mesh, NkArmature &armature, NkSkinWeights &weights, uint32 iterations) {
		// (etude-rig-tripo-32, CRITERES_32 section 1) deux parametres de plus : passesPlancher (la reference du plancher est le
		// tronc LISSE par passesPlancher passes du meme operateur, au lieu du tronc brut de P qui faisait des dents) et
		// plancherInverse (contre-epreuve de sens : la reference devient un plafond du tronc). 0 et false : -30, au bit. Avant :
		// static void LisserPoidsBras(const NkSkinMesh &mesh, NkArmature &armature, NkSkinWeights &weights, uint32 iterations,
		//							const NkVector<float32> *plafondBras = nullptr, float32 doseTronc = 0.f) {
		// (etude-rig-tripo-33, CRITERES_33 section 2) un parametre de plus, horsLissage (nullptr : -32, au bit) : un sommet marque
		// (> 0) n'entre pas dans la zone ; il n'est pas lisse et reste un voisin fixe. Avant :
		// static void LisserPoidsBras(const NkSkinMesh &mesh, NkArmature &armature, NkSkinWeights &weights, uint32 iterations,
		//							const NkVector<float32> *plafondBras = nullptr, float32 doseTronc = 0.f,
		//							uint32 passesPlancher = 0u, bool plancherInverse = false) {
		static void LisserPoidsBras(const NkSkinMesh &mesh, NkArmature &armature, NkSkinWeights &weights, uint32 iterations,
									const NkVector<float32> *plafondBras = nullptr, float32 doseTronc = 0.f,
									uint32 passesPlancher = 0u, bool plancherInverse = false,
									const NkVector<float32> *horsLissage = nullptr) {
			const uint32 nv = mesh.VertexCount();
			const uint32 nb = (uint32)armature.bones.Size();
			const uint32 nt = (uint32)mesh.indices.Size() / 3u;
			if (nv == 0u || nb == 0u || weights.VertexCount() != nv) {
				return;
			}
			// les voisins par indice : chaque coin d'un triangle donne deux aretes orientees, puis sans doublon par sommet
			NkVector<uint32> debut;
			debut.Resize(nv + 1u, 0u);
			for (uint32 f = 0; f < nt; ++f) {
				const uint32 *tr = mesh.indices.Data() + 3u * f;
				if (tr[0] >= nv || tr[1] >= nv || tr[2] >= nv) {
					continue;
				}
				for (uint32 c = 0; c < 3u; ++c) {
					debut[tr[c] + 1u] += 2u;
				}
			}
			for (uint32 v = 0; v < nv; ++v) {
				debut[v + 1u] += debut[v];
			}
			NkVector<uint32> voisins;
			voisins.Resize(debut[nv] > 0u ? debut[nv] : 1u, 0u);
			NkVector<uint32> rempli;
			rempli.Resize(nv, 0u);
			for (uint32 f = 0; f < nt; ++f) {
				const uint32 *tr = mesh.indices.Data() + 3u * f;
				if (tr[0] >= nv || tr[1] >= nv || tr[2] >= nv) {
					continue;
				}
				for (uint32 c = 0; c < 3u; ++c) {
					const uint32 a = tr[c];
					voisins[debut[a] + rempli[a]] = tr[(c + 1u) % 3u];
					voisins[debut[a] + rempli[a] + 1u] = tr[(c + 2u) % 3u];
					rempli[a] += 2u;
				}
			}
			NkVector<uint32> degre;
			degre.Resize(nv, 0u);
			for (uint32 v = 0; v < nv; ++v) {
				uint32 *l = voisins.Data() + debut[v];
				const uint32 n = rempli[v];
				for (uint32 i = 1; i < n; ++i) {
					const uint32 x = l[i];
					uint32 j = i;
					while (j > 0u && l[j - 1u] > x) {
						l[j] = l[j - 1u];
						--j;
					}
					l[j] = x;
				}
				uint32 m = 0;
				for (uint32 i = 0; i < n; ++i) {
					if (m == 0u || l[m - 1u] != l[i]) {
						l[m] = l[i];
						++m;
					}
				}
				degre[v] = m;
			}
			// la zone : autour de la tete de chaque bras
			NkVector<int32> rang;
			rang.Resize(nv, -1);
			NkVector<uint32> zone;
			NkVector<uint32> coteZone; // (etude-rig-tripo-30) le bras qui a pris le sommet dans la zone
			const char *nomsBras[2] = {"upperarm.L", "upperarm.R"};
			for (uint32 c = 0; c < 2u; ++c) {
				const int32 ua = armature.Find(nomsBras[c]);
				if (ua < 0) {
					continue;
				}
				const NkVec3f h = armature.bones[(uint32)ua].head;
				const float32 lon = Len(Sub(armature.bones[(uint32)ua].tail, h));
				for (uint32 v = 0; v < nv; ++v) {
					// (etude-rig-tripo-33) avant : if (rang[v] < 0 && Len(Sub(mesh.positions[v], h)) <= 0.9f * lon) {
					const bool sorti = horsLissage != nullptr && v < (uint32)horsLissage->Size() && (*horsLissage)[v] > 0.f;
					if (rang[v] < 0 && !sorti && Len(Sub(mesh.positions[v], h)) <= 0.9f * lon) {
						rang[v] = (int32)zone.Size();
						zone.PushBack(v);
						coteZone.PushBack(c);
					}
				}
			}
			// (etude-rig-tripo-30) avec des bornes : le tronc de chaque cote (le parent de la clavicule), les os du bras (l'os et
			// ses descendants), les os du tronc (hors du sous-arbre des clavicules)
			const bool borne = plafondBras != nullptr || doseTronc > 0.f;
			int32 troncCote[2] = {-1, -1};
			NkVector<uint32> duBras;
			NkVector<uint32> estTronc;
			if (borne) {
				duBras.Resize(nb, 0u);
				estTronc.Resize(nb, 1u);
				for (uint32 c = 0; c < 2u; ++c) {
					const int32 ua = armature.Find(nomsBras[c]);
					const int32 clav = ua >= 0 ? armature.bones[(uint32)ua].parent : -1;
					if (clav < 0) {
						continue;
					}
					troncCote[c] = armature.bones[(uint32)clav].parent;
					for (uint32 b = 0; b < nb; ++b) {
						int32 x = (int32)b;
						uint32 pas = 0u;
						while (x >= 0 && pas <= nb) {
							if (x == ua) {
								duBras[b] = 1u;
							}
							if (x == clav) {
								estTronc[b] = 0u;
								break;
							}
							x = armature.bones[(uint32)x].parent;
							++pas;
						}
					}
				}
			}
			const uint32 nz = (uint32)zone.Size();
			if (nz == 0u) {
				return;
			}
			NkVector<float32> tamponA;
			NkVector<float32> tamponB;
			tamponA.Resize(nz * nb, 0.f);
			tamponB.Resize(nz * nb, 0.f);
			float32 *cur = tamponA.Data();
			float32 *nxt = tamponB.Data();
			for (uint32 k = 0; k < nz; ++k) {
				const NkSkinInfluence *in = weights.Of(zone[k]);
				for (uint32 s = 0; s < NkSkinWeights::kSlots; ++s) {
					if (in[s].bone >= 0 && (uint32)in[s].bone < nb) {
						cur[k * nb + (uint32)in[s].bone] += in[s].weight;
					}
				}
			}
			// (etude-rig-tripo-30) le tronc de chaque sommet de la zone avant le lissage (le plancher de la section 2)
			NkVector<float32> tronc0;
			if (borne) {
				tronc0.Resize(nz, 0.f);
				for (uint32 k = 0; k < nz; ++k) {
					for (uint32 b = 0; b < nb; ++b) {
						if (estTronc[b] != 0u) {
							tronc0[k] += cur[k * nb + b];
						}
					}
				}
				// (etude-rig-tripo-32, CRITERES_32 section 1) la reference lissee : passesPlancher passes de Jacobi, 0,5 . soi
				// + 0,5 . moyenne des voisins (dans la zone : leur reference ; hors zone : leur tronc, fixe).
				NkVector<float32> tronc1;
				tronc1.Resize(passesPlancher > 0u ? nz : 1u, 0.f);
				for (uint32 pas = 0; pas < passesPlancher; ++pas) {
					for (uint32 k = 0; k < nz; ++k) {
						const uint32 v = zone[k];
						float32 somme = 0.f;
						for (uint32 i = 0; i < degre[v]; ++i) {
							const uint32 n = voisins[debut[v] + i];
							if (rang[n] >= 0) {
								somme += tronc0[(uint32)rang[n]];
							} else {
								const NkSkinInfluence *in = weights.Of(n);
								for (uint32 s = 0; s < NkSkinWeights::kSlots; ++s) {
									if (in[s].bone >= 0 && (uint32)in[s].bone < nb && estTronc[(uint32)in[s].bone] != 0u) {
										somme += in[s].weight;
									}
								}
							}
						}
						tronc1[k] = degre[v] > 0u ? 0.5f * tronc0[k] + 0.5f * somme / (float32)degre[v] : tronc0[k];
					}
					for (uint32 k = 0; k < nz; ++k) {
						tronc0[k] = tronc1[k];
					}
				}
			}
			for (uint32 it = 0; it < iterations; ++it) {
				for (uint32 k = 0; k < nz; ++k) {
					const uint32 v = zone[k];
					float32 *dst = nxt + k * nb;
					const float32 *src = cur + k * nb;
					for (uint32 b = 0; b < nb; ++b) {
						dst[b] = 0.f;
					}
					for (uint32 i = 0; i < degre[v]; ++i) {
						const uint32 n = voisins[debut[v] + i];
						if (rang[n] >= 0) {
							const float32 *sn = cur + (uint32)rang[n] * nb;
							for (uint32 b = 0; b < nb; ++b) {
								dst[b] += sn[b];
							}
						} else {
							const NkSkinInfluence *in = weights.Of(n);
							for (uint32 s = 0; s < NkSkinWeights::kSlots; ++s) {
								if (in[s].bone >= 0 && (uint32)in[s].bone < nb) {
									dst[(uint32)in[s].bone] += in[s].weight;
								}
							}
						}
					}
					const float32 dg = degre[v] > 0u ? (float32)degre[v] : 1.f;
					for (uint32 b = 0; b < nb; ++b) {
						dst[b] = 0.5f * src[b] + 0.5f * dst[b] / dg;
					}
					// (etude-rig-tripo-30, CRITERES_30 section 3) le flanc DANS le lissage : la part du bras <= plafond (1 - f de
					// H1), l'excedent au tronc du cote du sommet, a chaque iteration (les voisins lissent le bord de la bande).
					if (plafondBras != nullptr && v < (uint32)plafondBras->Size() && (*plafondBras)[v] < 1.f &&
						troncCote[coteZone[k]] >= 0) {
						float32 a = 0.f;
						for (uint32 b = 0; b < nb; ++b) {
							if (duBras[b] != 0u) {
								a += dst[b];
							}
						}
						const float32 cap = (*plafondBras)[v];
						if (a > cap) {
							const float32 kb = cap / a;
							for (uint32 b = 0; b < nb; ++b) {
								if (duBras[b] != 0u) {
									dst[b] *= kb;
								}
							}
							dst[(uint32)troncCote[coteZone[k]]] += a - cap;
						}
					}
					// (etude-rig-tripo-30, CRITERES_30 section 2) le lissage ne retire pas de tronc : tronc >= dose . tronc avant
					// le lissage ; le manque est pris aux autres os, en proportion.
					if (doseTronc > 0.f) {
						float32 tr = 0.f;
						float32 tot = 0.f;
						for (uint32 b = 0; b < nb; ++b) {
							tot += dst[b];
							if (estTronc[b] != 0u) {
								tr += dst[b];
							}
						}
						const float32 plancher = doseTronc * tronc0[k] * tot;
						// (etude-rig-tripo-32) plancherInverse : tronc <= reference (contre-epreuve de sens), le surplus aux autres os
						if (plancherInverse) {
							if (tr > plancher && tot > tr) {
								const float32 kt = plancher / tr;
								const float32 ka = (tot - plancher) / (tot - tr);
								for (uint32 b = 0; b < nb; ++b) {
									dst[b] *= estTronc[b] != 0u ? kt : ka;
								}
							}
						} else if (tr > 0.f && tr < plancher && tot > tr) {
							const float32 kt = plancher / tr;
							const float32 ka = (tot - plancher) / (tot - tr);
							for (uint32 b = 0; b < nb; ++b) {
								dst[b] *= estTronc[b] != 0u ? kt : ka;
							}
						}
					}
				}
				float32 *echange = cur;
				cur = nxt;
				nxt = echange;
			}
			// la somme ramenee a 1, puis les kSlots plus forts, ecrits dans les cases du sommet
			for (uint32 k = 0; k < nz; ++k) {
				float32 *row = cur + k * nb;
				float32 somme = 0.f;
				for (uint32 b = 0; b < nb; ++b) {
					somme += row[b];
				}
				if (somme <= 0.f) {
					continue;
				}
				NkSkinInfluence *out = weights.Of(zone[k]);
				for (uint32 s = 0; s < NkSkinWeights::kSlots; ++s) {
					int32 meilleur = -1;
					for (uint32 b = 0; b < nb; ++b) {
						if (row[b] > 0.f && (meilleur < 0 || row[b] > row[(uint32)meilleur])) {
							meilleur = (int32)b;
						}
					}
					if (meilleur < 0) {
						out[s].bone = -1;
						out[s].weight = 0.f;
						continue;
					}
					out[s].bone = meilleur;
					out[s].weight = row[(uint32)meilleur] / somme;
					row[(uint32)meilleur] = 0.f;
				}
				weights.Normalize(zone[k]);
			}
		}

		// (08/12/2026, etude-rig-tripo-28, CRITERES_28 section 2) H1 : LE FLANC SOUS L'AISSELLE RENDU AU TRONC. Mesure de
		// -27 (zone A, bras leve) : MakeHuman donne tronc 0,395 / clavicule 0,084 / bras 0,520, P 0,236 / 0,116 / 0,648 ;
		// les parts de MH sur la bande basse (h >= 0,4) rendent F1 VERT. Regle, sur des donnees du squelette seulement :
		// sommet sous la tete du bras, du cote du bras ET en dedans de la tete (le repos est en A : le bras lui-meme est
		// sous la tete mais en dehors), a distance de la tete <= 0,6 . longueur de l'os ; h = (tete.y - y) / longueur ;
		// f = 0,6 . L(0,2 ; 0,5 ; h), L(u) = 3u^2 - 2u^3 ; la part du bras (l'os et ses descendants) plafonnee a 1 - f,
		// l'excedent au tronc (le parent de la clavicule). Contre-epreuve (mutation) : f = 0,6 sur h < 0,2 seulement.
		// (etude-rig-tripo-30) un parametre de plus, plafondSortie (nullptr : le comportement de -28 et -29, au bit) ; avant :
		// static void RendreFlancAuTronc(const NkSkinMesh &mesh, NkArmature &armature, NkSkinWeights &weights, bool mutation) {
		// (etude-rig-tripo-33, CRITERES_33 section 2) un parametre de plus, bandeSortie (nullptr : -32, au bit) : la fonction ne
		// touche alors a aucun poids, elle marque 1 les sommets de la BANDE du flanc (lambda > 0, h dans [0,1 ; 0,5]). Avant :
		// static void RendreFlancAuTronc(const NkSkinMesh &mesh, NkArmature &armature, NkSkinWeights &weights, bool mutation,
		//							   NkVector<float32> *plafondSortie = nullptr) {
		static void RendreFlancAuTronc(const NkSkinMesh &mesh, NkArmature &armature, NkSkinWeights &weights, bool mutation,
									   NkVector<float32> *plafondSortie = nullptr, NkVector<float32> *bandeSortie = nullptr) {
			const uint32 nv = mesh.VertexCount();
			const uint32 nb = (uint32)armature.bones.Size();
			if (nv == 0u || nb == 0u || weights.VertexCount() != nv) {
				return;
			}
			NkVector<uint32> duBras;
			duBras.Resize(nb, 0u);
			const char *nomsBras[2] = {"upperarm.L", "upperarm.R"};
			for (uint32 c = 0; c < 2u; ++c) {
				const int32 ua = armature.Find(nomsBras[c]);
				if (ua < 0) {
					continue;
				}
				const int32 clav = armature.bones[(uint32)ua].parent;
				const int32 tronc = clav >= 0 ? armature.bones[(uint32)clav].parent : -1;
				const NkVec3f h = armature.bones[(uint32)ua].head;
				const float32 lon = Len(Sub(armature.bones[(uint32)ua].tail, h));
				if (tronc < 0 || lon <= 0.f) {
					continue;
				}
				// les os du bras : l'os et tous ses descendants
				for (uint32 b = 0; b < nb; ++b) {
					int32 x = (int32)b;
					uint32 pas = 0u;
					while (x >= 0 && x != ua && pas < nb) {
						x = armature.bones[(uint32)x].parent;
						++pas;
					}
					duBras[b] = (x == ua) ? 1u : 0u;
				}
				const float32 cote = h.x >= 0.f ? 1.f : -1.f;
				// (etude-rig-tripo-28, run 2, CRITERES_28 section 2bis) le flanc par l'axe du bras. Le run 1 prenait le flanc
				// « en dedans de la tete » (cote * (p.x - h.x) <= 0, condition gardee en commentaire ci-dessous) : 3 sommets
				// seulement, la tete du bras est DANS le corps et le flanc en dehors de son x. Desormais : au-dela de la
				// surface interieure du bras, sous son axe : delta = (p - tete) . n, n perpendiculaire a l'axe vers le bas ;
				// lambda = L(r ; 1,5 r ; delta), r = distance moyenne a l'axe des sommets a t dans [0,3 ; 0,7] dont la part
				// du bras est >= 0,9 (le rayon du bras).
				const NkVec3f axe = Sub(armature.bones[(uint32)ua].tail, h);
				const float32 ux = axe.x / lon, uy = axe.y / lon, uz = axe.z / lon;
				NkVec3f nBas = axe;
				nBas.x = uy * ux;
				nBas.y = -1.f + uy * uy;
				nBas.z = uy * uz;
				const float32 lnBas = Len(nBas);
				if (lnBas <= 0.f) {
					continue;
				}
				auto partBras = [&](uint32 v) -> float32 {
					const NkSkinInfluence *iv = weights.Of(v);
					float32 a = 0.f;
					for (uint32 j = 0; j < NkSkinWeights::kSlots; ++j) {
						if (iv[j].bone >= 0 && (uint32)iv[j].bone < nb && duBras[(uint32)iv[j].bone] != 0u) {
							a += iv[j].weight;
						}
					}
					return a;
				};
				float32 rSomme = 0.f;
				uint32 rNombre = 0u;
				for (uint32 v = 0; v < nv; ++v) {
					NkVec3f d = Sub(mesh.positions[v], h);
					const float32 t = (d.x * ux + d.y * uy + d.z * uz) / lon;
					if (t < 0.3f || t > 0.7f || partBras(v) < 0.9f) {
						continue;
					}
					d.x -= t * lon * ux;
					d.y -= t * lon * uy;
					d.z -= t * lon * uz;
					rSomme += Len(d);
					++rNombre;
				}
				const float32 rayon = rNombre > 0u ? rSomme / (float32)rNombre : 0.f;
				if (rayon <= 0.f) {
					continue;
				}
				for (uint32 v = 0; v < nv; ++v) {
					const NkVec3f &p = mesh.positions[v];
					// run 1 : if (p.y >= h.y || cote * p.x <= 0.f || cote * (p.x - h.x) > 0.f || Len(Sub(p, h)) > 0.6f * lon) {
					if (p.y >= h.y || cote * p.x <= 0.f || Len(Sub(p, h)) > 0.6f * lon) {
						continue;
					}
					const float32 delta = ((p.x - h.x) * nBas.x + (p.y - h.y) * nBas.y + (p.z - h.z) * nBas.z) / lnBas;
					float32 l = (delta - rayon) / (0.5f * rayon);
					l = l < 0.f ? 0.f : (l > 1.f ? 1.f : l);
					const float32 lambda = l * l * (3.f - 2.f * l);
					const float32 hv = (h.y - p.y) / lon;
					// (etude-rig-tripo-33, CRITERES_33 section 2) avec bandeSortie : marquer la bande, ne rien changer aux poids.
					if (bandeSortie != nullptr) {
						if (lambda > 0.f && hv >= 0.1f && hv <= 0.5f && v < (uint32)bandeSortie->Size()) {
							(*bandeSortie)[v] = 1.f;
						}
						continue;
					}
					float32 f = 0.f;
					if (mutation) {
						f = hv < 0.2f ? 0.6f : 0.f;
					} else {
						// (etude-rig-tripo-31, CRITERES_31 section 1) NK_RIG31_PROFIL=1 : la rampe de f commence a h = 0,1 (au lieu
						// de 0,2), pour mordre dans la bande h 0,3-0,4 ou MH gagne le plus de volume et ou le plafond 1 - f (>= 0,7)
						// ne mordait jamais (diag31.txt) ; NK_RIG31_PROFIL_MUT=1, contre-epreuve de POSITION : la rampe commence a
						// h = 0,4 (sous la bande). Sans ces variables : 0,2, au bit. Avant :
						// float32 q = (hv - 0.2f) / 0.3f;
						float32 debutRampe = 0.2f;
						const char *varProfil = env::GetEnvVar("NK_RIG31_PROFIL");
						const char *varProfilMut = env::GetEnvVar("NK_RIG31_PROFIL_MUT");
						if (varProfilMut != nullptr && varProfilMut[0] == '1') {
							debutRampe = 0.4f;
						} else if (varProfil != nullptr && varProfil[0] == '1') {
							debutRampe = 0.1f;
						}
						float32 q = (hv - debutRampe) / 0.3f;
						q = q < 0.f ? 0.f : (q > 1.f ? 1.f : q);
						f = 0.6f * q * q * (3.f - 2.f * q);
					}
					f *= lambda;
					// (etude-rig-tripo-29, CRITERES_29 section 1) contre-epreuve de dose, NK_RIG29_FLANC_DEMI=1 : la moitie de f,
					// memes sommets ; celle de -28 (bande h < 0,2) ne touchait aucun sommet (PFm = PL au bit) : elle ne refutait rien.
					const char *varDemi = env::GetEnvVar("NK_RIG29_FLANC_DEMI");
					if (varDemi != nullptr && varDemi[0] == '1') {
						f *= 0.5f;
					}
					if (f <= 0.f) {
						continue;
					}
					// (etude-rig-tripo-30, CRITERES_30 section 3) avec plafondSortie, la bande ne touche pas aux poids : elle rend
					// le plafond du bras (1 - f) par sommet, que LisserPoidsBras tient a chaque iteration (le flanc DANS le lissage).
					if (plafondSortie != nullptr) {
						if (v < (uint32)plafondSortie->Size() && 1.f - f < (*plafondSortie)[v]) {
							(*plafondSortie)[v] = 1.f - f;
						}
						continue;
					}
					NkSkinInfluence *in = weights.Of(v);
					float32 a = 0.f;
					for (uint32 j = 0; j < NkSkinWeights::kSlots; ++j) {
						if (in[j].bone >= 0 && (uint32)in[j].bone < nb && duBras[(uint32)in[j].bone] != 0u) {
							a += in[j].weight;
						}
					}
					const float32 plafond = 1.f - f;
					if (a <= plafond) {
						continue;
					}
					const float32 k = plafond / a;
					for (uint32 j = 0; j < NkSkinWeights::kSlots; ++j) {
						if (in[j].bone >= 0 && (uint32)in[j].bone < nb && duBras[(uint32)in[j].bone] != 0u) {
							in[j].weight *= k;
						}
					}
					weights.Set(v, tronc, weights.Get(v, tronc) + (a - plafond));
					weights.Normalize(v);
				}
			}
		}

		// (08/12/2026, etude-rig-tripo-34, PLAN_epaule_rig etape 5, CRITERES_34) LE PARTAGE DE L'OS D'AIDE. Pour chaque os d'aide H
		// (swingSource S, le bras) : a = poids du bras (S et ses os de torsion, enfants de S a twistSource), t = poids des autres
		// os (1 - a sur des poids normalises), d = distance du sommet a la tete de S, s = 1 - L(0,3 lon ; 0,6 lon ; d), L le
		// lissage 3u^2 - 2u^3 (decroissance CONTINUE, pas la sphere dure de -25), m = s . min(a, t). H recoit 2m, pris au prorata :
		// m/a sur les os du bras, m/t sur les autres ; puis 4 influences au plus et renormalisation (Limit) sur les sommets
		// touches seulement : les autres gardent leurs poids au bit.
		static void PartagerAide(const NkSkinMesh &mesh, const NkArmature &armature, NkSkinWeights &weights) {
			const uint32 nb = (uint32)armature.bones.Size();
			for (uint32 hb = 0; hb < nb; ++hb) {
				if (armature.bones[hb].swingSource.Empty()) {
					continue;
				}
				const int32 s = armature.Find(armature.bones[hb].swingSource.CStr());
				if (s < 0 || (uint32)s == hb) {
					continue;
				}
				const NkVec3f tete = armature.bones[(uint32)s].head;
				const float32 lon = Len(Sub(armature.bones[(uint32)s].tail, tete));
				if (lon <= 1e-6f) {
					continue;
				}
				NkVector<uint32> duBras;
				duBras.Resize(nb, 0u);
				for (uint32 b = 0; b < nb; ++b) {
					duBras[b] = ((int32)b == s || (armature.bones[b].parent == s && !armature.bones[b].twistSource.Empty())) ? 1u : 0u;
				}
				const char *varAxe37 = env::GetEnvVar("NK_RIG37_AXE");
				const bool axe37 = varAxe37 != nullptr && varAxe37[0] == '1';
				const NkVec3f axeV = Sub(armature.bones[(uint32)s].tail, tete);
				const NkVec3f axeU(axeV.x / lon, axeV.y / lon, axeV.z / lon);
				for (uint32 v = 0; v < mesh.VertexCount(); ++v) {
					const float32 dd = Len(Sub(mesh.positions[v], tete));
					float32 u = (dd - 0.3f * lon) / (0.3f * lon);
					u = u < 0.f ? 0.f : (u > 1.f ? 1.f : u);
					float32 sAide = 1.f - u * u * (3.f - 2.f * u);
					// (08/12/2026, etude-rig-tripo-37, CRITERES_37 section 2) NK_RIG37_AXE=1 : la part de l'aide est multipliee par
					// smoothstep(0 ; 0,6 lon ; r), r = distance du sommet a la droite de l'axe tete->queue de S. Sans la variable : inchange.
					if (axe37 && sAide > 0.f) {
						const NkVec3f dv = Sub(mesh.positions[v], tete);
						const float32 pl = Dot(dv, axeU);
						const NkVec3f rv = Sub(dv, NkVec3f(axeU.x * pl, axeU.y * pl, axeU.z * pl));
						float32 ur = Len(rv) / (0.6f * lon);
						ur = ur > 1.f ? 1.f : ur;
						sAide *= ur * ur * (3.f - 2.f * ur);
					}
					if (sAide <= 0.f) {
						continue;
					}
					float32 a = 0.f;
					float32 t = 0.f;
					for (uint32 b = 0; b < nb; ++b) {
						const float32 w = b == hb ? 0.f : weights.Get(v, (int32)b);
						if (w > 0.f) {
							a += duBras[b] != 0u ? w : 0.f;
							t += duBras[b] != 0u ? 0.f : w;
						}
					}
					const float32 m = sAide * (a < t ? a : t);
					if (m <= 0.f) {
						continue;
					}
					const float32 ka = (a - m) / a;
					const float32 kt = (t - m) / t;
					for (uint32 b = 0; b < nb; ++b) {
						const float32 w = b == hb ? 0.f : weights.Get(v, (int32)b);
						if (w > 0.f) {
							weights.Set(v, (int32)b, w * (duBras[b] != 0u ? ka : kt));
						}
					}
					weights.Set(v, (int32)hb, weights.Get(v, (int32)hb) + 2.f * m);
					weights.Limit(v, 4u);
				}
			}
		}

		static bool PoserPoidsAuto(const NkSkinMesh &mesh, NkArmature &armature, NkSkinWeights &weights, NkAutoWeightMethod methode,
								   NkAutoWeightReport *report, bool visibiliteInterieure, bool reperesDansLeVolume) {
			NkAutoWeightOptions o;
			o.method = methode;
			o.visibiliteInterieure = visibiliteInterieure;
			// (07/12/2026, etude-rig-tripo-6) LES OS DE TORSION ne recoivent rien de la methode (chaleur, voxels,
			// proximite) : ils sont rendus non deformants le temps du calcul, puis la passe commune ci-dessous
			// leur donne une part du poids de leur parent. Les poids des autres os ne changent donc pas.
			NkVector<uint32> torsions;
			// (08/12/2026, etude-rig-tripo-34) l'os d'aide (swingSource) : non deformant pendant la methode, comme les os de
			// torsion, mais HORS de la passe commune (il recoit sa part par PartagerAide). Sans os d'aide : rien ne change.
			NkVector<uint32> aides;
			for (uint32 b = 0; b < (uint32)armature.bones.Size(); ++b) {
				if (!armature.bones[b].twistSource.Empty() && armature.bones[b].deform) {
					torsions.PushBack(b);
					armature.bones[b].deform = false;
				} else if (!armature.bones[b].swingSource.Empty() && armature.bones[b].deform) {
					aides.PushBack(b);
					armature.bones[b].deform = false;
				}
			}
			const bool ok = NkAutoWeights(mesh, armature, o, weights, report);
			for (uint32 i = 0; i < (uint32)torsions.Size(); ++i) {
				armature.bones[torsions[i]].deform = true;
			}
			for (uint32 i = 0; i < (uint32)aides.Size(); ++i) {
				armature.bones[aides[i]].deform = true;
			}
			if (!ok) {
				return false;
			}
			// (08/12/2026, etude-rig-tripo-22, CRITERES_22) variables d'etude, lues seulement avec l'option, pour separer
			// les deux regles : NK_RIG22_SANS_Z1=1 (pas de Z1), NK_RIG22_SANS_Z2=1 (pas de Z2), NK_RIG22_Z1_MARCHE=1 (Z1
			// en marche, comme -21, au lieu de la rampe). Sans elles : Z1 en rampe et Z2.
			// (08/12/2026, etude-rig-tripo-22, mesure 1) Z1 CASSE L'EPAULE : marche seule 7,81 %, rampe seule 14,50 %,
			// Z2 seule 1,29 % (seuil 2 %) ; Z1 ne change pas le tronc (G2 0,9167 avec ou sans). Z1 est donc COUPEE par
			// defaut : NK_RIG22_Z1_RAMPE=1 rend la rampe, NK_RIG22_Z1_MARCHE=1 la marche. Avant :
			// const bool z1 = reperesDansLeVolume && !(varSansZ1 != nullptr && varSansZ1[0] == '1');
			const char *varSansZ1 = env::GetEnvVar("NK_RIG22_SANS_Z1");
			const char *varSansZ2 = env::GetEnvVar("NK_RIG22_SANS_Z2");
			const char *varMarche = env::GetEnvVar("NK_RIG22_Z1_MARCHE");
			const char *varRampe = env::GetEnvVar("NK_RIG22_Z1_RAMPE");
			const bool z1Demandee = (varMarche != nullptr && varMarche[0] == '1') || (varRampe != nullptr && varRampe[0] == '1');
			const bool z1 = reperesDansLeVolume && z1Demandee && !(varSansZ1 != nullptr && varSansZ1[0] == '1');
			const bool z2 = reperesDansLeVolume && !(varSansZ2 != nullptr && varSansZ2[0] == '1');
			const bool z1Marche = z1 && varMarche != nullptr && varMarche[0] == '1';
			// (etude-rig-tripo-22) avant : if (reperesDansLeVolume) { BornerClavicules(...); } ; Z2 a desormais sa variable.
			if (z2) {
				// (etude-rig-tripo-23) avant : BornerClavicules(mesh, armature, weights); ; la regle D (CRITERES_23 section 6),
				// avec l'option seulement, NK_RIG23_SANS_DOS=1 la coupe.
				const char *varSansDos = env::GetEnvVar("NK_RIG23_SANS_DOS");
				BornerClavicules(mesh, armature, weights, !(varSansDos != nullptr && varSansDos[0] == '1')); // (etude-rig-tripo-21, CRITERES_21 Z2)
			}
			// La passe commune (CRITERES_6, F) : t, la projection du sommet sur l'os parent (0 tete, 1 queue) ;
			// s(t) monte lineairement de 0 a 1 entre t0 et t1. Source enfant (fraction > 0 : avant-bras, cou) :
			// t0 = 0,3, t1 = 0,8, l'os de torsion recoit w.s(t). Source = le parent (fraction < 0 : bras) :
			// t0 = 0,2, t1 = 0,7, il recoit w.(1 - s(t)). Le parent garde le reste.
			for (uint32 i = 0; i < (uint32)torsions.Size(); ++i) {
				const uint32 b = torsions[i];
				const int32 p = armature.bones[b].parent;
				if (p < 0) {
					continue;
				}
				const NkVec3f h = armature.bones[(uint32)p].head;
				const NkVec3f d = Sub(armature.bones[(uint32)p].tail, h);
				const float32 l2 = Dot(d, d);
				if (l2 < 1e-12f) {
					continue;
				}
				const bool versSource = armature.bones[b].twistFraction > 0.f;
				const float32 t0 = versSource ? 0.3f : 0.2f;
				const float32 t1 = versSource ? 0.8f : 0.7f;
				// (08/12/2026, etude-rig-tripo-23, CRITERES_23 BR) BORNE RADIALE de l'os de torsion du bras, avec l'option
				// seulement (NK_RIG23_SANS_BR=1 la coupe) : un sommet plus loin du segment du bras que k.r (r, rayon du bras
				// a sa racine, meme definition que Z2, mesure ici avant la passe) ne recoit rien de l'os de torsion ; la part
				// qu'il aurait recue va a l'os deformant le plus proche hors de la chaine du bras (jamais au bras : rendu au
				// bras, qui tourne en entier, le flanc s'ecrase, c'est ce qui cassait l'epaule avec Z1). La clavicule est
				// exclue hors de sa zone Z2 (sous ymin ou au-dela du milieu). k = 1,9 : regle ecrite avant le diagnostic
				// (99e centile de perp/r du bras de reference, 1,79, arrondi au dixieme superieur, + 0,1) ;
				// NK_RIG23_K15=1 : k = 1,5 (etude, dit).
				const char *varSansBr = env::GetEnvVar("NK_RIG23_SANS_BR");
				const char *varK15 = env::GetEnvVar("NK_RIG23_K15");
				const int32 uaG = armature.Find("upperarm.L");
				const int32 uaD = armature.Find("upperarm.R");
				const bool br = reperesDansLeVolume && !versSource && (p == uaG || p == uaD) &&
								!(varSansBr != nullptr && varSansBr[0] == '1');
				const float32 kBr = (varK15 != nullptr && varK15[0] == '1') ? 1.5f : 1.9f;
				float32 rBr = 0.f;
				float32 yminBr = 0.f;
				float32 xcBr = 0.f;
				float32 signeBr = 1.f;
				const int32 clavBr = armature.bones[(uint32)p].parent;
				// (08/12/2026, etude-rig-tripo-26, CRITERES_26 DT) LE DOS DE LA TETE DU BRAS, variable d'etude : avec l'option
				// et la borne radiale seulement, NK_RIG26_DT=1 l'allume (eteinte par defaut : P reste e667b684 au bit).
				// NK_RIG26_DT_MUT=1, la contre-epreuve, met la part du tronc DEVANT la tete au lieu de derriere.
				// MESURE (forme26.txt) : NON GARDEE, le pli EMPIRE (T90 p99 24,21 contre P 20,35, MH 13,63 ; 14 aretes > 30 deg
				// contre 4) : rendre au tronc immobile creuse un gradient de poids plus raide. Laissee eteinte, pour la trace.
				const char *varDt = env::GetEnvVar("NK_RIG26_DT");
				const char *varDtMut = env::GetEnvVar("NK_RIG26_DT_MUT");
				const bool dt = br && varDt != nullptr && varDt[0] == '1';
				const float32 signeDt = (varDtMut != nullptr && varDtMut[0] == '1') ? -1.f : 1.f;
				const int32 troncDt = clavBr >= 0 ? armature.bones[(uint32)clavBr].parent : -1;
				if (br) {
					float32 somme = 0.f;
					uint32 n = 0;
					for (uint32 v = 0; v < mesh.VertexCount(); ++v) {
						if (weights.Get(v, p) < 0.5f) {
							continue;
						}
						const NkVec3f q = Sub(mesh.positions[v], h);
						const float32 tq = Dot(q, d) / l2;
						if (tq < 0.25f || tq > 0.5f) {
							continue;
						}
						somme += Len(Sub(q, Mul(d, tq)));
						++n;
					}
					rBr = n > 0u ? somme / (float32)n : 0.f;
					yminBr = h.y - rBr;
					const int32 gp = clavBr >= 0 ? armature.bones[(uint32)clavBr].parent : -1;
					xcBr = gp >= 0 ? armature.bones[(uint32)gp].head.x : h.x;
					signeBr = h.x - xcBr >= 0.f ? 1.f : -1.f;
				}
				for (uint32 v = 0; v < mesh.VertexCount(); ++v) {
					const float32 w = weights.Get(v, p);
					if (w <= 0.f) {
						continue;
					}
					const float32 t = Dot(Sub(mesh.positions[v], h), d) / l2;
					if (br && rBr > 0.f) {
						const float32 tc = t < 0.f ? 0.f : (t > 1.f ? 1.f : t);
						const NkVec3f &pos = mesh.positions[v];
						if (Len(Sub(Sub(pos, h), Mul(d, tc))) > kBr * rBr) {
							const bool horsZone = (pos.x - xcBr) * signeBr < 0.f || pos.y < yminBr;
							int32 voisin = -1;
							float32 dMin = 0.f;
							for (uint32 c = 0; c < (uint32)armature.bones.Size(); ++c) {
								if (!armature.bones[c].deform || !armature.bones[c].twistSource.Empty() || !armature.bones[c].swingSource.Empty()) { // (etude-rig-tripo-34) l'aide comme absente
									continue;
								}
								if ((int32)c == clavBr && horsZone) {
									continue;
								}
								int32 a = (int32)c;
								while (a >= 0 && a != p) {
									a = armature.bones[(uint32)a].parent;
								}
								if (a == p) {
									continue; // le bras et ses descendants
								}
								const NkVec3f hc = armature.bones[c].head;
								const NkVec3f dc = Sub(armature.bones[c].tail, hc);
								const float32 lc = Dot(dc, dc);
								float32 tt = lc > 1e-12f ? Dot(Sub(pos, hc), dc) / lc : 0.f;
								tt = tt < 0.f ? 0.f : (tt > 1.f ? 1.f : tt);
								const float32 dist = Len(Sub(Sub(pos, hc), Mul(dc, tt)));
								if (voisin < 0 || dist < dMin) {
									voisin = (int32)c;
									dMin = dist;
								}
							}
							if (voisin >= 0) {
								float32 sv = (t - t0) / (t1 - t0);
								sv = sv < 0.f ? 0.f : (sv > 1.f ? 1.f : sv);
								const float32 partBr = 1.f - sv; // la part de l'os de torsion (source = le parent)
								weights.Set(v, p, w * (1.f - partBr));
								weights.Set(v, voisin, weights.Get(v, voisin) + w * partBr);
								continue;
							}
						}
					}
					// (08/12/2026, etude-rig-tripo-21, CRITERES_21 Z1) avec reperesDansLeVolume, l'os de torsion du bras
					// (source = le parent) ne prend aucun sommet a t < 0 (cote tronc) : le bras garde son poids.
					// (etude-rig-tripo-22) la marche de -21 ne reste que sous NK_RIG22_Z1_MARCHE=1 ; avant :
					// if (reperesDansLeVolume && !versSource && t < 0.f) { continue; }
					if (z1Marche && !versSource && t < 0.f) {
						continue;
					}
					float32 s = (t - t0) / (t1 - t0);
					s = s < 0.f ? 0.f : (s > 1.f ? 1.f : s);
					// (etude-rig-tripo-22) avant : const float32 part = versSource ? s : 1.f - s;
					float32 part = versSource ? s : 1.f - s;
					// (etude-rig-tripo-29, CRITERES_29 section 2ter) H4, NK_RIG29_TORSION=1 avec l'option : la rampe du twist du
					// bras devient 1 - L((s - 0,2) / 0,8) (MH : le twist garde 0,8 a 0,96 du bras a t 0,3-0,4 ; la rampe lineaire
					// 0,6 a 0,7 ; T90 tord le bras de 45 deg entre upperarm et twist : ce partage y fait le pli). Contre-epreuve
					// NK_RIG29_TORSION_MUT=1 : le sens oppose, 1 - L((s + 0,2) / 0,8).
					if (reperesDansLeVolume && !versSource) {
						const char *varTor = env::GetEnvVar("NK_RIG29_TORSION");
						if (varTor != nullptr && varTor[0] == '1') {
							const char *varTorMut = env::GetEnvVar("NK_RIG29_TORSION_MUT");
							const bool torMut = varTorMut != nullptr && varTorMut[0] == '1';
							float32 q = torMut ? (s + 0.2f) / 0.8f : (s - 0.2f) / 0.8f;
							q = q < 0.f ? 0.f : (q > 1.f ? 1.f : q);
							part = 1.f - q * q * (3.f - 2.f * q);
						}
					}
					// (08/12/2026, etude-rig-tripo-22, CRITERES_22) Z1 EN RAMPE : la part de l'os de torsion du bras va de 0
					// en t = 0 a pleine en t = 0,2, lissee (3u^2 - 2u^3, u = t / 0,2) ; le poids retire reste a l'os du bras
					// (le parent), jamais au tronc. Rien a t <= 0 : le sommet est laisse tel quel, comme la marche.
					if (z1 && !z1Marche && !versSource) {
						float32 u = t / 0.2f;
						if (u <= 0.f) {
							continue;
						}
						u = u > 1.f ? 1.f : u;
						part *= u * u * (3.f - 2.f * u);
					}
					// (etude-rig-tripo-26, CRITERES_26 DT) derriere la tete du bras (le personnage regarde +z, comme la regle D),
					// au niveau de la tete ou au-dessus, du cote du tronc jusqu'a t = 0,3 : le tronc (le parent de la clavicule)
					// recoit la fraction g de la part de l'os de torsion, g = 0,5 . (1 - L(0 ; 0,3 ; t)) . L(0 ; r ; h.z - z)
					// . L(h.y - r ; h.y - r/2 ; y), L le lissage 3u^2 - 2u^3, r le rayon du bras (rBr). Le bras garde sa part.
					if (dt && rBr > 0.f && troncDt >= 0) {
						const NkVec3f &pd = mesh.positions[v];
						auto lisseDt = [](float32 a, float32 c, float32 x) -> float32 {
							float32 q = (x - a) / (c - a);
							q = q < 0.f ? 0.f : (q > 1.f ? 1.f : q);
							return q * q * (3.f - 2.f * q);
						};
						const float32 g = 0.5f * (1.f - lisseDt(0.f, 0.3f, t)) * lisseDt(0.f, rBr, signeDt * (h.z - pd.z)) *
										  lisseDt(h.y - rBr, h.y - 0.5f * rBr, pd.y);
						if (g > 0.f) {
							weights.Set(v, p, w * (1.f - part));
							weights.Set(v, (int32)b, w * part * (1.f - g));
							weights.Set(v, troncDt, weights.Get(v, troncDt) + w * part * g);
							continue;
						}
					}
					weights.Set(v, p, w * (1.f - part));
					weights.Set(v, (int32)b, w * part);
				}
			}
			// (08/12/2026, etude-rig-tripo-34, PLAN_epaule_rig etape 5) le partage de l'os d'aide, APRES la rampe H4 (passe
			// commune ci-dessus) et AVANT le flanc et le lissage PL (qui lisse aussi sa colonne). Sans os d'aide : aucune ecriture.
			if (!aides.Empty()) {
				PartagerAide(mesh, armature, weights);
			}
			// (etude-rig-tripo-27, CRITERES_27 section 1) le lissage PL, avec l'option et NK_RIG27_PL=1 seulement, en dernier
			// (comme l'instrument, qui lissait les poids finis de P).
			// (etude-rig-tripo-28, CRITERES_28 section 2) H1, le flanc rendu au tronc, avec l'option et NK_RIG28_FLANC=1
			// seulement, AVANT le lissage PL (qui lisse les poids finis) ; NK_RIG28_FLANC_MUT=1 : la contre-epreuve.
			// (etude-rig-tripo-29, CRITERES_29 section 1) NK_RIG29_FLANC_APRES=1 : l'ordre inverse (PL puis flanc), pour que
			// le lissage n'etale plus ce que H1 rend au tronc. Sans cette variable, l'ordre de -28 (flanc puis PL), au bit.
			const char *varFlanc = env::GetEnvVar("NK_RIG28_FLANC");
			const char *varFlancMut = env::GetEnvVar("NK_RIG28_FLANC_MUT");
			const char *varFlancApres = env::GetEnvVar("NK_RIG29_FLANC_APRES");
			const bool flanc = reperesDansLeVolume && varFlanc != nullptr && varFlanc[0] == '1';
			const bool flancApres = varFlancApres != nullptr && varFlancApres[0] == '1';
			const bool flancMut = varFlancMut != nullptr && varFlancMut[0] == '1';
			// (etude-rig-tripo-33, CRITERES_33 section 2) NK_RIG33_BANDE=1 (avec NK_RIG27_PL=1) : la bande du flanc, calculee sur les
			// poids AVANT le flanc, est sortie du lissage PL. Sans elle : -32, au bit.
			const char *varBande33 = env::GetEnvVar("NK_RIG33_BANDE");
			const bool bande33 = reperesDansLeVolume && varBande33 != nullptr && varBande33[0] == '1';
			NkVector<float32> masque33;
			if (bande33) {
				masque33.Resize(mesh.VertexCount(), 0.f);
				RendreFlancAuTronc(mesh, armature, weights, false, nullptr, &masque33);
			}
			if (flanc && !flancApres) {
				RendreFlancAuTronc(mesh, armature, weights, flancMut);
			}
			const char *varPl = env::GetEnvVar("NK_RIG27_PL");
			const char *varPlMut = env::GetEnvVar("NK_RIG27_PL_MUT");
			if (reperesDansLeVolume && varPl != nullptr && varPl[0] == '1') {
				// (etude-rig-tripo-30, CRITERES_30 sections 2 et 3) NK_RIG30_PLANCHER=1 : le lissage ne retire pas de tronc
				// (plancher = le tronc du sommet avant le lissage ; NK_RIG30_DEMI=1, contre-epreuve de dose : la moitie) ;
				// NK_RIG30_FLANC=1 : le plafond du bras de H1 tenu DANS le lissage (NK_RIG29_FLANC_DEMI=1 : f / 2). Sans ces
				// variables : l'appel de -27, au bit. Avant :
				// LisserPoidsBras(mesh, armature, weights, (varPlMut != nullptr && varPlMut[0] == '1') ? 5u : 10u);
				const char *varPlancher = env::GetEnvVar("NK_RIG30_PLANCHER");
				const char *varDemi30 = env::GetEnvVar("NK_RIG30_DEMI");
				const char *varFlanc30 = env::GetEnvVar("NK_RIG30_FLANC");
				float32 doseTronc = 0.f;
				if (varPlancher != nullptr && varPlancher[0] == '1') {
					doseTronc = (varDemi30 != nullptr && varDemi30[0] == '1') ? 0.5f : 1.f;
				}
				const bool flanc30 = varFlanc30 != nullptr && varFlanc30[0] == '1';
				NkVector<float32> plafond30;
				if (flanc30) {
					plafond30.Resize(mesh.VertexCount(), 1.f);
					RendreFlancAuTronc(mesh, armature, weights, false, &plafond30);
				}
				// (etude-rig-tripo-32, CRITERES_32 section 1) NK_RIG32_PLANCHER_LISSE=n (1 a 9) : la reference du plancher lissee n
				// fois ; NK_RIG32_PLANCHER_MUT=1 : la contre-epreuve de sens (un plafond). Sans elles : l'appel de -30, au bit. Avant :
				// LisserPoidsBras(mesh, armature, weights, (varPlMut != nullptr && varPlMut[0] == '1') ? 5u : 10u,
				//				flanc30 ? &plafond30 : nullptr, doseTronc);
				const char *varLisse32 = env::GetEnvVar("NK_RIG32_PLANCHER_LISSE");
				const char *varMut32 = env::GetEnvVar("NK_RIG32_PLANCHER_MUT");
				uint32 passes32 = 0u;
				if (varLisse32 != nullptr && varLisse32[0] >= '1' && varLisse32[0] <= '9') {
					passes32 = (uint32)(varLisse32[0] - '0');
				}
				const bool mut32 = varMut32 != nullptr && varMut32[0] == '1';
				// (etude-rig-tripo-33) avant : LisserPoidsBras(mesh, armature, weights, (varPlMut != nullptr && varPlMut[0] == '1') ? 5u
				//							: 10u, flanc30 ? &plafond30 : nullptr, doseTronc, passes32, mut32);
				LisserPoidsBras(mesh, armature, weights, (varPlMut != nullptr && varPlMut[0] == '1') ? 5u : 10u,
								flanc30 ? &plafond30 : nullptr, doseTronc, passes32, mut32, bande33 ? &masque33 : nullptr);
			}
			if (flanc && flancApres) {
				RendreFlancAuTronc(mesh, armature, weights, flancMut);
			}
			return true;
		}

		// (08/12/2026, etude-rig-tripo-24, CRITERES_24 section 1) BANC D'INVARIANCE, variable d'etude seulement :
		// NK_RIG24_TOURNER_Y=90, 180 ou 270 pose les poids sur une COPIE du personnage tournee autour de y (le maillage et
		// le squelette ; rotation exacte : echange et signe des composantes x et z), puis rend au squelette sa position
		// (rotation inverse, exacte). Les poids, par sommet et par os, doivent etre ceux du personnage non tourne. Sans
		// la variable : PoserPoidsAuto, rien d'autre.
		static NkVec3f TournerY(const NkVec3f &p, int32 quarts) {
			switch (quarts & 3) {
				case 1:
					return NkVec3f{p.z, p.y, -p.x};
				case 2:
					return NkVec3f{-p.x, p.y, -p.z};
				case 3:
					return NkVec3f{-p.z, p.y, p.x};
				default:
					return p;
			}
		}

		static bool PoserPoidsAutoEtude(const NkSkinMesh &mesh, NkArmature &armature, NkSkinWeights &weights, NkAutoWeightMethod methode,
										NkAutoWeightReport *report, bool visibiliteInterieure, bool reperesDansLeVolume) {
			const char *varTourner = env::GetEnvVar("NK_RIG24_TOURNER_Y");
			int32 quarts = 0;
			if (varTourner != nullptr) {
				quarts = varTourner[0] == '9' ? 1 : (varTourner[0] == '1' ? 2 : (varTourner[0] == '2' ? 3 : 0));
			}
			if (quarts == 0) {
				return PoserPoidsAuto(mesh, armature, weights, methode, report, visibiliteInterieure, reperesDansLeVolume);
			}
			NkSkinMesh copie = mesh;
			for (uint32 v = 0; v < copie.VertexCount(); ++v) {
				copie.positions[v] = TournerY(copie.positions[v], quarts);
				copie.bmin = v == 0u ? copie.positions[v] : copie.bmin;
				copie.bmax = v == 0u ? copie.positions[v] : copie.bmax;
				copie.bmin.x = copie.positions[v].x < copie.bmin.x ? copie.positions[v].x : copie.bmin.x;
				copie.bmin.y = copie.positions[v].y < copie.bmin.y ? copie.positions[v].y : copie.bmin.y;
				copie.bmin.z = copie.positions[v].z < copie.bmin.z ? copie.positions[v].z : copie.bmin.z;
				copie.bmax.x = copie.positions[v].x > copie.bmax.x ? copie.positions[v].x : copie.bmax.x;
				copie.bmax.y = copie.positions[v].y > copie.bmax.y ? copie.positions[v].y : copie.bmax.y;
				copie.bmax.z = copie.positions[v].z > copie.bmax.z ? copie.positions[v].z : copie.bmax.z;
			}
			for (uint32 v = 0; v < (uint32)copie.normals.Size(); ++v) {
				copie.normals[v] = TournerY(copie.normals[v], quarts);
			}
			for (uint32 b = 0; b < (uint32)armature.bones.Size(); ++b) {
				armature.bones[b].head = TournerY(armature.bones[b].head, quarts);
				armature.bones[b].tail = TournerY(armature.bones[b].tail, quarts);
			}
			const bool ok = PoserPoidsAuto(copie, armature, weights, methode, report, visibiliteInterieure, reperesDansLeVolume);
			for (uint32 b = 0; b < (uint32)armature.bones.Size(); ++b) {
				armature.bones[b].head = TournerY(armature.bones[b].head, 4 - quarts);
				armature.bones[b].tail = TournerY(armature.bones[b].tail, 4 - quarts);
			}
			return ok;
		}

		bool NkRigDocument::BuildRig(NkRigTemplate t, bool poidsAuto, NkAutoWeightMethod methode, NkAutoWeightReport *report) {
			Begin("Rig automatique", NK_RigPart_Armature | NK_RigPart_Poids | NK_RigPart_Controles | NK_RigPart_Reperes);
			if (landmarks.Empty() || rigTemplate != t) {
				rigTemplate = t;
				NkAutoRigOptions o;
				o.reperesDansLeVolume = reperesDansLeVolume; // (etude-rig-tripo-20) faux par defaut : comme avant
				(void)NkRigDetectLandmarks(mesh, t, o, landmarks, nullptr);
			}
			NkAutoRigOptions opt;
			NkArmature neuve;
			if (!NkRigBuildArmature(t, landmarks, opt, neuve)) {
				Rendre(mUndo[(uint32)mUndo.Size() - 1u]);
				Cancel();
				return false;
			}
			// Des uid NEUFS : les os d'avant ne pretent pas leur identite (ni leurs pistes).
			const uint32 base = armature.nextUid;
			for (uint32 k = 0; k < neuve.Count(); ++k) {
				neuve.bones[k].uid = base + k;
			}
			neuve.nextUid = base + neuve.Count();
			armature = neuve;
			NkRigGenerateControls(t, armature, controls);
			weights.Resize(mesh.VertexCount());
			for (uint32 v = 0; v < weights.VertexCount(); ++v) {
				NkSkinInfluence *s = weights.Of(v);
				for (uint32 k = 0; k < NkSkinWeights::kSlots; ++k) {
					s[k] = NkSkinInfluence{};
				}
			}
			if (poidsAuto) {
				NkAutoWeightOptions wo;
				wo.method = methode;
				// (08/12/2026, etude-rig-tripo-9) L'appel direct ci-dessous laissait les os de torsion entrer dans
				// la methode et sautait la passe s(t) : le rig du panneau n'etait pas celui d'AutoWeights (torsion
				// totale 453,9 contre 537,0, banc-rig de -8). Garde pour la seule contre-epreuve
				// NK_RIG_BUILDRIG_SANS_TORSION=1 (CRITERES_9, U3) ; le chemin normal est PoserPoidsAuto.
				const char *ancien = env::GetEnvVar("NK_RIG_BUILDRIG_SANS_TORSION");
				if (ancien != nullptr && ancien[0] == '1') {
					(void)NkAutoWeights(mesh, armature, wo, weights, report);
				} else {
					// (08/12/2026, etude-rig-tripo-19) l'option du document passe aussi :
					// (void)PoserPoidsAuto(mesh, armature, weights, methode, report);
					// (void)PoserPoidsAuto(mesh, armature, weights, methode, report, poidsVisibiliteInterieure);
					// (etude-rig-tripo-21) et l'option des reperes, pour Z1 et Z2 :
					// (etude-rig-tripo-24) avant : (void)PoserPoidsAuto(... memes arguments) ; l'etude passe par le banc d'invariance.
					(void)PoserPoidsAutoEtude(mesh, armature, weights, methode, report, poidsVisibiliteInterieure, reperesDansLeVolume);
				}
			}
			Touch(NK_RigPart_Armature | NK_RigPart_Poids | NK_RigPart_Controles | NK_RigPart_Reperes);
			return true;
		}

		void NkRigDocument::ImportJoints(const NkMat4f *world, const int32 *parent, const NkString *names, uint32 n) {
			armature = NkArmature::FromJoints(world, parent, names, n);
			Touch(NK_RigPart_Armature);
		}

		uint32 NkRigDocument::GenerateControls(NkRigTemplate t) {
			NkVector<NkRigControl> neufs;
			NkRigGenerateControls(t, armature, neufs);
			if (neufs.Empty()) {
				return 0;
			}
			Begin("Controles du gabarit", NK_RigPart_Controles);
			controls = neufs;
			Touch(NK_RigPart_Controles);
			return (uint32)controls.Size();
		}

		// =====================================================================
		// LA PEAU
		// =====================================================================
		bool NkRigDocument::AutoWeights(NkAutoWeightMethod methode, NkAutoWeightReport *report) {
			Begin("Poids automatiques", NK_RigPart_Poids);
			// (08/12/2026, etude-rig-tripo-9) Le corps d'ici (os de torsion hors de la methode, puis passe s(t))
			// a ete DEPLACE, inchange, dans PoserPoidsAuto (plus haut) : BuildRig passe desormais par lui aussi.
			// (08/12/2026, etude-rig-tripo-19) l'option du document passe aussi :
			// if (!PoserPoidsAuto(mesh, armature, weights, methode, report)) {
			// if (!PoserPoidsAuto(mesh, armature, weights, methode, report, poidsVisibiliteInterieure)) {
			// (etude-rig-tripo-21) et l'option des reperes, pour Z1 et Z2 :
			// (etude-rig-tripo-24) avant : if (!PoserPoidsAuto(... memes arguments)) { ; le banc d'invariance.
			if (!PoserPoidsAutoEtude(mesh, armature, weights, methode, report, poidsVisibiliteInterieure, reperesDansLeVolume)) {
				Cancel();
				return false;
			}
			Touch(NK_RigPart_Poids);
			return true;
		}

		void NkRigDocument::BeginStroke(const char *label) {
			if (mTrait) {
				return;
			}
			Begin(label, NK_RigPart_Poids);
			mTrait = true;
			mTraitChanges = 0;
		}

		uint32 NkRigDocument::Dab(int32 bone, const NkWeightBrush &brush, const uint32 *verts, const float32 *factors, uint32 n) {
			if (!mTrait) {
				BeginStroke();
			}
			NkWeightBrush b = brush;
			b.symmetryX = brush.symmetryX;
			const uint32 c = NkApplyBrush(weights, mesh, armature, bone, b, verts, factors, n);
			mTraitChanges += c;
			if (c > 0) {
				Touch(NK_RigPart_Poids);
			}
			return c;
		}

		void NkRigDocument::EndStroke() {
			if (!mTrait) {
				return;
			}
			mTrait = false;
			if (mTraitChanges == 0) {
				Cancel();
			}
		}

		bool NkRigDocument::SetVertexWeight(uint32 v, int32 bone, float32 w, bool normaliser) {
			if (v >= weights.VertexCount() || bone < 0 || (uint32)bone >= armature.Count()) {
				return false;
			}
			Begin("Poids d'un sommet", NK_RigPart_Poids);
			NkWeightBrush b;
			b.mode = NkBrushMode::NK_BrushMode_Remplacer;
			b.value = w;
			b.strength = 1.f;
			b.autoNormalize = normaliser;
			const float32 un = 1.f;
			(void)NkApplyBrush(weights, mesh, armature, bone, b, &v, &un, 1);
			Touch(NK_RigPart_Poids);
			return true;
		}

		void NkRigDocument::NormalizeWeights() {
			Begin("Normaliser les poids", NK_RigPart_Poids);
			weights.NormalizeAll();
			Touch(NK_RigPart_Poids);
		}

		void NkRigDocument::LimitWeights(uint32 n) {
			Begin("Limiter les influences", NK_RigPart_Poids);
			weights.LimitAll(n);
			Touch(NK_RigPart_Poids);
		}

		uint32 NkRigDocument::PruneWeights(float32 seuil) {
			Begin("Nettoyer les poids", NK_RigPart_Poids);
			const uint32 r = weights.Prune(seuil);
			if (r == 0) {
				Cancel();
				return 0;
			}
			Touch(NK_RigPart_Poids);
			return r;
		}

		uint32 NkRigDocument::MirrorWeights(bool depuisGauche) {
			Begin("Poids en miroir", NK_RigPart_Poids);
			const uint32 r = weights.MirrorX(mesh, armature, depuisGauche);
			if (r == 0) {
				Cancel();
				return 0;
			}
			Touch(NK_RigPart_Poids);
			return r;
		}

		// =====================================================================
		// LES FORMES
		// =====================================================================
		int32 NkRigDocument::AddShape(const char *name) {
			Begin("Nouvelle forme", NK_RigPart_Formes);
			const int32 k = shapes.AddFromBasis(name);
			if (k < 0) {
				Cancel();
				return -1;
			}
			Touch(NK_RigPart_Formes);
			return k;
		}

		int32 NkRigDocument::AddShapeFromPositions(const char *name, const NkVec3f *pos, uint32 n) {
			Begin("Forme depuis la pose", NK_RigPart_Formes);
			const int32 k = shapes.AddFromPositions(name, pos, n);
			if (k < 0) {
				Cancel();
				return -1;
			}
			Touch(NK_RigPart_Formes);
			return k;
		}

		int32 NkRigDocument::AddShapeFromMix(const char *name) {
			Begin("Forme depuis le melange", NK_RigPart_Formes);
			const int32 k = shapes.AddFromMix(name);
			if (k < 0) {
				Cancel();
				return -1;
			}
			Touch(NK_RigPart_Formes);
			return k;
		}

		bool NkRigDocument::RemoveShape(uint32 k) {
			if (k == 0 || k >= shapes.Count()) {
				return false;
			}
			Begin("Supprimer une forme", NK_RigPart_Formes);
			shapes.Remove(k);
			Touch(NK_RigPart_Formes);
			return true;
		}

		NkString NkRigDocument::RenameShape(uint32 k, const char *name) {
			if (k >= shapes.Count() || name == nullptr || name[0] == '\0') {
				return NkString();
			}
			Begin("Renommer une forme", NK_RigPart_Formes);
			const NkString r = shapes.Rename(k, name);
			Touch(NK_RigPart_Formes);
			return r;
		}

		void NkRigDocument::SetShapeValue(uint32 k, float32 v) {
			if (k == 0 || k >= shapes.Count()) {
				return;
			}
			Begin("Valeur d'une forme", NK_RigPart_Formes, 0x10000u + k);
			shapes.SetValue(k, v);
			Touch(NK_RigPart_Formes);
		}

		bool NkRigDocument::SetShapeRelative(uint32 k, int32 r) {
			if (k == 0 || k >= shapes.Count() || r < 0 || (uint32)r >= shapes.Count() || r == (int32)k) {
				return false;
			}
			Begin("Forme relative", NK_RigPart_Formes);
			shapes.keys[k].relativeTo = r;
			Touch(NK_RigPart_Formes);
			return true;
		}

		bool NkRigDocument::SetShapeDriver(uint32 k, const NkShapeDriver &d) {
			if (k == 0 || k >= shapes.Count()) {
				return false;
			}
			Begin("Pilote d'une forme", NK_RigPart_Formes);
			shapes.keys[k].driver = d;
			Touch(NK_RigPart_Formes);
			return true;
		}

		void NkRigDocument::MoveShapeVertices(uint32 k, const uint32 *verts, const float32 *factors, uint32 n, const NkVec3f &delta, uint32 fusion) {
			if (k >= shapes.Count() || n == 0) {
				return;
			}
			Begin("Sculpter une forme", NK_RigPart_Formes, fusion);
			shapes.MoveVertices(k, verts, factors, n, delta, symetrie, &mesh.mirror);
			Touch(NK_RigPart_Formes);
		}

		void NkRigDocument::SculptShape(uint32 k, NkShapeBrush brush, const uint32 *verts, const float32 *factors, uint32 n, float32 amount,
										uint32 fusion) {
			if (k == 0 || k >= shapes.Count() || n == 0) {
				return;
			}
			Begin("Sculpter une forme", NK_RigPart_Formes, fusion);
			shapes.SculptVertices(k, brush, verts, factors, n, amount, mesh, symetrie);
			Touch(NK_RigPart_Formes);
		}

		void NkRigDocument::LockBoneWeights(uint32 bone, bool on) {
			if (bone >= armature.Count() || weights.Locked((int32)bone) == on) {
				return;
			}
			Begin(on ? "Verrouiller les poids d'un os" : "Deverrouiller les poids d'un os", NK_RigPart_Poids);
			weights.Lock((int32)bone, on);
			Touch(NK_RigPart_Poids);
		}

		uint32 NkRigDocument::WeightValues(int32 bone, const uint32 *verts, const float32 *values, uint32 n, float32 force,
										   const NkWeightBrush &brush) {
			if (bone < 0 || (uint32)bone >= armature.Count() || n == 0) {
				return 0;
			}
			Begin("Degrade de poids", NK_RigPart_Poids);
			NkWeightBrush b = brush;
			b.symmetryX = symetrie;
			const uint32 c = NkApplyWeightValues(weights, mesh, armature, bone, b, verts, values, n, force);
			if (c == 0) {
				Cancel();
				return 0;
			}
			Touch(NK_RigPart_Poids);
			return c;
		}

		int32 NkRigDocument::MirrorShape(uint32 k) {
			if (k == 0 || k >= shapes.Count()) {
				return -1;
			}
			Begin("Forme en miroir", NK_RigPart_Formes);
			const int32 j = shapes.Mirror(k, mesh.mirror);
			if (j < 0) {
				Cancel();
				return -1;
			}
			Touch(NK_RigPart_Formes);
			return j;
		}

		const char *const *NkRigDocument::FaceShapeNames(uint32 &n) {
			static const char *const kNoms[] = {"machoire_ouverte", "sourire", "joues_gonflees", "sourcils_leves",
												"clin_oeil.L", "clin_oeil.R", "levres_pincees"};
			n = (uint32)(sizeof(kNoms) / sizeof(kNoms[0]));
			return kNoms;
		}

		namespace {
			/// Une bosse lisse : 1 au centre, 0 a +/- `demi`.
			float32 Bosse(float32 t, float32 c, float32 demi) {
				const float32 u = (t - c) / demi;
				const float32 a = 1.f - u * u;
				return a > 0.f ? a * a : 0.f;
			}
			float32 Rampe(float32 t, float32 a, float32 b) {
				float32 u = (t - a) / (b - a);
				u = u < 0.f ? 0.f : (u > 1.f ? 1.f : u);
				return u * u * (3.f - 2.f * u);
			}
		} // namespace

		uint32 NkRigDocument::AddFaceShapes(const NkVector<NkString> &noms, NkString *pourquoi) {
			// LA TETE : l'os « head », sinon les reperes menton / sommet.
			NkVec3f base, haut;
			const int32 tete = armature.Find("head");
			if (tete >= 0) {
				base = armature.bones[(uint32)tete].head;
				haut = armature.bones[(uint32)tete].tail;
			} else if (NkRigFindLandmark(landmarks, "menton") >= 0 && NkRigFindLandmark(landmarks, "sommet_tete") >= 0) {
				base = landmarks[(uint32)NkRigFindLandmark(landmarks, "menton")].position;
				haut = landmarks[(uint32)NkRigFindLandmark(landmarks, "sommet_tete")].position;
			} else {
				if (pourquoi != nullptr) {
					*pourquoi = NkString("aucune tete reperee : il faut un os « head » ou les reperes « menton » et « sommet_tete »");
				}
				return 0;
			}
			const float32 H = Dist(base, haut);
			if (!(H > 1e-5f) || shapes.VertexCount() == 0) {
				if (pourquoi != nullptr) {
					*pourquoi = NkString("tete degeneree ou maillage vide");
				}
				return 0;
			}
			const NkVec3f c = Lerp(base, haut, 0.42f);
			NkVector<uint32> zone;
			// Une COPIE : les formes ajoutees plus bas reallouent le tableau des formes.
			const NkVector<NkVec3f> b0 = shapes.keys[0].positions;
			for (uint32 v = 0; v < (uint32)b0.Size(); ++v) {
				if (Dist(b0[v], c) < H * 0.75f && b0[v].y > base.y - 0.08f * H) {
					zone.PushBack(v);
				}
			}
			if (zone.Empty()) {
				if (pourquoi != nullptr) {
					*pourquoi = NkString("aucun sommet dans la tete");
				}
				return 0;
			}
			Begin("Formes de visage", NK_RigPart_Formes);
			uint32 creees = 0;
			for (uint32 n = 0; n < (uint32)noms.Size(); ++n) {
				const NkString &nom = noms[n];
				uint32 nb = 0;
				const char *const *kNoms = FaceShapeNames(nb);
				bool connu = false;
				for (uint32 q = 0; q < nb; ++q) {
					connu = connu || nom == NkString(kNoms[q]);
				}
				if (!connu) {
					continue;
				}
				const int32 k = shapes.AddFromBasis(nom.CStr());
				if (k < 0) {
					continue;
				}
				NkVector<NkVec3f> &p = shapes.keys[(uint32)k].positions;
				for (uint32 z = 0; z < (uint32)zone.Size(); ++z) {
					const uint32 v = zone[z];
					const NkVec3f u = Mul(Sub(b0[v], c), 1.f / H);
					const float32 devant = Rampe(u.z, -0.05f, 0.25f);
					const float32 sx = u.x >= 0.f ? 1.f : -1.f;
					NkVec3f d = V(0.f, 0.f, 0.f);
					if (nom == NkString("machoire_ouverte")) {
						const float32 w = Rampe(-u.y, 0.02f, 0.3f) * Bosse(u.x, 0.f, 0.5f) * (0.35f + 0.65f * devant);
						d = V(0.f, -0.12f * w, -0.03f * w);
					} else if (nom == NkString("sourire")) {
						const float32 w = Bosse(u.y, -0.2f, 0.14f) * Bosse(std::fabs(u.x), 0.22f, 0.16f) * devant;
						d = V(sx * 0.02f * w, 0.035f * w, -0.015f * w);
					} else if (nom == NkString("joues_gonflees")) {
						const float32 w = Bosse(u.y, -0.08f, 0.2f) * Bosse(std::fabs(u.x), 0.32f, 0.2f) * Rampe(u.z, -0.25f, 0.1f);
						d = V(sx * 0.045f * w, 0.f, 0.015f * w);
					} else if (nom == NkString("sourcils_leves")) {
						const float32 w = Bosse(u.y, 0.2f, 0.12f) * Bosse(u.x, 0.f, 0.38f) * devant;
						d = V(0.f, 0.04f * w, 0.005f * w);
					} else if (nom == NkString("clin_oeil.L") || nom == NkString("clin_oeil.R")) {
						const float32 cote = nom == NkString("clin_oeil.L") ? 1.f : -1.f;
						const float32 w = Bosse(u.y, 0.08f, 0.1f) * Bosse(u.x * cote, 0.18f, 0.13f) * devant;
						d = V(0.f, -0.03f * w, -0.02f * w);
					} else if (nom == NkString("levres_pincees")) {
						const float32 w = Bosse(u.y, -0.2f, 0.1f) * Bosse(u.x, 0.f, 0.18f) * devant;
						d = V(-u.x * 0.25f * w, -(u.y + 0.2f) * 0.3f * w, -0.025f * w);
					}
					p[v] = Add(p[v], Mul(d, H));
				}
				++creees;
			}
			if (creees == 0) {
				Cancel();
				if (pourquoi != nullptr) {
					*pourquoi = NkString("aucun nom de forme reconnu");
				}
				return 0;
			}
			Touch(NK_RigPart_Formes);
			return creees;
		}

	} // namespace anim
} // namespace nkentseu
