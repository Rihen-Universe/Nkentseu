// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NKAnima/tests/test_editor.cpp — ce que les pages Animation et Animateur
// d'UnkenyEditor demandent au noyau (2026-10-01, feuille de route R21/R22/R35).
//
// PRE-ENREGISTREMENT (ecrit avant le premier build) :
//   (e1) un clip a PISTES DE PROPRIETES fait l'aller-retour .nkanim (v4, section
//        'PROP') : cibles, noms, genres, cles, interpolations ; evaluation egale
//   (e2) un clip SANS piste de propriete s'ecrit toujours en v2 (octet 4 = 2) :
//        un lecteur d'hier le relit
//   (e3) « par paliers » : une piste NK_PropertyKind_Step saute, elle ne glisse pas
//   (e4) un .nkanim v4 lu par la MACHINE est refuse (c'est un clip)
//   (e5) la machine se RELIT entiere pour un editeur : reference d'un etat,
//        transitions, conditions, defauts ; SetStateClipRef
//   (e6) la disposition ('GRPH') fait l'aller-retour ; une machine SANS
//        disposition s'ecrit avec UNE section (octet pour octet comme avant)
// =============================================================================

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
	bool Close(float32 a, float32 b) {
		return std::fabs(a - b) < 1e-4f;
	}

	anim::NkAnimationClip ClipProperties() {
		anim::NkAnimationClip c;
		c.name = "saut";
		c.fps = 24.f;
		anim::NkAnimationClip::NkPropertyTrack &pos =
			c.AddPropertyTrack("", "Transform.position", PK::NK_PropertyKind_Vec2);
		pos.curve.AddKey(0.f, math::NkVec4f(0.f, 0.f, 0.f, 0.f), anim::NkInterpMode::NK_InterpMode_Linear);
		pos.curve.AddKey(1.f, math::NkVec4f(2.f, 4.f, 0.f, 0.f), anim::NkInterpMode::NK_InterpMode_Ease_Out);
		pos.curve.AddKey(2.f, math::NkVec4f(4.f, 0.f, 0.f, 0.f), anim::NkInterpMode::NK_InterpMode_Linear);
		anim::NkAnimationClip::NkPropertyTrack &col =
			c.AddPropertyTrack("Bras/Main", "Sprite.couleur", PK::NK_PropertyKind_Color);
		col.curve.AddKey(0.f, math::NkVec4f(1.f, 1.f, 1.f, 1.f));
		col.curve.AddKey(2.f, math::NkVec4f(1.f, 0.f, 0.f, 0.5f));
		anim::NkAnimationClip::NkPropertyTrack &visible =
			c.AddPropertyTrack("", "Sprite.visible", PK::NK_PropertyKind_Step);
		visible.curve.AddKey(0.f, math::NkVec4f(1.f, 0.f, 0.f, 0.f), anim::NkInterpMode::NK_InterpMode_Step);
		visible.curve.AddKey(1.f, math::NkVec4f(0.f, 0.f, 0.f, 0.f), anim::NkInterpMode::NK_InterpMode_Step);
		c.RecalcDuration();
		return c;
	}
} // namespace

// (e1) + (e3)
TEST_CASE(NKAnima, EDITOR_e1_ClipPropertiesRoundTrip) {
	anim::NkAnimationClip c = ClipProperties();
	ASSERT_TRUE(Close(c.duration, 2.f));
	// AddPropertyTrack ne double pas une piste existante.
	c.AddPropertyTrack("", "Transform.position", PK::NK_PropertyKind_Number);
	ASSERT_EQUAL(3u, (uint32)c.propertyTracks.Size());
	ASSERT_TRUE(c.SaveBinary("nkanima_test_prop.nkanim"));
	NkVector<nk_uint8> bytes = NkFile::ReadAllBytes("nkanima_test_prop.nkanim");
	ASSERT_TRUE(bytes.Size() > 8u);
	ASSERT_EQUAL(4u, (uint32)bytes[4]);
	anim::NkAnimationClip lu;
	ASSERT_TRUE(lu.LoadBinary("nkanima_test_prop.nkanim"));
	NkFile::Delete("nkanima_test_prop.nkanim");
	ASSERT_EQUAL(3u, (uint32)lu.propertyTracks.Size());
	anim::NkAnimationClip::NkPropertyTrack *pos = lu.FindPropertyTrack("", "Transform.position");
	anim::NkAnimationClip::NkPropertyTrack *col = lu.FindPropertyTrack("Bras/Main", "Sprite.couleur");
	anim::NkAnimationClip::NkPropertyTrack *visible = lu.FindPropertyTrack("", "Sprite.visible");
	ASSERT_TRUE(pos != nullptr && col != nullptr && visible != nullptr);
	if (pos == nullptr || col == nullptr || visible == nullptr) {
		return; // l'assertion est deja comptee : ne pas dereferencer
	}
	ASSERT_TRUE(pos->kind == PK::NK_PropertyKind_Vec2 && col->kind == PK::NK_PropertyKind_Color &&
				visible->kind == PK::NK_PropertyKind_Step);
	ASSERT_EQUAL(3u, pos->curve.KeyCount());
	ASSERT_TRUE(pos->curve.GetKey(1).interp == anim::NkInterpMode::NK_InterpMode_Ease_Out);
	// L'evaluation relue est celle d'origine, en plusieurs instants.
	anim::NkAnimationClip ref = ClipProperties();
	for (int32 k = 0; k <= 20; ++k) {
		const float32 t = 0.1f * static_cast<float32>(k);
		const math::NkVec4f a = ref.propertyTracks[0].curve.Evaluate(t);
		const math::NkVec4f b = pos->curve.Evaluate(t);
		ASSERT_TRUE(Close(a.x, b.x) && Close(a.y, b.y));
		const math::NkVec4f ca = ref.propertyTracks[1].curve.Evaluate(t);
		const math::NkVec4f cb = col->curve.Evaluate(t);
		ASSERT_TRUE(Close(ca.y, cb.y) && Close(ca.w, cb.w));
	}
	// Mi-chemin de la couleur : le vert a 0,5 (lineaire).
	ASSERT_TRUE(Close(col->curve.Evaluate(1.f).y, 0.5f));
	// (e3) Paliers : a 0,99 s encore 1, a 1 s deja 0 -- aucune valeur entre les deux.
	ASSERT_TRUE(Close(visible->curve.Evaluate(0.5f).x, 1.f));
	ASSERT_TRUE(Close(visible->curve.Evaluate(0.99f).x, 1.f));
	ASSERT_TRUE(Close(visible->curve.Evaluate(1.f).x, 0.f));
}

// (e2) + (e4)
TEST_CASE(NKAnima, EDITOR_e2_ClipWithoutPropertiesStaysV2) {
	anim::NkAnimationClip c;
	c.name = "os";
	c.ResizeBones(1);
	c.AddBoneKey(0, 0.f, math::NkMat4f::Identity());
	ASSERT_TRUE(c.SaveBinary("nkanima_test_v2.nkanim"));
	NkVector<nk_uint8> bytes = NkFile::ReadAllBytes("nkanima_test_v2.nkanim");
	NkFile::Delete("nkanima_test_v2.nkanim");
	ASSERT_TRUE(bytes.Size() > 8u);
	ASSERT_EQUAL(2u, (uint32)bytes[4]);
	// (e4) Un clip v4 n'est pas une machine.
	anim::NkAnimationClip p = ClipProperties();
	ASSERT_TRUE(p.SaveBinary("nkanima_test_v4.nkanim"));
	SM m;
	ASSERT_FALSE(m.LoadBinary("nkanima_test_v4.nkanim"));
	NkFile::Delete("nkanima_test_v4.nkanim");
}

// (e5) + (e6)
TEST_CASE(NKAnima, EDITOR_e5_MachineReadBackWhole) {
	SM m;
	const int32 ground = m.AddSubMachine("Sol");
	const int32 idle = m.AddEmptyState("idle", ground);
	const int32 walk = m.AddEmptyState("marche", ground);
	const int32 jump = m.AddEmptyState("saut");
	m.SetStateTag(walk, 1);
	m.SetStateClipRef(walk, "marche_clip");
	m.DeclareParam("vitesse", SM::NkParamKind::NK_ParamKind_Float, 0.f);
	m.DeclareParam("auSol", SM::NkParamKind::NK_ParamKind_Bool, 1.f);
	const int32 t0 = m.AddTransitionEx(idle, walk, 0.1f, 2);
	m.AddCondition(t0, "vitesse", Kind::NK_CondKind_Float_Greater, 0.1f);
	m.AddCondition(t0, "auSol", Kind::NK_CondKind_Bool_True);
	const int32 t1 = m.AddAnyStateTransition(SM::NK_ROOT, jump, 0.f, 1);
	m.AddCondition(t1, "saut", Kind::NK_CondKind_Trigger);
	ASSERT_EQUAL(1, (int32)m.GetStateRefKind(walk));
	ASSERT_TRUE(m.GetStateRef(walk) == "marche_clip");
	ASSERT_EQUAL(0, (int32)m.GetStateRefKind(idle));
	ASSERT_EQUAL(2u, m.GetTransitionCount());
	ASSERT_EQUAL(idle, m.GetTransitionFrom(0));
	ASSERT_EQUAL(walk, m.GetTransitionTo(0));
	ASSERT_FALSE(m.IsAnyStateTransition(0));
	ASSERT_TRUE(m.IsAnyStateTransition(1));
	ASSERT_EQUAL(SM::NK_ROOT, m.GetTransitionScope(1));
	ASSERT_TRUE(Close(m.GetTransitionFade(0), 0.1f));
	ASSERT_EQUAL(2, m.GetTransitionPriority(0));
	ASSERT_EQUAL(2u, m.GetConditionCount(0));
	NkString name;
	Kind kind = Kind::NK_CondKind_Bool_True;
	float32 threshold = 0.f;
	ASSERT_TRUE(m.GetCondition(0, 0, name, kind, threshold));
	ASSERT_TRUE(name == "vitesse" && kind == Kind::NK_CondKind_Float_Greater && Close(threshold, 0.1f));
	ASSERT_FALSE(m.GetCondition(0, 5, name, kind, threshold));
	const int32 pOnGround = m.FindParam("auSol", SM::NkParamKind::NK_ParamKind_Bool);
	ASSERT_TRUE(pOnGround >= 0 && Close(m.GetParamDefault((uint32)pOnGround), 1.f));

	// (e6) Sans disposition : UNE section, comme avant.
	NkVector<nk_uint8> without;
	m.SaveToBytes(without);
	ASSERT_EQUAL(1u, (uint32)without[8]);
	m.SetStatePosition(walk, 120.f, -40.f);
	m.SetPseudoPosition(ground, 0, -200.f, 10.f);
	m.SetPseudoPosition(SM::NK_ROOT, 1, 5.f, 6.f);
	NkVector<nk_uint8> with;
	m.SaveToBytes(with);
	ASSERT_EQUAL(2u, (uint32)with[8]);
	SM lu;
	ASSERT_TRUE(lu.LoadFromBytes(with.Data(), with.Size()));
	float32 x = 0.f, y = 0.f;
	ASSERT_TRUE(lu.GetStatePosition(walk, x, y) && Close(x, 120.f) && Close(y, -40.f));
	ASSERT_FALSE(lu.GetStatePosition(idle, x, y));
	ASSERT_TRUE(lu.GetPseudoPosition(ground, 0, x, y) && Close(x, -200.f) && Close(y, 10.f));
	ASSERT_TRUE(lu.GetPseudoPosition(SM::NK_ROOT, 1, x, y) && Close(x, 5.f));
	ASSERT_FALSE(lu.GetPseudoPosition(SM::NK_ROOT, 0, x, y));
	// La definition, elle, est intacte : la transition tire comme avant.
	ASSERT_TRUE(lu.GetStateRef(walk) == "marche_clip");
	ASSERT_EQUAL(2u, lu.GetConditionCount(0));
	lu.SetBool("auSol", true);
	lu.SetFloat("vitesse", 1.f);
	lu.Update(0.016f);
	lu.Update(0.2f);
	ASSERT_TRUE(lu.GetCurrentPath() == "Sol/marche");
}
