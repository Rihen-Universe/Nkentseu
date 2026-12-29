// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
#include "pch.h"
//
// NkInputMapText.cpp
// =============================================================================
// Description :
//   NkInputMap en TEXTE : ce qu'un joueur, un outil ou un fichier de projet
//   lit et ecrit. Une ligne par chose, et toute ligne fautive est REFUSEE avec
//   son numero -- une configuration illisible qui passe en silence donne un
//   jeu ou une touche ne repond pas, sans message.
//
// Le format :
//     # commentaire
//     action   <nom> <bouton|axe1|axe2> [seuil=0.5]
//     contexte <nom> [priorite=<n>] [consomme|traverse] [eteint]
//     lier     <action> <source> [options...]      (dans le dernier contexte)
//
//   Sources :
//     Key:SPACE  Mouse:LEFT  Wheel:V  Gamepad:SOUTH  GamepadAxis:LEFT_X   (NkInputCode)
//     Composite:<plus>,<moins>                     -> axe 1D
//     Composite:<droite>,<gauche>,<haut>,<bas>     -> axe 2D (ZQSD, WASD, fleches)
//     Stick:LEFT | Stick:RIGHT                     MouseDelta
//     Gesture:TAP|DOUBLE_TAP|LONG_PRESS|SWIPE_LEFT|SWIPE_RIGHT|SWIPE_UP|SWIPE_DOWN|PINCH|ROTATE|PAN
//     Zone:<x>,<y>,<l>,<h>                         Joystick:<x>,<y>,<l>,<h>[,<rayon>]
//
//   Options :
//     zm=<min>[:<max>]  (axiale)   zmr=<min>[:<max>]  (radiale)
//     echelle=<x>[,<y>]   inverser=x|y|xy   permuter   courbe=<e>   lissage=<s>
//     quand=enfonce|presse|relache|maintenu:<s>|tape:<s>|double:<s>
//     accord=<code>[+<code>...]
//
//   Les codes sont ceux de NkInputCode::ToString / FromString : le vocabulaire
//   des touches est celui de NkLoadBindings, il n'y en a pas un second.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#include "NKEvent/NkInputMap.h"

#include <cstdio>

namespace nkentseu {

	namespace {

		/// Un nombre que detail::NkReadNumber relit : jamais d'exposant, et sans
		/// zeros inutiles (« 0.2 », pas « 0.2000 ») -- le texte doit se LIRE.
		NkString Number(float32 v) {
			char b[32];
			std::snprintf(b, sizeof(b), "%.4f", static_cast<double>(v));
			int32 n = 0;
			while (b[n] != '\0') {
				++n;
			}
			while (n > 0 && b[n - 1] == '0') {
				--n;
			}
			if (n > 0 && b[n - 1] == '.') {
				--n;
			}
			b[n] = '\0';
			if (b[0] == '-' && b[1] == '0' && b[2] == '\0') {
				return NkString("0");
			}
			return NkString(b);
		}

		bool Prefix(const char *word, const char *prefix, const char *&rest) noexcept {
			if (word == nullptr) {
				return false;
			}
			int32 k = 0;
			while (prefix[k] != '\0') {
				// Casse indifferente : « composite: » vaut « Composite: ».
				char a = word[k];
				char b = prefix[k];
				if (a >= 'A' && a <= 'Z') {
					a = static_cast<char>(a - 'A' + 'a');
				}
				if (b >= 'A' && b <= 'Z') {
					b = static_cast<char>(b - 'A' + 'a');
				}
				if (a != b) {
					return false;
				}
				++k;
			}
			rest = word + k;
			return true;
		}

		/// Coupe `texte` sur `sep` ; rend le nombre de morceaux (au plus `capacite`).
		uint32 Split(const char *text, char sep, NkString *pieces, uint32 capacity) {
			uint32 n = 0;
			const char *start = text;
			const char *p = text;
			while (true) {
				if (*p == sep || *p == '\0') {
					if (n < capacity) {
						pieces[n] = NkString(start, static_cast<nk_size>(p - start));
					}
					++n;
					if (*p == '\0') {
						break;
					}
					start = p + 1;
				}
				++p;
			}
			return n;
		}

		const char *kGestures[] = {"TAP",	   "DOUBLE_TAP", "LONG_PRESS", "SWIPE_LEFT", "SWIPE_RIGHT",
								   "SWIPE_UP", "SWIPE_DOWN", "PINCH",	   "ROTATE",	 "PAN"};

		const char *NameType(NkInputValueType t) noexcept {
			switch (t) {
				case NkInputValueType::NK_InputValueType_Button:
					return "bouton";
				case NkInputValueType::NK_InputValueType_Axis_1D:
					return "axe1";
				case NkInputValueType::NK_InputValueType_Axis_2D:
					return "axe2";
			}
			return "bouton";
		}

		bool ReadType(const char *word, NkInputValueType &t) noexcept {
			if (NkInputNameEquals(word, "bouton") || NkInputNameEquals(word, "button")) {
				t = NkInputValueType::NK_InputValueType_Button;
				return true;
			}
			if (NkInputNameEquals(word, "axe1") || NkInputNameEquals(word, "axis1d")) {
				t = NkInputValueType::NK_InputValueType_Axis_1D;
				return true;
			}
			if (NkInputNameEquals(word, "axe2") || NkInputNameEquals(word, "axis2d")) {
				t = NkInputValueType::NK_InputValueType_Axis_2D;
				return true;
			}
			return false;
		}

		/// La source d'une liaison en texte.
		NkString WriteSource(const NkInputSource &s) {
			switch (s.kind) {
				case NkInputSourceKind::NK_InputSourceKind_Code:
					return s.code.ToString();
				case NkInputSourceKind::NK_InputSourceKind_Composite: {
					NkString t = "Composite:";
					for (uint32 p = 0; p < s.partCount; ++p) {
						if (p > 0) {
							t += ",";
						}
						t += s.parts[p].ToString();
					}
					return t;
				}
				case NkInputSourceKind::NK_InputSourceKind_Stick:
					return NkString(s.rightStick ? "Stick:RIGHT" : "Stick:LEFT");
				case NkInputSourceKind::NK_InputSourceKind_Mouse_Delta:
					return NkString("MouseDelta");
				case NkInputSourceKind::NK_InputSourceKind_Gesture:
					return NkString("Gesture:") + kGestures[static_cast<uint32>(s.gesture)];
				case NkInputSourceKind::NK_InputSourceKind_Screen_Button:
					return "Zone:" + Number(s.zoneX) + "," + Number(s.zoneY) + "," + Number(s.zoneW) + "," +
						   Number(s.zoneH);
				case NkInputSourceKind::NK_InputSourceKind_Screen_Stick:
					return "Joystick:" + Number(s.zoneX) + "," + Number(s.zoneY) + "," + Number(s.zoneW) + "," +
						   Number(s.zoneH) + "," + Number(s.radius);
				case NkInputSourceKind::NK_InputSourceKind_None:
					break;
			}
			return NkString("?");
		}

		/// Lit une source ; `erreur` dit pourquoi en cas d'echec.
		bool ReadSource(const NkString &word, NkInputSource &s, NkString &error) {
			const char *m = word.CStr();
			const char *rest = nullptr;
			if (Prefix(m, "Composite:", rest)) {
				NkString parts[5];
				const uint32 n = Split(rest, ',', parts, 5);
				if (n != 2 && n != 4) {
					error = "un composite a 2 parties (plus, moins) ou 4 (droite, gauche, haut, bas)";
					return false;
				}
				for (uint32 p = 0; p < n; ++p) {
					bool ok = false;
					s.parts[p] = NkInputCode::FromString(parts[p], &ok);
					if (!ok) {
						error = NkString::Fmt("partie inconnue « {0} »", parts[p]);
						return false;
					}
				}
				s.kind = NkInputSourceKind::NK_InputSourceKind_Composite;
				s.partCount = static_cast<uint8>(n);
				return true;
			}
			if (Prefix(m, "Stick:", rest)) {
				if (NkInputNameEquals(rest, "LEFT") || NkInputNameEquals(rest, "GAUCHE")) {
					s.rightStick = false;
				} else if (NkInputNameEquals(rest, "RIGHT") || NkInputNameEquals(rest, "DROIT")) {
					s.rightStick = true;
				} else {
					error = NkString::Fmt("stick inconnu « {0} » (LEFT ou RIGHT)", NkString(rest));
					return false;
				}
				s.kind = NkInputSourceKind::NK_InputSourceKind_Stick;
				return true;
			}
			if (NkInputNameEquals(m, "MouseDelta")) {
				s.kind = NkInputSourceKind::NK_InputSourceKind_Mouse_Delta;
				return true;
			}
			if (Prefix(m, "Gesture:", rest)) {
				for (uint32 g = 0; g < static_cast<uint32>(NkInputGesture::NK_InputGesture_Count); ++g) {
					if (NkInputNameEquals(rest, kGestures[g])) {
						s.kind = NkInputSourceKind::NK_InputSourceKind_Gesture;
						s.gesture = static_cast<NkInputGesture>(g);
						return true;
					}
				}
				error = NkString::Fmt("geste inconnu « {0} »", NkString(rest));
				return false;
			}
			const bool zone = Prefix(m, "Zone:", rest);
			const bool joy = !zone && Prefix(m, "Joystick:", rest);
			if (zone || joy) {
				NkString v[6];
				const uint32 n = Split(rest, ',', v, 6);
				const bool countOk = zone ? n == 4 : (n == 4 || n == 5);
				if (!countOk) {
					error = zone ? "une zone demande x,y,l,h" : "un joystick demande x,y,l,h[,rayon]";
					return false;
				}
				float32 f[5] = {0.f, 0.f, 0.f, 0.f, 0.08f};
				for (uint32 k = 0; k < n; ++k) {
					if (!detail::NkReadNumber(v[k], f[k])) {
						error = NkString::Fmt("nombre illisible « {0} »", v[k]);
						return false;
					}
				}
				s.kind = zone ? NkInputSourceKind::NK_InputSourceKind_Screen_Button
							  : NkInputSourceKind::NK_InputSourceKind_Screen_Stick;
				s.zoneX = f[0];
				s.zoneY = f[1];
				s.zoneW = f[2];
				s.zoneH = f[3];
				s.radius = f[4] > 0.f ? f[4] : 0.08f;
				return true;
			}
			bool ok = false;
			s.code = NkInputCode::FromString(word, &ok);
			if (!ok) {
				error = NkString::Fmt("entree inconnue « {0} »", word);
				return false;
			}
			s.kind = NkInputSourceKind::NK_InputSourceKind_Code;
			return true;
		}

		/// « 0.2 » ou « 0.2:0.9 ».
		bool ReadMinMax(const char *text, float32 &lo, float32 &hi) {
			NkString v[3];
			const uint32 n = Split(text, ':', v, 3);
			if (n < 1 || n > 2 || !detail::NkReadNumber(v[0], lo)) {
				return false;
			}
			hi = 1.f;
			return n == 1 || detail::NkReadNumber(v[1], hi);
		}

		bool ReadOption(const NkString &word, NkInputBinding &b, NkString &error) {
			const char *m = word.CStr();
			const char *r = nullptr;
			float32 v = 0.f;
			if (Prefix(m, "zmr=", r) || Prefix(m, "zm=", r)) {
				const bool radial = m[2] == 'r' || m[2] == 'R';
				float32 lo = 0.f;
				float32 hi = 1.f;
				if (!ReadMinMax(r, lo, hi)) {
					error = NkString::Fmt("zone morte illisible « {0} »", word);
					return false;
				}
				b = b.WithDeadZone(radial ? NkInputDeadZone::NK_InputDeadZone_Radial
										  : NkInputDeadZone::NK_InputDeadZone_Axial,
								   lo, hi);
				return true;
			}
			if (Prefix(m, "echelle=", r)) {
				NkString e[3];
				const uint32 n = Split(r, ',', e, 3);
				float32 x = 1.f;
				float32 y = 1.f;
				if (n < 1 || n > 2 || !detail::NkReadNumber(e[0], x) || (n == 2 && !detail::NkReadNumber(e[1], y))) {
					error = NkString::Fmt("echelle illisible « {0} »", word);
					return false;
				}
				b.modifiers.scaleX = x;
				b.modifiers.scaleY = n == 2 ? y : 1.f;
				return true;
			}
			if (Prefix(m, "inverser=", r)) {
				const bool x = NkInputNameEquals(r, "x") || NkInputNameEquals(r, "xy");
				const bool y = NkInputNameEquals(r, "y") || NkInputNameEquals(r, "xy");
				if (!x && !y) {
					error = NkString::Fmt("attendu inverser=x, y ou xy, lu « {0} »", word);
					return false;
				}
				b.modifiers.invertX = x;
				b.modifiers.invertY = y;
				return true;
			}
			if (NkInputNameEquals(m, "permuter")) {
				b.modifiers.swapXY = true;
				return true;
			}
			if (Prefix(m, "courbe=", r)) {
				if (!detail::NkReadNumber(NkString(r), v) || v <= 0.f) {
					error = NkString::Fmt("courbe illisible « {0} »", word);
					return false;
				}
				b.modifiers.curve = v;
				return true;
			}
			if (Prefix(m, "lissage=", r)) {
				if (!detail::NkReadNumber(NkString(r), v) || v < 0.f) {
					error = NkString::Fmt("lissage illisible « {0} »", word);
					return false;
				}
				b.modifiers.smoothing = v;
				return true;
			}
			if (Prefix(m, "quand=", r)) {
				NkString q[3];
				const uint32 n = Split(r, ':', q, 3);
				float32 t = 0.f;
				if (n == 2 && !detail::NkReadNumber(q[1], t)) {
					error = NkString::Fmt("duree illisible « {0} »", word);
					return false;
				}
				const char *k = q[0].CStr();
				NkInputTriggerKind kind = NkInputTriggerKind::NK_InputTriggerKind_Down;
				if (NkInputNameEquals(k, "enfonce")) {
					kind = NkInputTriggerKind::NK_InputTriggerKind_Down;
				} else if (NkInputNameEquals(k, "presse")) {
					kind = NkInputTriggerKind::NK_InputTriggerKind_Pressed;
				} else if (NkInputNameEquals(k, "relache")) {
					kind = NkInputTriggerKind::NK_InputTriggerKind_Released;
				} else if (NkInputNameEquals(k, "maintenu")) {
					kind = NkInputTriggerKind::NK_InputTriggerKind_Hold;
				} else if (NkInputNameEquals(k, "tape")) {
					kind = NkInputTriggerKind::NK_InputTriggerKind_Tap;
				} else if (NkInputNameEquals(k, "double")) {
					kind = NkInputTriggerKind::NK_InputTriggerKind_Double_Tap;
				} else {
					error = NkString::Fmt("declencheur inconnu « {0} »", word);
					return false;
				}
				const bool requestedDuration = kind == NkInputTriggerKind::NK_InputTriggerKind_Hold ||
											   kind == NkInputTriggerKind::NK_InputTriggerKind_Tap ||
											   kind == NkInputTriggerKind::NK_InputTriggerKind_Double_Tap;
				if (requestedDuration && n != 2) {
					error = NkString::Fmt("« {0} » demande une duree (ex. maintenu:0.5)", word);
					return false;
				}
				b = b.WithTrigger(kind, t);
				return true;
			}
			if (Prefix(m, "accord=", r)) {
				NkString c[NK_INPUT_CHORD_MAX + 1];
				const uint32 n = Split(r, '+', c, NK_INPUT_CHORD_MAX + 1);
				if (n > static_cast<uint32>(NK_INPUT_CHORD_MAX)) {
					error = NkString::Fmt("un accord a {0} touches au plus", NK_INPUT_CHORD_MAX);
					return false;
				}
				for (uint32 k = 0; k < n; ++k) {
					bool ok = false;
					const NkInputCode code = NkInputCode::FromString(c[k], &ok);
					if (!ok) {
						error = NkString::Fmt("touche d'accord inconnue « {0} »", c[k]);
						return false;
					}
					b = b.WithChord(code);
				}
				return true;
			}
			error = NkString::Fmt("option inconnue « {0} »", word);
			return false;
		}

		NkString WriteOptions(const NkInputBinding &b) {
			NkString t;
			const NkInputModifiers &m = b.modifiers;
			if (m.deadZone != NkInputDeadZone::NK_InputDeadZone_None) {
				t += m.deadZone == NkInputDeadZone::NK_InputDeadZone_Radial ? " zmr=" : " zm=";
				t += Number(m.deadZoneMin);
				if (m.deadZoneMax != 1.f) {
					t += ":" + Number(m.deadZoneMax);
				}
			}
			if (m.scaleX != 1.f || m.scaleY != 1.f) {
				t += " echelle=" + Number(m.scaleX);
				if (m.scaleY != 1.f) {
					t += "," + Number(m.scaleY);
				}
			}
			if (m.invertX || m.invertY) {
				t += (m.invertX && m.invertY) ? " inverser=xy" : (m.invertX ? " inverser=x" : " inverser=y");
			}
			if (m.swapXY) {
				t += " permuter";
			}
			if (m.curve != 1.f) {
				t += " courbe=" + Number(m.curve);
			}
			if (m.smoothing > 0.f) {
				t += " lissage=" + Number(m.smoothing);
			}
			switch (b.trigger.kind) {
				case NkInputTriggerKind::NK_InputTriggerKind_Down:
					break;
				case NkInputTriggerKind::NK_InputTriggerKind_Pressed:
					t += " quand=presse";
					break;
				case NkInputTriggerKind::NK_InputTriggerKind_Released:
					t += " quand=relache";
					break;
				case NkInputTriggerKind::NK_InputTriggerKind_Hold:
					t += " quand=maintenu:" + Number(b.trigger.time);
					break;
				case NkInputTriggerKind::NK_InputTriggerKind_Tap:
					t += " quand=tape:" + Number(b.trigger.time);
					break;
				case NkInputTriggerKind::NK_InputTriggerKind_Double_Tap:
					t += " quand=double:" + Number(b.trigger.time);
					break;
			}
			if (b.chordCount > 0) {
				t += " accord=";
				for (uint32 k = 0; k < b.chordCount; ++k) {
					if (k > 0) {
						t += "+";
					}
					t += b.chord[k].ToString();
				}
			}
			return t;
		}

	} // namespace

	NkString NkInputMap::Save() const {
		NkString s = "# NkInputMap -- actions, contextes, liaisons (NkInputMap::Save)\n";
		for (uint32 a = 0; a < mDefs.Size(); ++a) {
			s += NkString("action ") + mDefs[a].name + " " + NameType(mDefs[a].type);
			if (mStates[a].threshold != 0.5f) {
				s += " seuil=" + Number(mStates[a].threshold);
			}
			s += "\n";
		}
		for (uint32 c = 0; c < mContexts.Size(); ++c) {
			const NkInputContext &ctx = mContexts[c];
			s += "contexte " + ctx.name + " priorite=" + NkString::Fmt("{0}", ctx.priority);
			s += ctx.consume ? " consomme" : " traverse";
			if (!ctx.enabled) {
				s += " eteint";
			}
			s += "\n";
			for (uint32 i = 0; i < ctx.bindings.Size(); ++i) {
				const NkInputBinding &b = ctx.bindings[i];
				s += NkString("lier ") + ActionName(b.action) + " " + WriteSource(b.source) + WriteOptions(b) + "\n";
			}
		}
		return s;
	}

	NkInputMapReport NkInputMap::Load(const NkString &text, bool clearBindings) {
		NkInputMapReport report;
		const char *p = text.Data();
		if (p == nullptr) {
			return report;
		}
		int32 current = -1;
		NkVector<int32> cleared; // les contextes deja vides par CE texte
		auto Clear = [&](int32 c) {
			if (!clearBindings || c < 0) {
				return;
			}
			for (uint32 k = 0; k < cleared.Size(); ++k) {
				if (cleared[k] == c) {
					return;
				}
			}
			cleared.PushBack(c);
			mContexts[static_cast<uint32>(c)].bindings.Clear();
		};

		uint32 number = 0;
		while (*p != '\0') {
			const char *start = p;
			while (*p != '\0' && *p != '\n') {
				++p;
			}
			const NkString line(start, static_cast<nk_size>(p - start));
			if (*p == '\n') {
				++p;
			}
			++number;
			NkString words[16];
			const uint32 n = detail::NkSplitWords(line, words, 16);
			if (n == 0 || (words[0].Data() != nullptr && words[0].Data()[0] == '#')) {
				continue;
			}
			const char *verb = words[0].CStr();

			if (NkInputNameEquals(verb, "action")) {
				NkInputValueType type = NkInputValueType::NK_InputValueType_Button;
				if (n < 3 || !ReadType(words[2].CStr(), type)) {
					report.errors.PushBack(
						NkString::Fmt("ligne {0} : attendu « action <nom> <bouton|axe1|axe2> »", number));
					continue;
				}
				float32 threshold = 0.5f;
				const char *r = nullptr;
				if (n >= 4 &&
					(!Prefix(words[3].CStr(), "seuil=", r) || !detail::NkReadNumber(NkString(r), threshold))) {
					report.errors.PushBack(
						NkString::Fmt("ligne {0} : option d'action illisible « {1} »", number, words[3]));
					continue;
				}
				const NkInputActionId existing = FindAction(words[1].CStr());
				if (existing != NK_INPUT_ACTION_INVALID && ActionType(existing) != type) {
					report.errors.PushBack(
						NkString::Fmt("ligne {0} : l'action « {1} » existe deja avec un autre type", number, words[1]));
					continue;
				}
				const NkInputActionId id = DeclareAction(words[1].CStr(), type, threshold);
				mStates[static_cast<uint32>(id)].threshold = threshold;
				++report.applied;
				continue;
			}

			if (NkInputNameEquals(verb, "contexte")) {
				if (n < 2) {
					report.errors.PushBack(NkString::Fmt("ligne {0} : un contexte demande un nom", number));
					continue;
				}
				int32 priority = 0;
				bool consumed = true;
				bool enabled = true;
				bool ok = true;
				for (uint32 k = 2; k < n && ok; ++k) {
					const char *r = nullptr;
					float32 v = 0.f;
					if (Prefix(words[k].CStr(), "priorite=", r) && detail::NkReadNumber(NkString(r), v)) {
						priority = static_cast<int32>(v);
					} else if (NkInputNameEquals(words[k].CStr(), "consomme")) {
						consumed = true;
					} else if (NkInputNameEquals(words[k].CStr(), "traverse")) {
						consumed = false;
					} else if (NkInputNameEquals(words[k].CStr(), "eteint")) {
						enabled = false;
					} else if (NkInputNameEquals(words[k].CStr(), "allume")) {
						enabled = true;
					} else {
						report.errors.PushBack(
							NkString::Fmt("ligne {0} : option de contexte inconnue « {1} »", number, words[k]));
						ok = false;
					}
				}
				if (!ok) {
					continue;
				}
				current = AddContext(words[1].CStr(), priority, consumed);
				NkInputContext &c = mContexts[static_cast<uint32>(current)];
				c.priority = priority;
				c.consume = consumed;
				c.enabled = enabled;
				Clear(current);
				++report.applied;
				continue;
			}

			if (NkInputNameEquals(verb, "lier")) {
				if (n < 3) {
					report.errors.PushBack(NkString::Fmt("ligne {0} : attendu « lier <action> <source> »", number));
					continue;
				}
				const NkInputActionId action = FindAction(words[1].CStr());
				if (action == NK_INPUT_ACTION_INVALID) {
					report.errors.PushBack(NkString::Fmt(
						"ligne {0} : action « {1} » inconnue, declarez-la avant (ligne « action » ou code)", number,
						words[1]));
					continue;
				}
				NkInputBinding b;
				b.action = action;
				NkString error;
				if (!ReadSource(words[2], b.source, error)) {
					report.errors.PushBack(NkString::Fmt("ligne {0} : {1}", number, error));
					continue;
				}
				bool ok = true;
				for (uint32 k = 3; k < n && ok; ++k) {
					ok = ReadOption(words[k], b, error);
				}
				if (!ok) {
					report.errors.PushBack(NkString::Fmt("ligne {0} : {1}", number, error));
					continue;
				}
				if (current < 0) {
					current = AddContext("Defaut", 0, true);
					Clear(current);
				}
				mContexts[static_cast<uint32>(current)].Add(b);
				++report.applied;
				continue;
			}

			report.errors.PushBack(NkString::Fmt("ligne {0} : attendu « action », « contexte » ou « lier », lu « {1} »",
												 number, words[0]));
		}
		ResetBindingStates();
		return report;
	}

} // namespace nkentseu
