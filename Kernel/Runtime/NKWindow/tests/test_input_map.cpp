/**
 * @file test_input_map.cpp
 * @brief NkInputMap, le systeme d'entree configurable du noyau, eprouve SANS fenetre
 *        ni materiel : les evenements sont construits a la main, les manettes sont
 *        une manette de banc derriere un VRAI NkGamepadSystem.
 * @details ⚠️ ICI ET PAS DANS NKEvent/tests, comme test_bindings_text.cpp : NkInputMap lit
 *             NkGamepadSystem, dont l'objet tire NkEventSystem, dont PumpOS vit dans
 *             NKWindow. NKEvent_Tests ne lie pas NKWindow ; NKWindow_Tests, si.
 *
 *          PRE-ENREGISTREMENT (ecrit avant le premier chiffre) :
 *            (m1)  types : bouton 0/1 ; axe 1D composite Q/D -> -1, 0 (les deux), +1 ;
 *                  axe 2D composite ZQSD en diagonale -> longueur 1 (pas 1,414)
 *            (m2)  stick 2D, zone morte radiale 0,2 : (0,1 ; 0,1) -> 0 ; (0,6 ; 0) -> 0,5 ;
 *                  (0,25 ; 0,05) garde un Y non nul, que l'axiale annule
 *            (m3)  modificateurs : echelle 2 bornee a 1 ; inversion ; permutation (une
 *                  touche vers le Y d'un axe 2D) ; courbe 2 (0,5 -> 0,25) ; lissage de
 *                  constante t : apres une image de t, 1 - e^-1 (0,632)
 *            (m4)  declencheurs : presse (une image), relache (une image au lacher),
 *                  maintenu:0,5 (rien a 0,4 s, oui a 0,5 s), tape:0,25 (appui court ->
 *                  une impulsion ; appui long -> rien), double:0,3
 *            (m5)  accord Ctrl+S -> Enregistrer, et S seul -> Reculer ; Ctrl+S ne fait
 *                  PAS reculer (la touche seule est bloquee par l'accord)
 *            (m6)  contextes : Menu (10, consomme) prend Haut ; Jeu (0) ne le voit plus ;
 *                  Menu eteint -> Jeu le retrouve ; (m6b) un contexte qui TRAVERSE ne
 *                  reserve rien
 *            (m7)  deux joueurs : manette 1 -> joueur 2 seul ; le clavier refuse par le
 *                  joueur 2 ; NkInputPlayers : la manette 2 qui presse Start rejoint le
 *                  premier joueur sans manette
 *            (m8)  capture : Espace devient K ; Echap annule ; une PARTIE de composite ;
 *                  un bouton de manette qui VIENT d'etre enfonce
 *            (m9)  texte : Save -> Load dans une carte neuve -> meme texte, memes
 *                  valeurs ; (m9n) cinq lignes fautives refusees AVEC leur numero, les
 *                  bonnes appliquees
 *            (m10) rappels : DEBUT une fois, EN COURS chaque image, FIN une fois ;
 *                  ReleaseAll donne la FIN tout de suite
 *            (m11) souris : deplacement cumule sur l'image puis 0 ; molette
 *            (m12) doigt : zone bouton ; joystick flottant (+60 px -> X 1, 30 px haut ->
 *                  Y +0,5)
 *            (m13) gestes : balayage droite -> une impulsion ; pincer -> somme des
 *                  variations
 *            (m14) une action SANS liaison posee par programme survit a Update ; liee,
 *                  elle est recalculee
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKEvent/NkInputMap.h"
#include "NKMemory/NkAllocator.h"

#include <cmath>
#include <cstring>

using namespace nkentseu;
using math::NkVec2f;

namespace {

	constexpr float kDt = 1.f / 60.f;

	class NkBenchGamepad final : public NkIGamepad {
		public:
			NkGamepadSnapshot state[NK_MAX_GAMEPADS];

			bool Init() override {
				return true;
			}

			void Shutdown() override {
			}

			void Poll() override {
			}

			uint32 GetConnectedCount() const override {
				uint32 n = 0;
				for (uint32 i = 0; i < NK_MAX_GAMEPADS; ++i) {
					n += state[i].connected ? 1u : 0u;
				}
				return n;
			}

			const NkGamepadSnapshot &GetSnapshot(uint32 i) const override {
				return state[i < NK_MAX_GAMEPADS ? i : 0];
			}

			void Rumble(uint32, float32, float32, float32, float32, uint32) override {
			}

			const char *GetName() const noexcept override {
				return "ManetteDeBanc";
			}
	};

	struct NkGamepads {
			NkGamepadSystem sys;
			NkBenchGamepad *bench = nullptr;

			NkGamepads() {
				memory::NkAllocator &a = memory::NkGetDefaultAllocator();
				bench = a.New<NkBenchGamepad>();
				sys.Init(memory::NkUniquePtr<NkIGamepad>(bench, memory::NkDefaultDelete<NkIGamepad>(&a)));
			}

			void Attach(uint32 i) {
				bench->state[i].Clear();
				bench->state[i].connected = true;
				sys.PollGamepads();
			}

			void Button(uint32 i, NkGamepadButton b, bool bottom) {
				bench->state[i].buttons[static_cast<uint32>(b)] = bottom;
				sys.PollGamepads();
			}

			void Stick(uint32 i, float x, float y) {
				bench->state[i].axes[static_cast<uint32>(NkGamepadAxis::NK_GamepadAxis_LX)] = x;
				bench->state[i].axes[static_cast<uint32>(NkGamepadAxis::NK_GamepadAxis_LY)] = y;
				sys.PollGamepads();
			}
	};

	void Key(NkInputMap &m, NkKey k, bool bottom) {
		if (bottom) {
			NkKeyPressEvent e(k);
			m.Read(e);
		} else {
			NkKeyReleaseEvent e(k);
			m.Read(e);
		}
	}

	float Length(const NkVec2f &v) {
		return std::sqrt(v.x * v.x + v.y * v.y);
	}

	NkInputCode K(NkKey k) {
		return NkInputCode::Key(k);
	}

} // namespace

TEST_CASE(NKEventInputMap, M1_Types) {
	NkInputMap m;
	const NkInputActionId skip = m.DeclareAction("Sauter", NkInputValueType::NK_InputValueType_Button);
	const NkInputActionId forward = m.DeclareAction("Avancer", NkInputValueType::NK_InputValueType_Axis_1D);
	const NkInputActionId move = m.DeclareAction("Bouger", NkInputValueType::NK_InputValueType_Axis_2D);
	const int32 game = m.AddContext("Jeu");
	m.Context(game)->Add(NkInputBinding::Key(skip, NkKey::NK_Key_Space));
	m.Context(game)->Add(NkInputBinding::Composite1D(forward, K(NkKey::NK_Key_D), K(NkKey::NK_Key_A)));
	m.Context(game)->Add(NkInputBinding::Composite2D(move, K(NkKey::NK_Key_Right), K(NkKey::NK_Key_Left),
													 K(NkKey::NK_Key_Up), K(NkKey::NK_Key_Down)));
	Key(m, NkKey::NK_Key_Space, true);
	Key(m, NkKey::NK_Key_A, true);
	Key(m, NkKey::NK_Key_Right, true);
	Key(m, NkKey::NK_Key_Up, true);
	m.Update(kDt, nullptr);
	ASSERT_TRUE(m.WasPressed(skip));
	ASSERT_NEAR(1.f, m.Value(skip), 1e-6f);
	ASSERT_NEAR(-1.f, m.Value(forward), 1e-6f);
	ASSERT_NEAR(1.f, Length(m.Value2D(move)), 1e-5f);
	Key(m, NkKey::NK_Key_D, true);
	m.Update(kDt, nullptr);
	ASSERT_NEAR(0.f, m.Value(forward), 1e-6f);
	ASSERT_FALSE(m.WasPressed(skip));
	ASSERT_TRUE(m.IsDown(skip));
}

TEST_CASE(NKEventInputMap, M2_StickRadialDeadZone) {
	NkGamepads pads;
	pads.Attach(0);
	NkInputMap m;
	const NkInputActionId move = m.DeclareAction("Bouger", NkInputValueType::NK_InputValueType_Axis_2D);
	const NkInputActionId axial = m.DeclareAction("Axial", NkInputValueType::NK_InputValueType_Axis_2D);
	const int32 game = m.AddContext("Jeu", 0, false); // traverse : les deux liaisons lisent le meme stick
	m.Context(game)->Add(NkInputBinding::Stick(move).WithDeadZone(NkInputDeadZone::NK_InputDeadZone_Radial, 0.2f));
	m.Context(game)->Add(NkInputBinding::Stick(axial).WithDeadZone(NkInputDeadZone::NK_InputDeadZone_Axial, 0.2f));
	pads.Stick(0, 0.1f, 0.1f);
	m.Update(kDt, &pads.sys);
	ASSERT_NEAR(0.f, Length(m.Value2D(move)), 1e-6f);
	pads.Stick(0, 0.6f, 0.f);
	m.Update(kDt, &pads.sys);
	ASSERT_NEAR(0.5f, m.Value2D(move).x, 1e-5f);
	pads.Stick(0, 0.25f, 0.05f);
	m.Update(kDt, &pads.sys);
	ASSERT_GREATER(m.Value2D(move).y, 1e-3f);
	ASSERT_NEAR(0.f, m.Value2D(axial).y, 1e-6f);
}

TEST_CASE(NKEventInputMap, M3_Modifiers) {
	NkGamepads pads;
	pads.Attach(0);
	NkInputMap m;
	const NkInputActionId a = m.DeclareAction("A", NkInputValueType::NK_InputValueType_Axis_1D);
	const NkInputActionId inv = m.DeclareAction("Inv", NkInputValueType::NK_InputValueType_Axis_1D);
	const NkInputActionId move = m.DeclareAction("Bouger", NkInputValueType::NK_InputValueType_Axis_2D);
	const NkInputActionId curve = m.DeclareAction("Courbe", NkInputValueType::NK_InputValueType_Axis_1D);
	const NkInputActionId smooth = m.DeclareAction("Lisse", NkInputValueType::NK_InputValueType_Axis_1D);
	const int32 c = m.AddContext("Jeu", 0, false);
	m.Context(c)->Add(NkInputBinding::Key(a, NkKey::NK_Key_E).WithScale(2.f));
	m.Context(c)->Add(NkInputBinding::Key(inv, NkKey::NK_Key_E).Inverted(true));
	m.Context(c)->Add(NkInputBinding::Key(move, NkKey::NK_Key_E).SwappedXY());
	m.Context(c)->Add(NkInputBinding::GamepadAxis(curve, NkGamepadAxis::NK_GamepadAxis_LX).WithCurve(2.f));
	m.Context(c)->Add(NkInputBinding::Key(smooth, NkKey::NK_Key_E).WithSmoothing(0.1f));
	Key(m, NkKey::NK_Key_E, true);
	pads.Stick(0, 0.5f, 0.f);
	m.Update(0.1f, &pads.sys);
	ASSERT_NEAR(1.f, m.Value(a), 1e-6f); // 2 borne a 1
	ASSERT_NEAR(-1.f, m.Value(inv), 1e-6f);
	ASSERT_NEAR(0.f, m.Value2D(move).x, 1e-6f);
	ASSERT_NEAR(1.f, m.Value2D(move).y, 1e-6f);
	ASSERT_NEAR(0.25f, m.Value(curve), 1e-5f);
	ASSERT_NEAR(1.f - std::exp(-1.f), m.Value(smooth), 1e-4f);
}

TEST_CASE(NKEventInputMap, M4_Triggers) {
	NkInputMap m;
	const NkInputActionId clip = m.DeclareAction("Presse", NkInputValueType::NK_InputValueType_Button);
	const NkInputActionId release = m.DeclareAction("Relache", NkInputValueType::NK_InputValueType_Button);
	const NkInputActionId held = m.DeclareAction("Tenu", NkInputValueType::NK_InputValueType_Button);
	const NkInputActionId typed = m.DeclareAction("Tape", NkInputValueType::NK_InputValueType_Button);
	const NkInputActionId dbl = m.DeclareAction("Double", NkInputValueType::NK_InputValueType_Button);
	const int32 c = m.AddContext("Jeu", 0, false);
	m.Context(c)->Add(
		NkInputBinding::Key(clip, NkKey::NK_Key_E).WithTrigger(NkInputTriggerKind::NK_InputTriggerKind_Pressed));
	m.Context(c)->Add(
		NkInputBinding::Key(release, NkKey::NK_Key_E).WithTrigger(NkInputTriggerKind::NK_InputTriggerKind_Released));
	m.Context(c)->Add(
		NkInputBinding::Key(held, NkKey::NK_Key_E).WithTrigger(NkInputTriggerKind::NK_InputTriggerKind_Hold, 0.5f));
	m.Context(c)->Add(
		NkInputBinding::Key(typed, NkKey::NK_Key_E).WithTrigger(NkInputTriggerKind::NK_InputTriggerKind_Tap, 0.25f));
	m.Context(c)->Add(NkInputBinding::Key(dbl, NkKey::NK_Key_E)
						  .WithTrigger(NkInputTriggerKind::NK_InputTriggerKind_Double_Tap, 0.3f));

	// Appui court (0,1 s) : presse une image, tape au lacher, pas de maintenu.
	Key(m, NkKey::NK_Key_E, true);
	m.Update(0.05f, nullptr);
	ASSERT_TRUE(m.IsDown(clip));
	m.Update(0.05f, nullptr);
	ASSERT_FALSE(m.IsDown(clip));
	m.Update(0.05f, nullptr);
	Key(m, NkKey::NK_Key_E, false);
	m.Update(0.05f, nullptr);
	ASSERT_TRUE(m.WasPressed(release));
	ASSERT_TRUE(m.WasPressed(typed));
	ASSERT_FALSE(m.IsDown(held));
	m.Update(0.05f, nullptr);
	ASSERT_FALSE(m.IsDown(release));
	// Second appui 0,1 s apres le premier : double tape.
	Key(m, NkKey::NK_Key_E, true);
	m.Update(0.05f, nullptr);
	ASSERT_TRUE(m.WasPressed(dbl));
	// Tenu : rien a 0,4 s, oui a 0,5 s ; et pas de tape au lacher (trop long).
	for (int i = 0; i < 8; ++i) {
		m.Update(0.05f, nullptr);
	}
	ASSERT_FALSE(m.IsDown(held)); // 0,40 s
	m.Update(0.05f, nullptr);
	m.Update(0.05f, nullptr);
	ASSERT_TRUE(m.IsDown(held)); // 0,50 s
	Key(m, NkKey::NK_Key_E, false);
	m.Update(0.05f, nullptr);
	ASSERT_FALSE(m.WasPressed(typed));
}

TEST_CASE(NKEventInputMap, M5_Agreement) {
	NkInputMap m;
	const NkInputActionId save = m.DeclareAction("Enregistrer", NkInputValueType::NK_InputValueType_Button);
	const NkInputActionId back = m.DeclareAction("Reculer", NkInputValueType::NK_InputValueType_Button);
	const int32 c = m.AddContext("Jeu");
	m.Context(c)->Add(NkInputBinding::Key(save, NkKey::NK_Key_S).WithChord(K(NkKey::NK_Key_Left_Ctrl)));
	m.Context(c)->Add(NkInputBinding::Key(back, NkKey::NK_Key_S));
	Key(m, NkKey::NK_Key_S, true);
	m.Update(kDt, nullptr);
	ASSERT_TRUE(m.IsDown(back));
	ASSERT_FALSE(m.IsDown(save));
	Key(m, NkKey::NK_Key_S, false);
	m.Update(kDt, nullptr);
	Key(m, NkKey::NK_Key_Left_Ctrl, true);
	Key(m, NkKey::NK_Key_S, true);
	m.Update(kDt, nullptr);
	ASSERT_TRUE(m.IsDown(save));
	ASSERT_FALSE(m.IsDown(back));
}

TEST_CASE(NKEventInputMap, M6_Contexts) {
	NkInputMap m;
	const NkInputActionId forward = m.DeclareAction("Avancer", NkInputValueType::NK_InputValueType_Button);
	const NkInputActionId raise = m.DeclareAction("MenuHaut", NkInputValueType::NK_InputValueType_Button);
	const int32 game = m.AddContext("Jeu", 0);
	const int32 menu = m.AddContext("Menu", 10, true);
	m.Context(game)->Add(NkInputBinding::Key(forward, NkKey::NK_Key_Up));
	m.Context(menu)->Add(NkInputBinding::Key(raise, NkKey::NK_Key_Up));
	Key(m, NkKey::NK_Key_Up, true);
	m.Update(kDt, nullptr);
	ASSERT_TRUE(m.IsDown(raise));
	ASSERT_FALSE(m.IsDown(forward));
	m.SetContextEnabled("Menu", false);
	m.Update(kDt, nullptr);
	ASSERT_TRUE(m.IsDown(forward));
	ASSERT_FALSE(m.IsDown(raise));
	// (m6b) un menu qui TRAVERSE ne reserve rien.
	m.SetContextEnabled("Menu", true);
	m.Context(menu)->consume = false;
	m.Update(kDt, nullptr);
	ASSERT_TRUE(m.IsDown(raise));
	ASSERT_TRUE(m.IsDown(forward));
}

TEST_CASE(NKEventInputMap, M7_Players) {
	NkGamepads pads;
	pads.Attach(0);
	pads.Attach(1);
	pads.Attach(2);
	NkInputMap j1;
	NkInputMap j2;
	NkInputMap *maps[2] = {&j1, &j2};
	NkInputActionId skip[2];
	for (int i = 0; i < 2; ++i) {
		skip[i] = maps[i]->DeclareAction("Sauter", NkInputValueType::NK_InputValueType_Button);
		const int32 c = maps[i]->AddContext("Jeu");
		maps[i]->Context(c)->Add(NkInputBinding::GamepadButton(skip[i], NkGamepadButton::NK_GamepadButton_South));
		maps[i]->Context(c)->Add(NkInputBinding::Key(skip[i], NkKey::NK_Key_Space));
	}
	j1.SetGamepad(0);
	j2.SetGamepad(1);
	j2.SetAcceptKeyboardMouse(false);
	pads.Button(1, NkGamepadButton::NK_GamepadButton_South, true);
	j1.Update(kDt, &pads.sys);
	j2.Update(kDt, &pads.sys);
	ASSERT_FALSE(j1.IsDown(skip[0]));
	ASSERT_TRUE(j2.IsDown(skip[1]));
	pads.Button(1, NkGamepadButton::NK_GamepadButton_South, false);
	Key(j1, NkKey::NK_Key_Space, true);
	Key(j2, NkKey::NK_Key_Space, true);
	j1.Update(kDt, &pads.sys);
	j2.Update(kDt, &pads.sys);
	ASSERT_TRUE(j1.IsDown(skip[0]));
	ASSERT_FALSE(j2.IsDown(skip[1]));

	// NkInputPlayers : la manette 2 presse Start et rejoint le joueur sans manette.
	NkInputMap k1;
	NkInputMap k2;
	k1.SetGamepad(0);
	k2.SetGamepad(NK_INPUT_NO_GAMEPAD);
	NkInputPlayers players;
	players.Add(k1);
	players.Add(k2);
	ASSERT_EQUAL(-1, players.Update(&pads.sys, NkGamepadButton::NK_GamepadButton_Start));
	pads.Button(2, NkGamepadButton::NK_GamepadButton_Start, true);
	ASSERT_EQUAL(1, players.Update(&pads.sys, NkGamepadButton::NK_GamepadButton_Start));
	ASSERT_EQUAL(2, k2.GetGamepad());
	ASSERT_EQUAL(1, players.PlayerForGamepad(2));
	// Sans systeme de manettes, personne ne perd la sienne.
	ASSERT_EQUAL(-1, players.Update(nullptr));
	ASSERT_EQUAL(2, k2.GetGamepad());
}

TEST_CASE(NKEventInputMap, M8_Capture) {
	NkGamepads pads;
	pads.Attach(0);
	NkInputMap m;
	const NkInputActionId skip = m.DeclareAction("Sauter", NkInputValueType::NK_InputValueType_Button);
	const NkInputActionId move = m.DeclareAction("Bouger", NkInputValueType::NK_InputValueType_Axis_2D);
	const int32 c = m.AddContext("Jeu");
	const int32 b0 = m.Context(c)->Add(NkInputBinding::Key(skip, NkKey::NK_Key_Space));
	const int32 b1 = m.Context(c)->Add(NkInputBinding::Composite2D(move, K(NkKey::NK_Key_D), K(NkKey::NK_Key_A),
																   K(NkKey::NK_Key_W), K(NkKey::NK_Key_S)));
	ASSERT_TRUE(m.BeginRebind(c, b0));
	Key(m, NkKey::NK_Key_K, true); // capturee : ne presse rien
	Key(m, NkKey::NK_Key_K, false);
	ASSERT_TRUE(m.LastRebindSucceeded());
	Key(m, NkKey::NK_Key_K, true);
	m.Update(kDt, &pads.sys);
	ASSERT_TRUE(m.IsDown(skip));
	Key(m, NkKey::NK_Key_K, false);
	// Echap annule, la liaison ne change pas.
	ASSERT_TRUE(m.BeginRebind(c, b0));
	Key(m, NkKey::NK_Key_Escape, true);
	ASSERT_FALSE(m.IsRebinding());
	ASSERT_FALSE(m.LastRebindSucceeded());
	ASSERT_TRUE(m.Context(c)->bindings[static_cast<uint32>(b0)].source.code == K(NkKey::NK_Key_K));
	// Une partie de composite : « haut » devient Z.
	ASSERT_TRUE(m.BeginRebind(c, b1, 2));
	Key(m, NkKey::NK_Key_Z, true);
	ASSERT_TRUE(m.Context(c)->bindings[static_cast<uint32>(b1)].source.parts[2] == K(NkKey::NK_Key_Z));
	// Un bouton de manette tenu AVANT la capture n'est pas pris ; un neuf, si.
	pads.Button(0, NkGamepadButton::NK_GamepadButton_North, true);
	m.Update(kDt, &pads.sys);
	ASSERT_TRUE(m.BeginRebind(c, b0));
	m.Update(kDt, &pads.sys);
	ASSERT_TRUE(m.IsRebinding());
	pads.Button(0, NkGamepadButton::NK_GamepadButton_East, true);
	m.Update(kDt, &pads.sys);
	ASSERT_FALSE(m.IsRebinding());
	ASSERT_TRUE(m.LastRebindCode() == NkInputCode::Gamepad(NkGamepadButton::NK_GamepadButton_East));
	// Une liaison sans code (souris) ne se capture pas.
	const NkInputActionId look = m.DeclareAction("Regard", NkInputValueType::NK_InputValueType_Axis_2D);
	const int32 b2 = m.Context(c)->Add(NkInputBinding::MouseDelta(look));
	ASSERT_FALSE(m.BeginRebind(c, b2));
}

TEST_CASE(NKEventInputMap, M9_Text) {
	NkInputMap a;
	const NkInputActionId skip = a.DeclareAction("Sauter", NkInputValueType::NK_InputValueType_Button);
	const NkInputActionId move = a.DeclareAction("Bouger", NkInputValueType::NK_InputValueType_Axis_2D);
	const NkInputActionId zoom = a.DeclareAction("Zoom", NkInputValueType::NK_InputValueType_Axis_1D, 0.2f);
	const int32 game = a.AddContext("Jeu", 0, true);
	const int32 menu = a.AddContext("Menu", 10, false);
	a.SetContextEnabled(menu, false);
	a.Context(game)->Add(NkInputBinding::Key(skip, NkKey::NK_Key_Space));
	a.Context(game)->Add(NkInputBinding::GamepadButton(skip, NkGamepadButton::NK_GamepadButton_South)
							 .WithTrigger(NkInputTriggerKind::NK_InputTriggerKind_Hold, 0.35f)
							 .WithChord(NkInputCode::Gamepad(NkGamepadButton::NK_GamepadButton_LB)));
	a.Context(game)->Add(NkInputBinding::Composite2D(move, K(NkKey::NK_Key_D), K(NkKey::NK_Key_A), K(NkKey::NK_Key_W),
													 K(NkKey::NK_Key_S)));
	a.Context(game)->Add(NkInputBinding::Stick(move)
							 .WithDeadZone(NkInputDeadZone::NK_InputDeadZone_Radial, 0.2f, 0.9f)
							 .WithCurve(1.5f)
							 .WithScale(1.f, -1.f));
	a.Context(game)->Add(
		NkInputBinding::MouseDelta(move).WithScale(0.1f, 0.1f).Inverted(false, true).WithSmoothing(0.05f));
	a.Context(game)->Add(NkInputBinding::Gesture(zoom, NkInputGesture::NK_InputGesture_Pinch));
	a.Context(game)->Add(NkInputBinding::Code(zoom, NkInputCode::Wheel(false)).WithScale(0.5f));
	a.Context(menu)->Add(NkInputBinding::ScreenButton(skip, 0.7f, 0.55f, 0.3f, 0.45f));
	a.Context(menu)->Add(NkInputBinding::ScreenStick(move, 0.f, 0.35f, 0.45f, 0.65f, 0.08f).SwappedXY());
	const NkString text = a.Save();

	NkInputMap b;
	const NkInputMapReport r = b.Load(text);
	ASSERT_TRUE(r.Ok());
	ASSERT_EQUAL(3, b.ActionCount());
	ASSERT_EQUAL(2, b.ContextCount());
	ASSERT_TRUE(b.Save() == text);
	ASSERT_FALSE(b.Context(b.FindContext("Menu"))->enabled);
	Key(a, NkKey::NK_Key_A, true);
	Key(b, NkKey::NK_Key_A, true);
	a.Update(kDt, nullptr);
	b.Update(kDt, nullptr);
	ASSERT_NEAR(a.Value2D(move).x, b.Value2D(b.FindAction("Bouger")).x, 1e-6f);

	// (m9n) cinq lignes fautives, trois bonnes.
	const NkString faulty = "# commentaire\n"
							"action Tirer bouton\n"
							"action Tirer axe2\n" // 3 : autre type
							"contexte Jeu priorite=0\n"
							"lier Voler Key:SPACE\n"				// 5 : action inconnue
							"lier Tirer Key:BLURB\n"				// 6 : entree inconnue
							"lier Tirer Key:SPACE quand=maintenu\n" // 7 : duree manquante
							"lier Tirer Composite:Key:A\n"			// 8 : une seule partie
							"lier Tirer Mouse:LEFT\n";
	NkInputMap c;
	const NkInputMapReport rf = c.Load(faulty);
	ASSERT_EQUAL(5u, static_cast<uint32>(rf.errors.Size()));
	ASSERT_EQUAL(3u, rf.applied);
	ASSERT_TRUE(rf.errors[0].Find("ligne 3") != NkString::npos);
	ASSERT_TRUE(rf.errors[4].Find("ligne 8") != NkString::npos);
	ASSERT_EQUAL(1, c.Context(c.FindContext("Jeu"))->Count());
}

TEST_CASE(NKEventInputMap, M10_Callbacks) {
	NkInputMap m;
	const NkInputActionId pull = m.DeclareAction("Tirer", NkInputValueType::NK_InputValueType_Button);
	const int32 c = m.AddContext("Jeu");
	m.Context(c)->Add(NkInputBinding::Key(pull, NkKey::NK_Key_F));
	int start = 0;
	int progress = 0;
	int end = 0;
	m.OnAction(pull, NkInputPhase::NK_InputPhase_Started,
			   [&](NkInputActionId, NkInputPhase, const NkInputActionState &) {
				   // Compte les débuts.
				   ++start;
			   });
	const uint32 token = m.OnAction(pull, NkInputPhase::NK_InputPhase_Ongoing,
									[&](NkInputActionId, NkInputPhase, const NkInputActionState &) {
										// Compte les progressions.
										++progress;
									});
	m.OnAction(pull, NkInputPhase::NK_InputPhase_Completed,
			   [&](NkInputActionId, NkInputPhase, const NkInputActionState &) {
				   // Compte les fins.
				   ++end;
			   });
	Key(m, NkKey::NK_Key_F, true);
	m.Update(kDt, nullptr);
	m.Update(kDt, nullptr);
	m.Update(kDt, nullptr);
	Key(m, NkKey::NK_Key_F, false);
	m.Update(kDt, nullptr);
	ASSERT_EQUAL(1, start);
	ASSERT_EQUAL(3, progress);
	ASSERT_EQUAL(1, end);
	// ReleaseAll : la fin arrive TOUT DE SUITE.
	m.RemoveCallback(token);
	Key(m, NkKey::NK_Key_F, true);
	m.Update(kDt, nullptr);
	m.ReleaseAll();
	ASSERT_EQUAL(2, end);
	ASSERT_TRUE(m.WasReleased(pull));
	ASSERT_FALSE(m.IsKeyHeld(NkKey::NK_Key_F));
	m.Update(kDt, nullptr);
	ASSERT_FALSE(m.IsDown(pull));
	ASSERT_EQUAL(3, progress);
}

TEST_CASE(NKEventInputMap, M11_Mouse) {
	NkInputMap m;
	const NkInputActionId look = m.DeclareAction("Regard", NkInputValueType::NK_InputValueType_Axis_2D, 0.01f);
	const NkInputActionId zoom = m.DeclareAction("Zoom", NkInputValueType::NK_InputValueType_Axis_1D);
	const int32 c = m.AddContext("Jeu");
	m.Context(c)->Add(NkInputBinding::MouseDelta(look).WithScale(0.01f, 0.01f));
	m.Context(c)->Add(NkInputBinding::Code(zoom, NkInputCode::Wheel(false)));
	NkMouseMoveEvent e1(10, 10, 0, 0, 20, 0);
	NkMouseMoveEvent e2(20, 10, 0, 0, 30, -10);
	ASSERT_TRUE(m.Read(e1)); // une liaison lit le deplacement : l'evenement est pris
	m.Read(e2);
	NkMouseWheelVerticalEvent w(1.0);
	m.Read(w);
	m.Update(kDt, nullptr);
	ASSERT_NEAR(0.5f, m.Value2D(look).x, 1e-5f);
	ASSERT_NEAR(-0.1f, m.Value2D(look).y, 1e-5f);
	ASSERT_NEAR(1.f, m.Value(zoom), 1e-6f);
	m.Update(kDt, nullptr);
	ASSERT_NEAR(0.f, m.Value2D(look).x, 1e-6f);
	ASSERT_NEAR(0.f, m.Value(zoom), 1e-6f);
}

TEST_CASE(NKEventInputMap, M12_Finger) {
	NkInputMap m;
	const NkInputActionId skip = m.DeclareAction("Sauter", NkInputValueType::NK_InputValueType_Button);
	const NkInputActionId move = m.DeclareAction("Bouger", NkInputValueType::NK_InputValueType_Axis_2D);
	const int32 c = m.AddContext("Jeu");
	m.SetScreenSurface(0.f, 0.f, 800.f, 600.f);
	m.Context(c)->Add(NkInputBinding::ScreenButton(skip, 0.75f, 0.5f, 0.25f, 0.5f));
	m.Context(c)->Add(NkInputBinding::ScreenStick(move, 0.f, 0.f, 0.5f, 1.f, 0.1f));
	NkTouchPoint p;
	p.id = 7;
	p.clientX = 700.f;
	p.clientY = 500.f;
	NkTouchBeginEvent set(&p, 1);
	m.Read(set);
	m.Update(kDt, nullptr);
	ASSERT_TRUE(m.IsDown(skip));
	NkTouchEndEvent raised(&p, 1);
	m.Read(raised);
	NkTouchPoint q;
	q.id = 3;
	q.clientX = 200.f;
	q.clientY = 300.f;
	NkTouchBeginEvent set2(&q, 1);
	m.Read(set2);
	q.clientX = 260.f;
	NkTouchMoveEvent moved(&q, 1);
	m.Read(moved);
	m.Update(kDt, nullptr);
	ASSERT_FALSE(m.IsDown(skip));
	ASSERT_NEAR(1.f, m.Value2D(move).x, 1e-5f);
	q.clientX = 200.f;
	q.clientY = 270.f;
	NkTouchMoveEvent moved2(&q, 1);
	m.Read(moved2);
	m.Update(kDt, nullptr);
	ASSERT_NEAR(0.5f, m.Value2D(move).y, 1e-5f);
}

TEST_CASE(NKEventInputMap, M13_Gestures) {
	NkInputMap m;
	const NkInputActionId page = m.DeclareAction("PageSuivante", NkInputValueType::NK_InputValueType_Button);
	const NkInputActionId zoom = m.DeclareAction("Zoom", NkInputValueType::NK_InputValueType_Axis_1D, 0.01f);
	const int32 c = m.AddContext("Jeu");
	m.Context(c)->Add(NkInputBinding::Gesture(page, NkInputGesture::NK_InputGesture_Swipe_Right));
	m.Context(c)->Add(NkInputBinding::Gesture(zoom, NkInputGesture::NK_InputGesture_Pinch));
	NkGestureSwipeEvent sw(NkSwipeDirection::NK_SwipeDirection_Right, 900.f);
	ASSERT_TRUE(m.Read(sw));
	NkGesturePinchEvent z1(1.1f, 0.1f);
	NkGesturePinchEvent z2(1.25f, 0.15f);
	m.Read(z1);
	m.Read(z2);
	m.Update(kDt, nullptr);
	ASSERT_TRUE(m.WasPressed(page));
	ASSERT_NEAR(0.25f, m.Value(zoom), 1e-5f);
	m.Update(kDt, nullptr);
	ASSERT_FALSE(m.IsDown(page));
	NkGestureSwipeEvent left(NkSwipeDirection::NK_SwipeDirection_Left, 900.f);
	ASSERT_FALSE(m.Read(left)); // aucune liaison : pas pris
}

TEST_CASE(NKEventInputMap, M14_ValueByProgram) {
	NkInputMap m;
	const NkInputActionId free = m.DeclareAction("Libre", NkInputValueType::NK_InputValueType_Button);
	const NkInputActionId linked = m.DeclareAction("Liee", NkInputValueType::NK_InputValueType_Button);
	const int32 c = m.AddContext("Jeu");
	m.Context(c)->Add(NkInputBinding::Key(linked, NkKey::NK_Key_E));
	m.SetValue(free, 1.f);
	m.SetValue(linked, 1.f);
	m.Update(kDt, nullptr);
	ASSERT_TRUE(m.IsDown(free));
	ASSERT_FALSE(m.IsDown(linked));
	// Un nom de contexte a espace devient UN mot (sinon Save/Load le couperait).
	NkInputMap t;
	const int32 mini = t.AddContext("Mini jeu");
	ASSERT_TRUE(t.FindContext("Mini_jeu") >= 0);
	// ... et le redeclarer sous le meme nom rend LE MEME contexte (idem action).
	ASSERT_EQUAL(mini, t.AddContext("Mini jeu"));
	const NkInputActionId skip = t.DeclareAction("Grand saut", NkInputValueType::NK_InputValueType_Button);
	ASSERT_EQUAL(skip, t.DeclareAction("Grand saut", NkInputValueType::NK_InputValueType_Button));
	ASSERT_EQUAL(skip, t.FindAction("Grand_saut"));
}
