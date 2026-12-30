// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file main10.cpp
 * @brief OpenGL-only example with explicit NkContext hints + screen colorization.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKWindow/Core/NkContext.h"
#include "NKWindow/Core/NkEvent.h"
#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKLogger/NkLog.h"

namespace {
	using namespace nkentseu;

	using NkGLClearColorFn = void (*)(float, float, float, float);
	using NkGLClearFn = void (*)(unsigned int);
	static constexpr unsigned int NK_GL_COLOR_BUFFER_BIT = 0x00004000u;

	static uint8 ChannelFromFrame(uint32 frame, uint32 speed, uint32 phase) {
		return static_cast<uint8>(((frame * speed) + phase) & 0xFFu);
	}
} // namespace

NKENTSEU_DEFINE_APP_DATA(([]() {
	nkentseu::NkAppData d{};
	d.appName = "SandboxOpenGLOnly";
	d.appVersion = "1.0.0";
	d.enableEventLogging = true;
	return d;
})());

int nkmain(const nkentseu::NkEntryState &) {
	using namespace nkentseu;

	NkContextInit();
	NkContextResetHints();
	NkContextSetApi(NkGraphicsApi::NK_GraphicsApi_OpenGL);
	NkContextWindowHint(NkContextHint::NK_ContextHint_Version_Major, 4);
	NkContextWindowHint(NkContextHint::NK_ContextHint_Version_Minor, 5);
	NkContextWindowHint(NkContextHint::NK_ContextHint_Profile,
						static_cast<int32>(NkContextProfile::NK_ContextProfile_Core));
	NkContextWindowHint(NkContextHint::NK_ContextHint_Debug, 0);
	NkContextWindowHint(NkContextHint::NK_ContextHint_Doublebuffer, 1);
	NkContextWindowHint(NkContextHint::NK_ContextHint_MSAA_Samples, 4);
	NkContextWindowHint(NkContextHint::NK_ContextHint_VSync, 1);
	NkContextWindowHint(NkContextHint::NK_ContextHint_Stereo, 0);
	NkContextWindowHint(NkContextHint::NK_ContextHint_Red_Bits, 8);
	NkContextWindowHint(NkContextHint::NK_ContextHint_Green_Bits, 8);
	NkContextWindowHint(NkContextHint::NK_ContextHint_Blue_Bits, 8);
	NkContextWindowHint(NkContextHint::NK_ContextHint_Alpha_Bits, 8);
	NkContextWindowHint(NkContextHint::NK_ContextHint_Depth_Bits, 24);
	NkContextWindowHint(NkContextHint::NK_ContextHint_Stencil_Bits, 8);

#if defined(NKENTSEU_PLATFORM_WINDOWS)
	NkWin32PixelFormatConfig pfd{};
	pfd.useCustomDescriptor = true;
	pfd.drawToWindow = true;
	pfd.supportOpenGL = true;
	pfd.doubleBuffer = true;
	pfd.pixelType = 0; // RGBA
	pfd.colorBits = 32;
	pfd.redBits = 8;
	pfd.greenBits = 8;
	pfd.blueBits = 8;
	pfd.alphaBits = 8;
	pfd.depthBits = 24;
	pfd.stencilBits = 8;
	NkContextSetWin32PixelFormat(pfd);
#endif

	NkContextConfig contextConfig = NkContextGetHints();

	NkWindowConfig windowConfig{};
	windowConfig.title = "Sandbox OpenGL Only";
	windowConfig.width = 1280;
	windowConfig.height = 720;
	windowConfig.resizable = true;
	NkContextApplyWindowHints(windowConfig);

	NkWindow window;
	if (!window.Create(windowConfig)) {
		logger.Error("[main10] Window creation failed: {0}", window.GetLastError().ToString());
		NkContextShutdown();
		return -1;
	}

	NkContext context{};
	if (!NkContextCreate(window, context, &contextConfig)) {
		logger.Error("[main10] Context creation failed: {0}", context.lastError.ToString());
		window.Close();
		NkContextShutdown();
		return -2;
	}

	if (!NkContextMakeCurrent(context)) {
		logger.Error("[main10] MakeCurrent failed: {0}", context.lastError.ToString());
		NkContextDestroy(context);
		window.Close();
		NkContextShutdown();
		return -3;
	}

	NkGLClearColorFn glClearColorFn =
		reinterpret_cast<NkGLClearColorFn>(NkContextGetProcAddress(context, "glClearColor"));
	NkGLClearFn glClearFn = reinterpret_cast<NkGLClearFn>(NkContextGetProcAddress(context, "glClear"));

	if (!glClearColorFn || !glClearFn) {
		logger.Error("[main10] Missing OpenGL symbols (glClearColor/glClear).");
		NkContextDestroy(context);
		window.Close();
		NkContextShutdown();
		return -4;
	}

	logger.Info("[main10] OpenGL context ready - colorizing screen.");

	auto &events = NkEvents();
	bool running = true;
	uint32 frame = 0;
	while (running && window.IsOpen()) {
		NkEvent *ev = nullptr;
		while ((ev = events.PollEvent()) != nullptr) {
			if (ev->Is<NkWindowCloseEvent>()) {
				running = false;
				break;
			}
		}

		const uint8 r8 = ChannelFromFrame(frame, 1, 0);
		const uint8 g8 = ChannelFromFrame(frame, 2, 96);
		const uint8 b8 = ChannelFromFrame(frame, 3, 192);

		const float rf = static_cast<float>(r8) / 255.0f;
		const float gf = static_cast<float>(g8) / 255.0f;
		const float bf = static_cast<float>(b8) / 255.0f;

		glClearColorFn(rf, gf, bf, 1.0f);
		glClearFn(NK_GL_COLOR_BUFFER_BIT);
		NkContextSwapBuffers(context);
		++frame;
	}

	NkContextDestroy(context);
	window.Close();
	NkContextShutdown();
	return 0;
}
