// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// test_smoke.cpp
// =============================================================================
// Description :
//   Essais de fumée des flux en mémoire et fichier.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKStream/NkBinaryStream.h"
#include "NKStream/NkFileStream.h"
#include "NKContainers/String/NkStringView.h"
#include "NKFileSystem/NkFile.h"

using namespace nkentseu;

TEST_CASE(NKStreamSmoke, BinaryStreamReadWrite) {
	NkBinaryStream stream(64);

	const int values[3] = {10, 20, 30};
	ASSERT_EQUAL(3, static_cast<int>(stream.Write(values, 3)));
	ASSERT_TRUE(stream.Seek(0));

	int out[3] = {0, 0, 0};
	ASSERT_EQUAL(3, static_cast<int>(stream.Read(out, 3)));
	ASSERT_EQUAL(20, out[1]);
}

TEST_CASE(NKStreamSmoke, FileStreamReadWrite) {
	const char *path = "nk_stream_test.tmp";

	NkFileStream w;
	ASSERT_TRUE(w.Open(path, NkStream::NK_OpenMode_Write | NkStream::NK_OpenMode_Binary));
	const char payload[] = "hello-stream";
	ASSERT_EQUAL(static_cast<int>(sizeof(payload) - 1), static_cast<int>(w.WriteRaw(payload, sizeof(payload) - 1)));
	w.Close();

	NkFileStream r;
	ASSERT_TRUE(r.Open(path, NkStream::NK_OpenMode_Read | NkStream::NK_OpenMode_Binary));
	char out[32] = {};
	ASSERT_EQUAL(static_cast<int>(sizeof(payload) - 1), static_cast<int>(r.ReadRaw(out, sizeof(payload) - 1)));
	ASSERT_TRUE(NkStringView(payload) == out);
	r.Close();

	ASSERT_TRUE(NkFile::Delete(path));
}
