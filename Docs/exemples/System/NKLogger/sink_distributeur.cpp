/**
 * @file sink_distributeur.cpp
 * @brief Exemple de la documentation (NKLogger) : NkDistributingSink, d'après les fragments de Sinks/NkDistributingSink.h
 *        (a_compiler/NkDistributingSink.md) rendus compilables : diffusion vers plusieurs sinks, ajout et retrait à chaud,
 *        motif global et motifs locaux, inspection, test de distribution, création selon des réglages.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à sink_distributeur.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKLogger/NkLogger.h"
#include "NKLogger/Sinks/NkDistributingSink.h"
#include "NKLogger/Sinks/NkConsoleSink.h"
#include "NKLogger/Sinks/NkFileSink.h"
#include "NKLogger/Sinks/NkNullSink.h"
#include "NKFileSystem/NkFile.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkScopedLock.h"
#include "NKCore/NkTypes.h"
#include "NKCore/NkTraits.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

// Sink de comptage du fragment 5 (la page l'écrivait avec gtest, qui n'existe pas ici). Il garde aussi le dernier texte
// formaté, pour montrer quel motif le distributeur a propagé.
class SinkCompteur : public NkISink {
	public:
		void Log(const NkLogMessage &message) override {
			if (!IsEnabled() || !ShouldLog(message.level)) {
				return;
			}
			++mNombre;
			NkString texte = mFormatter ? mFormatter->Format(message) : NkString(message.message);
			mDernier = texte;
		}
		void Flush() override {}
		void SetFormatter(memory::NkUniquePtr<NkLoggerFormatter> formatter) override { mFormatter = traits::NkMove(formatter); }
		void SetPattern(const NkString &pattern) override { mFormatter = memory::NkMakeUnique<NkLoggerFormatter>(pattern); }
		NkLoggerFormatter *GetFormatter() const override { return mFormatter.Get(); }
		NkString GetPattern() const override { return mFormatter ? mFormatter->GetPattern() : NkString(); }
		usize Nombre() const { return mNombre; }
		const NkString &Dernier() const { return mDernier; }

	private:
		usize mNombre = 0;
		NkString mDernier;
		memory::NkUniquePtr<NkLoggerFormatter> mFormatter;
};

static const char *Niveau(NkLogLevel niveau) {
	switch (niveau) {
		case NkLogLevel::NK_LogLevel_Trace: return "Trace";
		case NkLogLevel::NK_LogLevel_Debug: return "Debug";
		case NkLogLevel::NK_LogLevel_Info: return "Info";
		case NkLogLevel::NK_LogLevel_Warn: return "Warn";
		default: return "autre";
	}
}

// [extrait:classique]
// Exemple 1 : console, fichier et second fichier derrière un seul distributeur. Le distributeur filtre d'abord avec son
// propre niveau, puis chaque sous-sink filtre avec le sien. La console est sans couleur pour une sortie stable.
memory::NkSharedPtr<NkDistributingSink> ConfigurerProduction(const NkString &fichier, const NkString &archive) {
	auto distributeur = memory::NkMakeShared<NkDistributingSink>();

	auto console = memory::NkMakeShared<NkConsoleSink>();
	console->SetLevel(NkLogLevel::NK_LogLevel_Warn); // seulement les avertissements et plus
	console->SetColorEnabled(false);
	console->SetUseStderrForErrors(false);
	distributeur->AddSink(console);

	NkFile::Delete(fichier.CStr());
	auto courant = memory::NkMakeShared<NkFileSink>(fichier.CStr());
	courant->SetLevel(NkLogLevel::NK_LogLevel_Info);
	distributeur->AddSink(courant);

	NkFile::Delete(archive.CStr());
	auto histoire = memory::NkMakeShared<NkFileSink>(archive.CStr());
	histoire->SetLevel(NkLogLevel::NK_LogLevel_Debug);
	distributeur->AddSink(histoire);

	// Le distributeur retient son motif et l'applique aussi aux sinks ajoutés ensuite (corrigé le 26/12/2026).
	distributeur->SetLevel(NkLogLevel::NK_LogLevel_Debug);
	distributeur->SetPattern("[%L] %v");
	return distributeur;
}
// [/extrait]

// [extrait:session]
// Exemple 2 : un sink de debug ajouté puis retiré à chaud. Le membre statique du fragment devient un membre ordinaire.
class SessionDebug {
	public:
		void Demarrer(NkDistributingSink &distributeur) {
			mSink = memory::NkMakeShared<SinkCompteur>();
			mSink->SetLevel(NkLogLevel::NK_LogLevel_Trace); // bavard au maximum
			distributeur.AddSink(mSink);
		}
		void Arreter(NkDistributingSink &distributeur) {
			if (mSink) {
				distributeur.RemoveSink(mSink);
				mSink.Reset(); // libération de la référence partagée
			}
		}
		usize Recus() const { return mSink ? mSink->Nombre() : 0; }

	private:
		memory::NkSharedPtr<SinkCompteur> mSink;
};
// [/extrait]

// [extrait:surveillance]
// Exemple 4 : état du distributeur. Le fragment appelait NkLogLevelToString et sink->IsEnabled() d'une façon qui ne
// compile pas ; on lit le niveau et l'état directement, et on affiche sans le texte d'un logger.
void AfficherEtat(const NkDistributingSink &distributeur) {
	const NkVector<memory::NkSharedPtr<NkISink>> sinks = distributeur.GetSinks(); // une copie : sûre hors verrou
	NkPrintln("distributeur : {} sinks, motif '{}'", static_cast<nk_uint64>(distributeur.GetSinkCount()), distributeur.GetPattern().CStr());
	for (usize i = 0; i < sinks.Size(); ++i) {
		if (sinks[i]) {
			NkPrintln("  sink {} : niveau {}, actif {}", static_cast<nk_uint64>(i), Niveau(sinks[i]->GetLevel()), sinks[i]->IsEnabled() ? "oui" : "non");
		}
	}
}
// [/extrait]

// [extrait:reglage]
// Exemple 6 : un distributeur construit selon une liste de réglages déjà lus (core::Config n'existe pas). Un type
// inconnu ou incomplet retombe sur un NkNullSink, comme dans le fragment.
struct ReglageSink {
	NkString type;
	NkString fichier;
	NkLogLevel niveau;
};
memory::NkSharedPtr<NkDistributingSink> CreerSelonReglages(const NkVector<ReglageSink> &reglages, const NkString &motif) {
	auto distributeur = memory::NkMakeShared<NkDistributingSink>();
	for (usize i = 0; i < reglages.Size(); ++i) {
		const ReglageSink &r = reglages[i];
		memory::NkSharedPtr<NkISink> sink;
		if (r.type == "console") {
			auto console = memory::NkMakeShared<NkConsoleSink>();
			console->SetColorEnabled(false);
			console->SetUseStderrForErrors(false);
			sink = console;
		} else if (r.type == "file" && !r.fichier.Empty()) {
			NkFile::Delete(r.fichier.CStr());
			sink = memory::NkMakeShared<NkFileSink>(r.fichier.CStr());
		} else {
			sink = memory::NkMakeShared<NkNullSink>(); // repli sûr
		}
		sink->SetLevel(r.niveau);
		distributeur->AddSink(sink);
	}
	distributeur->SetPattern(motif);
	return distributeur;
}
// [/extrait]

int main() {
	// [extrait:classique_usage]
	{
		auto distributeur = ConfigurerProduction("Build/DocExemples/ds_app.log", "Build/DocExemples/ds_archive.log");
		NkLogMessage debug(NkLogLevel::NK_LogLevel_Debug, "detail");
		NkLogMessage info(NkLogLevel::NK_LogLevel_Info, "demarrage");
		NkLogMessage alerte(NkLogLevel::NK_LogLevel_Warn, "disque presque plein");
		distributeur->Log(debug);
		distributeur->Log(info);
		distributeur->Log(alerte);
		distributeur->Flush();
		NkPrintln("fichier courant : {} octets, archive : {} octets", static_cast<nk_uint64>(NkFile::GetFileSize("Build/DocExemples/ds_app.log")),
			static_cast<nk_uint64>(NkFile::GetFileSize("Build/DocExemples/ds_archive.log")));
		NkPrintln("courant contient 'detail' : {}, archive contient 'detail' : {}",
			NkFile::ReadAllText("Build/DocExemples/ds_app.log").Find("detail") != NkString::npos ? "oui" : "non",
			NkFile::ReadAllText("Build/DocExemples/ds_archive.log").Find("detail") != NkString::npos ? "oui" : "non");
		NkFile::Delete("Build/DocExemples/ds_app.log");
		NkFile::Delete("Build/DocExemples/ds_archive.log");
	}
	// [/extrait]

	// [extrait:session_usage]
	{
		NkDistributingSink distributeur;
		SessionDebug session;
		NkLogMessage message(NkLogLevel::NK_LogLevel_Trace, "avant");
		session.Demarrer(distributeur);
		distributeur.SetLevel(NkLogLevel::NK_LogLevel_Trace);
		distributeur.Log(message);
		NkPrintln("pendant la session : {} message, {} sink", static_cast<nk_uint64>(session.Recus()), static_cast<nk_uint64>(distributeur.GetSinkCount()));
		session.Arreter(distributeur);
		distributeur.Log(message);
		NkPrintln("après la session : {} sink", static_cast<nk_uint64>(distributeur.GetSinkCount()));
	}
	// [/extrait]

	// [extrait:hierarchie_usage]
	// Exemple 3 : motif global puis surcharge locale. Un SetPattern fait sur le sink APRÈS celui du distributeur l'emporte.
	{
		NkDistributingSink distributeur;
		auto court = memory::NkMakeShared<SinkCompteur>();
		auto detail = memory::NkMakeShared<SinkCompteur>();
		auto herite = memory::NkMakeShared<SinkCompteur>();
		distributeur.AddSink(court);
		distributeur.AddSink(detail);
		distributeur.AddSink(herite);
		distributeur.SetPattern("[%L] %v");   // global : tous les trois
		court->SetPattern("%v");              // surcharge locale
		detail->SetPattern("[%l] <%v>");      // surcharge locale
		NkLogMessage message(NkLogLevel::NK_LogLevel_Warn, "bonjour");
		distributeur.Log(message);
		NkPrintln("court  : {}", court->Dernier().CStr());
		NkPrintln("detail : {}", detail->Dernier().CStr());
		NkPrintln("herite : {}", herite->Dernier().CStr());
		// Un sink ajouté APRÈS le SetPattern global reçoit le motif retenu par le distributeur (corrigé le 26/12/2026).
		auto tardif = memory::NkMakeShared<SinkCompteur>();
		distributeur.AddSink(tardif);
		NkPrintln("sink tardif, motif : '{}'", tardif->GetPattern().CStr());
	}
	// [/extrait]

	// [extrait:etat_usage]
	{
		NkDistributingSink distributeur;
		auto a = memory::NkMakeShared<SinkCompteur>();
		a->SetLevel(NkLogLevel::NK_LogLevel_Info);
		auto b = memory::NkMakeShared<SinkCompteur>();
		b->SetEnabled(false);
		distributeur.AddSink(a);
		distributeur.AddSink(b);
		distributeur.SetPattern("[%L] %v");
		AfficherEtat(distributeur);
		NkPrintln("contient a : {}", distributeur.ContainsSink(a) ? "oui" : "non");
		distributeur.AddSink(a);
		NkPrintln("  taille après un second AddSink(a) (un sink déjà présent est refusé) : {}", static_cast<nk_uint64>(distributeur.GetSinkCount()));
		distributeur.ClearSinks();
		NkPrintln("après ClearSinks : {} sinks, motif '{}'", static_cast<nk_uint64>(distributeur.GetSinkCount()), distributeur.GetPattern().CStr());
	}
	// [/extrait]

	// [extrait:distribution_usage]
	// Exemple 5 : trois sinks de comptage, un message, chacun doit en avoir reçu un exactement.
	{
		NkDistributingSink distributeur;
		auto s1 = memory::NkMakeShared<SinkCompteur>();
		auto s2 = memory::NkMakeShared<SinkCompteur>();
		auto s3 = memory::NkMakeShared<SinkCompteur>();
		distributeur.AddSink(s1);
		distributeur.AddSink(s2);
		distributeur.AddSink(s3);
		NkLogMessage message(NkLogLevel::NK_LogLevel_Info, "Test broadcast");
		distributeur.Log(message);
		NkPrintln("reçus : {} {} {} (attendu 1 1 1)", static_cast<nk_uint64>(s1->Nombre()), static_cast<nk_uint64>(s2->Nombre()), static_cast<nk_uint64>(s3->Nombre()));
		// Contre-épreuve : un distributeur désactivé ne diffuse plus.
		distributeur.SetEnabled(false);
		distributeur.Log(message);
		NkPrintln("après SetEnabled(false) : {} {} {}", static_cast<nk_uint64>(s1->Nombre()), static_cast<nk_uint64>(s2->Nombre()), static_cast<nk_uint64>(s3->Nombre()));
	}
	// [/extrait]

	// [extrait:reglage_usage]
	{
		NkVector<ReglageSink> reglages;
		reglages.PushBack(ReglageSink{"console", "", NkLogLevel::NK_LogLevel_Warn});
		reglages.PushBack(ReglageSink{"file", "Build/DocExemples/ds_reglage.log", NkLogLevel::NK_LogLevel_Info});
		reglages.PushBack(ReglageSink{"inconnu", "", NkLogLevel::NK_LogLevel_Info});
		auto distributeur = CreerSelonReglages(reglages, "[%L] %v");
		NkLogMessage message(NkLogLevel::NK_LogLevel_Warn, "alerte reglage");
		distributeur->Log(message);
		distributeur->Flush();
		NkPrintln("sinks créés : {}, fichier : {}", static_cast<nk_uint64>(distributeur->GetSinkCount()),
			NkFile::ReadAllText("Build/DocExemples/ds_reglage.log").Find("alerte reglage") != NkString::npos ? "message présent" : "vide");
		NkFile::Delete("Build/DocExemples/ds_reglage.log");
	}
	// [/extrait]
	return 0;
}
