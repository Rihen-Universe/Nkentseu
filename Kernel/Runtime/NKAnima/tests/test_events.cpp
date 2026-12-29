// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NKAnima/tests/test_events.cpp : LE BANC DES EVENEMENTS D'UN CLIP
// (Clip/NkClipEvents.h, 14/10/2026).
//
// Une marche d'une seconde, en boucle : « pied_gauche » a 0, « pied_droit » a 0,5
// (pile sur une image a 60 Hz), « souffle » a 0,8. Chaque critere est MESURE (la
// valeur est imprimee) ; sa mutation, dans le MEME binaire par NK_RT_MUTATION, doit
// le faire rougir :
//
//   un evenement pose sur une image tire une fois       clip_events_closed  (EV1)
//   le passage de la boucle ne perd rien                clip_events_no_loop (EV1, EV2)
//
//   NK_RT_MUTATION=clip_events_closed ./Build/Tests/Debug-Windows/NKAnima_Tests.exe
// =============================================================================
#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKAnima/NKAnima.h"
#include "NKAnima/Clip/NkClipEvents.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

using namespace nkentseu;
using namespace nkentseu::anim;

namespace {

	struct Mutations {
			Mutations() {
				const char *e = std::getenv("NK_RT_MUTATION");
				uint32 bits = 0u;
				if (e != nullptr) {
					bits |= std::strstr(e, "clip_events_closed") ? (uint32)NK_ClipEventMutation_Closed : 0u;
					bits |= std::strstr(e, "clip_events_no_loop") ? (uint32)NK_ClipEventMutation_No_Loop : 0u;
				}
				NkClipEventSetMutations(bits);
			}

			~Mutations() {
				NkClipEventSetMutations(0u);
			}
	};

	void Stair(NkClipEventTrack &p) {
		p.Add(0.8f, NkString("souffle"));
		p.Add(0.f, NkString("pied_gauche"));
		p.Add(0.5f, NkString("pied_droit"));
	}

} // namespace

// -----------------------------------------------------------------------------
// EV1 : CHAQUE EVENEMENT, UNE FOIS PAR CYCLE. Trois secondes jouees image par image
// a 60 Hz (la premiere image avec `includeStart`) : chaque evenement tire 3 fois
// (pied_gauche 4 : a 0, 1, 2 et 3 s), dans l'ordre du temps. Pour memoire, le lecteur
// NkAnimationPlayer sur la meme marche : son marker « pied_droit » est compte et
// imprime (constat : il ne tire qu'au premier cycle).
//                                  [mutations : clip_events_closed ; clip_events_no_loop]
// -----------------------------------------------------------------------------
TEST_CASE(NKAnima, EV1_Each_event_once_per_cycle) {
	Mutations _m;
	NkClipEventTrack p;
	Stair(p);
	ASSERT_TRUE(p.events[0].name == NkString("pied_gauche") && p.events[2].name == NkString("souffle"));
	uint32 count[3] = {0, 0, 0};
	NkVector<uint32> all, out;
	for (int32 i = 0; i < 180; ++i) {
		const float32 e0 = (float32)i / 60.f, e1 = (float32)(i + 1) / 60.f;
		out.Clear();
		p.Collect(1.f, true, e0, e1, out, i == 0);
		for (usize k = 0; k < out.Size(); ++k) {
			++count[out[k]];
			all.PushBack(out[k]);
		}
	}
	// L'ordre du temps : gauche (0), droit (0,5), souffle (0,8), gauche (1), ...
	bool order = all.Size() == 10u;
	for (usize k = 0; order && k < all.Size(); ++k) {
		order = all[k] == (uint32)(k % 3u);
	}
	// Le lecteur existant, pour memoire.
	NkAnimationClip clip;
	clip.duration = 1.f;
	clip.loop = true;
	clip.position.AddKey(0.f, NkVec3f{0.f, 0.f, 0.f});
	clip.position.AddKey(1.f, NkVec3f{0.f, 0.f, 1.f});
	NkAnimationPlayer reader;
	reader.SetClip(&clip);
	uint32 readerStep = 0;
	reader.AddMarker(0.5f, NkString("pied_droit"));
	reader.SetMarkerCallback([&readerStep](const NkString &) {
		// Compte les marqueurs reçus.
		++readerStep;
	});
	reader.Play(NkPlayMode::NK_PlayMode_Loop, 1.f);
	for (int32 i = 0; i < 180; ++i) {
		reader.Update(1.f / 60.f);
	}
	std::printf("  [EV1] 3 s a 60 Hz : pied_gauche %u (4 : a 0, 1, 2, 3 s), pied_droit %u (3), souffle %u (3), ordre "
				"du temps = %d ; "
				"pour memoire, le marker du lecteur NkAnimationPlayer a tire %u fois\n",
				count[0], count[1], count[2], order ? 1 : 0, readerStep);
	ASSERT_TRUE_MSG(count[0] == 4u && count[1] == 3u && count[2] == 3u,
					"chaque evenement tire une fois par cycle, meme pose sur une image");
	ASSERT_TRUE_MSG(order, "dans l'ordre du temps");
}

// -----------------------------------------------------------------------------
// EV2 : LES SAUTS DE TEMPS ET LE REBOURS. De 0,7 a 3,2 s d'un coup : souffle, puis
// les deux pieds deux fois, souffle, ..., dans l'ordre (8 evenements). A rebours de
// 1,6 a 0,4 s : pied_droit (1,5), pied_gauche (1,0), souffle (0,8), pied_droit (0,5),
// du plus tard au plus tot. Un clip qui ne boucle pas : de 0,3 a 5 s, pied_droit
// et souffle, une fois.                                  [mutation : clip_events_no_loop]
// -----------------------------------------------------------------------------
TEST_CASE(NKAnima, EV2_Time_jumps_and_reverse_play) {
	Mutations _m;
	NkClipEventTrack p;
	Stair(p);
	NkVector<uint32> jump, backward, one;
	p.Collect(1.f, true, 0.7f, 3.2f, jump);
	p.Collect(1.f, true, 1.6f, 0.4f, backward);
	p.Collect(1.f, false, 0.3f, 5.f, one);
	// Attendus : 0,8 1,0 1,5 1,8 2,0 2,5 2,8 3,0 -> souffle, gauche, droit, souffle, gauche, droit, souffle, gauche.
	const uint32 expectedJump[8] = {2, 0, 1, 2, 0, 1, 2, 0};
	bool correctJump = jump.Size() == 8u;
	for (usize k = 0; correctJump && k < 8u; ++k) {
		correctJump = jump[k] == expectedJump[k];
	}
	const bool backwardCorrect =
		backward.Size() == 4u && backward[0] == 1u && backward[1] == 0u && backward[2] == 2u && backward[3] == 1u;
	const bool oneCorrect = one.Size() == 2u && one[0] == 1u && one[1] == 2u;
	std::printf("  [EV2] 0,7 -> 3,2 s : %u evenements (8), dans l'ordre = %d ; 1,6 -> 0,4 s a rebours : %u (4), ordre "
				"= %d ; sans boucle 0,3 -> 5 s : "
				"%u (2) = %d\n",
				(uint32)jump.Size(), correctJump ? 1 : 0, (uint32)backward.Size(), backwardCorrect ? 1 : 0,
				(uint32)one.Size(), oneCorrect ? 1 : 0);
	ASSERT_TRUE_MSG(correctJump, "un saut de temps traverse tous les cycles, dans l'ordre");
	ASSERT_TRUE_MSG(backwardCorrect, "a rebours : du plus tard au plus tot");
	ASSERT_TRUE_MSG(oneCorrect, "un clip qui ne boucle pas : ses evenements une fois");

	// Un evenement pose a la FIN du clip (t = D) : c'est le debut du cycle suivant. De
	// 0,6 a 2,6 s : milieu (0,7), fin (1,0), milieu (1,7), fin (2,0) ; 2,7 est hors.
	NkClipEventTrack q;
	q.Add(1.f, NkString("fin"));
	q.Add(0.7f, NkString("milieu")); // indice 0 (range avant « fin », indice 1)
	NkVector<uint32> f;
	q.Collect(1.f, true, 0.6f, 2.6f, f);
	const bool correctEnd = f.Size() == 4u && f[0] == 0u && f[1] == 1u && f[2] == 0u && f[3] == 1u;
	std::printf("  [EV2] evenement pose a t = D : %u rencontres (4), ordre milieu / fin / milieu / fin = %d\n",
				(uint32)f.Size(), correctEnd ? 1 : 0);
	ASSERT_TRUE_MSG(correctEnd, "un evenement pose a la fin du clip tire au debut de chaque cycle, a son rang");
}
