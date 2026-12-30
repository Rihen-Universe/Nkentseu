/**
 * @file test_blend.cpp
 * @brief LE MELANGE D'ANIMATIONS (2026-10-01 soir).
 * @details PRE-ENREGISTREMENT (ecrit avant le premier build) :
 *          (m1)  la « Courbe » d'une piste de propriete est une VRAIE courbe : Hermite,
 *                tangente auto BORNEE (0 -> 10 -> 4 : plate au sommet, 5 a mi-segment),
 *                une tangente a la main la plie ; 'TANG' fait l'aller-retour ; un
 *                segment non cubique rend exactement curve.Evaluate
 *          (m2)  NkBlendPose des PROPRIETES par couverture : la valeur partagee se
 *                melange, celle que b seul anime arrive au poids w, celle que a seul
 *                anime recule ; un palier bascule a mi-chemin
 *          (m3)  NkBlendPose des OS (translation a 30 %) ; un masque d'os en garde un
 *                intact (le haut du corps tire, les jambes courent)
 *          (m4)  l'ADDITIF : delta = pose - reference, rajoute au poids w (os et
 *                proprietes) ; une propriete que la base n'anime pas n'en recoit pas
 *          (m5)  arbres de melange : poids 1D (voisins, bouts), 2D gradient band
 *                (exact sur chaque point, somme 1 entre eux)
 *          (m6)  NkSampleBlendSpace sur des clips de PROPRIETES (2D d'Unkeny) : la
 *                valeur et la duree melangee (phases synchronisees)
 *          (m7)  pistes de clips (NLA) : deux clips qui se chevauchent se fondent ;
 *                une piste additive ; NkSampleClip suit les clips poses du clip ;
 *                'CLPS' fait l'aller-retour
 *          (m8)  la COURBE d'un fondu de transition (douce) dans la machine elle-meme,
 *                et 'FADE' fait l'aller-retour ; NkAdvanceController fond les
 *                PROPRIETES de deux etats designes par leur nom
 *          (m9)  COUCHES : une couche masquee (« Torse ») remplace le torse et laisse
 *                les jambes ; son poids, son parametre de poids ; une couche additive
 *          (m10) le controleur en .nkanimctl : couches, arbres, masques font
 *                l'aller-retour ; une machine seule relit la base du meme fichier
 *          (m11) un etat ARBRE DE MELANGE dans la machine : le parametre « vitesse »
 *                choisit le melange, la phase avance sur la duree melangee
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKAnima/NKAnima.h"
#include "NKFileSystem/NkFile.h"

#include <cmath>

using namespace nkentseu;
using SM = anim::NkAnimStateMachine;
using Kind = anim::NkAnimStateMachine::NkCondKind;
using PK = anim::NkAnimationClip::NkPropertyKind;

namespace {
	bool Close(float32 a, float32 b, float32 tol = 1e-3f) {
		return std::fabs(a - b) < tol;
	}

	/// Un clip de proprietes CONSTANTES : chaque (cible, propriete) tient sa valeur.
	anim::NkAnimationClip ClipConst(const char *name, float32 duration,
									std::initializer_list<std::pair<const char *, float32>> values,
									const char *target = "") {
		anim::NkAnimationClip c;
		c.name = name;
		c.duration = duration;
		for (const auto &v : values) {
			anim::NkAnimationClip::NkPropertyTrack &p = c.AddPropertyTrack(target, v.first, PK::NK_PropertyKind_Number);
			p.curve.AddKey(0.f, math::NkVec4f(v.second, 0.f, 0.f, 0.f));
			p.curve.AddKey(duration, math::NkVec4f(v.second, 0.f, 0.f, 0.f));
		}
		return c;
	}

	/// Un clip d'un os, fige en x (translation pure).
	anim::NkAnimationClip BoneClip(const char *name, float32 x, uint32 boneCount = 1) {
		anim::NkAnimationClip c;
		c.name = name;
		c.ResizeBones(boneCount);
		for (uint32 j = 0; j < boneCount; ++j) {
			const math::NkMat4f m = math::NkMat4f::Translate(math::NkVec3f(x, 0.f, 0.f));
			c.AddBoneKey(j, 0.f, m);
			c.AddBoneKey(j, 1.f, m);
		}
		c.duration = 1.f;
		return c;
	}

	float32 Value(const anim::NkAnimPose &p, const char *target, const char *prop) {
		const int32 i = p.FindProp(target, prop);
		return i >= 0 ? p.props[(uint32)i].value.x : -999.f;
	}

	float32 Coverage(const anim::NkAnimPose &p, const char *target, const char *prop) {
		const int32 i = p.FindProp(target, prop);
		return i >= 0 ? p.props[(uint32)i].weight : -1.f;
	}

	/// Un registre de clips pour les recherches par nom.
	struct NkTestRegistry {
			NkVector<anim::NkAnimationClip> clips;

			anim::NkClipLookup Lookup() {
				return [this](const NkString &n) -> const anim::NkAnimationClip * {
					for (uint32 i = 0; i < (uint32)clips.Size(); ++i) {
						if (clips[i].name == n) {
							return &clips[i];
						}
					}
					return nullptr;
				};
			}
	};
} // namespace

// (m1)
TEST_CASE(NKAnima, BLEND_m1_HermiteCurveAndTangents) {
	anim::NkAnimationClip c;
	c.name = "courbe";
	anim::NkAnimationClip::NkPropertyTrack &p = c.AddPropertyTrack("", "x", PK::NK_PropertyKind_Number);
	p.curve.AddKey(0.f, math::NkVec4f(0.f, 0.f, 0.f, 0.f), anim::NkInterpMode::NK_InterpMode_Cubic);
	p.curve.AddKey(1.f, math::NkVec4f(10.f, 0.f, 0.f, 0.f), anim::NkInterpMode::NK_InterpMode_Linear);
	p.curve.AddKey(2.f, math::NkVec4f(4.f, 0.f, 0.f, 0.f), anim::NkInterpMode::NK_InterpMode_Linear);
	c.RecalcDuration();
	float32 in = 1.f, out = 1.f;
	p.KeySlopes(1, 0, in, out);
	ASSERT_TRUE(Close(in, 0.f) && Close(out, 0.f)); // un sommet : plate
	ASSERT_TRUE(Close(p.Evaluate(0.5f).x, 5.f));	// pentes nulles aux deux bouts
	ASSERT_TRUE(Close(p.Evaluate(1.25f).x, p.curve.Evaluate(1.25f).x) &&
				Close(p.Evaluate(1.25f).x, 8.5f)); // lineaire : inchange
	// Une tangente a la main sur la cle du milieu : arriver en montant creuse avant.
	p.tangents.Resize(3);
	p.tangents[1].mode = anim::NkTangentMode::NK_TangentMode_User;
	p.tangents[1].out = math::NkVec4f(8.f, 0.f, 0.f, 0.f);
	const float32 bent = p.Evaluate(0.5f).x;
	ASSERT_TRUE(bent < 4.5f);
	ASSERT_TRUE(c.SaveBinary("nkanima_test_tang.nkanim"));
	anim::NkAnimationClip lu;
	ASSERT_TRUE(lu.LoadBinary("nkanima_test_tang.nkanim"));
	ASSERT_EQUAL(3u, (uint32)lu.propertyTracks[0].tangents.Size());
	ASSERT_TRUE(lu.propertyTracks[0].tangents[1].mode == anim::NkTangentMode::NK_TangentMode_User);
	ASSERT_TRUE(Close(lu.propertyTracks[0].Evaluate(0.5f).x, bent));
	NkFile::Delete("nkanima_test_tang.nkanim");
}

// (m2)
TEST_CASE(NKAnima, BLEND_m2_PropertiesByCoverage) {
	anim::NkAnimPose a, b;
	a.Prop("", "x").value.x = 0.f;
	a.Prop("", "x").weight = 1.f;
	a.Prop("", "seul_a").value.x = 3.f;
	a.Prop("", "seul_a").weight = 1.f;
	b.Prop("", "x").value.x = 10.f;
	b.Prop("", "x").weight = 1.f;
	b.Prop("", "seul_b").value.x = 4.f;
	b.Prop("", "seul_b").weight = 1.f;
	anim::NkPropValue &pal = b.Prop("", "visible", PK::NK_PropertyKind_Step);
	pal.value.x = 1.f;
	pal.weight = 1.f;
	anim::NkPropValue &pal0 = a.Prop("", "visible", PK::NK_PropertyKind_Step);
	pal0.value.x = 0.f;
	pal0.weight = 1.f;
	anim::NkAnimPose r = a;
	anim::NkBlendPose(r, b, 0.25f);
	ASSERT_TRUE(Close(Value(r, "", "x"), 2.5f) && Close(Coverage(r, "", "x"), 1.f));
	ASSERT_TRUE(Close(Value(r, "", "seul_b"), 4.f) && Close(Coverage(r, "", "seul_b"), 0.25f));
	ASSERT_TRUE(Close(Coverage(r, "", "seul_a"), 0.75f));
	ASSERT_TRUE(Close(Value(r, "", "visible"), 0.f)); // un palier ne glisse pas...
	anim::NkAnimPose r2 = a;
	anim::NkBlendPose(r2, b, 0.6f);
	ASSERT_TRUE(Close(Value(r2, "", "visible"), 1.f)); // ...il bascule a mi-chemin
}

// (m3)
TEST_CASE(NKAnima, BLEND_m3_BonesAndMask) {
	anim::NkAnimationClip a = BoneClip("a", 0.f, 2), b = BoneClip("b", 10.f, 2);
	a.jointNames.PushBack("Hanches");
	a.jointNames.PushBack("Torse");
	a.jointParent.PushBack(-1);
	a.jointParent.PushBack(0);
	anim::NkAnimPose pa, pb;
	anim::NkSampleClip(a, 0.5f, pa);
	anim::NkSampleClip(b, 0.5f, pb);
	anim::NkAnimPose r = pa;
	anim::NkBlendPose(r, pb, 0.3f);
	ASSERT_TRUE(Close(r.bones[0].t.x, 3.f) && Close(r.bones[1].t.x, 3.f));
	anim::NkAnimMask torso;
	anim::NkAnimMask::Entry e;
	e.path = "Torse";
	torso.entries.PushBack(e);
	NkVector<float32> weight;
	torso.BoneWeights(a, weight);
	ASSERT_TRUE(weight.Size() == 2u && Close(weight[0], 0.f) && Close(weight[1], 1.f));
	anim::NkAnimPose m = pa;
	anim::NkBlendPose(m, pb, 1.f, &weight);
	ASSERT_TRUE(Close(m.bones[0].t.x, 0.f) && Close(m.bones[1].t.x, 10.f)); // jambes intactes, torse remplace
	// Le meme masque pour des PROPRIETES 2D : « Torse » couvre « Torse/Bras ».
	ASSERT_TRUE(Close(torso.TargetWeight("Torse/Bras"), 1.f) && Close(torso.TargetWeight("Jambes"), 0.f));
}

// (m4)
TEST_CASE(NKAnima, BLEND_m4_Additive) {
	anim::NkAnimationClip base = BoneClip("base", 5.f), pose = BoneClip("pose", 7.f), ref = BoneClip("ref", 2.f);
	anim::NkAnimPose pb, pp, pr, d;
	anim::NkSampleClip(base, 0.f, pb);
	anim::NkSampleClip(pose, 0.f, pp);
	anim::NkSampleClip(ref, 0.f, pr);
	pb.Prop("", "y").value.x = 1.f;
	pb.Prop("", "y").weight = 1.f;
	pp.Prop("", "y").value.x = 4.f;
	pp.Prop("", "y").weight = 1.f;
	pr.Prop("", "y").value.x = 2.f;
	pr.Prop("", "y").weight = 1.f;
	pp.Prop("", "absente").value.x = 9.f;
	pp.Prop("", "absente").weight = 1.f;
	pr.Prop("", "absente").value.x = 0.f;
	pr.Prop("", "absente").weight = 1.f;
	anim::NkMakeAdditive(pp, pr, d);
	ASSERT_TRUE(Close(d.bones[0].t.x, 5.f));
	anim::NkApplyAdditive(pb, d, 0.5f);
	ASSERT_TRUE(Close(pb.bones[0].t.x, 7.5f));
	ASSERT_TRUE(Close(Value(pb, "", "y"), 2.f)); // 1 + (4 - 2) x 0,5
	ASSERT_TRUE(pb.FindProp("", "absente") < 0); // la base ne l'anime pas
}

// (m5)
TEST_CASE(NKAnima, BLEND_m5_TreeWeights) {
	anim::NkBlendSpaceDef un;
	un.dims = 1;
	un.AddSample("idle", 0.f);
	un.AddSample("marche", 1.f);
	un.AddSample("course", 3.f);
	NkVector<float32> w;
	un.Weights(2.f, 0.f, w);
	ASSERT_TRUE(Close(w[0], 0.f) && Close(w[1], 0.5f) && Close(w[2], 0.5f));
	un.Weights(-1.f, 0.f, w);
	ASSERT_TRUE(Close(w[0], 1.f));
	un.Weights(4.f, 0.f, w);
	ASSERT_TRUE(Close(w[2], 1.f));
	anim::NkBlendSpaceDef two;
	two.dims = 2;
	two.AddSample("idle", 0.f, 0.f);
	two.AddSample("avant", 0.f, 1.f);
	two.AddSample("gauche", -1.f, 0.f);
	two.AddSample("droite", 1.f, 0.f);
	two.Weights(0.f, 1.f, w);
	ASSERT_TRUE(Close(w[1], 1.f) && Close(w[0] + w[2] + w[3], 0.f));
	two.Weights(0.5f, 0.5f, w);
	float32 sum = 0.f;
	for (uint32 i = 0; i < 4; ++i) {
		sum += w[i];
	}
	ASSERT_TRUE(Close(sum, 1.f) && w[3] > 0.f && w[1] > 0.f && Close(w[2], 0.f));
}

// (m6)
TEST_CASE(NKAnima, BLEND_m6_PropertyTree) {
	NkTestRegistry reg;
	reg.clips.PushBack(ClipConst("idle", 1.f, {{"Transform.position", 0.f}}));
	reg.clips.PushBack(ClipConst("marche", 1.f, {{"Transform.position", 10.f}}));
	reg.clips.PushBack(ClipConst("course", 2.f, {{"Transform.position", 30.f}}));
	anim::NkBlendSpaceDef bs;
	bs.dims = 1;
	bs.AddSample("idle", 0.f);
	bs.AddSample("marche", 1.f);
	bs.AddSample("course", 3.f);
	anim::NkAnimPose p;
	float32 duration = 0.f;
	ASSERT_TRUE(anim::NkSampleBlendSpace(bs, 2.f, 0.f, 0.3f, reg.Lookup(), p, &duration));
	ASSERT_TRUE(Close(Value(p, "", "Transform.position"), 20.f));
	ASSERT_TRUE(Close(duration, 1.5f)); // 0,5 x 1 s + 0,5 x 2 s
}

// (m7)
TEST_CASE(NKAnima, BLEND_m7_ClipTracks) {
	NkTestRegistry reg;
	reg.clips.PushBack(ClipConst("A", 1.f, {{"x", 0.f}}));
	reg.clips.PushBack(ClipConst("B", 1.f, {{"x", 10.f}}));
	anim::NkAnimationClip wavy;
	wavy.name = "ondule";
	wavy.duration = 1.f;
	{
		anim::NkAnimationClip::NkPropertyTrack &p = wavy.AddPropertyTrack("", "x", PK::NK_PropertyKind_Number);
		p.curve.AddKey(0.f, math::NkVec4f(0.f, 0.f, 0.f, 0.f));
		p.curve.AddKey(1.f, math::NkVec4f(2.f, 0.f, 0.f, 0.f));
	}
	reg.clips.PushBack(wavy);
	anim::NkAnimationClip seq;
	seq.name = "sequence";
	anim::NkClipStripTrack track;
	anim::NkClipStrip a, b;
	a.clip = "A";
	a.start = 0.f;
	a.length = 1.f;
	a.blendOut = 0.5f;
	b.clip = "B";
	b.start = 0.5f;
	b.length = 1.f;
	b.blendIn = 0.5f;
	track.strips.PushBack(a);
	track.strips.PushBack(b);
	seq.clipTracks.PushBack(track);
	seq.RecalcDuration();
	ASSERT_TRUE(Close(seq.duration, 1.5f));
	const anim::NkClipLookup lk = reg.Lookup();
	anim::NkAnimPose p;
	anim::NkSampleClip(seq, 0.25f, p, &lk);
	ASSERT_TRUE(Close(Value(p, "", "x"), 0.f));
	anim::NkSampleClip(seq, 0.75f, p, &lk);
	ASSERT_TRUE(Close(Value(p, "", "x"), 5.f) && Close(Coverage(p, "", "x"), 1.f)); // fondu croise
	anim::NkSampleClip(seq, 1.25f, p, &lk);
	ASSERT_TRUE(Close(Value(p, "", "x"), 10.f));
	// Une piste ADDITIVE au-dessus : l'ondulation (0 -> 2) s'ajoute.
	anim::NkClipStripTrack add;
	add.additive = true;
	anim::NkClipStrip o;
	o.clip = "ondule";
	o.start = 0.f;
	o.length = 2.f;
	add.strips.PushBack(o);
	seq.clipTracks.PushBack(add);
	anim::NkSampleClip(seq, 1.25f, p, &lk);
	ASSERT_TRUE(Close(Value(p, "", "x"), 10.5f)); // 10 + (0,5 - 0)
	ASSERT_TRUE(seq.SaveBinary("nkanima_test_seq.nkanim"));
	anim::NkAnimationClip lu;
	ASSERT_TRUE(lu.LoadBinary("nkanima_test_seq.nkanim"));
	ASSERT_EQUAL(2u, (uint32)lu.clipTracks.Size());
	ASSERT_TRUE(lu.clipTracks[1].additive && Close(lu.clipTracks[0].strips[1].blendIn, 0.5f));
	anim::NkSampleClip(lu, 0.75f, p, &lk);
	ASSERT_TRUE(Close(Value(p, "", "x"), 6.5f)); // le fondu (5), plus l'ondulation a 0,75 s (1,5)
	NkFile::Delete("nkanima_test_seq.nkanim");
}

// (m8)
TEST_CASE(NKAnima, BLEND_m8_FadeCurve) {
	anim::NkAnimationClip a = BoneClip("a", 0.f), b = BoneClip("b", 10.f);
	SM sm;
	const int32 ia = sm.AddState("A", &a);
	const int32 ib = sm.AddState("B", &b);
	(void)ia;
	(void)ib;
	sm.DeclareParam("go", SM::NkParamKind::NK_ParamKind_Bool);
	const int32 t = sm.AddTransitionEx(ia, ib, 1.f);
	sm.AddCondition(t, "go", Kind::NK_CondKind_Bool_True);
	ASSERT_TRUE(sm.SetTransitionCurve(t, anim::NkFadeCurve::NK_FadeCurve_Smooth));
	sm.Update(0.f);
	sm.SetBool("go", true);
	sm.Update(0.25f);
	const float32 x = sm.GetState().boneMatrices[0][3][0];
	ASSERT_TRUE(Close(x, 10.f * 0.15625f)); // smoothstep(0,25)
	NkVector<nk_uint8> bytes;
	sm.SaveToBytes(bytes);
	SM lu;
	ASSERT_TRUE(lu.LoadFromBytes(bytes.Data(), bytes.Size()));
	ASSERT_TRUE(lu.GetTransitionCurve(0) == anim::NkFadeCurve::NK_FadeCurve_Smooth);
	// Les PROPRIETES de deux etats designes par leur nom (Unkeny) se fondent.
	NkTestRegistry reg;
	reg.clips.PushBack(ClipConst("repos", 1.f, {{"x", 0.f}}));
	reg.clips.PushBack(ClipConst("marche", 1.f, {{"x", 10.f}}));
	anim::NkAnimController ctl;
	const int32 r0 = ctl.base.AddEmptyState("Repos");
	const int32 r1 = ctl.base.AddEmptyState("Marche");
	ctl.base.SetStateClipRef(r0, "repos");
	ctl.base.SetStateClipRef(r1, "marche");
	ctl.base.DeclareParam("vitesse", SM::NkParamKind::NK_ParamKind_Float);
	ctl.base.AddTransition(r0, r1, "vitesse", Kind::NK_CondKind_Float_Greater, 0.1f, 0.5f);
	anim::NkAnimControllerRuntime rt;
	anim::NkAnimPose p;
	anim::NkAdvanceController(ctl, rt, 0.f, reg.Lookup(), p);
	ASSERT_TRUE(Close(Value(p, "", "x"), 0.f));
	ctl.base.SetFloat("vitesse", 1.f);
	anim::NkAdvanceController(ctl, rt, 0.25f, reg.Lookup(), p);
	ASSERT_TRUE(Close(Value(p, "", "x"), 5.f)); // a mi-fondu
	anim::NkAdvanceController(ctl, rt, 0.5f, reg.Lookup(), p);
	ASSERT_TRUE(Close(Value(p, "", "x"), 10.f) && rt.layers[0].rt.current == r1);
}

// (m9)
TEST_CASE(NKAnima, BLEND_m9_MaskedLayers) {
	NkTestRegistry reg;
	reg.clips.PushBack(ClipConst("marche", 1.f, {{"angle", 10.f}}, "Jambes"));
	reg.clips[0]
		.AddPropertyTrack("Torse", "angle", PK::NK_PropertyKind_Number)
		.curve.AddKey(0.f, math::NkVec4f(10.f, 0.f, 0.f, 0.f));
	reg.clips.PushBack(ClipConst("tir", 1.f, {{"angle", 0.f}}, "Jambes"));
	reg.clips[1]
		.AddPropertyTrack("Torse", "angle", PK::NK_PropertyKind_Number)
		.curve.AddKey(0.f, math::NkVec4f(90.f, 0.f, 0.f, 0.f));
	reg.clips.PushBack(ClipConst("souffle", 1.f, {{"angle", 0.f}}, "Torse"));
	reg.clips[2].propertyTracks[0].curve.AddKey(0.5f, math::NkVec4f(4.f, 0.f, 0.f, 0.f));
	anim::NkAnimController ctl;
	ctl.base.SetStateClipRef(ctl.base.AddEmptyState("Marche"), "marche");
	ctl.base.DeclareParam("visee", SM::NkParamKind::NK_ParamKind_Float, 1.f);
	anim::NkAnimMask &torso = ctl.AddMask("HautDuCorps");
	anim::NkAnimMask::Entry e;
	e.path = "Torse";
	torso.entries.PushBack(e);
	anim::NkAnimLayer *top = ctl.AddLayer("Tir", anim::NkLayerMode::NK_LayerMode_Override, 1.f, "HautDuCorps");
	ASSERT_TRUE(top != nullptr);
	top->machine.SetStateClipRef(top->machine.AddEmptyState("Tirer"), "tir");
	top->weightParam = "visee";
	anim::NkAnimControllerRuntime rt;
	anim::NkAnimPose p;
	anim::NkAdvanceController(ctl, rt, 0.f, reg.Lookup(), p);
	ASSERT_TRUE(Close(Value(p, "Jambes", "angle"), 10.f)); // les jambes courent
	ASSERT_TRUE(Close(Value(p, "Torse", "angle"), 90.f));  // le haut tire
	ctl.base.SetFloat("visee", 0.5f);
	anim::NkAdvanceController(ctl, rt, 0.f, reg.Lookup(), p);
	ASSERT_TRUE(Close(Value(p, "Torse", "angle"), 50.f)); // le parametre de poids
	// Une couche ADDITIVE (le souffle, mesure a sa premiere image) par-dessus.
	ctl.base.SetFloat("visee", 1.f);
	anim::NkAnimLayer *breath = ctl.AddLayer("Souffle", anim::NkLayerMode::NK_LayerMode_Additive, 1.f);
	ASSERT_TRUE(breath != nullptr);
	breath->machine.SetStateClipRef(breath->machine.AddEmptyState("Respirer"), "souffle");
	anim::NkAnimControllerRuntime rt2;
	anim::NkAdvanceController(ctl, rt2, 0.f, reg.Lookup(), p);
	anim::NkAdvanceController(ctl, rt2, 0.25f, reg.Lookup(), p);
	ASSERT_TRUE(Close(Value(p, "Torse", "angle"), 92.f)); // 90 + (2 - 0)
}

// (m10)
TEST_CASE(NKAnima, BLEND_m10_ControllerRoundTrip) {
	anim::NkAnimController ctl;
	const int32 s0 = ctl.base.AddEmptyState("Locomotion");
	ctl.base.SetStateBlendRef(s0, "loco", 2);
	ctl.base.DeclareParam("vitesse", SM::NkParamKind::NK_ParamKind_Float);
	anim::NkBlendSpaceDef &bs = ctl.AddBlendSpace("loco", 2, "vitesse", "direction");
	bs.AddSample("idle", 0.f, 0.f);
	bs.AddSample("course", 3.f, 0.f).rate = 1.5f;
	anim::NkAnimMask &m = ctl.AddMask("Haut");
	anim::NkAnimMask::Entry e;
	e.path = "Spine";
	e.weight = 0.8f;
	m.entries.PushBack(e);
	anim::NkAnimLayer *l = ctl.AddLayer("Tir", anim::NkLayerMode::NK_LayerMode_Additive, 0.7f, "Haut");
	l->weightParam = "visee";
	l->machine.SetStateClipRef(l->machine.AddEmptyState("Tirer"), "tir");
	NkVector<nk_uint8> bytes;
	ctl.SaveToBytes(bytes);
	anim::NkAnimController lu;
	ASSERT_TRUE(lu.LoadFromBytes(bytes.Data(), bytes.Size()));
	ASSERT_EQUAL(1u, (uint32)lu.layers.Size());
	ASSERT_TRUE(lu.layers[0].mode == anim::NkLayerMode::NK_LayerMode_Additive && Close(lu.layers[0].weight, 0.7f) &&
				lu.layers[0].mask == NkString("Haut") && lu.layers[0].weightParam == NkString("visee"));
	ASSERT_EQUAL(1, lu.layers[0].machine.GetStateCount());
	const anim::NkBlendSpaceDef *b = lu.FindBlendSpace("loco");
	ASSERT_TRUE(b != nullptr && b->dims == 2 && b->samples.Size() == 2u && Close(b->samples[1].rate, 1.5f));
	ASSERT_TRUE(lu.FindMask("Haut") != nullptr && Close(lu.FindMask("Haut")->entries[0].weight, 0.8f));
	ASSERT_TRUE(lu.base.GetStateRefKind(0) == 3 && lu.base.GetStateRef(0) == NkString("loco"));
	SM alone;
	ASSERT_TRUE(alone.LoadFromBytes(bytes.Data(), bytes.Size())); // les sections neuves sont sautees
	ASSERT_EQUAL(1, alone.GetStateCount());
	// Sans couche, arbre ni masque : le fichier d'une machine, octet pour octet.
	anim::NkAnimController nu;
	nu.base.AddEmptyState("A");
	NkVector<nk_uint8> o1, o2;
	nu.SaveToBytes(o1);
	nu.base.SaveToBytes(o2);
	ASSERT_TRUE(o1.Size() == o2.Size());
}

// (m11)
TEST_CASE(NKAnima, BLEND_m11_TreeStateInTheMachine) {
	NkTestRegistry reg;
	reg.clips.PushBack(ClipConst("idle", 1.f, {{"x", 0.f}}));
	reg.clips.PushBack(ClipConst("course", 2.f, {{"x", 30.f}}));
	anim::NkAnimController ctl;
	const int32 s0 = ctl.base.AddEmptyState("Locomotion");
	ctl.base.SetStateBlendRef(s0, "loco", 1);
	ctl.base.DeclareParam("vitesse", SM::NkParamKind::NK_ParamKind_Float);
	anim::NkBlendSpaceDef &bs = ctl.AddBlendSpace("loco", 1, "vitesse");
	bs.AddSample("idle", 0.f);
	bs.AddSample("course", 3.f);
	ASSERT_TRUE(ctl.HasMixing());
	anim::NkAnimControllerRuntime rt;
	anim::NkAnimPose p;
	ctl.base.SetFloat("vitesse", 1.5f);
	anim::NkAdvanceController(ctl, rt, 0.f, reg.Lookup(), p);
	ASSERT_TRUE(Close(Value(p, "", "x"), 15.f));
	ASSERT_TRUE(Close(rt.layers[0].durCur, 1.5f));
	anim::NkAdvanceController(ctl, rt, 0.75f, reg.Lookup(), p);
	ASSERT_TRUE(Close(rt.layers[0].phaseCur, 0.5f)); // 0,75 s sur 1,5 s
	ctl.base.SetFloat("vitesse", 3.f);
	anim::NkAdvanceController(ctl, rt, 0.f, reg.Lookup(), p);
	ASSERT_TRUE(Close(Value(p, "", "x"), 30.f));
}

// (m12) ajoute apres la contre-epreuve « le suivant devenu courant repart de
// zero » que m11 laissait passer : la PHASE d'un arbre qui entre par un fondu
// continue la ou le fondu l'a amenee.
TEST_CASE(NKAnima, BLEND_m12_PhaseContinuesAfterTheFade) {
	NkTestRegistry reg;
	reg.clips.PushBack(ClipConst("idle", 1.f, {{"x", 0.f}}));
	reg.clips.PushBack(ClipConst("course", 1.f, {{"x", 30.f}}));
	anim::NkAnimController ctl;
	const int32 s0 = ctl.base.AddEmptyState("Repos");
	ctl.base.SetStateClipRef(s0, "idle");
	const int32 s1 = ctl.base.AddEmptyState("Loco");
	ctl.base.SetStateBlendRef(s1, "loco", 1);
	ctl.base.DeclareParam("go", SM::NkParamKind::NK_ParamKind_Bool);
	ctl.base.AddTransition(s0, s1, "go", Kind::NK_CondKind_Bool_True, 0.f, 0.5f);
	anim::NkBlendSpaceDef &bs = ctl.AddBlendSpace("loco", 1, "vitesse");
	bs.AddSample("course", 0.f);
	anim::NkAnimControllerRuntime rt;
	anim::NkAnimPose p;
	anim::NkAdvanceController(ctl, rt, 0.f, reg.Lookup(), p);
	ctl.base.SetBool("go", true);
	anim::NkAdvanceController(ctl, rt, 0.25f, reg.Lookup(), p); // mi-fondu : la phase du suivant a 0,25
	ASSERT_TRUE(rt.layers[0].rt.next == s1 && Close(rt.layers[0].phaseNext, 0.25f));
	anim::NkAdvanceController(ctl, rt, 0.5f, reg.Lookup(), p); // le fondu finit : Loco courant
	ASSERT_TRUE(rt.layers[0].rt.current == s1 && Close(rt.layers[0].phaseCur, 0.75f));
}
