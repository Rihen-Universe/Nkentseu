/**
 * @file atomiques_complet.cpp
 * @brief Exemple de la documentation (NKCore) : NkAtomic, d'après les sept fragments de NkAtomic.h (a_compiler/NkAtomic.md)
 *        rendus compilables : compteur, producteur et consommateur, comparer-et-échanger, verrou tournant, barrières,
 *        compteurs de statistiques, allocateur suivi. Complète atomiques.cpp (un seul fil, l'API).
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à atomiques_complet.attendu.
 *          Ici plusieurs fils tournent VRAIMENT, mais seuls des totaux (qui ne dépendent pas de l'ordre) sont affichés : la
 *          sortie est donc la même à chaque course. memcpy et NK_FOUNDATION_LOG_DEBUG des fragments sont remplacés (pas de
 *          <cstring>, journal instable).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCore/NkAtomic.h"
#include "NKCore/NkTypes.h"
#include "NKThreading/NkThread.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

// [extrait:compteur]
// Exemple 1 : un compteur partagé par plusieurs fils, sans verrou. Le fragment faisait aussi « g_frameCounter++ » et la
// lecture implicite par conversion ; les deux sont montrés.
static NkAtomicUInt32 g_compteurImages{0};
void FilDeRendu() {
	for (nk_int32 i = 0; i < 1000; ++i) {
		NkAtomicIncrement(g_compteurImages); // rend la valeur d'AVANT l'ajout
	}
	g_compteurImages++;
	const nk_uint32 lue = g_compteurImages.Load(NkMemoryOrder::NK_MemoryOrder_Relaxed);
	(void)lue; // lecture rapide, cohérence éventuellement retardée
}
// [/extrait]

// [extrait:producteur]
// Exemple 2 : publication Release / lecture Acquire. La donnée non atomique est vue correctement par le consommateur.
struct DonneesPartagees {
	NkAtomic<nk_bool> prete{false};
	nk_int32 charge = 0; // non atomique, protégée par la synchronisation
};
void Producteur(DonneesPartagees &donnees, nk_int32 valeur) {
	donnees.charge = valeur;
	donnees.prete.Store(true, NkMemoryOrder::NK_MemoryOrder_Release);
}
nk_int32 Consommateur(DonneesPartagees &donnees) {
	while (!donnees.prete.Load(NkMemoryOrder::NK_MemoryOrder_Acquire)) {
#if defined(NKENTSEU_COMPILER_MSVC)
		YieldProcessor();
#elif defined(__x86_64__) || defined(__i386__)
		__builtin_ia32_pause();
#endif
	}
	return donnees.charge;
}
// [/extrait]

// [extrait:cas]
// Exemple 3 : mise à jour conditionnelle par comparer-et-échanger.
void MettreAJourMaximum(NkAtomicInt32 &maximumCourant, nk_int32 nouvelle) {
	nk_int32 attendue = maximumCourant.Load();
	while (nouvelle > attendue) {
		if (maximumCourant.CompareExchangeWeak(attendue, nouvelle)) {
			break; // succès : maximum mis à jour
		}
		// échec : attendue contient maintenant la valeur courante, la boucle reprend
	}
}
bool EssayerDrapeau(NkAtomicBool &drapeau, bool attendu, bool voulu) {
	nk_bool a = attendu;
	return drapeau.CompareExchangeStrong(a, voulu);
}
// [/extrait]

// [extrait:verrou]
// Exemple 4 : un verrou tournant pour une section critique très courte. memcpy est remplacé par une boucle.
struct TamponPartage {
	NkSpinLock verrou;
	char donnees[256];
	nk_size taille = 0;
};
static void Copier(TamponPartage &tampon, const char *source, nk_size longueur) {
	if (longueur <= sizeof(tampon.donnees)) {
		for (nk_size i = 0; i < longueur; ++i) {
			tampon.donnees[i] = source[i];
		}
		tampon.taille = longueur;
	}
}
void EcrireManuel(TamponPartage &tampon, const char *source, nk_size longueur) {
	tampon.verrou.Lock();
	Copier(tampon, source, longueur);
	tampon.verrou.Unlock();
}
void EcrireSur(TamponPartage &tampon, const char *source, nk_size longueur) {
	NkScopedSpinLock garde(tampon.verrou); // libéré à la sortie, même par return
	Copier(tampon, source, longueur);
}
bool EssayerEcrire(TamponPartage &tampon, const char *source, nk_size longueur) {
	if (!tampon.verrou.TryLock()) {
		return false;
	}
	Copier(tampon, source, longueur);
	tampon.verrou.Unlock(); // à la main, avec TryLock
	return true;
}
// [/extrait]

// [extrait:barrieres]
// Exemple 5 : les barrières mémoire, avec une file circulaire. Ici un seul fil l'utilise à la suite : le but est de
// montrer l'écriture de la donnée, la barrière Release, puis la publication de l'index.
struct FileSansVerrou {
	NkAtomic<nk_size> indexEcriture{0};
	NkAtomic<nk_size> indexLecture{0};
	nk_int32 tampon[1024];
};
void Produire(FileSansVerrou &file, nk_int32 valeur) {
	const nk_size index = file.indexEcriture.Load();
	file.tampon[index % 1024] = valeur;
	NkAtomicReleaseFence();
	file.indexEcriture.Store(index + 1, NkMemoryOrder::NK_MemoryOrder_Release);
}
bool Consommer(FileSansVerrou &file, nk_int32 &sortie) {
	const nk_size lecture = file.indexLecture.Load();
	const nk_size ecriture = file.indexEcriture.Load(NkMemoryOrder::NK_MemoryOrder_Acquire);
	if (lecture >= ecriture) {
		return false; // file vide
	}
	NkAtomicAcquireFence();
	sortie = file.tampon[lecture % 1024];
	file.indexLecture.Store(lecture + 1, NkMemoryOrder::NK_MemoryOrder_Release);
	return true;
}
// [/extrait]

// [extrait:statistiques]
// Exemple 6 : les alias prédéfinis dans une classe de statistiques. Le fragment écrivait
// « NkAtomicUInt64::operator++(m_hitCount) », qui ne compile pas ; on écrit simplement m_succes++.
struct InstantaneStats {
	nk_uint64 succes;
	nk_uint64 echecs;
};
class StatsConcurrentes {
	public:
		StatsConcurrentes() : mSucces(0), mEchecs(0), mActif(true) {}
		void EnregistrerSucces() { mSucces++; }
		void EnregistrerEchec() { mEchecs++; }
		void SetActif(bool valeur) { mActif.Store(valeur, NkMemoryOrder::NK_MemoryOrder_Release); }
		bool EstActif() const { return mActif; } // conversion implicite : Load()
		InstantaneStats Instantane() const {
			return {mSucces.Load(NkMemoryOrder::NK_MemoryOrder_Acquire), mEchecs.Load(NkMemoryOrder::NK_MemoryOrder_Acquire)};
		}

	private:
		NkAtomicUInt64 mSucces;
		NkAtomicUInt64 mEchecs;
		NkAtomicBool mActif;
};
// [/extrait]

// [extrait:allocateur]
// Exemple 7 : un allocateur qui compte atomiquement. PlatformAllocate, GetAllocationSize et le journal du fragment
// n'existent pas : on suit seulement les tailles données.
struct StatsAllocation {
	nk_size totalAlloue;
	nk_uint32 nombreAllocations;
	nk_uint32 nombreLiberations;
	nk_uint32 actives;
};
class AllocateurSuivi {
	public:
		void Allouer(nk_size taille) {
			mTotalAlloue += taille;
			mAllocations++;
		}
		void Liberer(nk_size taille) {
			mTotalAlloue -= taille;
			mLiberations++;
		}
		StatsAllocation Stats() const {
			return {mTotalAlloue.Load(), mAllocations.Load(), mLiberations.Load(), mAllocations.Load() - mLiberations.Load()};
		}

	private:
		NkAtomicSize mTotalAlloue{0};
		NkAtomicUInt32 mAllocations{0};
		NkAtomicUInt32 mLiberations{0};
};
// [/extrait]

int main() {
	// [extrait:compteur_usage]
	{
		threading::NkThread fils[4];
		for (auto &fil : fils) {
			fil = threading::NkThread([](void *) { FilDeRendu(); });
		}
		for (auto &fil : fils) {
			fil.Join();
		}
		const nk_uint32 valeur = g_compteurImages; // lecture implicite
		NkPrintln("compteur après 4 fils x (1000 + 1) : {}", valeur);
	}
	// [/extrait]

	// [extrait:producteur_usage]
	{
		DonneesPartagees donnees;
		nk_int32 lue = 0;
		threading::NkThread consommateur([&](void *) { lue = Consommateur(donnees); });
		Producteur(donnees, 123);
		consommateur.Join();
		NkPrintln("le consommateur a lu : {}", lue);
	}
	// [/extrait]

	// [extrait:cas_usage]
	{
		NkAtomicInt32 maximum(0);
		threading::NkThread fils[4];
		for (nk_int32 i = 0; i < 4; ++i) {
			fils[i] = threading::NkThread([&maximum, i](void *) {
				for (nk_int32 k = 0; k < 500; ++k) {
					MettreAJourMaximum(maximum, i * 1000 + k);
				}
			});
		}
		for (auto &fil : fils) {
			fil.Join();
		}
		NkPrintln("maximum trouvé : {}", maximum.Load());
		NkAtomicBool drapeau(false);
		NkPrintln("drapeau faux -> vrai : {}, encore : {}", EssayerDrapeau(drapeau, false, true) ? "oui" : "non", EssayerDrapeau(drapeau, false, true) ? "oui" : "non");
	}
	// [/extrait]

	// [extrait:verrou_usage]
	{
		TamponPartage tampon;
		EcrireManuel(tampon, "abc", 3);
		NkPrintln("EcrireManuel : taille {}", static_cast<nk_uint64>(tampon.taille));
		EcrireSur(tampon, "abcdef", 6);
		NkPrintln("EcrireSur : taille {}", static_cast<nk_uint64>(tampon.taille));
		NkPrintln("EssayerEcrire libre : {}", EssayerEcrire(tampon, "xy", 2) ? "oui" : "non");
		tampon.verrou.Lock();
		NkPrintln("EssayerEcrire verrou pris : {}", EssayerEcrire(tampon, "z", 1) ? "oui" : "non");
		tampon.verrou.Unlock();
		// Contre-épreuve : un compteur protégé par le verrou ne perd aucune mise à jour entre quatre fils.
		NkSpinLock verrou;
		nk_int32 protege = 0;
		threading::NkThread fils[4];
		for (auto &fil : fils) {
			fil = threading::NkThread([&](void *) {
				for (nk_int32 i = 0; i < 2000; ++i) {
					NkScopedSpinLock garde(verrou);
					++protege;
				}
			});
		}
		for (auto &fil : fils) {
			fil.Join();
		}
		NkPrintln("compteur protégé par le verrou tournant : {}", protege);
	}
	// [/extrait]

	// [extrait:barrieres_usage]
	{
		static FileSansVerrou file;
		for (nk_int32 i = 1; i <= 3; ++i) {
			Produire(file, i * 10);
		}
		nk_int32 sortie = 0;
		while (Consommer(file, sortie)) {
			NkPrintln("sorti : {}", sortie);
		}
		NkPrintln("file vide ensuite : {}", Consommer(file, sortie) ? "non" : "oui");
	}
	// [/extrait]

	// [extrait:statistiques_usage]
	{
		StatsConcurrentes stats;
		threading::NkThread fils[2];
		for (auto &fil : fils) {
			fil = threading::NkThread([&](void *) {
				for (nk_int32 i = 0; i < 500; ++i) {
					stats.EnregistrerSucces();
					if (i % 5 == 0) {
						stats.EnregistrerEchec();
					}
				}
			});
		}
		for (auto &fil : fils) {
			fil.Join();
		}
		const InstantaneStats photo = stats.Instantane();
		stats.SetActif(false);
		NkPrintln("succès {}, échecs {}, actif {}", photo.succes, photo.echecs, stats.EstActif() ? "oui" : "non");
	}
	// [/extrait]

	// [extrait:allocateur_usage]
	{
		AllocateurSuivi allocateur;
		allocateur.Allouer(100);
		allocateur.Allouer(50);
		allocateur.Liberer(100);
		const StatsAllocation s = allocateur.Stats();
		NkPrintln("alloué {}, allocations {}, libérations {}, actives {}", static_cast<nk_uint64>(s.totalAlloue), s.nombreAllocations, s.nombreLiberations, s.actives);
	}
	// [/extrait]
	return 0;
}
