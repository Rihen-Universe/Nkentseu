/**
 * @file test_hfsm.cpp
 * @brief la machine a etats HIERARCHIQUE (2026-09-29).
 * @details PRE-ENREGISTREMENT (ecrit avant le premier build) :
 *            (h0)  l'API PLATE d'avant rend les memes choix : premier AddState courant,
 *                  seuils float, any-state from=-1, premiere transition vraie dans
 *                  l'ordre d'ajout, rappels debut/fin
 *            (h0b) DIFFERENTIEL : l'ancienne machine (recopiee en oracle) et la neuve,
 *                  sur 300 definitions plates tirees au hasard, rendent les memes etats,
 *                  les memes rappels et la meme pose, pas a pas
 *            (h1)  sous-machine : on y ENTRE par son etat d'entree (SetEntryState), une
 *                  transition DEPUIS le composite tient de n'importe quel enfant, et on
 *                  en SORT ; chemin "Sol/marche", IsInState du composite
 *            (h2)  any-state PAR NIVEAU : celle de « Air » ne tire que dedans, celle de
 *                  la racine de partout ; une cible deja active n'est pas re-entree
 *            (h3)  un declencheur est CONSOMME au tir : deux transitions sur le meme
 *                  declencheur, une seule tire ; pose pendant un fondu, il attend la fin
 *            (h4)  conditions combinees (ET), priorites, niveau englobant d'abord,
 *                  NK_CondKind_Time_In_State
 *            (h5)  fondu entre FEUILLES de niveaux differents (0 -> niveau 2) : a mi-fondu
 *                  l'os est a mi-chemin, poids 0,5 ; apres, la feuille cible est courante
 *            (h6)  parametres PARTAGES : par tous les niveaux, et entre deux machines
 *            (h7b) un clip qui annonce un milliard d'os (ou de cles) est refuse, et vite
 *            (h7)  un .nkanim v1 et un v2 ecrits A LA MAIN se relisent ; un clip
 *                  s'ecrit toujours en v2, octet pour octet
 *            (h8)  .nkanimctl (decision de Rihen du 30/09) : magic 'NKAC', la machine
 *                  fait l'aller-retour et se comporte pareil ; une section inconnue est
 *                  sautee ; lu comme CLIP, il est refuse (et le clip reste intact)
 *            (h8b) le .nkanim v3 que la machine ecrivait le 29/09 se RELIT toujours ;
 *                  le clip le refuse en le nommant ; un magic etranger est refuse
 *            (h9)  UNE definition, deux personnages (GetRuntime / SetRuntime) : chacun
 *                  avance comme s'il avait sa propre machine
 *            (h10) (10/12/2026) NK_CondKind_Time_In_State depuis le DEBUT du clip (fondu d'entree
 *                  compris) ; contre-epreuve NK_RT_MUTATION=exit_from_fade_end
 *
 *          Contre-epreuves faites a la main (mutation temporaire, puis remise) : voir
 *          le rapport de la branche comble/nkanima-hfsm.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKAnima/NKAnima.h"
#include "NKFileSystem/NkFile.h"
#include "NKPlatform/NkEnv.h" // (h10) la contre-epreuve NK_RT_MUTATION

#include <cstring>

using namespace nkentseu;
using SM = anim::NkAnimStateMachine;
using Kind = anim::NkAnimStateMachine::NkCondKind;

namespace {
	// Un clip « legacy » (matrices directes) d'un os, fige en x : son os est
	// une translation pure, ce qui rend le fondu lisible au chiffre pres.
	anim::NkAnimationClip ClipX(const char *name, float32 x) {
		anim::NkAnimationClip c;
		c.name = name;
		c.ResizeBones(1);
		const math::NkMat4f m = math::NkMat4f::Translate(math::NkVec3f(x, 0.f, 0.f));
		c.AddBoneKey(0, 0.f, m);
		c.AddBoneKey(0, 1.f, m);
		c.duration = 1.f;
		return c;
	}

	float32 BoneX(const SM &sm) {
		const anim::NkAnimationState &s = sm.GetState();
		return s.boneMatrices.Empty() ? -999.f : s.boneMatrices[0][3][0];
	}

	// La machine de plateforme d'Unkeny, en plus petit : Sol{idle, marche},
	// Air{saut, chute}. Les index sont rendus pour les temoins.
	struct NkTestPlatform {
			SM sm;
			int32 ground = -1, idle = -1, walk = -1, air = -1, jump = -1, fall = -1;

			NkTestPlatform() {
				ground = sm.AddSubMachine("Sol");
				idle = sm.AddEmptyState("idle", ground);
				walk = sm.AddEmptyState("marche", ground);
				air = sm.AddSubMachine("Air");
				jump = sm.AddEmptyState("saut", air);
				fall = sm.AddEmptyState("chute", air);
				sm.DeclareParam("auSol", SM::NkParamKind::NK_ParamKind_Bool, 1.f);
				int32 t = sm.AddTransitionEx(idle, walk, 0.f);
				sm.AddCondition(t, "vitesse", Kind::NK_CondKind_Float_Greater, 0.1f);
				t = sm.AddTransitionEx(walk, idle, 0.f);
				sm.AddCondition(t, "vitesse", Kind::NK_CondKind_Float_Less, 0.1f);
				t = sm.AddTransitionEx(ground, jump, 0.f, 1);
				sm.AddCondition(t, "saut", Kind::NK_CondKind_Trigger);
				t = sm.AddTransitionEx(ground, fall, 0.f);
				sm.AddCondition(t, "auSol", Kind::NK_CondKind_Bool_False);
				t = sm.AddTransitionEx(jump, fall, 0.f);
				sm.AddCondition(t, "vy", Kind::NK_CondKind_Float_Less, 0.f);
				t = sm.AddTransitionEx(air, ground, 0.f);
				sm.AddCondition(t, "auSol", Kind::NK_CondKind_Bool_True);
				sm.AddCondition(t, "vy", Kind::NK_CondKind_Float_Less, 0.01f);
			}
	};

	void PutU32(NkVector<nk_uint8> &b, uint32 v) {
		for (int32 k = 0; k < 4; ++k) {
			b.PushBack((nk_uint8)((v >> (8 * k)) & 0xFFu));
		}
	}

	void PutF32(NkVector<nk_uint8> &b, float32 v) {
		uint32 u = 0;
		std::memcpy(&u, &v, 4);
		PutU32(b, u);
	}

	void PutStr(NkVector<nk_uint8> &b, const char *s) {
		const uint32 n = (uint32)std::strlen(s);
		PutU32(b, n);
		for (uint32 i = 0; i < n; ++i) {
			b.PushBack((nk_uint8)s[i]);
		}
	}

	// Un .nkanim ecrit OCTET PAR OCTET d'apres le commentaire de format, pas
	// par SaveBinary : un aller-retour par le meme code aurait la meme erreur
	// dans les deux sens. Un os, deux cles (x = 1 puis x = 3).
	NkVector<nk_uint8> NkanimHandwritten(uint32 version) {
		NkVector<nk_uint8> b;
		PutU32(b, 0x4E414B4Eu);
		PutU32(b, version);
		PutStr(b, "ancien");
		PutF32(b, 2.f);	 // duration
		PutF32(b, 24.f); // fps
		b.PushBack(1);	 // loop
		PutU32(b, 1);	 // boneCount
		PutStr(b, "os0");
		b.PushBack(1); // enabled
		PutU32(b, 2);
		for (int32 k = 0; k < 2; ++k) {
			PutF32(b, (float32)k * 2.f);
			const math::NkMat4f m = math::NkMat4f::Translate(math::NkVec3f(k == 0 ? 1.f : 3.f, 0.f, 0.f));
			for (int32 i = 0; i < 16; ++i) {
				PutF32(b, m.data[i]);
			}
			b.PushBack((nk_uint8)anim::NkInterpMode::NK_InterpMode_Linear);
		}
		if (version >= 2) {
			b.PushBack(1); // skeletalLocal
			PutU32(b, 1);  // jointParent
			PutU32(b, (uint32)-1);
			PutU32(b, 0); // inverseBind
			PutU32(b, 1); // topo
			PutU32(b, 0);
		}
		return b;
	}

	// ── L'ORACLE du chemin plat ────────────────────────────────────────────────
	// NkAnimStateMachine d'AVANT le 2026-09-29 (commit 07a5a050a), recopiee pour
	// le choix d'etat, le fondu et la pose des clips « legacy » : memes tables
	// de parametres (deux NkHashMap), meme boucle, meme `break`. Le temoin (h0b)
	// fait tourner les deux machines sur des definitions tirees au hasard et
	// exige les MEMES etats, les MEMES rappels et la MEME pose a chaque pas.
	class NkOldStateMachine {
		public:
			int32 AddState(const NkString &name, const anim::NkAnimationClip *clip) {
				St s;
				s.name = name;
				s.clip = clip;
				mStates.PushBack(s);
				if (mCurrent < 0)
					mCurrent = (int32)mStates.Size() - 1;
				return (int32)mStates.Size() - 1;
			}

			void AddTransition(int32 from, int32 to, const NkString &paramName, Kind kind, float32 threshold,
							   float32 fadeDur) {
				Tr tr;
				tr.from = from;
				tr.to = to;
				tr.param = paramName;
				tr.kind = kind;
				tr.threshold = threshold;
				tr.fadeDur = fadeDur;
				mTransitions.PushBack(tr);
			}

			void SetBool(const NkString &name, bool v) {
				mBools[name] = v;
			}

			void SetFloat(const NkString &name, float32 v) {
				mFloats[name] = v;
			}

			void ForceState(int32 idx) {
				if (idx >= 0 && idx < (int32)mStates.Size()) {
					mCurrent = idx;
					mNext = -1;
					mFadeT = 0.f;
				}
			}

			int32 GetCurrentState() const {
				return mCurrent;
			}

			float32 X() const {
				return mBones.Empty() ? -999.f : mBones[0][3][0];
			}

			NkVector<NkString> logLines;

			void Update(float32 dt) {
				if (mCurrent < 0 || mCurrent >= (int32)mStates.Size())
					return;
				if (mNext < 0) {
					for (uint32 i = 0; i < (uint32)mTransitions.Size(); i++) {
						const Tr &tr = mTransitions[i];
						if (tr.to < 0 || tr.to >= (int32)mStates.Size() || tr.to == mCurrent)
							continue;
						if (tr.from >= 0 && tr.from != mCurrent)
							continue;
						if (!CondTrue(tr))
							continue;
						mNext = tr.to;
						mFadeDur = tr.fadeDur > 1e-3f ? tr.fadeDur : 1e-3f;
						mFadeT = mFadeDur;
						mStates[(uint32)mNext].time = 0.f;
						logLines.PushBack(mStates[(uint32)mCurrent].name + ">" + mStates[(uint32)mNext].name + ":0");
						break;
					}
				}
				Eval(mCurrent, dt, mBones);
				if (mNext >= 0) {
					Eval(mNext, dt, mNextBones);
					mFadeT -= dt;
					const float32 w = 1.f - (mFadeT > 0.f ? mFadeT / mFadeDur : 0.f);
					for (uint32 i = 0; i < (uint32)mBones.Size() && i < (uint32)mNextBones.Size(); i++) {
						for (int r = 0; r < 4; r++)
							for (int c = 0; c < 4; c++)
								mBones[i][r][c] = mBones[i][r][c] + (mNextBones[i][r][c] - mBones[i][r][c]) * w;
					}
					if (mFadeT <= 0.f) {
						const int32 prev = mCurrent;
						mCurrent = mNext;
						mNext = -1;
						logLines.PushBack(mStates[(uint32)prev].name + ">" + mStates[(uint32)mCurrent].name + ":1");
					}
				}
			}

		private:
			struct St {
					NkString name;
					const anim::NkAnimationClip *clip = nullptr;
					float32 time = 0.f;
			};

			struct Tr {
					int32 from = -1;
					int32 to = -1;
					NkString param;
					Kind kind = Kind::NK_CondKind_Bool_True;
					float32 threshold = 0.f;
					float32 fadeDur = 0.25f;
			};

			bool CondTrue(const Tr &tr) const {
				if (tr.kind == Kind::NK_CondKind_Bool_True) {
					const bool *b = mBools.Find(tr.param);
					return b && *b;
				}
				const float32 *f = mFloats.Find(tr.param);
				const float32 v = f ? *f : 0.f;
				return (tr.kind == Kind::NK_CondKind_Float_Greater) ? (v > tr.threshold) : (v < tr.threshold);
			}

			void Eval(int32 idx, float32 dt, NkVector<math::NkMat4f> &out) {
				St &st = mStates[(uint32)idx];
				if (!st.clip)
					return;
				st.time += dt;
				const float32 dur = st.clip->duration > 1e-4f ? st.clip->duration : 1.f;
				st.time -= floorf(st.time / dur) * dur;
				out.Resize(st.clip->boneCount);
				for (uint32 i = 0; i < st.clip->boneCount; i++)
					out[i] = st.clip->boneTracks[i].Evaluate(st.time);
			}

			NkVector<St> mStates;
			NkVector<Tr> mTransitions;
			NkHashMap<NkString, bool> mBools;
			NkHashMap<NkString, float32> mFloats;
			int32 mCurrent = -1;
			int32 mNext = -1;
			float32 mFadeT = 0.f;
			float32 mFadeDur = 0.f;
			NkVector<math::NkMat4f> mBones, mNextBones;
	};

	// Tirage reproductible (LCG de Numerical Recipes) : une graine = un scenario.
	struct NkTestRandom {
			uint32 e;

			explicit NkTestRandom(uint32 seed) : e(seed) {
			}

			uint32 U() {
				e = e * 1664525u + 1013904223u;
				return e >> 8;
			}

			int32 Between(int32 lo, int32 hi) {
				return lo + (int32)(U() % (uint32)(hi - lo + 1));
			}

			float32 F(float32 lo, float32 hi) {
				return lo + (hi - lo) * (float32)(U() % 10001u) / 10000.f;
			}
	};
} // namespace

// (h0)
TEST_CASE(NKAnima, HFSM_h0_FlatApiUnchanged) {
	anim::NkAnimationClip a = ClipX("idle", 0.f);
	anim::NkAnimationClip b = ClipX("walk", 1.f);
	anim::NkAnimationClip c = ClipX("jump", 2.f);
	SM sm;
	const int32 idle = sm.AddState("idle", &a);
	ASSERT_EQUAL(0, sm.GetCurrentState()); // le premier AddState est courant, sans Update
	const int32 walk = sm.AddState("walk", &b);
	const int32 jump = sm.AddState("jump", &c);
	ASSERT_EQUAL(0, sm.GetCurrentState());
	sm.AddTransition(idle, walk, "speed", Kind::NK_CondKind_Float_Greater, 0.5f, 0.f);
	sm.AddTransition(walk, idle, "speed", Kind::NK_CondKind_Float_Less, 0.2f, 0.f);
	sm.AddTransition(-1, jump, "jump", Kind::NK_CondKind_Bool_True, 0.f, 0.f);
	int32 starts = 0, ends = 0;
	sm.SetTransitionCallback([&](const NkString &, const NkString &, bool finished) {
		// Compte les fins et les débuts de transition.
		(finished ? ends : starts)++;
	});
	sm.Update(0.1f);
	ASSERT_EQUAL(idle, sm.GetCurrentState());
	sm.SetFloat("speed", 0.6f);
	sm.Update(0.1f);
	ASSERT_EQUAL(walk, sm.GetCurrentState());
	sm.SetFloat("speed", 0.3f); // ni < 0,2 ni > 0,5 : on reste
	sm.Update(0.1f);
	ASSERT_EQUAL(walk, sm.GetCurrentState());
	sm.SetBool("jump", true);
	sm.Update(0.1f);
	ASSERT_EQUAL(jump, sm.GetCurrentState());
	ASSERT_TRUE(sm.GetCurrentStateName() == "jump");
	sm.Update(0.1f); // cible deja courante : l'any-state ne re-entre pas
	ASSERT_EQUAL(jump, sm.GetCurrentState());
	ASSERT_EQUAL(2, starts);
	ASSERT_EQUAL(2, ends);
	ASSERT_NEAR(2.f, BoneX(sm), 1e-4f);
	sm.SetBool("jump", false);
	sm.SetFloat("speed", 0.1f); // walk -> idle ne part pas de jump
	sm.Update(0.1f);
	ASSERT_EQUAL(jump, sm.GetCurrentState());
	sm.ForceState(idle);
	ASSERT_EQUAL(idle, sm.GetCurrentState());

	// Deux any-state vraies ensemble : la PREMIERE ajoutee gagne. Et l'ancienne
	// regle jusque dans son travers : la cible atteinte, la premiere saute (sa
	// cible est courante) et la seconde tire : elles alternent. Ce n'est pas
	// une qualite, c'est ce que faisait le code : le chemin plat le garde.
	SM n;
	n.AddState("a", &a);
	const int32 nb = n.AddState("b", &b);
	const int32 nc = n.AddState("c", &c);
	n.AddTransition(-1, nb, "x", Kind::NK_CondKind_Bool_True, 0.f, 0.f);
	n.AddTransition(-1, nc, "x", Kind::NK_CondKind_Bool_True, 0.f, 0.f);
	n.SetBool("x", true);
	n.Update(0.1f);
	ASSERT_EQUAL(nb, n.GetCurrentState());
	n.Update(0.1f);
	ASSERT_EQUAL(nc, n.GetCurrentState());
	n.Update(0.1f);
	ASSERT_EQUAL(nb, n.GetCurrentState());
	// Un meme nom en bool ET en float : deux parametres (comme les deux tables d'avant).
	sm.SetBool("jump", true);
	sm.SetFloat("jump", 7.f);
	ASSERT_TRUE(sm.GetBool("jump"));
	ASSERT_NEAR(7.f, sm.GetFloat("jump"), 1e-6f);
	ASSERT_NEAR(0.f, sm.GetFloat("absent"), 1e-6f);
}

// (h0b) le chemin plat, DIFFERENTIEL contre l'oracle : 300 machines tirees au
// hasard (2 a 5 etats, 1 a 8 transitions, any-state, trois conditions, fondus
// nuls ou non), 80 pas chacune, parametres et ForceState au hasard.
TEST_CASE(NKAnima, HFSM_h0b_FlatDifferentialAgainstOld) {
	static const char *kNames[3] = {"p", "q", "r"};
	int32 gaps = 0;
	int32 switches = 0;
	for (uint32 seed = 1; seed <= 300; ++seed) {
		NkTestRandom h(seed);
		const int32 nStates = h.Between(2, 5);
		NkVector<anim::NkAnimationClip> clips;
		clips.Resize((usize)nStates);
		NkOldStateMachine previous;
		SM isNew;
		NkVector<NkString> logLines;
		isNew.SetTransitionCallback([&](const NkString &from, const NkString &to, bool finished) {
			logLines.PushBack(from + ">" + to + (finished ? ":1" : ":0"));
		});
		for (int32 i = 0; i < nStates; ++i) {
			clips[(usize)i] = ClipX("c", (float32)(i * 3));
			const NkString name = NkString::Format("e%d", i);
			previous.AddState(name, &clips[(usize)i]);
			isNew.AddState(name, &clips[(usize)i]);
		}
		const int32 nTr = h.Between(1, 8);
		for (int32 t = 0; t < nTr; ++t) {
			const int32 from = h.Between(-1, nStates - 1);
			const int32 to = h.Between(0, nStates - 1);
			const Kind k = (Kind)h.Between(0, 2);
			const NkString param(kNames[h.Between(0, 2)]);
			const float32 threshold = h.F(-1.f, 1.f);
			const float32 fade = h.Between(0, 2) == 0 ? 0.f : h.F(0.05f, 0.4f);
			previous.AddTransition(from, to, param, k, threshold, fade);
			isNew.AddTransition(from, to, param, k, threshold, fade);
		}
		for (int32 step = 0; step < 80; ++step) {
			const int32 gesture = h.Between(0, 9);
			const NkString param(kNames[h.Between(0, 2)]);
			if (gesture <= 3) {
				const float32 v = h.F(-1.5f, 1.5f);
				previous.SetFloat(param, v);
				isNew.SetFloat(param, v);
			} else if (gesture <= 6) {
				const bool v = h.Between(0, 1) == 1;
				previous.SetBool(param, v);
				isNew.SetBool(param, v);
			} else if (gesture == 7) {
				const int32 e = h.Between(-1, nStates);
				previous.ForceState(e);
				isNew.ForceState(e);
			}
			const float32 dt = h.F(0.01f, 0.2f);
			previous.Update(dt);
			isNew.Update(dt);
			const float32 dx = previous.X() - BoneX(isNew);
			if (previous.GetCurrentState() != isNew.GetCurrentState() || dx > 1e-4f || dx < -1e-4f) {
				++gaps;
			}
		}
		bool sameLog = logLines.Size() == previous.logLines.Size();
		for (usize i = 0; sameLog && i < logLines.Size(); ++i) {
			sameLog = logLines[i] == previous.logLines[i];
		}
		gaps += sameLog ? 0 : 1;
		switches += (int32)logLines.Size();
	}
	ASSERT_EQUAL(0, gaps);
	// Le temoin n'est pas vide : les scenarios basculent vraiment.
	ASSERT_GREATER(switches, 1000);
}

// (h1)
TEST_CASE(NKAnima, HFSM_h1_SubMachineEntryExit) {
	SM sm;
	const int32 outside = sm.AddEmptyState("dehors");
	const int32 ground = sm.AddSubMachine("Sol");
	const int32 idle = sm.AddEmptyState("idle", ground);
	const int32 walk = sm.AddEmptyState("marche", ground);
	ASSERT_EQUAL(1, sm.GetStateDepth(idle));
	ASSERT_EQUAL(idle, sm.GetEntryState(ground)); // par defaut : le premier enfant
	ASSERT_TRUE(sm.SetEntryState(ground, walk));
	ASSERT_FALSE(sm.SetEntryState(ground, outside));		 // pas un enfant : refuse
	ASSERT_EQUAL(-1, sm.AddEmptyState("orphelin", outside)); // parent qui n'est pas une sous-machine
	int32 t = sm.AddTransitionEx(outside, ground, 0.f);
	sm.AddCondition(t, "entrer", Kind::NK_CondKind_Bool_True);
	t = sm.AddTransitionEx(walk, idle, 0.f);
	sm.AddCondition(t, "arret", Kind::NK_CondKind_Bool_True);
	t = sm.AddTransitionEx(ground, outside, 0.f); // DEPUIS le composite
	sm.AddCondition(t, "sortir", Kind::NK_CondKind_Bool_True);

	sm.Update(0.1f);
	ASSERT_EQUAL(outside, sm.GetCurrentState());
	sm.SetBool("entrer", true);
	sm.Update(0.1f);
	ASSERT_EQUAL(walk, sm.GetCurrentState()); // entree explicite, pas le premier enfant
	ASSERT_TRUE(sm.GetCurrentPath() == "Sol/marche");
	ASSERT_TRUE(sm.IsInState(ground));
	ASSERT_FALSE(sm.IsInState(outside));
	sm.SetBool("entrer", false);
	sm.SetBool("arret", true);
	sm.Update(0.1f);
	ASSERT_EQUAL(idle, sm.GetCurrentState()); // transition INTERIEURE
	sm.SetBool("sortir", true);
	sm.Update(0.1f);
	ASSERT_EQUAL(outside, sm.GetCurrentState()); // sortie depuis un enfant quelconque
	ASSERT_FALSE(sm.IsInState(ground));
	ASSERT_EQUAL(ground, sm.FindState("Sol"));
	ASSERT_EQUAL(walk, sm.FindState("Sol/marche"));
	ASSERT_EQUAL(-1, sm.FindState("Air/marche"));
	// ForceState sur un composite : on y entre par son entree.
	sm.ForceState(ground);
	ASSERT_EQUAL(walk, sm.GetCurrentState());
}

// (h2)
TEST_CASE(NKAnima, HFSM_h2_AnyStatePerLevel) {
	NkTestPlatform p;
	SM &sm = p.sm;
	const int32 dead = sm.AddEmptyState("mort");
	const int32 tAir = sm.AddAnyStateTransition(p.air, p.fall, 0.f);
	sm.AddCondition(tAir, "lourd", Kind::NK_CondKind_Bool_True);
	const int32 tRoot = sm.AddAnyStateTransition(SM::NK_ROOT, dead, 0.f);
	sm.AddCondition(tRoot, "mort", Kind::NK_CondKind_Trigger);
	ASSERT_EQUAL(-1, sm.AddAnyStateTransition(p.idle, dead, 0.f)); // une feuille n'est pas une portee
	int32 switches = 0;
	sm.SetTransitionCallback([&](const NkString &, const NkString &, bool finished) {
		// Compte les transitions terminées.
		switches += finished ? 0 : 1;
	});

	sm.SetBool("lourd", true);
	sm.Update(0.1f);
	ASSERT_EQUAL(p.idle, sm.GetCurrentState()); // any-state de « Air » : muette hors de Air
	sm.SetTrigger("saut");
	sm.Update(0.1f);
	ASSERT_EQUAL(p.jump, sm.GetCurrentState());
	sm.SetFloat("vy", 3.f); // ne tombe pas encore : c'est l'any-state qui doit jouer
	sm.Update(0.1f);
	ASSERT_EQUAL(p.fall, sm.GetCurrentState()); // any-state de Air, depuis saut
	const int32 before = switches;
	sm.Update(0.1f);
	sm.Update(0.1f);
	ASSERT_EQUAL(before, switches); // chute deja active : pas re-entree a chaque trame
	sm.SetTrigger("mort");
	sm.Update(0.1f);
	ASSERT_EQUAL(dead, sm.GetCurrentState()); // any-state de la racine : de partout
}

// (h3)
TEST_CASE(NKAnima, HFSM_h3_TriggerConsumedOnce) {
	anim::NkAnimationClip ca = ClipX("a", 0.f);
	anim::NkAnimationClip cb = ClipX("b", 1.f);
	SM sm;
	const int32 a = sm.AddState("a", &ca);
	const int32 b = sm.AddState("b", &cb);
	int32 t = sm.AddTransitionEx(a, b, 0.f);
	sm.AddCondition(t, "coup", Kind::NK_CondKind_Trigger);
	t = sm.AddTransitionEx(b, a, 0.f);
	sm.AddCondition(t, "coup", Kind::NK_CondKind_Trigger);
	sm.SetTrigger("coup");
	ASSERT_TRUE(sm.GetTrigger("coup"));
	sm.Update(0.1f);
	ASSERT_EQUAL(b, sm.GetCurrentState());
	ASSERT_FALSE(sm.GetTrigger("coup")); // consomme par la transition qui a tire
	sm.Update(0.1f);
	sm.Update(0.1f);
	ASSERT_EQUAL(b, sm.GetCurrentState()); // l'autre transition n'a rien recu

	// Pose PENDANT un fondu : il n'est pas perdu, il tire a la fin du fondu.
	const int32 slow = sm.AddTransitionEx(b, a, 0.5f, 5);
	sm.AddCondition(slow, "lent", Kind::NK_CondKind_Trigger);
	sm.SetTrigger("lent");
	sm.Update(0.1f); // debut du fondu b -> a
	ASSERT_EQUAL(a, sm.GetNextState());
	sm.SetTrigger("coup");
	sm.Update(0.2f);
	sm.Update(0.3f); // fin du fondu : a est courant
	ASSERT_EQUAL(a, sm.GetCurrentState());
	ASSERT_TRUE(sm.GetTrigger("coup")); // toujours pose : pas de transition pendant le fondu
	sm.Update(0.1f);
	ASSERT_EQUAL(b, sm.GetCurrentState());
	ASSERT_FALSE(sm.GetTrigger("coup"));
	// ResetTrigger baisse sans tirer.
	sm.SetTrigger("coup");
	sm.ResetTrigger("coup");
	sm.Update(0.1f);
	ASSERT_EQUAL(b, sm.GetCurrentState());
}

// (h4)
TEST_CASE(NKAnima, HFSM_h4_ConditionsPrioritiesTime) {
	NkTestPlatform p;
	SM &sm = p.sm;
	sm.Update(0.1f);
	ASSERT_EQUAL(p.idle, sm.GetCurrentState());
	// Air -> Sol veut auSol ET vy < 0,01 : en l'air on descend vers la chute.
	sm.SetBool("auSol", false);
	sm.Update(0.1f);
	ASSERT_EQUAL(p.fall, sm.GetCurrentState());
	sm.SetBool("auSol", true);
	sm.SetFloat("vy", 2.f); // au sol mais encore en montee : la conjonction ne tient pas
	sm.Update(0.1f);
	ASSERT_EQUAL(p.fall, sm.GetCurrentState());
	sm.SetFloat("vy", 0.f);
	sm.Update(0.1f);
	ASSERT_EQUAL(p.idle, sm.GetCurrentState()); // entree de Sol

	// Priorite : saut (1) l'emporte sur auSol = false (0), ajoutee avant elle.
	sm.SetBool("auSol", false);
	sm.SetTrigger("saut");
	sm.Update(0.1f);
	ASSERT_EQUAL(p.jump, sm.GetCurrentState());

	// A priorite egale, le niveau ENGLOBANT d'abord, meme ajoute apres.
	SM n;
	const int32 g = n.AddSubMachine("G");
	const int32 x = n.AddEmptyState("x", g);
	const int32 y = n.AddEmptyState("y", g);
	const int32 z = n.AddEmptyState("z");
	int32 t = n.AddTransitionEx(x, y, 0.f);
	n.AddCondition(t, "go", Kind::NK_CondKind_Bool_True);
	t = n.AddTransitionEx(g, z, 0.f);
	n.AddCondition(t, "go", Kind::NK_CondKind_Bool_True);
	n.SetBool("go", true);
	n.Update(0.1f);
	ASSERT_EQUAL(z, n.GetCurrentState());

	// NK_CondKind_Time_In_State : l'etat source compte depuis son ENTREE, et un parent
	// garde son temps quand on change d'enfant.
	SM m;
	const int32 grp = m.AddSubMachine("grp");
	const int32 u = m.AddEmptyState("u", grp);
	const int32 v = m.AddEmptyState("v", grp);
	const int32 w = m.AddEmptyState("w");
	t = m.AddTransitionEx(u, v, 0.f);
	// 0,25 et non 0,3 : trois pas de 0,1 f font 0,3 a un ulp pres, et un seuil
	// pose sur la frontiere teste l'arrondi, pas la machine.
	m.AddCondition(t, "", Kind::NK_CondKind_Time_In_State, 0.25f);
	t = m.AddTransitionEx(grp, w, 0.f);
	m.AddCondition(t, "", Kind::NK_CondKind_Time_In_State, 0.55f);
	m.Update(0.1f);
	m.Update(0.1f);
	ASSERT_EQUAL(u, m.GetCurrentState());
	m.Update(0.1f); // 0,3 s dans u
	ASSERT_EQUAL(v, m.GetCurrentState());
	ASSERT_NEAR(0.3f, m.GetTimeInState(grp), 1e-4f); // grp n'a pas ete re-entre
	m.Update(0.1f);
	m.Update(0.1f);
	ASSERT_EQUAL(v, m.GetCurrentState());
	m.Update(0.1f); // 0,6 s dans grp
	ASSERT_EQUAL(w, m.GetCurrentState());
	ASSERT_NEAR(-1.f, m.GetTimeInState(grp), 1e-6f);
}

// (h5)
TEST_CASE(NKAnima, HFSM_h5_FadeBetweenLevels) {
	anim::NkAnimationClip c0 = ClipX("sol", 0.f);
	anim::NkAnimationClip c2 = ClipX("haut", 10.f);
	SM sm;
	const int32 low = sm.AddState("bas", &c0);			// niveau 0
	const int32 air = sm.AddSubMachine("Air");			// niveau 0
	const int32 summit = sm.AddSubMachine("Cime", air); // niveau 1
	const int32 top = sm.AddState(summit, "haut", &c2); // niveau 2
	ASSERT_EQUAL(2, sm.GetStateDepth(top));
	const int32 t = sm.AddTransitionEx(low, air, 1.f);
	sm.AddCondition(t, "monter", Kind::NK_CondKind_Bool_True);
	sm.Update(0.25f);
	ASSERT_NEAR(0.f, BoneX(sm), 1e-4f);
	sm.SetBool("monter", true);
	sm.Update(0.25f); // declenche : 0,25 s de fondu
	ASSERT_EQUAL(top, sm.GetNextState());
	ASSERT_NEAR(0.25f, sm.GetFadeWeight(), 1e-4f);
	sm.Update(0.25f); // mi-fondu
	ASSERT_NEAR(0.5f, sm.GetFadeWeight(), 1e-4f);
	ASSERT_NEAR(5.f, BoneX(sm), 1e-3f); // l'os a mi-chemin entre les deux FEUILLES
	ASSERT_EQUAL(low, sm.GetCurrentState());
	sm.Update(0.25f);
	sm.Update(0.25f);
	ASSERT_EQUAL(top, sm.GetCurrentState());
	ASSERT_EQUAL(-1, sm.GetNextState());
	ASSERT_NEAR(0.f, sm.GetFadeWeight(), 1e-6f);
	ASSERT_NEAR(10.f, BoneX(sm), 1e-3f);
	ASSERT_TRUE(sm.GetCurrentPath() == "Air/Cime/haut");
}

// (h6)
TEST_CASE(NKAnima, HFSM_h6_SharedParameters) {
	// Par tous les niveaux : un parametre pose une fois est lu par une
	// transition de niveau 2 (la sous-machine n'a pas de table a elle).
	SM sm;
	const int32 a = sm.AddSubMachine("A");
	const int32 b = sm.AddSubMachine("B", a);
	const int32 p = sm.AddEmptyState("p", b);
	const int32 q = sm.AddEmptyState("q", b);
	const int32 t = sm.AddTransitionEx(p, q, 0.f);
	sm.AddCondition(t, "k", Kind::NK_CondKind_Float_Greater, 1.f);
	sm.SetFloat("k", 2.f);
	sm.Update(0.1f);
	ASSERT_EQUAL(q, sm.GetCurrentState());
	ASSERT_EQUAL(1u, sm.GetParamCount());

	// Entre machines : la couche « haut du corps » lit les parametres de la
	// locomotion.
	SM loco;
	loco.AddEmptyState("x");
	SM top;
	const int32 h0 = top.AddEmptyState("repos");
	const int32 h1 = top.AddEmptyState("vise");
	const int32 th = top.AddTransitionEx(h0, h1, 0.f);
	top.AddCondition(th, "viser", Kind::NK_CondKind_Trigger);
	ASSERT_TRUE(top.ShareParametersWith(&loco));
	ASSERT_FALSE(loco.ShareParametersWith(&top)); // cycle refuse
	loco.SetTrigger("viser");
	top.Update(0.1f);
	ASSERT_EQUAL(h1, top.GetCurrentState());
	ASSERT_FALSE(loco.GetTrigger("viser")); // consomme chez son proprietaire
}

// (h7)
TEST_CASE(NKAnima, NKANIM_h7_OldFormatReadBack) {
	const char *paths[2] = {"nkanima_test_v1.nkanim", "nkanima_test_v2.nkanim"};
	for (uint32 v = 1; v <= 2; ++v) {
		const NkVector<nk_uint8> bytes = NkanimHandwritten(v);
		ASSERT_TRUE(NkFile::WriteAllBytes(paths[v - 1], bytes));
		anim::NkAnimationClip c;
		ASSERT_TRUE(c.LoadBinary(paths[v - 1]));
		ASSERT_TRUE(c.name == "ancien");
		ASSERT_NEAR(2.f, c.duration, 1e-6f);
		ASSERT_NEAR(24.f, c.fps, 1e-6f);
		ASSERT_EQUAL(1u, c.boneCount);
		ASSERT_EQUAL(2u, c.boneTracks[0].KeyCount());
		ASSERT_NEAR(2.f, c.boneTracks[0].Evaluate(1.f)[3][0], 1e-4f); // mi-chemin entre 1 et 3
		ASSERT_EQUAL(v >= 2, c.skeletalLocal);
		ASSERT_EQUAL(v >= 2 ? 1u : 0u, (uint32)c.jointTopo.Size());
		// Un clip s'ECRIT toujours en v2 : reecrit, le v2 revient octet pour octet.
		if (v == 2) {
			ASSERT_TRUE(c.SaveBinary("nkanima_test_v2_reecrit.nkanim"));
			const NkVector<nk_uint8> reread = NkFile::ReadAllBytes("nkanima_test_v2_reecrit.nkanim");
			bool same = reread.Size() == bytes.Size();
			for (usize i = 0; same && i < reread.Size(); ++i) {
				same = reread[i] == bytes[i];
			}
			ASSERT_TRUE(same);
			NkFile::Delete("nkanima_test_v2_reecrit.nkanim");
		}
		NkFile::Delete(paths[v - 1]);
	}
	// La machine refuse un clip seul, proprement.
	const NkVector<nk_uint8> v2 = NkanimHandwritten(2);
	SM sm;
	ASSERT_FALSE(sm.LoadFromBytes(v2.Data(), v2.Size()));
	// (h7b) Un clip qui ANNONCE plus qu'il ne contient (un milliard d'os, puis
	// un milliard de cles) est refuse, et vite : le compte est borne par ce qui
	// reste a lire. Avant le 30/09, ce fichier bloquait le lecteur.
	for (int32 cas = 0; cas < 2; ++cas) {
		NkVector<nk_uint8> wrong;
		PutU32(wrong, 0x4E414B4Eu);
		PutU32(wrong, 2);
		PutStr(wrong, "menteur");
		PutF32(wrong, 1.f);
		PutF32(wrong, 30.f);
		wrong.PushBack(1);
		if (cas == 0) {
			PutU32(wrong, 1000000000u); // os
		} else {
			PutU32(wrong, 1);
			PutStr(wrong, "os0");
			wrong.PushBack(1);
			PutU32(wrong, 1000000000u); // cles
		}
		ASSERT_TRUE(NkFile::WriteAllBytes("nkanima_test_menteur.nkanim", wrong));
		anim::NkAnimationClip c;
		ASSERT_FALSE(c.LoadBinary("nkanima_test_menteur.nkanim"));
		NkFile::Delete("nkanima_test_menteur.nkanim");
	}
}

namespace {
	// La machine des temoins (h8) et (h8b) : un groupe {a, b} d'entree b
	// (etiquette 7), un etat z, un parametre declare, une transition a deux
	// conditions et une any-state de portee « grp ».
	struct NkReferenceMachine {
			anim::NkAnimationClip ca = ClipX("clipA", 0.f);
			anim::NkAnimationClip cb = ClipX("clipB", 4.f);
			SM src;
			SM::NkResolver res;
			int32 grp = -1, b = -1, z = -1;

			NkReferenceMachine() {
				grp = src.AddSubMachine("grp");
				src.AddState(grp, "a", &ca);
				b = src.AddState(grp, "b", &cb);
				src.SetEntryState(grp, b);
				src.SetStateTag(b, 7);
				z = src.AddEmptyState("z");
				src.DeclareParam("seuil", SM::NkParamKind::NK_ParamKind_Float, 0.25f);
				int32 t = src.AddTransitionEx(grp, z, 0.f, 3);
				src.AddCondition(t, "go", Kind::NK_CondKind_Trigger);
				src.AddCondition(t, "seuil", Kind::NK_CondKind_Float_Greater, 0.5f);
				t = src.AddAnyStateTransition(grp, b, 0.1f, 2);
				src.AddCondition(t, "retour", Kind::NK_CondKind_Bool_False);
				res.clip = [this](const NkString &n) -> const anim::NkAnimationClip * {
					return n == "clipA" ? &ca : (n == "clipB" ? &cb : nullptr);
				};
			}

			// La machine relue se comporte-t-elle comme l'originale ? Rend le
			// nombre d'ecarts (0 = oui).
			int32 Gaps(SM &read) const {
				int32 e = 0;
				e += read.GetStateCount() != src.GetStateCount();
				e += read.GetTransitionCount() != src.GetTransitionCount();
				e += read.GetParamCount() != src.GetParamCount();
				e += read.GetEntryState(grp) != b;
				e += read.GetStateTag(b) != 7;
				e += read.GetCurrentState() != b;
				e += (read.GetFloat("seuil") != 0.25f); // le DEFAUT est relu
				read.Update(0.1f);
				const float32 x = BoneX(read);
				e += (x < 3.999f || x > 4.001f); // le clip retrouve par son nom
				read.SetTrigger("go");
				read.Update(0.1f);
				e += read.GetCurrentState() != b; // seuil 0,25 < 0,5 : la conjonction ne tient pas
				read.SetFloat("seuil", 0.9f);
				read.Update(0.1f);
				e += read.GetCurrentState() != z;
				return e;
			}
	};

	// Un .nkanim v3 tel que la machine l'ecrivait du 29 au 30/09 : [NKAN][3],
	// un corps de clip VIDE ecrit a la main d'apres le commentaire de format
	// (30 octets), puis les sections. Celles-ci n'ont pas change : on les prend
	// du .nkanimctl d'aujourd'hui, a partir de son compteur (octet 8).
	NkVector<nk_uint8> NkanimV3OfTheTwentyNinth(const NkVector<nk_uint8> &ctl) {
		NkVector<nk_uint8> b;
		PutU32(b, 0x4E414B4Eu); // 'NKAN'
		PutU32(b, 3);
		PutStr(b, "");	 // nom
		PutF32(b, 0.f);	 // duration
		PutF32(b, 30.f); // fps
		b.PushBack(1);	 // loop
		PutU32(b, 0);	 // boneCount
		b.PushBack(0);	 // skeletalLocal
		PutU32(b, 0);	 // jointParent
		PutU32(b, 0);	 // inverseBind
		PutU32(b, 0);	 // topo
		for (usize i = 8; i < ctl.Size(); ++i) {
			b.PushBack(ctl[i]);
		}
		return b;
	}
} // namespace

// (h8)
TEST_CASE(NKAnima, NKANIMCTL_h8_MachineRoundTrip) {
	NkReferenceMachine ref;
	NkVector<nk_uint8> bytes;
	ref.src.SaveToBytes(bytes);
	// Le fichier se reconnait a son MAGIC : 'NKAC', version 1.
	ASSERT_TRUE(bytes.Size() > 12u && bytes[0] == 'N' && bytes[1] == 'K' && bytes[2] == 'A' && bytes[3] == 'C');
	ASSERT_EQUAL(1u, (uint32)bytes[4]);
	// Une section INCONNUE glissee avant 'HFSM' : un lecteur d'aujourd'hui doit
	// la sauter. Le compteur de sections est a l'octet 8.
	NkVector<nk_uint8> withUnknown;
	for (usize i = 0; i < 8; ++i) {
		withUnknown.PushBack(bytes[i]);
	}
	PutU32(withUnknown, 2);
	PutU32(withUnknown, 0x534F4D45u); // 'EMOS'
	PutU32(withUnknown, 3);
	withUnknown.PushBack(9);
	withUnknown.PushBack(9);
	withUnknown.PushBack(9);
	for (usize i = 12; i < bytes.Size(); ++i) {
		withUnknown.PushBack(bytes[i]);
	}
	SM lu;
	ASSERT_TRUE(lu.LoadFromBytes(withUnknown.Data(), withUnknown.Size(), ref.res));
	ASSERT_EQUAL(0, ref.Gaps(lu));

	// Fichier .nkanimctl : ecrit, relu par la machine ; lu comme CLIP, refuse.
	ASSERT_TRUE(ref.src.SaveBinary("nkanima_test.nkanimctl"));
	SM f;
	ASSERT_TRUE(f.LoadBinary("nkanima_test.nkanimctl", ref.res));
	ASSERT_EQUAL(0, ref.Gaps(f));
	anim::NkAnimationClip asClip;
	asClip.name = "intact";
	ASSERT_FALSE(asClip.LoadBinary("nkanima_test.nkanimctl"));
	ASSERT_TRUE(asClip.name == "intact"); // refuse AVANT de toucher au clip
	NkFile::Delete("nkanima_test.nkanimctl");
	// Tronque : refuse.
	SM shortOne;
	ASSERT_FALSE(shortOne.LoadFromBytes(bytes.Data(), bytes.Size() - 5, ref.res));
}

// (h8b)
TEST_CASE(NKAnima, NKANIMCTL_h8b_OldNkanimV3ReadBack) {
	NkReferenceMachine ref;
	NkVector<nk_uint8> ctl;
	ref.src.SaveToBytes(ctl);
	const NkVector<nk_uint8> v3 = NkanimV3OfTheTwentyNinth(ctl);
	ASSERT_TRUE(NkFile::WriteAllBytes("nkanima_test_machine_v3.nkanim", v3));
	// La machine RELIT l'ancien emballage, et se comporte pareil.
	SM lu;
	ASSERT_TRUE(lu.LoadBinary("nkanima_test_machine_v3.nkanim", ref.res));
	ASSERT_EQUAL(0, ref.Gaps(lu));
	// Le clip le REFUSE en le nommant (il le lisait comme un clip vide).
	anim::NkAnimationClip asClip;
	asClip.name = "intact";
	ASSERT_FALSE(asClip.LoadBinary("nkanima_test_machine_v3.nkanim"));
	ASSERT_TRUE(asClip.name == "intact");
	NkFile::Delete("nkanima_test_machine_v3.nkanim");
	// Un magic etranger : refuse, ni machine ni clip.
	NkVector<nk_uint8> foreign = ctl;
	foreign[3] = 'X';
	SM x;
	ASSERT_FALSE(x.LoadFromBytes(foreign.Data(), foreign.Size(), ref.res));
}

// (h9)
TEST_CASE(NKAnima, HFSM_h9_OneDefinitionTwoCharacters) {
	// Reference : deux machines distinctes. Essai : une seule, dont on echange
	// l'etat d'execution et les parametres a chaque pas.
	NkTestPlatform r1, r2, shared;
	SM::NkRuntime e1, e2;
	float32 speed[2] = {0.f, 0.f};
	float32 vy[2] = {0.f, 0.f};
	bool onGround[2] = {true, true};
	for (int32 k = 0; k < 40; ++k) {
		speed[0] = (k >= 5) ? 1.f : 0.f;
		vy[0] = (k >= 25) ? 2.f : 0.f; // en montee apres le saut : il y reste
		onGround[1] = !(k >= 10 && k < 20);
		const bool jump0 = (k == 25);
		r1.sm.SetFloat("vitesse", speed[0]);
		r1.sm.SetFloat("vy", vy[0]);
		r1.sm.SetBool("auSol", onGround[0]);
		if (jump0) {
			r1.sm.SetTrigger("saut");
		}
		r1.sm.Update(0.05f);
		r2.sm.SetFloat("vitesse", speed[1]);
		r2.sm.SetBool("auSol", onGround[1]);
		r2.sm.Update(0.05f);
		for (int32 who = 0; who < 2; ++who) {
			SM &m = shared.sm;
			m.ResetParams();
			m.SetRuntime(who == 0 ? e1 : e2);
			m.SetFloat("vitesse", speed[who]);
			m.SetFloat("vy", vy[who]);
			m.SetBool("auSol", onGround[who]);
			if (who == 0 && jump0) {
				m.SetTrigger("saut");
			}
			m.Update(0.05f);
			(who == 0 ? e1 : e2) = m.GetRuntime();
		}
		ASSERT_EQUAL(r1.sm.GetCurrentState(), e1.current);
		ASSERT_EQUAL(r2.sm.GetCurrentState(), e2.current);
	}
	ASSERT_EQUAL(r1.jump, e1.current); // le premier a saute
	ASSERT_EQUAL(r2.idle, e2.current); // le second est retombe
	// Un index perime (modele change) repart de l'entree au lieu de lire n'importe quoi.
	SM::NkRuntime wrong;
	wrong.current = 999;
	shared.sm.SetRuntime(wrong);
	shared.sm.Update(0.05f);
	ASSERT_EQUAL(shared.idle, shared.sm.GetCurrentState());
}

// (h10) (10/12/2026) NK_CondKind_Time_In_State compte depuis le DEBUT du clip de l'etat source, fondu d'entree compris
// (le temps de sortie de Unity). ECRIT AVANT LA MESURE : pas de 1/64 s (exact en binaire) ; A -> B si go, fondu 0,25 s
// (16 pas) ; B -> C apres 1,4 s dans B, fondu 0,25 s. go est pose avant le pas 161 : le fondu vers B se joue aux pas
// 161 a 176, le clip de B part au pas 161. Le fondu B -> C doit partir au pas 250 (B a joue (250 - 160) / 64 = 1,40625
// s, le premier pas ou 1,4 est atteint), et GetTimeInState(B) vaut 0,25 au pas 176 (le fondu d'entree deja joue).
// L'ancien contrat (depuis la fin du fondu) partait au pas 266 et rendait 0 au pas 176. Contre-epreuve dans le MEME
// binaire : NK_RT_MUTATION=exit_from_fade_end remet l'ancien contrat ; ce test doit ROUGIR.
TEST_CASE(NKAnima, HFSM_h10_AfterFromClipStart) {
	const char *mut = env::GetEnvVar("NK_RT_MUTATION");
	const bool previous = mut != nullptr && NkString(mut) == NkString("exit_from_fade_end");
	const uint32 before = anim::NkAnimStateMachineMutations();
	if (previous) {
		anim::NkAnimStateMachineSetMutations(before | anim::NK_AnimStateMachineMutation_Exit_From_Fade_End);
	}
	SM m;
	const int32 a = m.AddEmptyState("A");
	const int32 b = m.AddEmptyState("B");
	const int32 c = m.AddEmptyState("C");
	int32 t = m.AddTransitionEx(a, b, 0.25f);
	m.AddCondition(t, "go", Kind::NK_CondKind_Bool_True);
	t = m.AddTransitionEx(b, c, 0.25f);
	m.AddCondition(t, "", Kind::NK_CondKind_Time_In_State, 1.4f);
	const float32 dt = 1.f / 64.f;
	int32 departure = -1;
	float32 inB176 = -9.f;
	for (int32 k = 1; k <= 300; ++k) {
		if (k == 161) {
			m.SetBool("go", true);
		}
		m.Update(dt);
		if (k == 176) {
			inB176 = m.GetTimeInState(b);
		}
		if (departure < 0 && m.GetRuntime().next == c) {
			departure = k;
		}
	}
	anim::NkAnimStateMachineSetMutations(before);
	ASSERT_EQUAL(250, departure);
	ASSERT_NEAR(0.25f, inB176, 1e-6f);
}
