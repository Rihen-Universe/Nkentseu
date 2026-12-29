// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// test_smoke.cpp
// =============================================================================
// Description :
//   Le banc de fumée de NKCamera (NkCamera2D, NkCameraConfig::Resolve, NkCameraFrame::DefaultStride).
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKCamera/NkCamera2D.h"
#include "NKCamera/NkCameraTypes.h"

using namespace nkentseu;

// La caméra 2D rend ce qu'on lui a posé.
TEST_CASE(NKCameraSmoke, Camera2DBasics) {
	NkCamera2D cam;
	cam.SetPosition(10.0f, 20.0f);
	cam.SetRotation(33.0f);

	ASSERT_NEAR(10.0f, cam.GetX(), 0.0001f);
	ASSERT_NEAR(20.0f, cam.GetY(), 0.0001f);
	ASSERT_NEAR(33.0f, cam.GetRotation(), 0.0001f);
}

// Une taille nommée donne sa largeur et sa hauteur ; une ligne RGBA8 de 640 pixels pèse 2560 octets.
TEST_CASE(NKCameraSmoke, ConfigResolveAndFrameStride) {
	NkCameraConfig cfg;
	cfg.preset = NkCameraResolution::NK_CameraResolution_VGA;
	cfg.Resolve();

	ASSERT_EQUAL(640, static_cast<int>(cfg.width));
	ASSERT_EQUAL(480, static_cast<int>(cfg.height));

	ASSERT_EQUAL(2560, static_cast<int>(NkCameraFrame::DefaultStride(640, NkPixelFormat::NK_PixelFormat_RGBA8)));
}
