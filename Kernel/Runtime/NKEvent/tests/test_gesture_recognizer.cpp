/**
 * @file test_gesture_recognizer.cpp
 * @brief Le reconnaisseur de gestes, nourri de suites de points SYNTHETIQUES, avec
 *        des instants choisis : aucun doigt, aucune horloge, aucune plateforme. Le
 *        meme banc tient donc partout ou NKEvent compile.
 * @details PRE-ENREGISTREMENT (ecrit avant le premier chiffre) :
 *          (g1)  tape : appui 100 ms sans bouger -> UNE tape, compte 1, un doigt, au
 *                point d'appui ; ni pan, ni balayage, ni appui long
 *          (g2)  double tape : la seconde commence 150 ms apres la premiere -> compte
 *                2 ; (g2n) 400 ms apres, ou a 100 px : compte 1
 *          (g3)  appui long : rien a 499 ms, UN appui long a 500 ms (duree 500), et
 *                pas de tape au relachement ; (g3n) un doigt qui glisse de 20 px a
 *                200 ms n'en donne pas
 *          (g4)  pan : rien sous la tolerance (5 px) ; au-dela, le premier pan porte
 *                tout le trajet (20 px) ; la somme des deltas = deplacement total ;
 *                lent : ni tape ni balayage au relachement
 *          (g5)  balayage : 150 px en 110 ms -> DROITE, vitesse ~1364 px/s ; vers le
 *                haut, y diminue -> HAUT ; (g5n) les memes 150 px en 600 ms : aucun
 *          (g6)  pincer : 100 -> 120 px d'ecart = echelle 1,2 au centre (160, 100),
 *                puis 150 px = 1,5 (delta 0,3) ; (g6n) 100 -> 102 px : aucun
 *          (g7)  rotation : la paire tourne de 10 deg (sens horaire a l'ecran) ->
 *                angle 10, sens horaire, et PAS de pincement (distance gardee)
 *          (g8)  annulation : un glisser annule ne donne ni balayage ni tape, et le
 *                reconnaisseur revient a zero contact
 *          (g9)  32 doigts poses et leves ensemble : une tape a 32 doigts ; un 33e
 *                doigt est ignore sans rien casser
 *          (g10) un doigt qui reste pose pendant qu'un second tape ne fait PAS de
 *                tape (la session dure tant qu'un doigt reste)
 *          (g11) ajoute apres coup, a la relecture : un destinataire qui pose un
 *                contact pendant la livraison d'une tape ne corrompt rien
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKEvent/NkGestureRecognizer.h"
#include "NKEvent/NkTouchEvent.h"

#include <cmath>

using namespace nkentseu;

namespace {

	/// Ce que le reconnaisseur a emis, en clair.
	struct NkGesture {
			NkEventType::Value type = NkEventType::NK_EventType_None;
			float x = 0.f;
			float y = 0.f;
			float value = 0.f; ///< echelle, angle, vitesse, duree selon le geste
			float delta = 0.f; ///< delta d'echelle / d'angle
			uint32 count = 0;  ///< tapCount
			uint32 fingers = 0;
			NkSwipeDirection dir = NkSwipeDirection::NK_SwipeDirection_None;
			bool clockwise = false;
	};

	struct NkBench {
			NkGestureRecognizer r;
			NkGesture g[256];
			uint32 n = 0;

			NkBench() {
				r.SetSink([this](NkEvent &e) {
					if (n >= 256) {
						return;
					}
					NkGesture &s = g[n++];
					s.type = e.GetType();
					if (auto *t = e.As<NkGestureTapEvent>()) {
						s.x = t->GetX();
						s.y = t->GetY();
						s.count = t->GetTapCount();
						s.fingers = t->GetNumFingers();
					} else if (auto *l = e.As<NkGestureLongPressEvent>()) {
						s.x = l->GetX();
						s.y = l->GetY();
						s.value = l->GetDurationMs();
						s.fingers = l->GetNumFingers();
					} else if (auto *p = e.As<NkGesturePanEvent>()) {
						s.x = p->GetDeltaX();
						s.y = p->GetDeltaY();
						s.fingers = p->GetNumFingers();
					} else if (auto *w = e.As<NkGestureSwipeEvent>()) {
						s.dir = w->GetDirection();
						s.value = w->GetSpeed();
						s.fingers = w->GetNumFingers();
					} else if (auto *z = e.As<NkGesturePinchEvent>()) {
						s.value = z->GetScale();
						s.delta = z->GetScaleDelta();
						s.x = z->GetCenterX();
						s.y = z->GetCenterY();
					} else if (auto *o = e.As<NkGestureRotateEvent>()) {
						s.value = o->GetAngle();
						s.delta = o->GetAngleDelta();
						s.clockwise = o->IsClockwise();
					}
				});
			}

			uint32 Count(NkEventType::Value t) const {
				uint32 c = 0;
				for (uint32 i = 0; i < n; ++i) {
					if (g[i].type == t) {
						++c;
					}
				}
				return c;
			}

			const NkGesture *Last(NkEventType::Value t) const {
				for (uint32 i = n; i > 0; --i) {
					if (g[i - 1].type == t) {
						return &g[i - 1];
					}
				}
				return nullptr;
			}

			static NkTouchPoint Pt(uint64 id, float x, float y) {
				NkTouchPoint p;
				p.id = id;
				p.clientX = x;
				p.clientY = y;
				return p;
			}

			void Place(uint64 id, float x, float y, double t) {
				const NkTouchPoint p = Pt(id, x, y);
				NkTouchBeginEvent e(&p, 1);
				r.OnTouchEvent(e, t);
			}

			void Move(uint64 id, float x, float y, double t) {
				const NkTouchPoint p = Pt(id, x, y);
				NkTouchMoveEvent e(&p, 1);
				r.OnTouchEvent(e, t);
			}

			void Move2(uint64 ia, float xa, float ya, uint64 ib, float xb, float yb, double t) {
				const NkTouchPoint p[2] = {Pt(ia, xa, ya), Pt(ib, xb, yb)};
				NkTouchMoveEvent e(p, 2);
				r.OnTouchEvent(e, t);
			}

			void Lift(uint64 id, float x, float y, double t) {
				const NkTouchPoint p = Pt(id, x, y);
				NkTouchEndEvent e(&p, 1);
				r.OnTouchEvent(e, t);
			}

			void Cancel(double t) {
				const NkTouchPoint p = Pt(1, 0.f, 0.f);
				NkTouchCancelEvent e(&p, 1);
				r.OnTouchEvent(e, t);
			}
	};

	constexpr NkEventType::Value TAP = NkEventType::NK_EventType_Gesture_Tap;
	constexpr NkEventType::Value LONG = NkEventType::NK_EventType_Gesture_Long_Press;
	constexpr NkEventType::Value PAN = NkEventType::NK_EventType_Gesture_Pan;
	constexpr NkEventType::Value SWIPE = NkEventType::NK_EventType_Gesture_Swipe;
	constexpr NkEventType::Value PINCH = NkEventType::NK_EventType_Gesture_Pinch;
	constexpr NkEventType::Value ROTATE = NkEventType::NK_EventType_Gesture_Rotate;

} // namespace

TEST_CASE(NKEventGestures, G1_SingleTap) {
	NkBench b;
	b.Place(1, 100.f, 100.f, 0.0);
	b.Lift(1, 100.f, 100.f, 100.0);
	ASSERT_EQUAL(1u, b.Count(TAP));
	const NkGesture *t = b.Last(TAP);
	ASSERT_NOT_NULL(t);
	ASSERT_EQUAL(1u, t->count);
	ASSERT_EQUAL(1u, t->fingers);
	ASSERT_NEAR(100.f, t->x, 1e-4f);
	ASSERT_NEAR(100.f, t->y, 1e-4f);
	ASSERT_EQUAL(0u, b.Count(PAN));
	ASSERT_EQUAL(0u, b.Count(SWIPE));
	ASSERT_EQUAL(0u, b.Count(LONG));
	ASSERT_EQUAL(0u, b.r.GetActiveContactCount());
}

TEST_CASE(NKEventGestures, G2_DoubleTap) {
	NkBench b;
	b.Place(1, 100.f, 100.f, 0.0);
	b.Lift(1, 100.f, 100.f, 100.0);
	b.Place(2, 104.f, 98.f, 250.0);
	b.Lift(2, 104.f, 98.f, 320.0);
	ASSERT_EQUAL(2u, b.Count(TAP));
	ASSERT_EQUAL(2u, b.Last(TAP)->count);

	// (g2n) trop tard
	NkBench c;
	c.Place(1, 100.f, 100.f, 0.0);
	c.Lift(1, 100.f, 100.f, 100.0);
	c.Place(2, 100.f, 100.f, 500.0);
	c.Lift(2, 100.f, 100.f, 560.0);
	ASSERT_EQUAL(1u, c.Last(TAP)->count);

	// (g2n) trop loin
	NkBench d;
	d.Place(1, 100.f, 100.f, 0.0);
	d.Lift(1, 100.f, 100.f, 100.0);
	d.Place(2, 200.f, 100.f, 200.0);
	d.Lift(2, 200.f, 100.f, 260.0);
	ASSERT_EQUAL(1u, d.Last(TAP)->count);
}

TEST_CASE(NKEventGestures, G3_LongPress) {
	NkBench b;
	b.Place(1, 50.f, 60.f, 0.0);
	ASSERT_EQUAL(0u, b.r.Update(499.0));
	ASSERT_EQUAL(1u, b.r.Update(500.0));
	ASSERT_EQUAL(0u, b.r.Update(900.0)); // une seule fois
	const NkGesture *l = b.Last(LONG);
	ASSERT_NOT_NULL(l);
	ASSERT_NEAR(500.f, l->value, 1e-3f);
	ASSERT_NEAR(50.f, l->x, 1e-4f);
	b.Lift(1, 50.f, 60.f, 1000.0);
	ASSERT_EQUAL(0u, b.Count(TAP));

	// (g3n) le doigt a glisse : ce n'est plus un appui long
	NkBench c;
	c.Place(1, 50.f, 60.f, 0.0);
	c.Move(1, 70.f, 60.f, 200.0);
	c.r.Update(600.0);
	ASSERT_EQUAL(0u, c.Count(LONG));
}

TEST_CASE(NKEventGestures, G4_Drag) {
	NkBench b;
	b.Place(1, 100.f, 100.f, 0.0);
	b.Move(1, 105.f, 100.f, 16.0);
	ASSERT_EQUAL(0u, b.Count(PAN));
	b.Move(1, 120.f, 100.f, 32.0);
	ASSERT_EQUAL(1u, b.Count(PAN));
	ASSERT_NEAR(20.f, b.Last(PAN)->x, 1e-4f);
	b.Move(1, 130.f, 110.f, 48.0);
	b.Move(1, 160.f, 140.f, 200.0);
	float sx = 0.f;
	float sy = 0.f;
	for (uint32 i = 0; i < b.n; ++i) {
		if (b.g[i].type == PAN) {
			sx += b.g[i].x;
			sy += b.g[i].y;
		}
	}
	ASSERT_NEAR(60.f, sx, 1e-3f);
	ASSERT_NEAR(40.f, sy, 1e-3f);
	b.Lift(1, 160.f, 140.f, 900.0);
	ASSERT_EQUAL(0u, b.Count(TAP));
	ASSERT_EQUAL(0u, b.Count(SWIPE));
}

TEST_CASE(NKEventGestures, G5_Swipe) {
	NkBench b;
	b.Place(1, 100.f, 100.f, 0.0);
	b.Move(1, 180.f, 102.f, 50.0);
	b.Move(1, 250.f, 105.f, 100.0);
	b.Lift(1, 250.f, 105.f, 110.0);
	ASSERT_EQUAL(1u, b.Count(SWIPE));
	const NkGesture *s = b.Last(SWIPE);
	ASSERT_TRUE(s->dir == NkSwipeDirection::NK_SwipeDirection_Right);
	const float expected = std::sqrt(150.f * 150.f + 5.f * 5.f) * 1000.f / 110.f;
	ASSERT_NEAR(expected, s->value, 1.f);
	ASSERT_EQUAL(0u, b.Count(TAP));

	// vers le haut : y diminue a l'ecran
	NkBench h;
	h.Place(1, 100.f, 300.f, 0.0);
	h.Move(1, 102.f, 150.f, 80.0);
	h.Lift(1, 102.f, 150.f, 90.0);
	ASSERT_TRUE(h.Last(SWIPE) != nullptr && h.Last(SWIPE)->dir == NkSwipeDirection::NK_SwipeDirection_Up);

	// (g5n) le meme trajet, lentement : un pan, pas un balayage
	NkBench c;
	c.Place(1, 100.f, 100.f, 0.0);
	c.Move(1, 180.f, 102.f, 300.0);
	c.Move(1, 250.f, 105.f, 590.0);
	c.Lift(1, 250.f, 105.f, 600.0);
	ASSERT_EQUAL(0u, c.Count(SWIPE));
	ASSERT_TRUE(c.Count(PAN) > 0u);
}

TEST_CASE(NKEventGestures, G6_Pinch) {
	NkBench b;
	b.Place(1, 100.f, 100.f, 0.0);
	b.Place(2, 200.f, 100.f, 5.0);
	b.Move2(1, 100.f, 100.f, 2, 220.f, 100.f, 20.0);
	ASSERT_EQUAL(1u, b.Count(PINCH));
	const NkGesture *z = b.Last(PINCH);
	ASSERT_NEAR(1.2f, z->value, 1e-4f);
	ASSERT_NEAR(160.f, z->x, 1e-4f);
	ASSERT_NEAR(100.f, z->y, 1e-4f);
	b.Move2(1, 100.f, 100.f, 2, 250.f, 100.f, 40.0);
	z = b.Last(PINCH);
	ASSERT_NEAR(1.5f, z->value, 1e-4f);
	ASSERT_NEAR(0.3f, z->delta, 1e-4f);
	ASSERT_EQUAL(0u, b.Count(ROTATE));
	ASSERT_TRUE(b.r.IsPinching());

	// (g6n) sous le seuil : rien
	NkBench c;
	c.Place(1, 100.f, 100.f, 0.0);
	c.Place(2, 200.f, 100.f, 5.0);
	c.Move2(1, 100.f, 100.f, 2, 202.f, 100.f, 20.0);
	ASSERT_EQUAL(0u, c.Count(PINCH));
}

TEST_CASE(NKEventGestures, G7_Rotation) {
	NkBench b;
	b.Place(1, 100.f, 100.f, 0.0);
	b.Place(2, 200.f, 100.f, 5.0);
	const float a = 10.f * 3.14159265f / 180.f;
	b.Move2(1, 100.f, 100.f, 2, 100.f + 100.f * std::cos(a), 100.f + 100.f * std::sin(a), 20.0);
	ASSERT_EQUAL(1u, b.Count(ROTATE));
	const NkGesture *o = b.Last(ROTATE);
	ASSERT_NEAR(10.f, o->value, 1e-2f);
	ASSERT_TRUE(o->clockwise);
	ASSERT_EQUAL(0u, b.Count(PINCH));
}

TEST_CASE(NKEventGestures, G8_Cancel) {
	NkBench b;
	b.Place(1, 100.f, 100.f, 0.0);
	b.Move(1, 250.f, 100.f, 50.0);
	b.Cancel(60.0);
	ASSERT_EQUAL(0u, b.Count(SWIPE));
	ASSERT_EQUAL(0u, b.Count(TAP));
	ASSERT_EQUAL(0u, b.r.GetActiveContactCount());
	// Apres l'annulation, une tape toute neuve compte 1.
	b.Place(3, 100.f, 100.f, 200.0);
	b.Lift(3, 100.f, 100.f, 260.0);
	ASSERT_EQUAL(1u, b.Count(TAP));
	ASSERT_EQUAL(1u, b.Last(TAP)->count);
}

TEST_CASE(NKEventGestures, G9_ThirtyTwoFingers) {
	NkBench b;
	NkTouchPoint p[33];
	for (uint32 i = 0; i < 33; ++i) {
		p[i] = NkBench::Pt(100 + i, 10.f * static_cast<float>(i), 50.f);
	}
	NkTouchBeginEvent placed(p, 33); // l'evenement lui-meme borne a 32
	b.r.OnTouchEvent(placed, 0.0);
	ASSERT_EQUAL(32u, b.r.GetActiveContactCount());
	// Un 33e doigt arrive seul : ignore, sans rien casser.
	NkTouchBeginEvent tooMany(&p[32], 1);
	b.r.OnTouchEvent(tooMany, 5.0);
	ASSERT_EQUAL(32u, b.r.GetActiveContactCount());
	NkTouchEndEvent raised(p, 32);
	b.r.OnTouchEvent(raised, 80.0);
	ASSERT_EQUAL(0u, b.r.GetActiveContactCount());
	ASSERT_EQUAL(1u, b.Count(TAP));
	ASSERT_EQUAL(32u, b.Last(TAP)->fingers);
}

TEST_CASE(NKEventGestures, G10_OneFingerRestingIsNotATap) {
	NkBench b;
	b.Place(1, 100.f, 100.f, 0.0);
	b.Place(2, 300.f, 100.f, 20.0);
	b.Lift(2, 300.f, 100.f, 80.0);
	ASSERT_EQUAL(0u, b.Count(TAP));
	ASSERT_EQUAL(1u, b.r.GetActiveContactCount());
}

// (g11) un destinataire qui POSE un contact pendant qu'on lui livre une tape :
// le contact reentrant n'est pas lu (pas de corruption), et le reconnaisseur
// reste coherent.
TEST_CASE(NKEventGestures, G11_NoReentry) {
	NkGestureRecognizer r;
	uint32 taps = 0;
	r.SetSink([&](NkEvent &e) {
		if (e.GetType() != NkEventType::NK_EventType_Gesture_Tap) {
			return;
		}
		++taps;
		NkTouchPoint p;
		p.id = 99;
		p.clientX = 10.f;
		p.clientY = 10.f;
		NkTouchBeginEvent reentrant(&p, 1);
		r.OnTouchEvent(reentrant, 150.0);
	});
	NkTouchPoint p;
	p.id = 1;
	p.clientX = 50.f;
	p.clientY = 50.f;
	NkTouchBeginEvent placed(&p, 1);
	NkTouchEndEvent raised(&p, 1);
	r.OnTouchEvent(placed, 0.0);
	r.OnTouchEvent(raised, 100.0);
	ASSERT_EQUAL(1u, taps);
	ASSERT_EQUAL(0u, r.GetActiveContactCount());
}
