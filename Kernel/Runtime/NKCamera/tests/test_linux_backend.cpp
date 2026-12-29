// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// test_linux_backend.cpp
// =============================================================================
// Description :
//   Le banc du dorsal Linux de NKCamera (25/12, corr-nkcamera).
//
//   Deux volets :
//    - partout : le dorsal Linux n'emploie pas la bibliothèque standard (lecture de sa source, depuis la racine) ;
//    - sous Linux seulement : la photo écrite sur disque dit vrai quand l'écriture échoue en route.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKContainers/String/NkString.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFile.h"
#include "NKLogger/NkLog.h"

using namespace nkentseu;

namespace {

	const char *const kLinuxBackendSource = "Kernel/Runtime/NKCamera/src/NKCamera/Backend/NkLinuxCameraBackend.h";

	bool IsIdentChar(char c) {
		return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
	}

	// Le code seul : les commentaires, les chaînes et les caractères deviennent des espaces.
	NkString CodeOnly(const NkString &t) {
		NkString out;
		const usize n = t.Size();
		usize i = 0;
		while (i < n) {
			const char c = t[i];
			if (c == '/' && i + 1 < n && t[i + 1] == '/') {
				while (i < n && t[i] != '\n')
					++i;
				continue;
			}
			if (c == '/' && i + 1 < n && t[i + 1] == '*') {
				i += 2;
				while (i + 1 < n && !(t[i] == '*' && t[i + 1] == '/'))
					++i;
				i += 2;
				out.Append(' ');
				continue;
			}
			if (c == '"' || c == '\'') {
				const char quote = c;
				++i;
				while (i < n && t[i] != quote) {
					if (t[i] == '\\')
						++i;
					++i;
				}
				++i;
				out.Append(' ');
				continue;
			}
			out.Append(c);
			++i;
		}
		return out;
	}

	// Les « std:: » du code.
	int CountStd(const NkString &code) {
		int count = 0;
		for (usize i = 0; i + 5 <= code.Size(); ++i) {
			if (code[i] == 's' && code[i + 1] == 't' && code[i + 2] == 'd' && code[i + 3] == ':' &&
				code[i + 4] == ':' && (i == 0 || !IsIdentChar(code[i - 1])))
				++count;
		}
		return count;
	}

	// Les appels « nom( » d'une fonction de la bibliothèque C : ni un membre (« .nom(», « ->nom( »), ni un nom
	// qualifié par un espace maison (« NkFile::nom( ») ; « ::nom( » (l'espace global) compte.
	int CountCalls(const NkString &code, const char *name) {
		usize len = 0;
		while (name[len])
			++len;
		int count = 0;
		for (usize i = 0; i + len <= code.Size(); ++i) {
			bool same = true;
			for (usize k = 0; k < len && same; ++k)
				same = code[i + k] == name[k];
			if (!same || (i + len < code.Size() && IsIdentChar(code[i + len])))
				continue;
			if (i > 0) {
				const char before = code[i - 1];
				if (IsIdentChar(before) || before == '.' || before == '>')
					continue;
				if (before == ':' && i >= 3 && code[i - 2] == ':' && IsIdentChar(code[i - 3]))
					continue;
			}
			usize j = i + len;
			while (j < code.Size() && (code[j] == ' ' || code[j] == '\t'))
				++j;
			if (j < code.Size() && code[j] == '(')
				++count;
		}
		return count;
	}

} // namespace

// Le dorsal Linux sans la bibliothèque standard : aucun « std:: », aucun appel de stdio, string.h, ctype.h,
// stdlib.h ou signal.h que Nkentseu remplace (strerror reste : pas d'équivalent maison pour l'instant).
TEST_CASE(NKCameraLinuxBackend, WithoutStandardLibrary) {
	ASSERT_TRUE(NkFile::Exists(kLinuxBackendSource)); // le banc se lance depuis la racine de l'arbre
	const NkString code = CodeOnly(NkFile::ReadAllText(kLinuxBackendSource));
	ASSERT_TRUE(code.Size() > 1000u);
	ASSERT_EQUAL(0, CountStd(code));
	const char *const libc[] = {"popen",  "pclose",	  "fopen",	 "fclose", "fwrite", "fread",	"fprintf",
								"printf", "fgets",	  "ferror",	 "memcpy", "memset", "strncmp", "strcmp",
								"strstr", "snprintf", "tolower", "system", "signal"};
	for (const char *name : libc) {
		const int calls = CountCalls(code, name);
		if (calls != 0)
			logger.Infof("[NKCameraLinuxBackend] encore %d appel(s) a %s", calls, name);
		ASSERT_EQUAL(0, calls);
	}
}

// Contre-épreuve du compteur : il voit bien un « std:: » et un appel de la bibliothèque C, et pas ce qui est en
// commentaire, en chaîne, membre ou qualifié par un espace maison.
TEST_CASE(NKCameraLinuxBackend, CounterSeesWhatItShould) {
	const NkString code = CodeOnly("int a = std::abs(1); ::memcpy(d, s, n); // std::x memcpy(\n"
								   "const char *t = \"std::y popen(\"; f.fopen(1); p->fwrite(2); NkFile::fclose(3);\n"
								   "x = popen (c, m);");
	ASSERT_EQUAL(1, CountStd(code));
	ASSERT_EQUAL(1, CountCalls(code, "memcpy"));
	ASSERT_EQUAL(1, CountCalls(code, "popen"));
	ASSERT_EQUAL(0, CountCalls(code, "fopen"));
	ASSERT_EQUAL(0, CountCalls(code, "fwrite"));
	ASSERT_EQUAL(0, CountCalls(code, "fclose"));
}

#if defined(NKENTSEU_PLATFORM_LINUX) && !defined(NKENTSEU_PLATFORM_ANDROID) && !defined(NKENTSEU_PLATFORM_HARMONYOS)

#include "NKCamera/Backend/NkLinuxCameraBackend.h"

#include <signal.h>
#include <sys/resource.h>
#include <sys/wait.h>

namespace nkentseu {

	// L'ami du dorsal (déclaré dans NkLinuxCameraBackend.h) : poser une image sans caméra.
	struct NkLinuxCameraBackendBench {
			static void SetLastFrame(NkLinuxCameraBackend &backend, const NkCameraFrame &frame) {
				threading::NkScopedLock<threading::NkMutex> lock(backend.mMutex);
				backend.mLastFrame = frame;
				backend.mHasFrame = true;
			}

			// Les aides privées du dorsal (lanceur de processus, PPM, minuscules), appelées telles quelles.
			using Shell = NkLinuxCameraBackend::ShellProcess;

			static int RunShellReadAll(const char *command, NkString &output) {
				return NkLinuxCameraBackend::RunShellReadAll(command, output);
			}

			static bool StartShell(const char *command, bool writeToChild, Shell &out) {
				return NkLinuxCameraBackend::StartShell(command, writeToChild, out);
			}

			static int FinishShell(Shell &p) {
				return NkLinuxCameraBackend::FinishShell(p);
			}

			static bool WriteAll(int fd, const uint8 *data, usize size) {
				return NkLinuxCameraBackend::WriteAll(fd, data, size);
			}

			static bool WritePpmFile(const char *path, uint32 w, uint32 h, const NkVector<uint8> &rgb) {
				return NkLinuxCameraBackend::WritePpmFile(path, w, h, rgb);
			}

			static NkString ToLowerCopy(const NkString &value) {
				return NkLinuxCameraBackend::ToLowerCopy(value);
			}

			static bool FfmpegExists() {
				return NkLinuxCameraBackend::FfmpegExists();
			}
	};

} // namespace nkentseu

namespace {

	const char *const kLinuxBenchDir = "Build/banc_nkcamera_linux";

	NkCameraFrame YuyvFrame(uint32 w, uint32 h) {
		NkCameraFrame f;
		f.width = w;
		f.height = h;
		f.format = NkPixelFormat::NK_PixelFormat_Yuyv;
		f.stride = w * 2u;
		f.data.Resize(usize(w) * usize(h) * 2u);
		for (usize i = 0; i < f.data.Size(); ++i)
			f.data[i] = uint8(i * 7u);
		return f;
	}

} // namespace

// Contre-épreuve : sans limite, la photo s'écrit en entier (« P6\n64 64\n255\n », 13 octets, puis 64 x 64 x 3).
TEST_CASE(NKCameraLinuxBackend, PhotoToFileWritesWholeFile) {
	NkDirectory::CreateRecursive(kLinuxBenchDir);
	NkLinuxCameraBackend backend;
	NkLinuxCameraBackendBench::SetLastFrame(backend, YuyvFrame(64, 64));
	const NkString path = NkString(kLinuxBenchDir) + "/entiere.ppm";
	ASSERT_TRUE(backend.CapturePhotoToFile(path));
	ASSERT_EQUAL(int(13 + 64 * 64 * 3), int(NkFile::GetFileSize(path.CStr())));
}

// Une écriture qui échoue en route (fichiers limités à 64 octets pour ce processus) doit se dire. Avant
// corr-nkcamera, fopen réussissait, fwrite et fclose échouaient en silence, et la photo se disait écrite.
TEST_CASE(NKCameraLinuxBackend, PhotoToFileReportsWriteFailure) {
	NkDirectory::CreateRecursive(kLinuxBenchDir);
	NkLinuxCameraBackend backend;
	NkLinuxCameraBackendBench::SetLastFrame(backend, YuyvFrame(64, 64));

	struct sigaction ignore = {};
	ignore.sa_handler = SIG_IGN;
	sigemptyset(&ignore.sa_mask);
	struct sigaction previous = {};
	sigaction(SIGXFSZ, &ignore, &previous); // sans cela, dépasser la limite tue le processus
	struct rlimit original = {};
	getrlimit(RLIMIT_FSIZE, &original);
	struct rlimit small = original;
	small.rlim_cur = 64;
	setrlimit(RLIMIT_FSIZE, &small);

	const bool written = backend.CapturePhotoToFile(NkString(kLinuxBenchDir) + "/coupee.ppm");

	setrlimit(RLIMIT_FSIZE, &original); // rendu AVANT de juger : une assertion qui échoue quitte le cas
	sigaction(SIGXFSZ, &previous, nullptr);
	ASSERT_FALSE(written);
}

// Le lanceur maison rend toute la sortie du fils et son statut (avant corr-nkcamera : popen, fgets, pclose).
TEST_CASE(NKCameraLinuxBackend, ShellReadsOutputAndStatus) {
	using Bench = NkLinuxCameraBackendBench;
	NkString out;
	const int ok = Bench::RunShellReadAll("printf 'a b\\nc'", out);
	ASSERT_TRUE(WIFEXITED(ok) != 0);
	ASSERT_EQUAL(0, WEXITSTATUS(ok));
	ASSERT_TRUE(out == "a b\nc");

	NkString none;
	const int three = Bench::RunShellReadAll("exit 3", none);
	ASSERT_TRUE(WIFEXITED(three) != 0);
	ASSERT_EQUAL(3, WEXITSTATUS(three));
	ASSERT_EQUAL(0, int(none.Size()));

	// Plus grand que le tube (64 Kio) : la lecture continue jusqu'à la fin du fils.
	NkString big;
	ASSERT_EQUAL(0, Bench::RunShellReadAll("head -c 100000 /dev/zero | tr '\\000' x", big));
	ASSERT_EQUAL(100000, int(big.Size()));
}

// Écrire dans l'entrée du fils : tout le tampon arrive, même plus grand que le tube, et le tube se referme.
TEST_CASE(NKCameraLinuxBackend, ShellWritesWholeBufferToChild) {
	using Bench = NkLinuxCameraBackendBench;
	NkDirectory::CreateRecursive(kLinuxBenchDir);
	const NkString path = NkString(kLinuxBenchDir) + "/tube.bin";
	const NkString command = NkString("cat > ") + path;
	NkVector<uint8> data;
	data.Resize(70000);
	for (usize i = 0; i < data.Size(); ++i)
		data[i] = uint8((i * 31u) ^ (i >> 8));

	Bench::Shell p;
	const bool started = Bench::StartShell(command.CStr(), true, p);
	const bool all = started && Bench::WriteAll(p.fd, data.Data(), data.Size());
	const int status = Bench::FinishShell(p);
	ASSERT_TRUE(started);
	ASSERT_TRUE(all);
	ASSERT_EQUAL(0, status);
	ASSERT_EQUAL(-1, p.fd);
	ASSERT_EQUAL(-1, int(p.pid));

	const NkVector<nk_uint8> back = NkFile::ReadAllBytes(path.CStr());
	ASSERT_EQUAL(int(data.Size()), int(back.Size()));
	bool same = back.Size() == data.Size();
	for (usize i = 0; same && i < data.Size(); ++i)
		same = back[i] == data[i];
	ASSERT_TRUE(same);
}

// Un fils qui ne lit pas et se termine : l'écriture doit échouer et se dire (SIGPIPE ignoré, comme dans
// StartVideoRecord). Contre-épreuve dans le même cas : vers « cat > /dev/null », tout s'écrit.
TEST_CASE(NKCameraLinuxBackend, WriteAllReportsClosedPipe) {
	using Bench = NkLinuxCameraBackendBench;
	struct sigaction ignore = {};
	ignore.sa_handler = SIG_IGN;
	sigemptyset(&ignore.sa_mask);
	struct sigaction previous = {};
	sigaction(SIGPIPE, &ignore, &previous);

	NkVector<uint8> data;
	data.Resize(usize(1) << 20); // 1 Mio, plus que le tube : l'écriture attend la fin du fils, puis échoue
	for (usize i = 0; i < data.Size(); ++i)
		data[i] = uint8(i);
	Bench::Shell dead;
	const bool deadStarted = Bench::StartShell("exec true", true, dead);
	const bool deadWritten = deadStarted && Bench::WriteAll(dead.fd, data.Data(), data.Size());
	Bench::FinishShell(dead);
	Bench::Shell sink;
	const bool sinkStarted = Bench::StartShell("cat > /dev/null", true, sink);
	const bool sinkWritten = sinkStarted && Bench::WriteAll(sink.fd, data.Data(), data.Size());
	const int sinkStatus = Bench::FinishShell(sink);

	sigaction(SIGPIPE, &previous, nullptr); // rendu AVANT de juger
	ASSERT_TRUE(deadStarted);
	ASSERT_FALSE(deadWritten);
	ASSERT_TRUE(sinkStarted);
	ASSERT_TRUE(sinkWritten);
	ASSERT_EQUAL(0, sinkStatus);
}

// Le PPM du dorsal, octet par octet : « P6\n2 1\n255\n » (11 octets) puis les 6 octets RVB.
TEST_CASE(NKCameraLinuxBackend, PpmFileExactBytes) {
	using Bench = NkLinuxCameraBackendBench;
	NkDirectory::CreateRecursive(kLinuxBenchDir);
	const NkString path = NkString(kLinuxBenchDir) + "/deux.ppm";
	NkVector<uint8> rgb;
	for (uint8 v = 1; v <= 6; ++v)
		rgb.PushBack(v);
	ASSERT_TRUE(Bench::WritePpmFile(path.CStr(), 2, 1, rgb));

	const NkVector<nk_uint8> back = NkFile::ReadAllBytes(path.CStr());
	const char expected[] = "P6\n2 1\n255\n\x01\x02\x03\x04\x05\x06";
	ASSERT_EQUAL(17, int(back.Size()));
	bool same = back.Size() == 17;
	for (usize i = 0; same && i < 17; ++i)
		same = back[i] == nk_uint8(expected[i]);
	ASSERT_TRUE(same);

	// Dans un dossier qui n'existe pas, l'ouverture échoue et se dit.
	ASSERT_FALSE(Bench::WritePpmFile("Build/banc_nkcamera_linux/absent/x.ppm", 2, 1, rgb));
}

// Minuscules ASCII (avant : std::tolower) ; ffmpeg se dit présent exactement quand le shell le trouve.
TEST_CASE(NKCameraLinuxBackend, LowerCaseAndFfmpegProbe) {
	using Bench = NkLinuxCameraBackendBench;
	ASSERT_TRUE(Bench::ToLowerCopy(NkString("H264_VAAPI Encoder")) == "h264_vaapi encoder");
	NkString ignored;
	const bool found = Bench::RunShellReadAll("command -v ffmpeg >/dev/null 2>&1", ignored) == 0;
	ASSERT_TRUE(found == Bench::FfmpegExists());
}

#endif
