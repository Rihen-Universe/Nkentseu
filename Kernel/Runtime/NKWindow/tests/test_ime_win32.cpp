// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// test_ime_win32.cpp
//
// La composition IME sous Win32, eprouvee SANS IME installe et SANS toucher au
// clavier du poste : les messages sont POSES dans la file de NOTRE fenetre
// (PostMessageW vers un HWND de ce processus), jamais injectes dans la session.
//
// PRE-ENREGISTREMENT (ecrit avant le premier chiffre) :
//   (i1)  conversion : « abc » curseur 2 -> « abc », curseur 2 ; « にほん »
//         -> 9 octets UTF-8, curseur 3 ; un emoji (DEUX unites UTF-16)
//         compte pour UN code point : curseur UTF-16 3 -> 2
//   (i2)  conversion tronquee : jamais au milieu d'un caractere
//   (i3)  une fenetre de ce processus recoit START / COMPOSITION / END poses
//         dans sa file : trois NkTextCompositionEvent, DEBUT, MISE A JOUR, FIN,
//         dans cet ordre, avec l'identifiant de la fenetre
//   (i4)  WM_CHAR en deux demi-codes (D83D, DE00) : UN NkTextInputEvent,
//         U+1F600 ; (i4n) un « a » ordinaire reste un « a »
//   (i5)  SetImeInlineComposition : faux par defaut, vrai quand on le demande,
//         faux quand on le retire
//   (i6)  emballage des coordonnees de la zone : l'aller-retour garde les
//         negatifs
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_WINDOWS) && !defined(NKENTSEU_PLATFORM_UWP) && !defined(NKENTSEU_PLATFORM_XBOX)

#include "NKWindow/NKWindow.h"
#include "NKWindow/Platform/Win32/NkWin32Ime.h"

#include <cstring>

using namespace nkentseu;

TEST_CASE(NKWindowIme, I1_Conversion) {
	char s[64];
	int32 c = -1;
	const wchar_t abc[] = L"abc";
	ASSERT_EQUAL(3u, NkWin32ImeConvert(abc, 3, 2, s, sizeof(s), c));
	ASSERT_TRUE(std::strcmp(s, "abc") == 0);
	ASSERT_EQUAL(2, c);

	const wchar_t nihon[] = {0x306B, 0x307B, 0x3093, 0};
	ASSERT_EQUAL(9u, NkWin32ImeConvert(nihon, 3, 3, s, sizeof(s), c));
	ASSERT_EQUAL(3, c);
	ASSERT_TRUE(static_cast<unsigned char>(s[0]) == 0xE3u);

	// a, U+1F600 (D83D DE00), b : curseur apres l'emoji = 3 unites UTF-16
	const wchar_t emoji[] = {L'a', 0xD83D, 0xDE00, L'b', 0};
	ASSERT_EQUAL(6u, NkWin32ImeConvert(emoji, 4, 3, s, sizeof(s), c));
	ASSERT_EQUAL(2, c);
	ASSERT_TRUE(static_cast<unsigned char>(s[1]) == 0xF0u);
}

TEST_CASE(NKWindowIme, I2_Truncation) {
	char s[5]; // 4 octets utiles
	int32 c = 0;
	const wchar_t nihon[] = {0x306B, 0x307B, 0};
	// 2 caracteres de 3 octets : un seul tient, le second n'est pas coupe
	ASSERT_EQUAL(3u, NkWin32ImeConvert(nihon, 2, 2, s, sizeof(s), c));
	ASSERT_EQUAL(3u, static_cast<uint32>(std::strlen(s)));
}

namespace {

	struct NkBenchWindow {
			NkWindow window;
			bool ok = false;

			NkBenchWindow() {
				NkWESystem::Instance().Initialise();
				NkWindowConfig cfg;
				cfg.title = "NKWindow_Tests IME";
				cfg.width = 320;
				cfg.height = 200;
				// INVISIBLE et sans activation : le banc ne prend jamais le focus
				// a la personne qui travaille devant l'ecran.
				cfg.visible = false;
				cfg.noActivate = true;
				ok = window.Create(cfg);
			}

			~NkBenchWindow() {
				window.Close();
			}

			HWND Hwnd() {
				return window.mData.mHwnd;
			}
	};

	/// Vide la file, en gardant ce qui interesse le banc.
	struct NkSurvey {
			NkCompositionPhase phases[8];
			uint64 windows[8];
			uint32 nComp = 0;
			uint32 codes[8];
			uint32 nText = 0;
	};

	void Pump(NkSurvey &r) {
		NkEventSystem &es = NkWESystem::Events();
		for (int32 turn = 0; turn < 4; ++turn) {
			NkEvent *e = nullptr;
			while ((e = es.PollEvent()) != nullptr) {
				if (auto *c = e->As<NkTextCompositionEvent>()) {
					if (r.nComp < 8) {
						r.phases[r.nComp] = c->GetPhase();
						r.windows[r.nComp] = c->GetWindowId();
						++r.nComp;
					}
				} else if (auto *t = e->As<NkTextInputEvent>()) {
					if (r.nText < 8) {
						r.codes[r.nText++] = t->GetCodepoint();
					}
				}
			}
		}
	}

} // namespace

TEST_CASE(NKWindowIme, I3_PhasesInQueue) {
	NkBenchWindow f;
	ASSERT_TRUE(f.ok);
	NkSurvey empty;
	Pump(empty); // ce que la creation de la fenetre a pu laisser
	ASSERT_TRUE(::PostMessageW(f.Hwnd(), WM_IME_STARTCOMPOSITION, 0, 0) != 0);
	ASSERT_TRUE(::PostMessageW(f.Hwnd(), WM_IME_COMPOSITION, 0, GCS_COMPSTR) != 0);
	ASSERT_TRUE(::PostMessageW(f.Hwnd(), WM_IME_ENDCOMPOSITION, 0, 0) != 0);
	NkSurvey r;
	Pump(r);
	ASSERT_EQUAL(3u, r.nComp);
	ASSERT_TRUE(r.phases[0] == NkCompositionPhase::NK_CompositionPhase_Begin);
	ASSERT_TRUE(r.phases[1] == NkCompositionPhase::NK_CompositionPhase_Update);
	ASSERT_TRUE(r.phases[2] == NkCompositionPhase::NK_CompositionPhase_End);
	ASSERT_EQUAL(f.window.GetId(), r.windows[1]);
}

TEST_CASE(NKWindowIme, I4_HalfCodesUtf16) {
	NkBenchWindow f;
	ASSERT_TRUE(f.ok);
	NkSurvey empty;
	Pump(empty);
	ASSERT_TRUE(::PostMessageW(f.Hwnd(), WM_CHAR, 0xD83D, 0) != 0);
	ASSERT_TRUE(::PostMessageW(f.Hwnd(), WM_CHAR, 0xDE00, 0) != 0);
	ASSERT_TRUE(::PostMessageW(f.Hwnd(), WM_CHAR, L'a', 0) != 0);
	NkSurvey r;
	Pump(r);
	ASSERT_EQUAL(2u, r.nText);
	ASSERT_EQUAL(0x1F600u, r.codes[0]);
	ASSERT_EQUAL(static_cast<uint32>('a'), r.codes[1]);
}

TEST_CASE(NKWindowIme, I5_CompositionDrawnByApplication) {
	NkBenchWindow f;
	ASSERT_TRUE(f.ok);
	ASSERT_FALSE(f.window.GetImeInlineComposition());
	f.window.SetImeInlineComposition(true);
	ASSERT_TRUE(f.window.GetImeInlineComposition());
	f.window.SetTextInputArea(10, 20, 100, 18);
	f.window.SetImeInlineComposition(false);
	ASSERT_FALSE(f.window.GetImeInlineComposition());
}

TEST_CASE(NKWindowIme, I6_ZoneWrapping) {
	int32 a = 0;
	int32 b = 0;
	ASSERT_TRUE(NkWin32ImeUnpack(NkWin32ImePack(-12, 700), a, b));
	ASSERT_EQUAL(-12, a);
	ASSERT_EQUAL(700, b);
	ASSERT_TRUE(NkWin32ImeUnpack(NkWin32ImePack(0, 0), a, b));
	ASSERT_EQUAL(0, a);
	ASSERT_EQUAL(0, b);
	ASSERT_FALSE(NkWin32ImeUnpack(nullptr, a, b));
}

#endif // Win32
