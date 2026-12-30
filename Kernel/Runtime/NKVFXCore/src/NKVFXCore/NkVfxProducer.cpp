// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// NkVfxProducer.cpp : le producteur sans hôte, qui fait naître, bouger et mourir les particules par pas fixe
// (voir NkVfxProducer.h).
// =============================================================================
// Un pas, dans cet ordre (l'ordre fait partie du résultat) :
//   1. chaque particule vieillit ; celle dont l'âge atteint la vie MEURT à sa dernière position (son sous-émetteur
//      de mort est annoncé) ; les autres bougent (gravité, frein exact exp(-drag·h), courbe de vitesse) et prennent
//      leur allure à leur âge (taille, couleur, angle, image). La mémoire est compactée SANS changer l'ordre ;
//   2. chaque émetteur, dans l'ordre, lâche sa rafale (au premier pas) puis son débit (tant qu'il boucle ou que son
//      âge est sous sa durée) ; chaque naissance annonce son sous-émetteur de naissance ;
//   3. la file des sous-naissances se vide dans l'ordre d'arrivée (un enfant qui annonce à son tour s'y ajoute).
//
// Deux contre-épreuves du CODE (NK_WS_MUTATION) :
//   - `vfx-sous-muet` : la mort n'annonce plus son sous-émetteur : P2 doit rougir ;
//   - `vfx-producteur-indice-decale` : une naissance refusée ne consomme pas son indice (les suivantes héritent de ses
//     tirages, le plafond DÉCALE les particules) : P4 doit rougir.
// =============================================================================

#include "NKVFXCore/NkVfxProducer.h"

#include "NKMath/NKMath.h"
#include "NKPlatform/NkEnv.h"
#include "NKVFXCore/NkVfxCurve.h"
#include "NKVFXCore/NkVfxFlipbook.h"

namespace nkentseu {
	namespace vfx {

		namespace {

			/// Vrai si la contre-épreuve `name` est demandée par NK_WS_MUTATION (comparaison exacte du texte).
			bool MutationRequested(const char *name) noexcept {
				const char *m = env::GetEnvVar("NK_WS_MUTATION");
				if (m == nullptr || name == nullptr) {
					return false;
				}
				while (*m != '\0' && *m == *name) {
					++m;
					++name;
				}
				return *m == '\0' && *name == '\0';
			}

			/// Le mélange de bits d'un tirage (le même que NkVfxPreview.cpp).
			uint32 MixBits(uint32 x) noexcept {
				x ^= x >> 16;
				x *= 0x7FEB352Du;
				x ^= x >> 15;
				x *= 0x846CA68Bu;
				x ^= x >> 16;
				return x;
			}

			/// Le tirage n° `channel` de la particule d'indice `index` sous la clé `key`.
			uint32 DrawHash(uint32 key, uint32 index, uint32 channel) noexcept {
				return MixBits(MixBits(key ^ (index * 0x85EBCA6Bu + 0x27D4EB2Fu)) + channel * 0x9E3779B9u);
			}

			/// Dans [0, 1) : les 24 bits hauts.
			float32 UnitFloat(uint32 h) noexcept {
				return static_cast<float32>(h >> 8) * (1.f / 16777216.f);
			}

			/// Le point à la fraction `t` du chemin de `a` à `b`.
			float32 Lerp(float32 a, float32 b, float32 t) noexcept {
				return a + (b - a) * t;
			}

			/// Deux couleurs RGBA mélangées canal par canal, arrondies et bornées à [0, 255].
			uint32 LerpColor(uint32 a, uint32 b, float32 t) noexcept {
				uint32 r = 0u;
				for (uint32 k = 0u; k < 4u; ++k) {
					const uint32 offset = 24u - 8u * k;
					const float32 ca = static_cast<float32>((a >> offset) & 0xFFu);
					const float32 cb = static_cast<float32>((b >> offset) & 0xFFu);
					float32 c = Lerp(ca, cb, t) + 0.5f;
					c = c < 0.f ? 0.f : (c > 255.f ? 255.f : c);
					r |= (static_cast<uint32>(c) & 0xFFu) << offset;
				}
				return r;
			}

			/// Vrai si deux noms d'émetteur sont égaux (au plus NK_VFX_NAME_MAX octets comparés).
			bool SameName(const char *a, const char *b) noexcept {
				for (uint32 i = 0u; i < NK_VFX_NAME_MAX; ++i) {
					if (a[i] != b[i]) {
						return false;
					}
					if (a[i] == '\0') {
						return true;
					}
				}
				return true;
			}

			/// L'indice de l'émetteur nommé `name` dans `s`, ou -1.
			int32 EmitterIndex(const NkVfxSystem &s, const char *name) noexcept {
				if (name[0] == '\0') {
					return -1;
				}
				const uint32 n = s.emitterCount < NK_VFX_EMITTERS_MAX ? s.emitterCount : NK_VFX_EMITTERS_MAX;
				for (uint32 e = 0u; e < n; ++e) {
					if (SameName(s.emitters[e].name, name)) {
						return static_cast<int32>(e);
					}
				}
				return -1;
			}

			/// Les contre-épreuves de ce fichier.
			struct NkVfxMutations {
					bool silentSub;
					bool shiftedIndex;
			};

			/// Les contre-épreuves, lues au premier appel puis gardées (un pas les consulte pour chaque particule).
			const NkVfxMutations &ReadMutations() noexcept {
				static const NkVfxMutations m = {MutationRequested("vfx-sous-muet"),
												 MutationRequested("vfx-producteur-indice-decale")};
				return m;
			}

		} // namespace

		// Repartir de zéro : aucune particule, bilan vide, et pour chaque émetteur sa clé de tirage et ses cibles.
		void NkVfxProducer::Start(const NkVfxSystem &s, NkVfxParticle *pool, uint32 capacity) noexcept {
			mSystem = &s;
			mPool = pool;
			mCapacity = pool != nullptr ? capacity : 0u;
			mCap = s.cap < mCapacity ? s.cap : mCapacity;
			mCount = 0u;
			mRemainder = 0.0;
			mEventCount = 0u;
			mStats = NkVfxProducerStats();
			const uint32 n = s.emitterCount < NK_VFX_EMITTERS_MAX ? s.emitterCount : NK_VFX_EMITTERS_MAX;
			for (uint32 e = 0u; e < NK_VFX_EMITTERS_MAX; ++e) {
				mStates[e] = EmitterState();
				mBirthTarget[e] = -1;
				mDeathTarget[e] = -1;
				if (e >= n) {
					continue;
				}
				const NkVfxEmitter &em = s.emitters[e];
				mStates[e].key = MixBits(s.seed * 0x9E3779B9u ^ MixBits(em.seed + 0x632BE5ABu * (e + 1u)));
				// Une cible absente, ou soi-même : aucun sous-émetteur (le format le refuse déjà ; on ne boucle
				// jamais).
				if (em.subOnBirth.present) {
					const int32 c = EmitterIndex(s, em.subOnBirth.target);
					mBirthTarget[e] = c != static_cast<int32>(e) ? c : -1;
				}
				if (em.subOnDeath.present) {
					const int32 c = EmitterIndex(s, em.subOnDeath.target);
					mDeathTarget[e] = c != static_cast<int32>(e) ? c : -1;
				}
			}
		}

		// L'allure d'une particule à son âge relatif : taille, couleur, angle et image de la planche.
		void NkVfxProducer::UpdateAppearance(NkVfxParticle &p) const noexcept {
			const NkVfxEmitter &em = mSystem->emitters[p.emitter];
			float32 u = p.life > 0.f ? p.age / p.life : 1.f;
			u = u < 0.f ? 0.f : (u > 1.f ? 1.f : u);
			float32 size = Lerp(em.startSize, em.endSize, u);
			if (em.sizeCurve.present) {
				size *= NkVfxEvaluate(em.sizeCurve, u);
			}
			p.size = size;
			p.color = em.gradient.present ? NkVfxEvaluate(em.gradient, u)
					  : u < 0.5f		  ? LerpColor(em.startColor, em.midColor, u * 2.f)
										  : LerpColor(em.midColor, em.endColor, u * 2.f - 1.f);
			p.angle = em.rotationCurve.present ? NkVfxEvaluate(em.rotationCurve, u) : 0.f;
			p.frame = em.flipbook.present ? NkVfxFrameAtTime(em.flipbook, p.age, p.life, p.draw) : 0u;
		}

		// Annonce une sous-naissance : si l'émetteur a une cible et que la chance le veut, l'événement entre dans la
		// file.
		void NkVfxProducer::QueueEvent(uint32 e, const NkVfxParticle &p, bool onDeath) noexcept {
			const int32 target = onDeath ? mDeathTarget[e] : mBirthTarget[e];
			if (target < 0) {
				return;
			}
			const NkVfxModuleSubEmitter &sub =
				onDeath ? mSystem->emitters[e].subOnDeath : mSystem->emitters[e].subOnBirth;
			// La clé de l'événement : le parent (son émetteur, sa clé de naissance) et le genre de l'événement.
			const uint32 key = MixBits(mStates[e].key ^ MixBits(0xA511E9B3u * (static_cast<uint32>(p.generation) + 1u) +
																(onDeath ? 0x5BD1E995u : 0x1B873593u)));
			if (!(UnitFloat(DrawHash(key, p.index, 7u)) < sub.chance)) {
				return; // la chance a dit non
			}

			// La file pleine perd l'événement, et le compte ; sinon il garde la position et la vitesse héritée.
			if (mEventCount >= NK_VFX_EVENTS_MAX) {
				++mStats.lostEvents;
				return;
			}
			Event &ev = mEvents[mEventCount++];
			ev.x = p.x;
			ev.y = p.y;
			ev.vx = p.vx * sub.inheritVelocity;
			ev.vy = p.vy * sub.inheritVelocity;
			ev.key = key;
			ev.index = p.index;
			ev.target = static_cast<uint8>(target);
			ev.generation = static_cast<uint8>(p.generation < 255u ? p.generation + 1u : 255u);
			ev.onDeath = onDeath;
			ev.parent = static_cast<uint8>(e);
		}

		// Une naissance : refusée et comptée si un plafond mord, sinon tirée de (clé, indice) et rangée dans la
		// mémoire.
		bool NkVfxProducer::Spawn(uint32 e, uint32 key, uint32 index, float32 x0, float32 y0, float32 hvx, float32 hvy,
								  uint8 generation) noexcept {
			const NkVfxEmitter &em = mSystem->emitters[e];

			// Les deux plafonds : celui de l'émetteur, puis celui du système.
			if (mStates[e].alive >= em.maxParticles) {
				++mStats.rejectedByEmitter;
				return false;
			}
			if (mCount >= mCap) {
				++mStats.rejectedByCap;
				return false;
			}

			// La vie, puis la position dans la zone (chaque tirage a son canal).
			NkVfxParticle p;
			p.emitter = static_cast<uint8>(e);
			p.generation = generation;
			p.index = index;
			p.life = Lerp(em.minLife, em.maxLife, UnitFloat(DrawHash(key, index, 0u)));
			const float32 u1 = UnitFloat(DrawHash(key, index, 1u));
			const float32 u2 = UnitFloat(DrawHash(key, index, 2u));
			float32 dx = 0.f, dy = 0.f;
			switch (em.zone) {
				case NkVfxZone::NK_VfxZone_Disc: {
					const float32 r = em.zoneRadius * math::NkSqrt(u1);
					const float32 a = 6.2831853f * u2;
					dx = r * math::NkCos(a);
					dy = r * math::NkSin(a);
					break;
				}
				case NkVfxZone::NK_VfxZone_Line:
					dx = (u1 - 0.5f) * em.zoneWidth;
					break;
				case NkVfxZone::NK_VfxZone_Box:
					dx = (u1 - 0.5f) * em.zoneWidth;
					dy = (u2 * 2.f - 1.f) * em.zoneRadius;
					break;
				default:
					break;
			}

			// La vitesse tirée autour de la direction, plus celle héritée du parent.
			const float32 angle = em.direction + (UnitFloat(DrawHash(key, index, 3u)) * 2.f - 1.f) * em.spread;
			const float32 speed = Lerp(em.minSpeed, em.maxSpeed, UnitFloat(DrawHash(key, index, 4u)));
			p.x = x0 + dx;
			p.y = y0 + dy;
			p.vx = speed * math::NkCos(angle) + hvx;
			p.vy = speed * math::NkSin(angle) + hvy;
			p.draw = DrawHash(key, index, 5u);
			UpdateAppearance(p);

			// La particule entre dans la mémoire, comptée, et annonce son sous-émetteur de naissance.
			mPool[mCount++] = p;
			++mStates[e].alive;
			++mStats.births;
			if (generation > 0u) {
				++mStats.subBirths;
			}
			QueueEvent(e, p, false);
			return true;
		}

		// Un pas fixe, dans l'ordre décrit en tête du fichier.
		void NkVfxProducer::Step() noexcept {
			if (mSystem == nullptr || mPool == nullptr) {
				return;
			}
			const NkVfxSystem &s = *mSystem;
			const float32 h = NK_VFX_STEP;
			++mStats.steps;
			mEventCount = 0u;

			// 1. vieillir, mourir, bouger.
			uint32 w = 0u;
			for (uint32 i = 0u; i < mCount; ++i) {
				NkVfxParticle p = mPool[i];
				const NkVfxEmitter &em = s.emitters[p.emitter];
				p.age += h;
				if (p.age >= p.life) {
					++mStats.deaths;
					if (mStates[p.emitter].alive > 0u) {
						--mStates[p.emitter].alive;
					}
					if (!ReadMutations().silentSub) {
						QueueEvent(p.emitter, p, true);
					}
					continue;
				}

				// Une vivante : la gravité, le frein exact, puis le déplacement multiplié par la courbe de vitesse.
				p.vy -= em.gravity * h;
				p.vx += em.gravityX * h; // (point 4 du lot 2) la composante horizontale, > 0 vers +x
				if (em.drag > 0.f) {
					const float32 k = math::NkExp(-em.drag * h);
					p.vx *= k;
					p.vy *= k;
				}
				const float32 mult = em.speedCurve.present ? NkVfxEvaluate(em.speedCurve, p.age / p.life) : 1.f;
				p.x += p.vx * mult * h;
				p.y += p.vy * mult * h;
				UpdateAppearance(p);
				mPool[w++] = p;
			}
			mCount = w;

			// 2. émettre.
			const uint32 n = s.emitterCount < NK_VFX_EMITTERS_MAX ? s.emitterCount : NK_VFX_EMITTERS_MAX;
			for (uint32 e = 0u; e < n; ++e) {
				const NkVfxEmitter &em = s.emitters[e];
				EmitterState &state = mStates[e];
				uint32 births = 0u;
				if (!state.burstDone) {
					state.burstDone = true;
					births = em.burst;
				}
				if ((em.loop || state.age < em.duration) && em.spawnRate > 0.f) {
					state.accumulator += em.spawnRate * h;
					const uint32 k = static_cast<uint32>(state.accumulator);
					state.accumulator -= static_cast<float32>(k);
					births += k;
				}
				for (uint32 k = 0u; k < births; ++k) {
					const bool born = Spawn(e, state.key, state.births, em.offsetX, em.offsetY, 0.f, 0.f, 0u);
					if (born || !ReadMutations().shiftedIndex) {
						++state.births; // refusée ou non, l'indice est consommé
					}
				}
				state.age += h;
			}

			// 3. les sous-naissances, dans l'ordre d'arrivée.
			for (uint32 q = 0u; q < mEventCount; ++q) {
				const Event ev = mEvents[q];
				const NkVfxModuleSubEmitter &sub =
					ev.onDeath ? s.emitters[ev.parent].subOnDeath : s.emitters[ev.parent].subOnBirth;
				const uint32 count = sub.count < NK_VFX_SUB_COUNT_MAX ? sub.count : NK_VFX_SUB_COUNT_MAX;
				for (uint32 k = 0u; k < count; ++k) {
					Spawn(ev.target, ev.key, ev.index * NK_VFX_SUB_COUNT_MAX + k, ev.x, ev.y, ev.vx, ev.vy,
						  ev.generation);
				}
			}
		}

		// Avancer de `dt` : des pas entiers, au plus NK_VFX_STEPS_PER_CALL_MAX ; le reste attend, le retard est jeté.
		uint32 NkVfxProducer::Advance(float32 dt) noexcept {
			if (!(dt > 0.f)) {
				return 0u;
			}
			mRemainder += static_cast<float64>(dt);
			const float64 step = static_cast<float64>(NK_VFX_STEP);
			uint32 done = 0u;
			// Une tolérance d'un millionième de pas : trois tranches de 1/60 font trois pas, pas deux.
			while (mRemainder >= step * (1.0 - 1e-6)) {
				if (done >= NK_VFX_STEPS_PER_CALL_MAX) {
					mStats.droppedSteps += static_cast<uint32>(mRemainder / step + 1e-6);
					mRemainder = 0.0;
					break;
				}
				mRemainder -= step;
				Step();
				++done;
			}
			if (mRemainder < 0.0) {
				mRemainder = 0.0;
			}
			return done;
		}

	} // namespace vfx
} // namespace nkentseu
