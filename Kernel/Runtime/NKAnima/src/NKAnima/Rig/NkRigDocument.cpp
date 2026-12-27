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
			constexpr uint32 kHistoryMax = 128;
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
			Touch(NK_RigPart_All);
		}

		// =====================================================================
		// L'ANNULATION
		// =====================================================================
		NkRigDocument::Photo NkRigDocument::Capture(const char *label, uint32 parts) const {
			Photo p;
			p.label = NkString(label != nullptr ? label : "");
			p.parts = parts;
			if (parts & NK_RigPart_Armature) {
				p.armature = armature;
			}
			if (parts & NK_RigPart_Weights) {
				p.weights = weights;
			}
			if (parts & NK_RigPart_Shapes) {
				p.shapes = shapes;
			}
			if (parts & NK_RigPart_Landmarks) {
				p.landmarks = landmarks;
				p.rigTemplate = rigTemplate;
			}
			if (parts & NK_RigPart_Controls) {
				p.controls = controls;
			}
			return p;
		}

		void NkRigDocument::Restore(const Photo &p) {
			if (p.parts & NK_RigPart_Armature) {
				// L'uid suivant ne RECULE jamais : un os cree apres l'annulation ne doit pas
				// reprendre l'identite d'un os annule (ses pistes d'animation la portent).
				const uint32 next = armature.nextUid;
				armature = p.armature;
				armature.nextUid = next > armature.nextUid ? next : armature.nextUid;
			}
			if (p.parts & NK_RigPart_Weights) {
				weights = p.weights;
			}
			if (p.parts & NK_RigPart_Shapes) {
				shapes = p.shapes;
			}
			if (p.parts & NK_RigPart_Landmarks) {
				landmarks = p.landmarks;
				rigTemplate = p.rigTemplate;
			}
			if (p.parts & NK_RigPart_Controls) {
				controls = p.controls;
			}
		}

		void NkRigDocument::Begin(const char *label, uint32 parts, uint32 fusion) {
			if (fusion != 0 && fusion == mFusion && !mUndo.Empty() && (mUndo[(uint32)mUndo.Size() - 1u].parts & parts) == parts) {
				return; // le geste continue : la photo d'avant son debut suffit
			}
			mUndo.PushBack(Capture(label, parts));
			mRedo.Clear();
			mFusion = fusion;
			if (mUndo.Size() > kHistoryMax) {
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
			if (mUndo.Empty() || mStroke) {
				return false;
			}
			const Photo p = mUndo[(uint32)mUndo.Size() - 1u];
			mRedo.PushBack(Capture(p.label.CStr(), p.parts));
			Restore(p);
			mUndo.PopBack();
			mFusion = 0;
			Touch(p.parts);
			return true;
		}

		bool NkRigDocument::Redo() {
			if (mRedo.Empty() || mStroke) {
				return false;
			}
			const Photo p = mRedo[(uint32)mRedo.Size() - 1u];
			mUndo.PushBack(Capture(p.label.CStr(), p.parts));
			Restore(p);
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
			if (i >= 0 && symmetry && armature.Side((uint32)i) != NkBoneSide::NK_BoneSide_Center) {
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
			if (k >= 0 && symmetry && armature.Side((uint32)k) != NkBoneSide::NK_BoneSide_Center) {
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
			const NkString mirror = symmetry && MirrorBone(i) >= 0 ? armature.bones[(uint32)MirrorBone(i)].name : NkString();
			if (!armature.Subdivide(i, cuts)) {
				Cancel();
				return false;
			}
			if (!mirror.Empty()) {
				const int32 m = armature.Find(mirror.CStr());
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
			Begin("Supprimer un os", NK_RigPart_Armature | NK_RigPart_Weights | NK_RigPart_Controls);
			const NkString mirror = symmetry && MirrorBone(i) >= 0 ? armature.bones[(uint32)MirrorBone(i)].name : NkString();
			auto RemoveBone = [&](uint32 b) {
				NkVector<int32> heirs;
				heirs.Resize(armature.Count(), -1);
				for (uint32 k = 0; k < armature.Count(); ++k) {
					heirs[k] = armature.bones[k].parent;
				}
				NkVector<int32> remap;
				armature.Remove(b, &remap);
				weights.RemapBones(remap, heirs);
				// Les controles : indices remappes, un controle qui perd un os disparait.
				for (uint32 c = 0; c < (uint32)controls.Size();) {
					bool lost = false;
					for (uint32 k = 0; k < (uint32)controls[c].chain.Size(); ++k) {
						const int32 o = controls[c].chain[k];
						const int32 n = (o >= 0 && (uint32)o < (uint32)remap.Size()) ? remap[(uint32)o] : -1;
						lost = lost || n < 0;
						controls[c].chain[k] = n;
					}
					if (lost) {
						controls.RemoveAt(c);
					} else {
						++c;
					}
				}
			};
			RemoveBone(i);
			if (!mirror.Empty()) {
				const int32 m = armature.Find(mirror.CStr());
				if (m >= 0) {
					RemoveBone((uint32)m);
				}
			}
			Touch(NK_RigPart_Armature | NK_RigPart_Weights | NK_RigPart_Controls);
			return true;
		}

		void NkRigDocument::MoveHead(uint32 i, const NkVec3f &p, uint32 fusion) {
			if (i >= armature.Count()) {
				return;
			}
			Begin("Deplacer la tete d'un os", NK_RigPart_Armature, fusion);
			armature.SetHead(i, p);
			const int32 m = symmetry ? MirrorBone(i) : -1;
			if (m >= 0) {
				armature.SetHead((uint32)m, MirrorX(p));
			}
			Touch(NK_RigPart_Armature);
		}

		void NkRigDocument::MoveTail(uint32 i, const NkVec3f &p, uint32 fusion) {
			if (i >= armature.Count()) {
				return;
			}
			Begin("Deplacer la queue d'un os", NK_RigPart_Armature, fusion);
			armature.SetTail(i, p);
			const int32 m = symmetry ? MirrorBone(i) : -1;
			if (m >= 0) {
				armature.SetTail((uint32)m, MirrorX(p));
			}
			Touch(NK_RigPart_Armature);
		}

		void NkRigDocument::TranslateBone(uint32 i, const NkVec3f &d, uint32 fusion) {
			if (i >= armature.Count()) {
				return;
			}
			Begin("Deplacer un os", NK_RigPart_Armature, fusion);
			armature.Translate(i, d);
			const int32 m = symmetry ? MirrorBone(i) : -1;
			if (m >= 0) {
				armature.Translate((uint32)m, MirrorX(d));
			}
			Touch(NK_RigPart_Armature);
		}

		void NkRigDocument::SetRoll(uint32 i, float32 r, uint32 fusion) {
			if (i >= armature.Count()) {
				return;
			}
			Begin("Roulis d'un os", NK_RigPart_Armature, fusion);
			armature.SetRoll(i, r);
			const int32 m = symmetry ? MirrorBone(i) : -1;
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
			const int32 m = symmetry ? MirrorBone(i) : -1;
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
				if (k != i && armature.IsAncestor(i, k) && armature.Side(k) != NkBoneSide::NK_BoneSide_Center) {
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
			uint32 doneCount = 0;
			// Dans l'ordre des parents : le miroir d'un enfant trouve celui de son parent.
			NkVector<uint32> order;
			armature.Topo(order);
			for (uint32 o = 0; o < (uint32)order.Size(); ++o) {
				const uint32 k = order[o];
				if (k < n && armature.Side(k) == NkBoneSide::NK_BoneSide_Left && armature.Symmetrize(k) >= 0) {
					++doneCount;
				}
			}
			if (doneCount == 0) {
				Cancel();
				return 0;
			}
			Touch(NK_RigPart_Armature);
			return doneCount;
		}

		// =====================================================================
		// LE RIG AUTOMATIQUE
		// =====================================================================
		bool NkRigDocument::DetectLandmarks(NkRigTemplate t, NkAutoRigReport *report) {
			Begin("Detecter les reperes", NK_RigPart_Landmarks);
			rigTemplate = t;
			NkAutoRigOptions opt;
			opt.landmarksInsideVolume = landmarksInsideVolume; // (etude-rig-tripo-20) faux par defaut : comme avant
			const bool ok = NkRigDetectLandmarks(mesh, t, opt, landmarks, report);
			Touch(NK_RigPart_Landmarks);
			return ok;
		}

		bool NkRigDocument::MoveLandmark(const char *id, const NkVec3f &p, uint32 fusion) {
			if (NkRigFindLandmark(landmarks, id) < 0) {
				return false;
			}
			Begin("Deplacer un repere", NK_RigPart_Landmarks, fusion);
			(void)NkRigMoveLandmark(landmarks, id, p, symmetry);
			Touch(NK_RigPart_Landmarks);
			return true;
		}

		// (08/12/2026, etude-rig-tripo-9) UN SEUL CHEMIN DES POIDS AUTOMATIQUES (CRITERES_9, U). Ce corps etait
		// celui de NkRigDocument::AutoWeights (etude-rig-tripo-6) ; BuildRig appelait NkAutoWeights directement,
		// les os de torsion entraient alors dans la methode et la passe s(t) n'avait pas lieu. Les deux passent
		// desormais par ici. Ne touche ni a l'annulation (Begin, Cancel, Touch) : c'est l'affaire de l'appelant.
		// (08/12/2026, etude-rig-tripo-21, CRITERES_21 Z2) Avec landmarksInsideVolume seulement : la clavicule (shoulder.X)
		// ne garde que le haut du buste de son cote. Au-dela du milieu (x de la tete de son parent, chest) ou sous
		// ymin = S.y - r (S, tete de upperarm.X ; r, rayon du bras a sa racine : distance moyenne a l'axe du bras des
		// sommets dont le poids du bras est >= 0,5 et dont t est dans [0,25 ; 0,5]), son poids passe a son parent.
		// Sous l'aisselle, c'est le flanc. Appelee AVANT la passe de torsion : le poids du bras est encore entier.
		// (08/12/2026, etude-rig-tripo-23, CRITERES_23 section 6) REGLE D, le parametre dos : derriere le segment de la
		// clavicule (z du sommet sous celui du point du segment a tc borne a [0 ; 1], tc projection sur le segment, 0 sa
		// tete, 1 sa queue ; le personnage regarde +z), elle ne garde que w.tc : rien au milieu du dos (MakeHuman CC0 y
		// donne 0,00 a 0,02 a la clavicule), tout a l'epaule ; le reste va a son parent. Avant :
		// static void ClampClavicles(const NkSkinMesh &mesh, const NkArmature &armature, NkSkinWeights &weights) {
		// (08/12/2026, etude-rig-tripo-24, CRITERES_24 section 1) L'AVANT TIRE DU SQUELETTE, plus d'axe en dur : le cote
		// (lat) est l'horizontale de upperarm.R -> upperarm.L ; l'avant est lat x y (la gauche du personnage a +x et le haut
		// a +y donnent +z). Le haut reste y (le personnage debout). Sans les deux bras : les anciens axes (+x, +z). La
		// variable d'etude NK_RIG24_AXES_FIXES=1 rend les anciens axes (la contre-epreuve sur une copie tournee).
		static void CharacterAxes(const NkArmature &armature, NkVec3f &lat, NkVec3f &forward) {
			lat = NkVec3f{1.f, 0.f, 0.f};
			forward = NkVec3f{0.f, 0.f, 1.f};
			const char *varFixed = env::GetEnvVar("NK_RIG24_AXES_FIXES");
			if (varFixed != nullptr && varFixed[0] == '1') {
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
			forward = NkVec3f{-lat.z, 0.f, lat.x};
		}

		static void ClampClavicles(const NkSkinMesh &mesh, const NkArmature &armature, NkSkinWeights &weights, bool back) {
			NkVec3f lat, forward;
			CharacterAxes(armature, lat, forward); // (etude-rig-tripo-24)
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
				float32 sum = 0.f;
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
					sum += Len(Sub(q, Mul(d, t)));
					++n;
				}
				if (n == 0u) {
					continue;
				}
				const float32 ymin = s0.y - sum / (float32)n;
				// (etude-rig-tripo-24) avant : le milieu en x, const float32 xc = ...head.x ; signe = s0.x - xc >= 0.f ? 1.f : -1.f ;
				// et le test (p.x - xc) * signe < 0.f. Desormais le cote lat du squelette (le meme test si lat vaut +x).
				const NkVec3f pc = armature.bones[(uint32)parent].head;
				const float32 sign = Dot(Sub(s0, pc), lat) >= 0.f ? 1.f : -1.f;
				for (uint32 v = 0; v < mesh.VertexCount(); ++v) {
					const float32 w = weights.Get(v, sh);
					if (w <= 0.f) {
						continue;
					}
					const NkVec3f &p = mesh.positions[v];
					if (Dot(Sub(p, pc), lat) * sign < 0.f || p.y < ymin) {
						weights.Set(v, sh, 0.f);
						weights.Set(v, parent, weights.Get(v, parent) + w);
					}
				}
				if (!back) {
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
					if (Dot(Sub(p, Add(a, Mul(dd, u))), forward) >= 0.f) {
						continue; // devant le segment : inchange
					}
					weights.Set(v, sh, w * u);
					weights.Set(v, parent, weights.Get(v, parent) + w * (1.f - u));
				}
			}
		}

		// (08/12/2026, etude-rig-tripo-19, D8) un parametre de plus, innerVisibility (l'option du document) :
		// static bool ApplyAutoWeights(const NkSkinMesh &mesh, NkArmature &armature, NkSkinWeights &weights, NkAutoWeightMethod methode,
		//						   NkAutoWeightReport *report) {
		// (08/12/2026, etude-rig-tripo-21) et landmarksInsideVolume (l'option de -20) pour les regles Z1 et Z2 de CRITERES_21 :
		// static bool ApplyAutoWeights(const NkSkinMesh &mesh, NkArmature &armature, NkSkinWeights &weights, NkAutoWeightMethod methode,
		//						   NkAutoWeightReport *report, bool innerVisibility) {
		// (08/12/2026, etude-rig-tripo-27, CRITERES_27 section 1) LE LISSAGE PL, variable d'etude : avec l'option seulement,
		// NK_RIG27_PL=1 l'allume (eteint par defaut : P reste e667b684 au bit). C'est lisser() de forme26.py, porte tel quel :
		// pour chaque bras (upperarm.L, upperarm.R), les sommets a distance de la tete <= 0,9 . longueur du bras ; k
		// iterations de Jacobi M <- 0,5 M + 0,5 (somme des voisins / degre), voisins = aretes uniques des triangles par
		// indice, les voisins hors zone restant fixes ; puis la somme ramenee a 1, les kSlots plus forts gardes. Mesure de
		// -26 (instrument) : F2 et F2b VERTS en T90 et au bras leve. k = 10 ; NK_RIG27_PL_MUT=1 (contre-epreuve) : k = 5.
		// (etude-rig-tripo-30, CRITERES_30 sections 2 et 3) deux parametres de plus, les bornes tenues A CHAQUE iteration :
		// armCeiling (par sommet, la part du bras <= plafond, l'excedent au tronc du cote) et trunkDose (le tronc du sommet
		// >= dose . son tronc avant le lissage). nullptr et 0 : le lissage de -27, au bit. Avant :
		// static void SmoothArmWeights(const NkSkinMesh &mesh, NkArmature &armature, NkSkinWeights &weights, uint32 iterations) {
		// (etude-rig-tripo-32, CRITERES_32 section 1) deux parametres de plus : floorPasses (la reference du plancher est le
		// tronc LISSE par floorPasses passes du meme operateur, au lieu du tronc brut de P qui faisait des dents) et
		// floorLevelInverse (contre-epreuve de sens : la reference devient un plafond du tronc). 0 et false : -30, au bit. Avant :
		// static void SmoothArmWeights(const NkSkinMesh &mesh, NkArmature &armature, NkSkinWeights &weights, uint32 iterations,
		//							const NkVector<float32> *armCeiling = nullptr, float32 trunkDose = 0.f) {
		// (etude-rig-tripo-33, CRITERES_33 section 2) un parametre de plus, smoothingExclusion (nullptr : -32, au bit) : un sommet marque
		// (> 0) n'entre pas dans la zone ; il n'est pas lisse et reste un voisin fixe. Avant :
		// static void SmoothArmWeights(const NkSkinMesh &mesh, NkArmature &armature, NkSkinWeights &weights, uint32 iterations,
		//							const NkVector<float32> *armCeiling = nullptr, float32 trunkDose = 0.f,
		//							uint32 floorPasses = 0u, bool floorLevelInverse = false) {
		static void SmoothArmWeights(const NkSkinMesh &mesh, NkArmature &armature, NkSkinWeights &weights, uint32 iterations,
									const NkVector<float32> *armCeiling = nullptr, float32 trunkDose = 0.f,
									uint32 floorPasses = 0u, bool floorLevelInverse = false,
									const NkVector<float32> *smoothingExclusion = nullptr) {
			const uint32 nv = mesh.VertexCount();
			const uint32 count = (uint32)armature.bones.Size();
			const uint32 nt = (uint32)mesh.indices.Size() / 3u;
			if (nv == 0u || count == 0u || weights.VertexCount() != nv) {
				return;
			}
			// les voisins par indice : chaque coin d'un triangle donne deux aretes orientees, puis sans doublon par sommet
			NkVector<uint32> start;
			start.Resize(nv + 1u, 0u);
			for (uint32 f = 0; f < nt; ++f) {
				const uint32 *tr = mesh.indices.Data() + 3u * f;
				if (tr[0] >= nv || tr[1] >= nv || tr[2] >= nv) {
					continue;
				}
				for (uint32 c = 0; c < 3u; ++c) {
					start[tr[c] + 1u] += 2u;
				}
			}
			for (uint32 v = 0; v < nv; ++v) {
				start[v + 1u] += start[v];
			}
			NkVector<uint32> neighbors;
			neighbors.Resize(start[nv] > 0u ? start[nv] : 1u, 0u);
			NkVector<uint32> filled;
			filled.Resize(nv, 0u);
			for (uint32 f = 0; f < nt; ++f) {
				const uint32 *tr = mesh.indices.Data() + 3u * f;
				if (tr[0] >= nv || tr[1] >= nv || tr[2] >= nv) {
					continue;
				}
				for (uint32 c = 0; c < 3u; ++c) {
					const uint32 a = tr[c];
					neighbors[start[a] + filled[a]] = tr[(c + 1u) % 3u];
					neighbors[start[a] + filled[a] + 1u] = tr[(c + 2u) % 3u];
					filled[a] += 2u;
				}
			}
			NkVector<uint32> degree;
			degree.Resize(nv, 0u);
			for (uint32 v = 0; v < nv; ++v) {
				uint32 *l = neighbors.Data() + start[v];
				const uint32 n = filled[v];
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
				degree[v] = m;
			}
			// la zone : autour de la tete de chaque bras
			NkVector<int32> rank;
			rank.Resize(nv, -1);
			NkVector<uint32> zone;
			NkVector<uint32> sideZone; // (etude-rig-tripo-30) le bras qui a pris le sommet dans la zone
			const char *armNames[2] = {"upperarm.L", "upperarm.R"};
			for (uint32 c = 0; c < 2u; ++c) {
				const int32 ua = armature.Find(armNames[c]);
				if (ua < 0) {
					continue;
				}
				const NkVec3f h = armature.bones[(uint32)ua].head;
				const float32 lon = Len(Sub(armature.bones[(uint32)ua].tail, h));
				for (uint32 v = 0; v < nv; ++v) {
					// (etude-rig-tripo-33) avant : if (rang[v] < 0 && Len(Sub(mesh.positions[v], h)) <= 0.9f * lon) {
					const bool exited = smoothingExclusion != nullptr && v < (uint32)smoothingExclusion->Size() && (*smoothingExclusion)[v] > 0.f;
					if (rank[v] < 0 && !exited && Len(Sub(mesh.positions[v], h)) <= 0.9f * lon) {
						rank[v] = (int32)zone.Size();
						zone.PushBack(v);
						sideZone.PushBack(c);
					}
				}
			}
			// (etude-rig-tripo-30) avec des bornes : le tronc de chaque cote (le parent de la clavicule), les os du bras (l'os et
			// ses descendants), les os du tronc (hors du sous-arbre des clavicules)
			const bool bound = armCeiling != nullptr || trunkDose > 0.f;
			int32 trunkSide[2] = {-1, -1};
			NkVector<uint32> armVertices;
			NkVector<uint32> isTrunk;
			if (bound) {
				armVertices.Resize(count, 0u);
				isTrunk.Resize(count, 1u);
				for (uint32 c = 0; c < 2u; ++c) {
					const int32 ua = armature.Find(armNames[c]);
					const int32 clavicle = ua >= 0 ? armature.bones[(uint32)ua].parent : -1;
					if (clavicle < 0) {
						continue;
					}
					trunkSide[c] = armature.bones[(uint32)clavicle].parent;
					for (uint32 b = 0; b < count; ++b) {
						int32 x = (int32)b;
						uint32 step = 0u;
						while (x >= 0 && step <= count) {
							if (x == ua) {
								armVertices[b] = 1u;
							}
							if (x == clavicle) {
								isTrunk[b] = 0u;
								break;
							}
							x = armature.bones[(uint32)x].parent;
							++step;
						}
					}
				}
			}
			const uint32 nz = (uint32)zone.Size();
			if (nz == 0u) {
				return;
			}
			NkVector<float32> bufferA;
			NkVector<float32> bufferB;
			bufferA.Resize(nz * count, 0.f);
			bufferB.Resize(nz * count, 0.f);
			float32 *cur = bufferA.Data();
			float32 *nxt = bufferB.Data();
			for (uint32 k = 0; k < nz; ++k) {
				const NkSkinInfluence *in = weights.Of(zone[k]);
				for (uint32 s = 0; s < NkSkinWeights::kSlots; ++s) {
					if (in[s].bone >= 0 && (uint32)in[s].bone < count) {
						cur[k * count + (uint32)in[s].bone] += in[s].weight;
					}
				}
			}
			// (etude-rig-tripo-30) le tronc de chaque sommet de la zone avant le lissage (le plancher de la section 2)
			NkVector<float32> trunk0;
			if (bound) {
				trunk0.Resize(nz, 0.f);
				for (uint32 k = 0; k < nz; ++k) {
					for (uint32 b = 0; b < count; ++b) {
						if (isTrunk[b] != 0u) {
							trunk0[k] += cur[k * count + b];
						}
					}
				}
				// (etude-rig-tripo-32, CRITERES_32 section 1) la reference lissee : floorPasses passes de Jacobi, 0,5 . soi
				// + 0,5 . moyenne des voisins (dans la zone : leur reference ; hors zone : leur tronc, fixe).
				NkVector<float32> trunk1;
				trunk1.Resize(floorPasses > 0u ? nz : 1u, 0.f);
				for (uint32 step = 0; step < floorPasses; ++step) {
					for (uint32 k = 0; k < nz; ++k) {
						const uint32 v = zone[k];
						float32 sum = 0.f;
						for (uint32 i = 0; i < degree[v]; ++i) {
							const uint32 n = neighbors[start[v] + i];
							if (rank[n] >= 0) {
								sum += trunk0[(uint32)rank[n]];
							} else {
								const NkSkinInfluence *in = weights.Of(n);
								for (uint32 s = 0; s < NkSkinWeights::kSlots; ++s) {
									if (in[s].bone >= 0 && (uint32)in[s].bone < count && isTrunk[(uint32)in[s].bone] != 0u) {
										sum += in[s].weight;
									}
								}
							}
						}
						trunk1[k] = degree[v] > 0u ? 0.5f * trunk0[k] + 0.5f * sum / (float32)degree[v] : trunk0[k];
					}
					for (uint32 k = 0; k < nz; ++k) {
						trunk0[k] = trunk1[k];
					}
				}
			}
			for (uint32 it = 0; it < iterations; ++it) {
				for (uint32 k = 0; k < nz; ++k) {
					const uint32 v = zone[k];
					float32 *dst = nxt + k * count;
					const float32 *src = cur + k * count;
					for (uint32 b = 0; b < count; ++b) {
						dst[b] = 0.f;
					}
					for (uint32 i = 0; i < degree[v]; ++i) {
						const uint32 n = neighbors[start[v] + i];
						if (rank[n] >= 0) {
							const float32 *sn = cur + (uint32)rank[n] * count;
							for (uint32 b = 0; b < count; ++b) {
								dst[b] += sn[b];
							}
						} else {
							const NkSkinInfluence *in = weights.Of(n);
							for (uint32 s = 0; s < NkSkinWeights::kSlots; ++s) {
								if (in[s].bone >= 0 && (uint32)in[s].bone < count) {
									dst[(uint32)in[s].bone] += in[s].weight;
								}
							}
						}
					}
					const float32 dg = degree[v] > 0u ? (float32)degree[v] : 1.f;
					for (uint32 b = 0; b < count; ++b) {
						dst[b] = 0.5f * src[b] + 0.5f * dst[b] / dg;
					}
					// (etude-rig-tripo-30, CRITERES_30 section 3) le flanc DANS le lissage : la part du bras <= plafond (1 - f de
					// H1), l'excedent au tronc du cote du sommet, a chaque iteration (les voisins lissent le bord de la bande).
					if (armCeiling != nullptr && v < (uint32)armCeiling->Size() && (*armCeiling)[v] < 1.f &&
						trunkSide[sideZone[k]] >= 0) {
						float32 a = 0.f;
						for (uint32 b = 0; b < count; ++b) {
							if (armVertices[b] != 0u) {
								a += dst[b];
							}
						}
						const float32 cap = (*armCeiling)[v];
						if (a > cap) {
							const float32 kb = cap / a;
							for (uint32 b = 0; b < count; ++b) {
								if (armVertices[b] != 0u) {
									dst[b] *= kb;
								}
							}
							dst[(uint32)trunkSide[sideZone[k]]] += a - cap;
						}
					}
					// (etude-rig-tripo-30, CRITERES_30 section 2) le lissage ne retire pas de tronc : tronc >= dose . tronc avant
					// le lissage ; le manque est pris aux autres os, en proportion.
					if (trunkDose > 0.f) {
						float32 tr = 0.f;
						float32 tot = 0.f;
						for (uint32 b = 0; b < count; ++b) {
							tot += dst[b];
							if (isTrunk[b] != 0u) {
								tr += dst[b];
							}
						}
						const float32 floorLevel = trunkDose * trunk0[k] * tot;
						// (etude-rig-tripo-32) floorLevelInverse : tronc <= reference (contre-epreuve de sens), le surplus aux autres os
						if (floorLevelInverse) {
							if (tr > floorLevel && tot > tr) {
								const float32 kt = floorLevel / tr;
								const float32 ka = (tot - floorLevel) / (tot - tr);
								for (uint32 b = 0; b < count; ++b) {
									dst[b] *= isTrunk[b] != 0u ? kt : ka;
								}
							}
						} else if (tr > 0.f && tr < floorLevel && tot > tr) {
							const float32 kt = floorLevel / tr;
							const float32 ka = (tot - floorLevel) / (tot - tr);
							for (uint32 b = 0; b < count; ++b) {
								dst[b] *= isTrunk[b] != 0u ? kt : ka;
							}
						}
					}
				}
				float32 *swap = cur;
				cur = nxt;
				nxt = swap;
			}
			// la somme ramenee a 1, puis les kSlots plus forts, ecrits dans les cases du sommet
			for (uint32 k = 0; k < nz; ++k) {
				float32 *row = cur + k * count;
				float32 sum = 0.f;
				for (uint32 b = 0; b < count; ++b) {
					sum += row[b];
				}
				if (sum <= 0.f) {
					continue;
				}
				NkSkinInfluence *out = weights.Of(zone[k]);
				for (uint32 s = 0; s < NkSkinWeights::kSlots; ++s) {
					int32 best = -1;
					for (uint32 b = 0; b < count; ++b) {
						if (row[b] > 0.f && (best < 0 || row[b] > row[(uint32)best])) {
							best = (int32)b;
						}
					}
					if (best < 0) {
						out[s].bone = -1;
						out[s].weight = 0.f;
						continue;
					}
					out[s].bone = best;
					out[s].weight = row[(uint32)best] / sum;
					row[(uint32)best] = 0.f;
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
		// (etude-rig-tripo-30) un parametre de plus, ceilingOut (nullptr : le comportement de -28 et -29, au bit) ; avant :
		// static void ReturnFlankToTrunk(const NkSkinMesh &mesh, NkArmature &armature, NkSkinWeights &weights, bool mutation) {
		// (etude-rig-tripo-33, CRITERES_33 section 2) un parametre de plus, bandOut (nullptr : -32, au bit) : la fonction ne
		// touche alors a aucun poids, elle marque 1 les sommets de la BANDE du flanc (lambda > 0, h dans [0,1 ; 0,5]). Avant :
		// static void ReturnFlankToTrunk(const NkSkinMesh &mesh, NkArmature &armature, NkSkinWeights &weights, bool mutation,
		//							   NkVector<float32> *ceilingOut = nullptr) {
		static void ReturnFlankToTrunk(const NkSkinMesh &mesh, NkArmature &armature, NkSkinWeights &weights, bool mutation,
									   NkVector<float32> *ceilingOut = nullptr, NkVector<float32> *bandOut = nullptr) {
			const uint32 nv = mesh.VertexCount();
			const uint32 count = (uint32)armature.bones.Size();
			if (nv == 0u || count == 0u || weights.VertexCount() != nv) {
				return;
			}
			NkVector<uint32> armVertices;
			armVertices.Resize(count, 0u);
			const char *armNames[2] = {"upperarm.L", "upperarm.R"};
			for (uint32 c = 0; c < 2u; ++c) {
				const int32 ua = armature.Find(armNames[c]);
				if (ua < 0) {
					continue;
				}
				const int32 clavicle = armature.bones[(uint32)ua].parent;
				const int32 trunk = clavicle >= 0 ? armature.bones[(uint32)clavicle].parent : -1;
				const NkVec3f h = armature.bones[(uint32)ua].head;
				const float32 lon = Len(Sub(armature.bones[(uint32)ua].tail, h));
				if (trunk < 0 || lon <= 0.f) {
					continue;
				}
				// les os du bras : l'os et tous ses descendants
				for (uint32 b = 0; b < count; ++b) {
					int32 x = (int32)b;
					uint32 step = 0u;
					while (x >= 0 && x != ua && step < count) {
						x = armature.bones[(uint32)x].parent;
						++step;
					}
					armVertices[b] = (x == ua) ? 1u : 0u;
				}
				const float32 side = h.x >= 0.f ? 1.f : -1.f;
				// (etude-rig-tripo-28, run 2, CRITERES_28 section 2bis) le flanc par l'axe du bras. Le run 1 prenait le flanc
				// « en dedans de la tete » (cote * (p.x - h.x) <= 0, condition gardee en commentaire ci-dessous) : 3 sommets
				// seulement, la tete du bras est DANS le corps et le flanc en dehors de son x. Desormais : au-dela de la
				// surface interieure du bras, sous son axe : delta = (p - tete) . n, n perpendiculaire a l'axe vers le bas ;
				// lambda = L(r ; 1,5 r ; delta), r = distance moyenne a l'axe des sommets a t dans [0,3 ; 0,7] dont la part
				// du bras est >= 0,9 (le rayon du bras).
				const NkVec3f axis = Sub(armature.bones[(uint32)ua].tail, h);
				const float32 ux = axis.x / lon, uy = axis.y / lon, uz = axis.z / lon;
				NkVec3f nLow = axis;
				nLow.x = uy * ux;
				nLow.y = -1.f + uy * uy;
				nLow.z = uy * uz;
				const float32 lnLow = Len(nLow);
				if (lnLow <= 0.f) {
					continue;
				}
				auto armShare = [&](uint32 v) -> float32 {
					const NkSkinInfluence *iv = weights.Of(v);
					float32 a = 0.f;
					for (uint32 j = 0; j < NkSkinWeights::kSlots; ++j) {
						if (iv[j].bone >= 0 && (uint32)iv[j].bone < count && armVertices[(uint32)iv[j].bone] != 0u) {
							a += iv[j].weight;
						}
					}
					return a;
				};
				float32 rSum = 0.f;
				uint32 rCount = 0u;
				for (uint32 v = 0; v < nv; ++v) {
					NkVec3f d = Sub(mesh.positions[v], h);
					const float32 t = (d.x * ux + d.y * uy + d.z * uz) / lon;
					if (t < 0.3f || t > 0.7f || armShare(v) < 0.9f) {
						continue;
					}
					d.x -= t * lon * ux;
					d.y -= t * lon * uy;
					d.z -= t * lon * uz;
					rSum += Len(d);
					++rCount;
				}
				const float32 radius = rCount > 0u ? rSum / (float32)rCount : 0.f;
				if (radius <= 0.f) {
					continue;
				}
				for (uint32 v = 0; v < nv; ++v) {
					const NkVec3f &p = mesh.positions[v];
					// run 1 : if (p.y >= h.y || cote * p.x <= 0.f || cote * (p.x - h.x) > 0.f || Len(Sub(p, h)) > 0.6f * lon) {
					if (p.y >= h.y || side * p.x <= 0.f || Len(Sub(p, h)) > 0.6f * lon) {
						continue;
					}
					const float32 delta = ((p.x - h.x) * nLow.x + (p.y - h.y) * nLow.y + (p.z - h.z) * nLow.z) / lnLow;
					float32 l = (delta - radius) / (0.5f * radius);
					l = l < 0.f ? 0.f : (l > 1.f ? 1.f : l);
					const float32 lambda = l * l * (3.f - 2.f * l);
					const float32 hv = (h.y - p.y) / lon;
					// (etude-rig-tripo-33, CRITERES_33 section 2) avec bandOut : marquer la bande, ne rien changer aux poids.
					if (bandOut != nullptr) {
						if (lambda > 0.f && hv >= 0.1f && hv <= 0.5f && v < (uint32)bandOut->Size()) {
							(*bandOut)[v] = 1.f;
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
						float32 rampStart = 0.2f;
						const char *varProfil = env::GetEnvVar("NK_RIG31_PROFIL");
						const char *varProfilMut = env::GetEnvVar("NK_RIG31_PROFIL_MUT");
						if (varProfilMut != nullptr && varProfilMut[0] == '1') {
							rampStart = 0.4f;
						} else if (varProfil != nullptr && varProfil[0] == '1') {
							rampStart = 0.1f;
						}
						float32 q = (hv - rampStart) / 0.3f;
						q = q < 0.f ? 0.f : (q > 1.f ? 1.f : q);
						f = 0.6f * q * q * (3.f - 2.f * q);
					}
					f *= lambda;
					// (etude-rig-tripo-29, CRITERES_29 section 1) contre-epreuve de dose, NK_RIG29_FLANC_DEMI=1 : la moitie de f,
					// memes sommets ; celle de -28 (bande h < 0,2) ne touchait aucun sommet (PFm = PL au bit) : elle ne refutait rien.
					const char *varHalf = env::GetEnvVar("NK_RIG29_FLANC_DEMI");
					if (varHalf != nullptr && varHalf[0] == '1') {
						f *= 0.5f;
					}
					if (f <= 0.f) {
						continue;
					}
					// (etude-rig-tripo-30, CRITERES_30 section 3) avec ceilingOut, la bande ne touche pas aux poids : elle rend
					// le plafond du bras (1 - f) par sommet, que SmoothArmWeights tient a chaque iteration (le flanc DANS le lissage).
					if (ceilingOut != nullptr) {
						if (v < (uint32)ceilingOut->Size() && 1.f - f < (*ceilingOut)[v]) {
							(*ceilingOut)[v] = 1.f - f;
						}
						continue;
					}
					NkSkinInfluence *in = weights.Of(v);
					float32 a = 0.f;
					for (uint32 j = 0; j < NkSkinWeights::kSlots; ++j) {
						if (in[j].bone >= 0 && (uint32)in[j].bone < count && armVertices[(uint32)in[j].bone] != 0u) {
							a += in[j].weight;
						}
					}
					const float32 ceiling = 1.f - f;
					if (a <= ceiling) {
						continue;
					}
					const float32 k = ceiling / a;
					for (uint32 j = 0; j < NkSkinWeights::kSlots; ++j) {
						if (in[j].bone >= 0 && (uint32)in[j].bone < count && armVertices[(uint32)in[j].bone] != 0u) {
							in[j].weight *= k;
						}
					}
					weights.Set(v, trunk, weights.Get(v, trunk) + (a - ceiling));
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
		static void ShareHelperWeights(const NkSkinMesh &mesh, const NkArmature &armature, NkSkinWeights &weights) {
			const uint32 count = (uint32)armature.bones.Size();
			for (uint32 hb = 0; hb < count; ++hb) {
				if (armature.bones[hb].swingSource.Empty()) {
					continue;
				}
				const int32 s = armature.Find(armature.bones[hb].swingSource.CStr());
				if (s < 0 || (uint32)s == hb) {
					continue;
				}
				const NkVec3f head = armature.bones[(uint32)s].head;
				const float32 lon = Len(Sub(armature.bones[(uint32)s].tail, head));
				if (lon <= 1e-6f) {
					continue;
				}
				NkVector<uint32> armVertices;
				armVertices.Resize(count, 0u);
				for (uint32 b = 0; b < count; ++b) {
					armVertices[b] = ((int32)b == s || (armature.bones[b].parent == s && !armature.bones[b].twistSource.Empty())) ? 1u : 0u;
				}
				const char *varAxis37 = env::GetEnvVar("NK_RIG37_AXE");
				const bool axis37 = varAxis37 != nullptr && varAxis37[0] == '1';
				const NkVec3f axisV = Sub(armature.bones[(uint32)s].tail, head);
				const NkVec3f axisU(axisV.x / lon, axisV.y / lon, axisV.z / lon);
				for (uint32 v = 0; v < mesh.VertexCount(); ++v) {
					const float32 dd = Len(Sub(mesh.positions[v], head));
					float32 u = (dd - 0.3f * lon) / (0.3f * lon);
					u = u < 0.f ? 0.f : (u > 1.f ? 1.f : u);
					float32 sHelper = 1.f - u * u * (3.f - 2.f * u);
					// (08/12/2026, etude-rig-tripo-37, CRITERES_37 section 2) NK_RIG37_AXE=1 : la part de l'aide est multipliee par
					// smoothstep(0 ; 0,6 lon ; r), r = distance du sommet a la droite de l'axe tete->queue de S. Sans la variable : inchange.
					if (axis37 && sHelper > 0.f) {
						const NkVec3f dv = Sub(mesh.positions[v], head);
						const float32 pl = Dot(dv, axisU);
						const NkVec3f rv = Sub(dv, NkVec3f(axisU.x * pl, axisU.y * pl, axisU.z * pl));
						float32 ur = Len(rv) / (0.6f * lon);
						ur = ur > 1.f ? 1.f : ur;
						sHelper *= ur * ur * (3.f - 2.f * ur);
					}
					if (sHelper <= 0.f) {
						continue;
					}
					float32 a = 0.f;
					float32 t = 0.f;
					for (uint32 b = 0; b < count; ++b) {
						const float32 w = b == hb ? 0.f : weights.Get(v, (int32)b);
						if (w > 0.f) {
							a += armVertices[b] != 0u ? w : 0.f;
							t += armVertices[b] != 0u ? 0.f : w;
						}
					}
					const float32 m = sHelper * (a < t ? a : t);
					if (m <= 0.f) {
						continue;
					}
					const float32 ka = (a - m) / a;
					const float32 kt = (t - m) / t;
					for (uint32 b = 0; b < count; ++b) {
						const float32 w = b == hb ? 0.f : weights.Get(v, (int32)b);
						if (w > 0.f) {
							weights.Set(v, (int32)b, w * (armVertices[b] != 0u ? ka : kt));
						}
					}
					weights.Set(v, (int32)hb, weights.Get(v, (int32)hb) + 2.f * m);
					weights.Limit(v, 4u);
				}
			}
		}

		static bool ApplyAutoWeights(const NkSkinMesh &mesh, NkArmature &armature, NkSkinWeights &weights, NkAutoWeightMethod method,
								   NkAutoWeightReport *report, bool innerVisibility, bool landmarksInsideVolume) {
			NkAutoWeightOptions o;
			o.method = method;
			o.innerVisibility = innerVisibility;
			// (07/12/2026, etude-rig-tripo-6) LES OS DE TORSION ne recoivent rien de la methode (chaleur, voxels,
			// proximite) : ils sont rendus non deformants le temps du calcul, puis la passe commune ci-dessous
			// leur donne une part du poids de leur parent. Les poids des autres os ne changent donc pas.
			NkVector<uint32> torsions;
			// (08/12/2026, etude-rig-tripo-34) l'os d'aide (swingSource) : non deformant pendant la methode, comme les os de
			// torsion, mais HORS de la passe commune (il recoit sa part par ShareHelperWeights). Sans os d'aide : rien ne change.
			NkVector<uint32> helpers;
			for (uint32 b = 0; b < (uint32)armature.bones.Size(); ++b) {
				if (!armature.bones[b].twistSource.Empty() && armature.bones[b].deform) {
					torsions.PushBack(b);
					armature.bones[b].deform = false;
				} else if (!armature.bones[b].swingSource.Empty() && armature.bones[b].deform) {
					helpers.PushBack(b);
					armature.bones[b].deform = false;
				}
			}
			const bool ok = NkAutoWeights(mesh, armature, o, weights, report);
			for (uint32 i = 0; i < (uint32)torsions.Size(); ++i) {
				armature.bones[torsions[i]].deform = true;
			}
			for (uint32 i = 0; i < (uint32)helpers.Size(); ++i) {
				armature.bones[helpers[i]].deform = true;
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
			// const bool z1 = landmarksInsideVolume && !(varNoZ1 != nullptr && varNoZ1[0] == '1');
			const char *varNoZ1 = env::GetEnvVar("NK_RIG22_SANS_Z1");
			const char *varNoZ2 = env::GetEnvVar("NK_RIG22_SANS_Z2");
			const char *varStep = env::GetEnvVar("NK_RIG22_Z1_MARCHE");
			const char *varRamp = env::GetEnvVar("NK_RIG22_Z1_RAMPE");
			const bool z1Requested = (varStep != nullptr && varStep[0] == '1') || (varRamp != nullptr && varRamp[0] == '1');
			const bool z1 = landmarksInsideVolume && z1Requested && !(varNoZ1 != nullptr && varNoZ1[0] == '1');
			const bool z2 = landmarksInsideVolume && !(varNoZ2 != nullptr && varNoZ2[0] == '1');
			const bool z1Step = z1 && varStep != nullptr && varStep[0] == '1';
			// (etude-rig-tripo-22) avant : if (landmarksInsideVolume) { ClampClavicles(...); } ; Z2 a desormais sa variable.
			if (z2) {
				// (etude-rig-tripo-23) avant : ClampClavicles(mesh, armature, weights); ; la regle D (CRITERES_23 section 6),
				// avec l'option seulement, NK_RIG23_SANS_DOS=1 la coupe.
				const char *varNoBack = env::GetEnvVar("NK_RIG23_SANS_DOS");
				ClampClavicles(mesh, armature, weights, !(varNoBack != nullptr && varNoBack[0] == '1')); // (etude-rig-tripo-21, CRITERES_21 Z2)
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
				const bool toSource = armature.bones[b].twistFraction > 0.f;
				const float32 t0 = toSource ? 0.3f : 0.2f;
				const float32 t1 = toSource ? 0.8f : 0.7f;
				// (08/12/2026, etude-rig-tripo-23, CRITERES_23 BR) BORNE RADIALE de l'os de torsion du bras, avec l'option
				// seulement (NK_RIG23_SANS_BR=1 la coupe) : un sommet plus loin du segment du bras que k.r (r, rayon du bras
				// a sa racine, meme definition que Z2, mesure ici avant la passe) ne recoit rien de l'os de torsion ; la part
				// qu'il aurait recue va a l'os deformant le plus proche hors de la chaine du bras (jamais au bras : rendu au
				// bras, qui tourne en entier, le flanc s'ecrase, c'est ce qui cassait l'epaule avec Z1). La clavicule est
				// exclue hors de sa zone Z2 (sous ymin ou au-dela du milieu). k = 1,9 : regle ecrite avant le diagnostic
				// (99e centile de perp/r du bras de reference, 1,79, arrondi au dixieme superieur, + 0,1) ;
				// NK_RIG23_K15=1 : k = 1,5 (etude, dit).
				const char *varNoArm = env::GetEnvVar("NK_RIG23_SANS_BR");
				const char *varK15 = env::GetEnvVar("NK_RIG23_K15");
				const int32 uaG = armature.Find("upperarm.L");
				const int32 uaD = armature.Find("upperarm.R");
				const bool br = landmarksInsideVolume && !toSource && (p == uaG || p == uaD) &&
								!(varNoArm != nullptr && varNoArm[0] == '1');
				const float32 kBr = (varK15 != nullptr && varK15[0] == '1') ? 1.5f : 1.9f;
				float32 rBr = 0.f;
				float32 yminBr = 0.f;
				float32 xcBr = 0.f;
				float32 signArm = 1.f;
				const int32 clavicleArm = armature.bones[(uint32)p].parent;
				// (08/12/2026, etude-rig-tripo-26, CRITERES_26 DT) LE DOS DE LA TETE DU BRAS, variable d'etude : avec l'option
				// et la borne radiale seulement, NK_RIG26_DT=1 l'allume (eteinte par defaut : P reste e667b684 au bit).
				// NK_RIG26_DT_MUT=1, la contre-epreuve, met la part du tronc DEVANT la tete au lieu de derriere.
				// MESURE (forme26.txt) : NON GARDEE, le pli EMPIRE (T90 p99 24,21 contre P 20,35, MH 13,63 ; 14 aretes > 30 deg
				// contre 4) : rendre au tronc immobile creuse un gradient de poids plus raide. Laissee eteinte, pour la trace.
				const char *varDt = env::GetEnvVar("NK_RIG26_DT");
				const char *varDtMut = env::GetEnvVar("NK_RIG26_DT_MUT");
				const bool dt = br && varDt != nullptr && varDt[0] == '1';
				const float32 signDt = (varDtMut != nullptr && varDtMut[0] == '1') ? -1.f : 1.f;
				const int32 trunkDt = clavicleArm >= 0 ? armature.bones[(uint32)clavicleArm].parent : -1;
				if (br) {
					float32 sum = 0.f;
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
						sum += Len(Sub(q, Mul(d, tq)));
						++n;
					}
					rBr = n > 0u ? sum / (float32)n : 0.f;
					yminBr = h.y - rBr;
					const int32 gp = clavicleArm >= 0 ? armature.bones[(uint32)clavicleArm].parent : -1;
					xcBr = gp >= 0 ? armature.bones[(uint32)gp].head.x : h.x;
					signArm = h.x - xcBr >= 0.f ? 1.f : -1.f;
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
							const bool outsideZone = (pos.x - xcBr) * signArm < 0.f || pos.y < yminBr;
							int32 neighbor = -1;
							float32 dMin = 0.f;
							for (uint32 c = 0; c < (uint32)armature.bones.Size(); ++c) {
								if (!armature.bones[c].deform || !armature.bones[c].twistSource.Empty() || !armature.bones[c].swingSource.Empty()) { // (etude-rig-tripo-34) l'aide comme absente
									continue;
								}
								if ((int32)c == clavicleArm && outsideZone) {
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
								if (neighbor < 0 || dist < dMin) {
									neighbor = (int32)c;
									dMin = dist;
								}
							}
							if (neighbor >= 0) {
								float32 sv = (t - t0) / (t1 - t0);
								sv = sv < 0.f ? 0.f : (sv > 1.f ? 1.f : sv);
								const float32 partBr = 1.f - sv; // la part de l'os de torsion (source = le parent)
								weights.Set(v, p, w * (1.f - partBr));
								weights.Set(v, neighbor, weights.Get(v, neighbor) + w * partBr);
								continue;
							}
						}
					}
					// (08/12/2026, etude-rig-tripo-21, CRITERES_21 Z1) avec landmarksInsideVolume, l'os de torsion du bras
					// (source = le parent) ne prend aucun sommet a t < 0 (cote tronc) : le bras garde son poids.
					// (etude-rig-tripo-22) la marche de -21 ne reste que sous NK_RIG22_Z1_MARCHE=1 ; avant :
					// if (landmarksInsideVolume && !toSource && t < 0.f) { continue; }
					if (z1Step && !toSource && t < 0.f) {
						continue;
					}
					float32 s = (t - t0) / (t1 - t0);
					s = s < 0.f ? 0.f : (s > 1.f ? 1.f : s);
					// (etude-rig-tripo-22) avant : const float32 part = toSource ? s : 1.f - s;
					float32 part = toSource ? s : 1.f - s;
					// (etude-rig-tripo-29, CRITERES_29 section 2ter) H4, NK_RIG29_TORSION=1 avec l'option : la rampe du twist du
					// bras devient 1 - L((s - 0,2) / 0,8) (MH : le twist garde 0,8 a 0,96 du bras a t 0,3-0,4 ; la rampe lineaire
					// 0,6 a 0,7 ; T90 tord le bras de 45 deg entre upperarm et twist : ce partage y fait le pli). Contre-epreuve
					// NK_RIG29_TORSION_MUT=1 : le sens oppose, 1 - L((s + 0,2) / 0,8).
					if (landmarksInsideVolume && !toSource) {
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
					if (z1 && !z1Step && !toSource) {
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
					if (dt && rBr > 0.f && trunkDt >= 0) {
						const NkVec3f &pd = mesh.positions[v];
						auto smoothDt = [](float32 a, float32 c, float32 x) -> float32 {
							float32 q = (x - a) / (c - a);
							q = q < 0.f ? 0.f : (q > 1.f ? 1.f : q);
							return q * q * (3.f - 2.f * q);
						};
						const float32 g = 0.5f * (1.f - smoothDt(0.f, 0.3f, t)) * smoothDt(0.f, rBr, signDt * (h.z - pd.z)) *
										  smoothDt(h.y - rBr, h.y - 0.5f * rBr, pd.y);
						if (g > 0.f) {
							weights.Set(v, p, w * (1.f - part));
							weights.Set(v, (int32)b, w * part * (1.f - g));
							weights.Set(v, trunkDt, weights.Get(v, trunkDt) + w * part * g);
							continue;
						}
					}
					weights.Set(v, p, w * (1.f - part));
					weights.Set(v, (int32)b, w * part);
				}
			}
			// (08/12/2026, etude-rig-tripo-34, PLAN_epaule_rig etape 5) le partage de l'os d'aide, APRES la rampe H4 (passe
			// commune ci-dessus) et AVANT le flanc et le lissage PL (qui lisse aussi sa colonne). Sans os d'aide : aucune ecriture.
			if (!helpers.Empty()) {
				ShareHelperWeights(mesh, armature, weights);
			}
			// (etude-rig-tripo-27, CRITERES_27 section 1) le lissage PL, avec l'option et NK_RIG27_PL=1 seulement, en dernier
			// (comme l'instrument, qui lissait les poids finis de P).
			// (etude-rig-tripo-28, CRITERES_28 section 2) H1, le flanc rendu au tronc, avec l'option et NK_RIG28_FLANC=1
			// seulement, AVANT le lissage PL (qui lisse les poids finis) ; NK_RIG28_FLANC_MUT=1 : la contre-epreuve.
			// (etude-rig-tripo-29, CRITERES_29 section 1) NK_RIG29_FLANC_APRES=1 : l'ordre inverse (PL puis flanc), pour que
			// le lissage n'etale plus ce que H1 rend au tronc. Sans cette variable, l'ordre de -28 (flanc puis PL), au bit.
			const char *varFlank = env::GetEnvVar("NK_RIG28_FLANC");
			const char *varFlankMut = env::GetEnvVar("NK_RIG28_FLANC_MUT");
			const char *varFlankAfter = env::GetEnvVar("NK_RIG29_FLANC_APRES");
			const bool flank = landmarksInsideVolume && varFlank != nullptr && varFlank[0] == '1';
			const bool flankAfter = varFlankAfter != nullptr && varFlankAfter[0] == '1';
			const bool flankMut = varFlankMut != nullptr && varFlankMut[0] == '1';
			// (etude-rig-tripo-33, CRITERES_33 section 2) NK_RIG33_BANDE=1 (avec NK_RIG27_PL=1) : la bande du flanc, calculee sur les
			// poids AVANT le flanc, est sortie du lissage PL. Sans elle : -32, au bit.
			const char *varBand33 = env::GetEnvVar("NK_RIG33_BANDE");
			const bool band33 = landmarksInsideVolume && varBand33 != nullptr && varBand33[0] == '1';
			NkVector<float32> mask33;
			if (band33) {
				mask33.Resize(mesh.VertexCount(), 0.f);
				ReturnFlankToTrunk(mesh, armature, weights, false, nullptr, &mask33);
			}
			if (flank && !flankAfter) {
				ReturnFlankToTrunk(mesh, armature, weights, flankMut);
			}
			const char *varPl = env::GetEnvVar("NK_RIG27_PL");
			const char *varPlMut = env::GetEnvVar("NK_RIG27_PL_MUT");
			if (landmarksInsideVolume && varPl != nullptr && varPl[0] == '1') {
				// (etude-rig-tripo-30, CRITERES_30 sections 2 et 3) NK_RIG30_PLANCHER=1 : le lissage ne retire pas de tronc
				// (plancher = le tronc du sommet avant le lissage ; NK_RIG30_DEMI=1, contre-epreuve de dose : la moitie) ;
				// NK_RIG30_FLANC=1 : le plafond du bras de H1 tenu DANS le lissage (NK_RIG29_FLANC_DEMI=1 : f / 2). Sans ces
				// variables : l'appel de -27, au bit. Avant :
				// SmoothArmWeights(mesh, armature, weights, (varPlMut != nullptr && varPlMut[0] == '1') ? 5u : 10u);
				const char *varFloor = env::GetEnvVar("NK_RIG30_PLANCHER");
				const char *varHalf30 = env::GetEnvVar("NK_RIG30_DEMI");
				const char *varFlank30 = env::GetEnvVar("NK_RIG30_FLANC");
				float32 trunkDose = 0.f;
				if (varFloor != nullptr && varFloor[0] == '1') {
					trunkDose = (varHalf30 != nullptr && varHalf30[0] == '1') ? 0.5f : 1.f;
				}
				const bool flank30 = varFlank30 != nullptr && varFlank30[0] == '1';
				NkVector<float32> ceiling30;
				if (flank30) {
					ceiling30.Resize(mesh.VertexCount(), 1.f);
					ReturnFlankToTrunk(mesh, armature, weights, false, &ceiling30);
				}
				// (etude-rig-tripo-32, CRITERES_32 section 1) NK_RIG32_PLANCHER_LISSE=n (1 a 9) : la reference du plancher lissee n
				// fois ; NK_RIG32_PLANCHER_MUT=1 : la contre-epreuve de sens (un plafond). Sans elles : l'appel de -30, au bit. Avant :
				// SmoothArmWeights(mesh, armature, weights, (varPlMut != nullptr && varPlMut[0] == '1') ? 5u : 10u,
				//				flanc30 ? &plafond30 : nullptr, trunkDose);
				const char *varSmooth32 = env::GetEnvVar("NK_RIG32_PLANCHER_LISSE");
				const char *varMut32 = env::GetEnvVar("NK_RIG32_PLANCHER_MUT");
				uint32 passes32 = 0u;
				if (varSmooth32 != nullptr && varSmooth32[0] >= '1' && varSmooth32[0] <= '9') {
					passes32 = (uint32)(varSmooth32[0] - '0');
				}
				const bool mut32 = varMut32 != nullptr && varMut32[0] == '1';
				// (etude-rig-tripo-33) avant : SmoothArmWeights(mesh, armature, weights, (varPlMut != nullptr && varPlMut[0] == '1') ? 5u
				//							: 10u, flanc30 ? &plafond30 : nullptr, trunkDose, passes32, mut32);
				SmoothArmWeights(mesh, armature, weights, (varPlMut != nullptr && varPlMut[0] == '1') ? 5u : 10u,
								flank30 ? &ceiling30 : nullptr, trunkDose, passes32, mut32, band33 ? &mask33 : nullptr);
			}
			if (flank && flankAfter) {
				ReturnFlankToTrunk(mesh, armature, weights, flankMut);
			}
			return true;
		}

		// (08/12/2026, etude-rig-tripo-24, CRITERES_24 section 1) BANC D'INVARIANCE, variable d'etude seulement :
		// NK_RIG24_TOURNER_Y=90, 180 ou 270 pose les poids sur une COPIE du personnage tournee autour de y (le maillage et
		// le squelette ; rotation exacte : echange et signe des composantes x et z), puis rend au squelette sa position
		// (rotation inverse, exacte). Les poids, par sommet et par os, doivent etre ceux du personnage non tourne. Sans
		// la variable : ApplyAutoWeights, rien d'autre.
		static NkVec3f RotateQuartersY(const NkVec3f &p, int32 quarters) {
			switch (quarters & 3) {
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

		static bool ApplyAutoWeightsStudy(const NkSkinMesh &mesh, NkArmature &armature, NkSkinWeights &weights, NkAutoWeightMethod method,
										NkAutoWeightReport *report, bool innerVisibility, bool landmarksInsideVolume) {
			const char *varRotate = env::GetEnvVar("NK_RIG24_TOURNER_Y");
			int32 quarters = 0;
			if (varRotate != nullptr) {
				quarters = varRotate[0] == '9' ? 1 : (varRotate[0] == '1' ? 2 : (varRotate[0] == '2' ? 3 : 0));
			}
			if (quarters == 0) {
				return ApplyAutoWeights(mesh, armature, weights, method, report, innerVisibility, landmarksInsideVolume);
			}
			NkSkinMesh copy = mesh;
			for (uint32 v = 0; v < copy.VertexCount(); ++v) {
				copy.positions[v] = RotateQuartersY(copy.positions[v], quarters);
				copy.bmin = v == 0u ? copy.positions[v] : copy.bmin;
				copy.bmax = v == 0u ? copy.positions[v] : copy.bmax;
				copy.bmin.x = copy.positions[v].x < copy.bmin.x ? copy.positions[v].x : copy.bmin.x;
				copy.bmin.y = copy.positions[v].y < copy.bmin.y ? copy.positions[v].y : copy.bmin.y;
				copy.bmin.z = copy.positions[v].z < copy.bmin.z ? copy.positions[v].z : copy.bmin.z;
				copy.bmax.x = copy.positions[v].x > copy.bmax.x ? copy.positions[v].x : copy.bmax.x;
				copy.bmax.y = copy.positions[v].y > copy.bmax.y ? copy.positions[v].y : copy.bmax.y;
				copy.bmax.z = copy.positions[v].z > copy.bmax.z ? copy.positions[v].z : copy.bmax.z;
			}
			for (uint32 v = 0; v < (uint32)copy.normals.Size(); ++v) {
				copy.normals[v] = RotateQuartersY(copy.normals[v], quarters);
			}
			for (uint32 b = 0; b < (uint32)armature.bones.Size(); ++b) {
				armature.bones[b].head = RotateQuartersY(armature.bones[b].head, quarters);
				armature.bones[b].tail = RotateQuartersY(armature.bones[b].tail, quarters);
			}
			const bool ok = ApplyAutoWeights(copy, armature, weights, method, report, innerVisibility, landmarksInsideVolume);
			for (uint32 b = 0; b < (uint32)armature.bones.Size(); ++b) {
				armature.bones[b].head = RotateQuartersY(armature.bones[b].head, 4 - quarters);
				armature.bones[b].tail = RotateQuartersY(armature.bones[b].tail, 4 - quarters);
			}
			return ok;
		}

		bool NkRigDocument::BuildRig(NkRigTemplate t, bool autoWeights, NkAutoWeightMethod method, NkAutoWeightReport *report) {
			Begin("Rig automatique", NK_RigPart_Armature | NK_RigPart_Weights | NK_RigPart_Controls | NK_RigPart_Landmarks);
			if (landmarks.Empty() || rigTemplate != t) {
				rigTemplate = t;
				NkAutoRigOptions o;
				o.landmarksInsideVolume = landmarksInsideVolume; // (etude-rig-tripo-20) faux par defaut : comme avant
				(void)NkRigDetectLandmarks(mesh, t, o, landmarks, nullptr);
			}
			NkAutoRigOptions opt;
			NkArmature rebuilt;
			if (!NkRigBuildArmature(t, landmarks, opt, rebuilt)) {
				Restore(mUndo[(uint32)mUndo.Size() - 1u]);
				Cancel();
				return false;
			}
			// Des uid NEUFS : les os d'avant ne pretent pas leur identite (ni leurs pistes).
			const uint32 base = armature.nextUid;
			for (uint32 k = 0; k < rebuilt.Count(); ++k) {
				rebuilt.bones[k].uid = base + k;
			}
			rebuilt.nextUid = base + rebuilt.Count();
			armature = rebuilt;
			NkRigGenerateControls(t, armature, controls);
			weights.Resize(mesh.VertexCount());
			for (uint32 v = 0; v < weights.VertexCount(); ++v) {
				NkSkinInfluence *s = weights.Of(v);
				for (uint32 k = 0; k < NkSkinWeights::kSlots; ++k) {
					s[k] = NkSkinInfluence{};
				}
			}
			if (autoWeights) {
				NkAutoWeightOptions wo;
				wo.method = method;
				// (08/12/2026, etude-rig-tripo-9) L'appel direct ci-dessous laissait les os de torsion entrer dans
				// la methode et sautait la passe s(t) : le rig du panneau n'etait pas celui d'AutoWeights (torsion
				// totale 453,9 contre 537,0, banc-rig de -8). Garde pour la seule contre-epreuve
				// NK_RIG_BUILDRIG_SANS_TORSION=1 (CRITERES_9, U3) ; le chemin normal est ApplyAutoWeights.
				const char *previous = env::GetEnvVar("NK_RIG_BUILDRIG_SANS_TORSION");
				if (previous != nullptr && previous[0] == '1') {
					(void)NkAutoWeights(mesh, armature, wo, weights, report);
				} else {
					// (08/12/2026, etude-rig-tripo-19) l'option du document passe aussi :
					// (void)ApplyAutoWeights(mesh, armature, weights, methode, report);
					// (void)ApplyAutoWeights(mesh, armature, weights, methode, report, weightInnerVisibility);
					// (etude-rig-tripo-21) et l'option des reperes, pour Z1 et Z2 :
					// (etude-rig-tripo-24) avant : (void)ApplyAutoWeights(... memes arguments) ; l'etude passe par le banc d'invariance.
					(void)ApplyAutoWeightsStudy(mesh, armature, weights, method, report, weightInnerVisibility, landmarksInsideVolume);
				}
			}
			Touch(NK_RigPart_Armature | NK_RigPart_Weights | NK_RigPart_Controls | NK_RigPart_Landmarks);
			return true;
		}

		void NkRigDocument::ImportJoints(const NkMat4f *world, const int32 *parent, const NkString *names, uint32 n) {
			armature = NkArmature::FromJoints(world, parent, names, n);
			Touch(NK_RigPart_Armature);
		}

		uint32 NkRigDocument::GenerateControls(NkRigTemplate t) {
			NkVector<NkRigControl> created;
			NkRigGenerateControls(t, armature, created);
			if (created.Empty()) {
				return 0;
			}
			Begin("Controles du gabarit", NK_RigPart_Controls);
			controls = created;
			Touch(NK_RigPart_Controls);
			return (uint32)controls.Size();
		}

		// =====================================================================
		// LA PEAU
		// =====================================================================
		bool NkRigDocument::AutoWeights(NkAutoWeightMethod method, NkAutoWeightReport *report) {
			Begin("Poids automatiques", NK_RigPart_Weights);
			// (08/12/2026, etude-rig-tripo-9) Le corps d'ici (os de torsion hors de la methode, puis passe s(t))
			// a ete DEPLACE, inchange, dans ApplyAutoWeights (plus haut) : BuildRig passe desormais par lui aussi.
			// (08/12/2026, etude-rig-tripo-19) l'option du document passe aussi :
			// if (!ApplyAutoWeights(mesh, armature, weights, methode, report)) {
			// if (!ApplyAutoWeights(mesh, armature, weights, methode, report, weightInnerVisibility)) {
			// (etude-rig-tripo-21) et l'option des reperes, pour Z1 et Z2 :
			// (etude-rig-tripo-24) avant : if (!ApplyAutoWeights(... memes arguments)) { ; le banc d'invariance.
			if (!ApplyAutoWeightsStudy(mesh, armature, weights, method, report, weightInnerVisibility, landmarksInsideVolume)) {
				Cancel();
				return false;
			}
			Touch(NK_RigPart_Weights);
			return true;
		}

		void NkRigDocument::BeginStroke(const char *label) {
			if (mStroke) {
				return;
			}
			Begin(label, NK_RigPart_Weights);
			mStroke = true;
			mStrokeChanges = 0;
		}

		uint32 NkRigDocument::Dab(int32 bone, const NkWeightBrush &brush, const uint32 *verts, const float32 *factors, uint32 n) {
			if (!mStroke) {
				BeginStroke();
			}
			NkWeightBrush b = brush;
			b.symmetryX = brush.symmetryX;
			const uint32 c = NkApplyBrush(weights, mesh, armature, bone, b, verts, factors, n);
			mStrokeChanges += c;
			if (c > 0) {
				Touch(NK_RigPart_Weights);
			}
			return c;
		}

		void NkRigDocument::EndStroke() {
			if (!mStroke) {
				return;
			}
			mStroke = false;
			if (mStrokeChanges == 0) {
				Cancel();
			}
		}

		bool NkRigDocument::SetVertexWeight(uint32 v, int32 bone, float32 w, bool normalize) {
			if (v >= weights.VertexCount() || bone < 0 || (uint32)bone >= armature.Count()) {
				return false;
			}
			Begin("Poids d'un sommet", NK_RigPart_Weights);
			NkWeightBrush b;
			b.mode = NkBrushMode::NK_BrushMode_Replace;
			b.value = w;
			b.strength = 1.f;
			b.autoNormalize = normalize;
			const float32 one = 1.f;
			(void)NkApplyBrush(weights, mesh, armature, bone, b, &v, &one, 1);
			Touch(NK_RigPart_Weights);
			return true;
		}

		void NkRigDocument::NormalizeWeights() {
			Begin("Normaliser les poids", NK_RigPart_Weights);
			weights.NormalizeAll();
			Touch(NK_RigPart_Weights);
		}

		void NkRigDocument::LimitWeights(uint32 n) {
			Begin("Limiter les influences", NK_RigPart_Weights);
			weights.LimitAll(n);
			Touch(NK_RigPart_Weights);
		}

		uint32 NkRigDocument::PruneWeights(float32 threshold) {
			Begin("Nettoyer les poids", NK_RigPart_Weights);
			const uint32 r = weights.Prune(threshold);
			if (r == 0) {
				Cancel();
				return 0;
			}
			Touch(NK_RigPart_Weights);
			return r;
		}

		uint32 NkRigDocument::MirrorWeights(bool fromLeft) {
			Begin("Poids en miroir", NK_RigPart_Weights);
			const uint32 r = weights.MirrorX(mesh, armature, fromLeft);
			if (r == 0) {
				Cancel();
				return 0;
			}
			Touch(NK_RigPart_Weights);
			return r;
		}

		// =====================================================================
		// LES FORMES
		// =====================================================================
		int32 NkRigDocument::AddShape(const char *name) {
			Begin("Nouvelle forme", NK_RigPart_Shapes);
			const int32 k = shapes.AddFromBasis(name);
			if (k < 0) {
				Cancel();
				return -1;
			}
			Touch(NK_RigPart_Shapes);
			return k;
		}

		int32 NkRigDocument::AddShapeFromPositions(const char *name, const NkVec3f *pos, uint32 n) {
			Begin("Forme depuis la pose", NK_RigPart_Shapes);
			const int32 k = shapes.AddFromPositions(name, pos, n);
			if (k < 0) {
				Cancel();
				return -1;
			}
			Touch(NK_RigPart_Shapes);
			return k;
		}

		int32 NkRigDocument::AddShapeFromMix(const char *name) {
			Begin("Forme depuis le melange", NK_RigPart_Shapes);
			const int32 k = shapes.AddFromMix(name);
			if (k < 0) {
				Cancel();
				return -1;
			}
			Touch(NK_RigPart_Shapes);
			return k;
		}

		bool NkRigDocument::RemoveShape(uint32 k) {
			if (k == 0 || k >= shapes.Count()) {
				return false;
			}
			Begin("Supprimer une forme", NK_RigPart_Shapes);
			shapes.Remove(k);
			Touch(NK_RigPart_Shapes);
			return true;
		}

		NkString NkRigDocument::RenameShape(uint32 k, const char *name) {
			if (k >= shapes.Count() || name == nullptr || name[0] == '\0') {
				return NkString();
			}
			Begin("Renommer une forme", NK_RigPart_Shapes);
			const NkString r = shapes.Rename(k, name);
			Touch(NK_RigPart_Shapes);
			return r;
		}

		void NkRigDocument::SetShapeValue(uint32 k, float32 v) {
			if (k == 0 || k >= shapes.Count()) {
				return;
			}
			Begin("Valeur d'une forme", NK_RigPart_Shapes, 0x10000u + k);
			shapes.SetValue(k, v);
			Touch(NK_RigPart_Shapes);
		}

		bool NkRigDocument::SetShapeRelative(uint32 k, int32 r) {
			if (k == 0 || k >= shapes.Count() || r < 0 || (uint32)r >= shapes.Count() || r == (int32)k) {
				return false;
			}
			Begin("Forme relative", NK_RigPart_Shapes);
			shapes.keys[k].relativeTo = r;
			Touch(NK_RigPart_Shapes);
			return true;
		}

		bool NkRigDocument::SetShapeDriver(uint32 k, const NkShapeDriver &d) {
			if (k == 0 || k >= shapes.Count()) {
				return false;
			}
			Begin("Pilote d'une forme", NK_RigPart_Shapes);
			shapes.keys[k].driver = d;
			Touch(NK_RigPart_Shapes);
			return true;
		}

		void NkRigDocument::MoveShapeVertices(uint32 k, const uint32 *verts, const float32 *factors, uint32 n, const NkVec3f &delta, uint32 fusion) {
			if (k >= shapes.Count() || n == 0) {
				return;
			}
			Begin("Sculpter une forme", NK_RigPart_Shapes, fusion);
			shapes.MoveVertices(k, verts, factors, n, delta, symmetry, &mesh.mirror);
			Touch(NK_RigPart_Shapes);
		}

		void NkRigDocument::SculptShape(uint32 k, NkShapeBrush brush, const uint32 *verts, const float32 *factors, uint32 n, float32 amount,
										uint32 fusion) {
			if (k == 0 || k >= shapes.Count() || n == 0) {
				return;
			}
			Begin("Sculpter une forme", NK_RigPart_Shapes, fusion);
			shapes.SculptVertices(k, brush, verts, factors, n, amount, mesh, symmetry);
			Touch(NK_RigPart_Shapes);
		}

		void NkRigDocument::LockBoneWeights(uint32 bone, bool on) {
			if (bone >= armature.Count() || weights.Locked((int32)bone) == on) {
				return;
			}
			Begin(on ? "Verrouiller les poids d'un os" : "Deverrouiller les poids d'un os", NK_RigPart_Weights);
			weights.Lock((int32)bone, on);
			Touch(NK_RigPart_Weights);
		}

		uint32 NkRigDocument::WeightValues(int32 bone, const uint32 *verts, const float32 *values, uint32 n, float32 force,
										   const NkWeightBrush &brush) {
			if (bone < 0 || (uint32)bone >= armature.Count() || n == 0) {
				return 0;
			}
			Begin("Degrade de poids", NK_RigPart_Weights);
			NkWeightBrush b = brush;
			b.symmetryX = symmetry;
			const uint32 c = NkApplyWeightValues(weights, mesh, armature, bone, b, verts, values, n, force);
			if (c == 0) {
				Cancel();
				return 0;
			}
			Touch(NK_RigPart_Weights);
			return c;
		}

		int32 NkRigDocument::MirrorShape(uint32 k) {
			if (k == 0 || k >= shapes.Count()) {
				return -1;
			}
			Begin("Forme en miroir", NK_RigPart_Shapes);
			const int32 j = shapes.Mirror(k, mesh.mirror);
			if (j < 0) {
				Cancel();
				return -1;
			}
			Touch(NK_RigPart_Shapes);
			return j;
		}

		const char *const *NkRigDocument::FaceShapeNames(uint32 &n) {
			static const char *const kNames[] = {"machoire_ouverte", "sourire", "joues_gonflees", "sourcils_leves",
												"clin_oeil.L", "clin_oeil.R", "levres_pincees"};
			n = (uint32)(sizeof(kNames) / sizeof(kNames[0]));
			return kNames;
		}

		namespace {
			/// Une bosse lisse : 1 au centre, 0 a +/- `demi`.
			float32 Bump(float32 t, float32 c, float32 half) {
				const float32 u = (t - c) / half;
				const float32 a = 1.f - u * u;
				return a > 0.f ? a * a : 0.f;
			}
			float32 Ramp(float32 t, float32 a, float32 b) {
				float32 u = (t - a) / (b - a);
				u = u < 0.f ? 0.f : (u > 1.f ? 1.f : u);
				return u * u * (3.f - 2.f * u);
			}
		} // namespace

		uint32 NkRigDocument::AddFaceShapes(const NkVector<NkString> &names, NkString *reason) {
			// LA TETE : l'os « head », sinon les reperes menton / sommet.
			NkVec3f base, top;
			const int32 head = armature.Find("head");
			if (head >= 0) {
				base = armature.bones[(uint32)head].head;
				top = armature.bones[(uint32)head].tail;
			} else if (NkRigFindLandmark(landmarks, "menton") >= 0 && NkRigFindLandmark(landmarks, "sommet_tete") >= 0) {
				base = landmarks[(uint32)NkRigFindLandmark(landmarks, "menton")].position;
				top = landmarks[(uint32)NkRigFindLandmark(landmarks, "sommet_tete")].position;
			} else {
				if (reason != nullptr) {
					*reason = NkString("aucune tete reperee : il faut un os « head » ou les reperes « menton » et « sommet_tete »");
				}
				return 0;
			}
			const float32 H = Dist(base, top);
			if (!(H > 1e-5f) || shapes.VertexCount() == 0) {
				if (reason != nullptr) {
					*reason = NkString("tete degeneree ou maillage vide");
				}
				return 0;
			}
			const NkVec3f c = Lerp(base, top, 0.42f);
			NkVector<uint32> zone;
			// Une COPIE : les formes ajoutees plus bas reallouent le tableau des formes.
			const NkVector<NkVec3f> b0 = shapes.keys[0].positions;
			for (uint32 v = 0; v < (uint32)b0.Size(); ++v) {
				if (Dist(b0[v], c) < H * 0.75f && b0[v].y > base.y - 0.08f * H) {
					zone.PushBack(v);
				}
			}
			if (zone.Empty()) {
				if (reason != nullptr) {
					*reason = NkString("aucun sommet dans la tete");
				}
				return 0;
			}
			Begin("Formes de visage", NK_RigPart_Shapes);
			uint32 created = 0;
			for (uint32 n = 0; n < (uint32)names.Size(); ++n) {
				const NkString &name = names[n];
				uint32 count = 0;
				const char *const *kNames = FaceShapeNames(count);
				bool known = false;
				for (uint32 q = 0; q < count; ++q) {
					known = known || name == NkString(kNames[q]);
				}
				if (!known) {
					continue;
				}
				const int32 k = shapes.AddFromBasis(name.CStr());
				if (k < 0) {
					continue;
				}
				NkVector<NkVec3f> &p = shapes.keys[(uint32)k].positions;
				for (uint32 z = 0; z < (uint32)zone.Size(); ++z) {
					const uint32 v = zone[z];
					const NkVec3f u = Mul(Sub(b0[v], c), 1.f / H);
					const float32 front = Ramp(u.z, -0.05f, 0.25f);
					const float32 sx = u.x >= 0.f ? 1.f : -1.f;
					NkVec3f d = V(0.f, 0.f, 0.f);
					if (name == NkString("machoire_ouverte")) {
						const float32 w = Ramp(-u.y, 0.02f, 0.3f) * Bump(u.x, 0.f, 0.5f) * (0.35f + 0.65f * front);
						d = V(0.f, -0.12f * w, -0.03f * w);
					} else if (name == NkString("sourire")) {
						const float32 w = Bump(u.y, -0.2f, 0.14f) * Bump(std::fabs(u.x), 0.22f, 0.16f) * front;
						d = V(sx * 0.02f * w, 0.035f * w, -0.015f * w);
					} else if (name == NkString("joues_gonflees")) {
						const float32 w = Bump(u.y, -0.08f, 0.2f) * Bump(std::fabs(u.x), 0.32f, 0.2f) * Ramp(u.z, -0.25f, 0.1f);
						d = V(sx * 0.045f * w, 0.f, 0.015f * w);
					} else if (name == NkString("sourcils_leves")) {
						const float32 w = Bump(u.y, 0.2f, 0.12f) * Bump(u.x, 0.f, 0.38f) * front;
						d = V(0.f, 0.04f * w, 0.005f * w);
					} else if (name == NkString("clin_oeil.L") || name == NkString("clin_oeil.R")) {
						const float32 side = name == NkString("clin_oeil.L") ? 1.f : -1.f;
						const float32 w = Bump(u.y, 0.08f, 0.1f) * Bump(u.x * side, 0.18f, 0.13f) * front;
						d = V(0.f, -0.03f * w, -0.02f * w);
					} else if (name == NkString("levres_pincees")) {
						const float32 w = Bump(u.y, -0.2f, 0.1f) * Bump(u.x, 0.f, 0.18f) * front;
						d = V(-u.x * 0.25f * w, -(u.y + 0.2f) * 0.3f * w, -0.025f * w);
					}
					p[v] = Add(p[v], Mul(d, H));
				}
				++created;
			}
			if (created == 0) {
				Cancel();
				if (reason != nullptr) {
					*reason = NkString("aucun nom de forme reconnu");
				}
				return 0;
			}
			Touch(NK_RigPart_Shapes);
			return created;
		}

	} // namespace anim
} // namespace nkentseu
