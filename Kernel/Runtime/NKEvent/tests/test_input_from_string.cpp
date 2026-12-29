// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// test_input_from_string.cpp
//
// Relire une commande depuis du texte. Sans ces conversions, une association
// touche-action ne pouvait pas venir d'un fichier : on savait ecrire
// "NK_SPACE", pas le relire. Un menu de configuration des commandes etait donc
// impossible, et les associations restaient figees dans le code.
//
// Ces tests fixent trois choses :
//   1. l'aller-retour NkInputCode -> texte -> NkInputCode ne perd rien,
//   2. un joueur peut ecrire "SPACE" ou "space" sans prefixe ni majuscules,
//   3. un texte qui ne designe rien est REFUSE, et le dit.
//
// Le troisieme point est le plus important : une configuration illisible qui
// passe en silence donne un jeu ou une touche ne repond pas, sans message.
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKEvent/NkEventDispatcher.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKEvent/NkMouseEvent.h"
#include "NKEvent/NkGamepadEvent.h"

using namespace nkentseu;

TEST_CASE(NKEventInputFromString, KeyWithAndWithoutPrefix) {
	bool ok = false;

	const NkInputCode a = NkInputCode::FromString("Key:NK_SPACE", &ok);
	ASSERT_TRUE(ok);
	ASSERT_TRUE(a.device == NkInputDevice::NK_InputDevice_Keyboard);
	ASSERT_TRUE(static_cast<NkKey>(a.code) == NkKey::NK_Key_Space);

	// Sans prefixe d'appareil : on suppose une touche.
	const NkInputCode b = NkInputCode::FromString("SPACE", &ok);
	ASSERT_TRUE(ok);
	ASSERT_TRUE(static_cast<NkKey>(b.code) == NkKey::NK_Key_Space);

	// Casse indifferente, des deux cotes.
	const NkInputCode c = NkInputCode::FromString("key:left", &ok);
	ASSERT_TRUE(ok);
	ASSERT_TRUE(static_cast<NkKey>(c.code) == NkKey::NK_Key_Left);
}

TEST_CASE(NKEventInputFromString, MouseWheelAndGamepad) {
	bool ok = false;

	const NkInputCode m = NkInputCode::FromString("Mouse:LEFT", &ok);
	ASSERT_TRUE(ok);
	ASSERT_TRUE(m.device == NkInputDevice::NK_InputDevice_Mouse);
	ASSERT_TRUE(static_cast<NkMouseButton>(m.code) == NkMouseButton::NK_MouseButton_Left);

	const NkInputCode w = NkInputCode::FromString("Wheel:H", &ok);
	ASSERT_TRUE(ok);
	ASSERT_TRUE(w.device == NkInputDevice::NK_InputDevice_Mousewheel);
	ASSERT_EQUAL(1u, w.code);

	const NkInputCode g = NkInputCode::FromString("Gamepad:SOUTH", &ok);
	ASSERT_TRUE(ok);
	ASSERT_TRUE(g.device == NkInputDevice::NK_InputDevice_Gamepad);
	ASSERT_TRUE(static_cast<NkGamepadButton>(g.code) == NkGamepadButton::NK_GamepadButton_South);

	const NkInputCode ax = NkInputCode::FromString("GamepadAxis:LEFT_X", &ok);
	ASSERT_TRUE(ok);
	ASSERT_TRUE(ax.device == NkInputDevice::NK_InputDevice_Gamepad_Axis);
	ASSERT_TRUE(static_cast<NkGamepadAxis>(ax.code) == NkGamepadAxis::NK_GamepadAxis_LX);
}

TEST_CASE(NKEventInputFromString, RoundTripWithoutLoss) {
	const NkInputCode codes[] = {
		NkInputCode::Key(NkKey::NK_Key_Escape),
		NkInputCode::Key(NkKey::NK_Key_Num_1),
		NkInputCode::Mouse(NkMouseButton::NK_MouseButton_Right),
		NkInputCode::Gamepad(NkGamepadButton::NK_GamepadButton_North),
		NkInputCode::GamepadAxis(NkGamepadAxis::NK_GamepadAxis_RY),
	};

	for (const NkInputCode &expected : codes) {
		bool ok = false;
		const NkInputCode reread = NkInputCode::FromString(expected.ToString(), &ok);
		ASSERT_TRUE(ok);
		ASSERT_TRUE(reread == expected);
	}
}

TEST_CASE(NKEventInputFromString, InvalidTextIsRejected) {
	bool ok = true;

	// Une touche qui n'existe pas.
	NkInputCode::FromString("Key:PATATE", &ok);
	ASSERT_FALSE(ok);

	// Un appareil qui n'existe pas.
	ok = true;
	NkInputCode::FromString("Clavier:SPACE", &ok);
	ASSERT_FALSE(ok);

	// Vide.
	ok = true;
	NkInputCode::FromString("", &ok);
	ASSERT_FALSE(ok);

	// Le pointeur nul ne doit pas faire tomber le programme.
	ok = true;
	NkInputCode::FromString(static_cast<const char *>(nullptr), &ok);
	ASSERT_FALSE(ok);
}

TEST_CASE(NKEventInputFromString, DirectConversions) {
	ASSERT_TRUE(NkKeyFromString("NK_A") == NkKey::NK_Key_A);
	ASSERT_TRUE(NkKeyFromString("a") == NkKey::NK_Key_A);
	ASSERT_TRUE(NkKeyFromString("inexistant") == NkKey::NK_Key_Unknown);

	ASSERT_TRUE(NkMouseButtonFromString("MIDDLE") == NkMouseButton::NK_MouseButton_Middle);
	ASSERT_TRUE(NkMouseButtonFromString("rien") == NkMouseButton::NK_MouseButton_Unknown);

	ASSERT_TRUE(NkGamepadButtonFromString("DPAD_UP") == NkGamepadButton::NK_GamepadButton_DPad_Up);
	ASSERT_TRUE(NkGamepadButtonFromString("dpad_up") == NkGamepadButton::NK_GamepadButton_DPad_Up);

	// Le prefixe est ignore des deux cotes : "NK_GP_SOUTH" repond a "SOUTH".
	ASSERT_TRUE(NkInputNameEquals("NK_GP_SOUTH", "SOUTH"));
	ASSERT_TRUE(NkInputNameEquals("NK_SPACE", "space"));
	ASSERT_FALSE(NkInputNameEquals("NK_SPACE", "SPACEBAR"));
}
