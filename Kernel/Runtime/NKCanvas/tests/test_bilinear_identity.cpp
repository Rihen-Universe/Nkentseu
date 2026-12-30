/**
 * @file test_bilinear_identity.cpp
 * @brief la VOIE RAPIDE du bilineaire du dorsal LOGICIEL (NkSoftwareRenderer2D, SSE2,
 *        25/12/2026) rend-elle les MEMES OCTETS que la reference scalaire du 23/12 ?
 * @details ORIGINE. Le bilineaire scalaire (23/12 : le « d » ne se dessine plus en « c ») coutait cher en logiciel :
 *          NKAgencyBanc salle_envois, 255 a 271 images en 24 s contre 322 a 330 au texel le plus proche. La voie
 *          rapide fait les memes operations flottantes, voie par voie en SSE2, et saute ce qui est exactement nul (la ligne
 *          calculee une fois par span quand v ne varie pas, la 2e ligne quand ty == 0). Ce banc le juge AU BIT.
 *
 *          LA METHODE. La VRAIE chaine (fenetre INVISIBLE noActivate, NkRenderWindow api SOFTWARE, NkSoftwareContext +
 *          NkSoftwareRenderer2D, NkGuiCanvasBackend::Submit pour le texte et les images, NkRenderWindow::Draw pour une
 *          render-texture), dans le MEME binaire : chaque scene est rendue avec NK_SW_BILINEAIRE=reference (le code scalaire de
 *          garde tel quel), puis par la voie rapide, puis encore par la reference (le rendu est-il
 *          deterministe ?), et les tampons sont compares octet par octet.
 *
 *          PRE-ENREGISTREMENT (criteres ecrits avant toute mesure, 25/12) :
 *            (i1) TEXTE : l'atlas d'Inter (suréchantillonne en largeur), 19 tailles de 11 a 20 px, a-z A-Z 0-9 et des lettres
 *                 accentuees, a des origines entieres ET fractionnaires en x et en y : 0 octet different ;
 *            (i2) IMAGES : une image RGBA lineaire (61 x 47, alpha varie) a l'echelle 0,5 a 2,7, decalages fractionnaires,
 *                 sous-rectangle, teinte et alpha, mode multiplier, quad tourne (v varie le long du span), maillage aux
 *                 couleurs de sommet (la couleur varie le long du span) : 0 octet different ;
 *            (i3) RENDER-TEXTURE (BGRA sous Windows) echantillonnee a l'echelle 1,9, tournee, en alpha et en addition :
 *                 0 octet different ;
 *            (i4) chaque scene est deterministe (reference == reference) et NON VIDE (assez de pixels peints).
 *          CONTRE-EPREUVE dans le meme binaire : NK_SW_MUTATION=ligne-forcee (la voie rapide saute la 2e ligne meme quand
 *          ty != 0) : (i1) a (i3) doivent ROUGIR. Elle prouve aussi que la voie rapide est bien prise (une voie jamais prise
 *          laisserait ce banc vert sous la mutation).
 *          MESURE DE LA CONTRE-EPREUVE (25/12, 21 h 10), et ce qu'elle a montre : (i2) 313 364 octets differents (pire 232),
 *          (i3) 36 746 (pire 197), ROUGE ; mais (i1) 0 : la prediction etait FAUSSE pour le texte. Ses quads sont poses au pixel
 *          entier en y (ty == 0 partout), la 2e ligne n'y sert jamais. Elle ne prouvait donc rien pour le texte. AJOUTEE APRES
 *          cette mesure, et dite ici : NK_SW_MUTATION=colonne-forcee (la voie rapide saute la 2e colonne, tx ignore ; l'atlas a
 *          2 texels par pixel en largeur, c'est la perte d'avant le 23/12) : (i1) doit ROUGIR.
 *          Une MESURE (imprimee, elle ne juge pas) : le temps d'une image, reference, voie rapide et texel le plus proche (la
 *          loi d'avant le 23/12, NK_SW_MUTATION=texel-proche, relue par le dorsal a chaque SubmitBatches), en alternance.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKPlatform/NkPlatformDetect.h"
#include "NKPlatform/NkEnv.h"
#include "NKCore/Text/NkOutput.h"
#include "NKMath/NkFunctions.h"
#include "NKGui/Core/NkGuiDrawList.h"
#include "NKGui/Core/NkGuiFont.h"
#include "NKTime/NkChrono.h"

#if defined(NKENTSEU_PLATFORM_WINDOWS)
#include "NKWindow/NKWindow.h"
#include "NKCanvas/Renderer/Targets/NkRenderWindow.h"
#include "NKCanvas/Renderer/Targets/NkRenderTexture.h"
#include "NKCanvas/Renderer/Resources/NkTexture.h"
#include "NKCanvas/Backend/Software/NkSoftwareContext.h"
#include "NKCanvas/UI/NkGuiCanvasBackend.h"
#endif

using namespace nkentseu;
using namespace nkentseu::nkgui;

#if defined(NKENTSEU_PLATFORM_WINDOWS)
namespace {

	static constexpr int32 WIDTH = 1024;
	static constexpr int32 HEIGHT = 512;
	static constexpr int32 IMG_L = 61, IMG_H = 47;
	static constexpr uint32 TEX_IMAGE = 0x51A70001u; ///< l'identifiant de l'image dans NkGuiCanvasBackend
	static constexpr int32 MIN_PAINTED = 2000;		 ///< (i4) une scene non vide

	static uint8 gRef[WIDTH * HEIGHT * 4];
	static uint8 gRef2[WIDTH * HEIGHT * 4];
	static uint8 gFast[WIDTH * HEIGHT * 4];
	static uint8 gImage[IMG_L * IMG_H * 4];

	/// La fenetre invisible et sa cible logicielle (comme test_software_glyphs.cpp).
	struct NkBench {
			NkWindow window;
			renderer::NkRenderWindow *target = nullptr;
			renderer::NkGuiCanvasBackend backend;
			bool ok = false;

			NkBench() {
				NkWESystem::Instance().Initialize();
				NkWindowConfig cfg;
				cfg.title = "NKCanvas_Tests bilineaire identite";
				cfg.width = WIDTH;
				cfg.height = HEIGHT;
				cfg.visible = false; // jamais montree, jamais activee
				cfg.noActivate = true;
				if (!window.Create(cfg))
					return;
				NkContextDesc desc;
				desc.api = NkGraphicsApi::NK_GraphicsApi_Software;
				target = memory::NkGetDefaultAllocator().New<renderer::NkRenderWindow>(window, desc);
				ok = target && target->IsValid() && backend.Init(target->GetRenderer());
			}

			~NkBench() {
				if (target)
					memory::NkGetDefaultAllocator().Delete(target);
				window.Close();
			}
	};

	/// Copie le tampon avant (apres Display) ; rend le nombre de pixels non noirs.
	int32 Read(NkBench &b, uint8 *dst) {
		NkSoftwareContext *sw = dynamic_cast<NkSoftwareContext *>(b.target->GetContext());
		if (!sw)
			return -1;
		const NkSoftwareFramebuffer &fb = sw->GetFrontBuffer();
		if (static_cast<int32>(fb.width) < WIDTH || static_cast<int32>(fb.height) < HEIGHT)
			return -1;
		int32 painted = 0;
		for (int32 y = 0; y < HEIGHT; ++y) {
			const uint8 *src = fb.pixels.Data() + static_cast<usize>(y) * fb.stride;
			uint8 *d = dst + static_cast<usize>(y) * WIDTH * 4u;
			for (int32 i = 0; i < WIDTH * 4; ++i)
				d[i] = src[i];
			for (int32 x = 0; x < WIDTH; ++x)
				painted += (d[x * 4] | d[x * 4 + 1] | d[x * 4 + 2]) != 0 ? 1 : 0;
		}
		return painted;
	}

	/// Octets differents entre deux tampons ; `pire` : le plus grand ecart d'un octet.
	int32 Gaps(const uint8 *a, const uint8 *c, int32 &worst) {
		int32 n = 0;
		worst = 0;
		for (int32 i = 0; i < WIDTH * HEIGHT * 4; ++i)
			if (a[i] != c[i]) {
				++n;
				const int32 e = a[i] > c[i] ? a[i] - c[i] : c[i] - a[i];
				worst = e > worst ? e : worst;
			}
		return n;
	}

	/// La voie du bilineaire, lue par le dorsal a chaque SubmitBatches : PATH_REFERENCE (NK_SW_BILINEAIRE=reference),
	/// PATH_FAST (le defaut, sous la mutation venue du lancement s'il y en a une), PATH_NEAREST (NK_SW_MUTATION=
	/// texel-proche, la loi d'avant le 23/12, pour la mesure seulement). La mutation du lancement est recopiee au debut
	/// du banc et remise apres chaque voie.
	enum { PATH_REFERENCE = 0, PATH_FAST = 1, PATH_NEAREST = 2 };

	static char gMutationLaunch[64] = {};

	void SelectPath(int32 path) {
		if (path == PATH_REFERENCE)
			(void)env::SetEnvVar("NK_SW_BILINEAIRE", "reference");
		else
			(void)env::UnsetEnvVar("NK_SW_BILINEAIRE");
		if (path == PATH_NEAREST)
			(void)env::SetEnvVar("NK_SW_MUTATION", "texel-proche");
		else if (gMutationLaunch[0] != 0)
			(void)env::SetEnvVar("NK_SW_MUTATION", gMutationLaunch);
		else
			(void)env::UnsetEnvVar("NK_SW_MUTATION");
	}

	/// Une image de 61 x 47 sans regularite : canaux et alpha varies (0 et 255 compris).
	void MakeImage() {
		uint32 g = 12345u;
		for (int32 y = 0; y < IMG_H; ++y)
			for (int32 x = 0; x < IMG_L; ++x) {
				g = g * 1103515245u + 12345u;
				uint8 *p = gImage + (y * IMG_L + x) * 4;
				p[0] = static_cast<uint8>((x * 37 + y * 11) & 255);
				p[1] = static_cast<uint8>(g >> 16);
				p[2] = static_cast<uint8>(((x ^ y) * 23) & 255);
				const int32 a = (x * 9 + y * 5) % 300;
				p[3] = static_cast<uint8>(a > 255 ? 255 : (a < 20 ? 0 : a));
			}
	}

	using SceneFunction = void (*)(NkBench &b, int32 round);

	/// Le texte (i1) : une taille par tour. La police, la render-texture et sa texture vivent dans le TEST (detruites
	/// avant la fenetre et son dorsal) ; ces pointeurs les montrent aux scenes.
	static NkGuiFont *gFont = nullptr;
	static renderer::NkRenderTexture *gRT = nullptr;
	static renderer::NkTexture *gTexRT = nullptr;
	static float32 gSize = 0.f;

	void TextScene(NkBench &b, int32 /*tour*/) {
		// a-z A-Z 0-9 et des accentuees (UTF-8) : e aigu, e grave, a grave, c cedille, o circonflexe, u trema, E aigu,
		// oe
		static const char *const lines[] = {
			"abcdefghijklmnopqrstuvwxyz ABCDEFGHIJKLM",
			"NOPQRSTUVWXYZ 0123456789 \xC3\xA9\xC3\xA8\xC3\xA0\xC3\xA7\xC3\xB4\xC3\xBC\xC3\x89\xC5\x93 dbqp"};
		static const float32 offsetX[] = {0.f, 0.25f, 0.5f, 0.75f};
		static const float32 offsetY[] = {0.f, 0.5f, 0.33f, 0.f};
		NkGuiDrawList dl;
		float32 y = 4.f + gSize;
		for (int32 d = 0; d < 4; ++d)
			for (int32 l = 0; l < 2; ++l) {
				const char *t = lines[l];
				int32 n = 0;
				while (t[n] != 0)
					++n;
				dl.AddTextRange(gFont->Face(), gFont->TexId(), math::NkVec2f(6.f + offsetX[d], y + offsetY[d]), t,
								t + n, NkColor{255, 255, 255, 255});
				if (d == 3) // une teinte, pour la modulation par la couleur
					dl.AddTextRange(gFont->Face(), gFont->TexId(), math::NkVec2f(520.f + offsetX[d], y + 0.5f), t,
									t + n, NkColor{230, 180, 90, 200});
				y += gSize * 1.5f;
			}
		b.target->Clear(renderer::NkColor2D::Black);
		b.backend.Submit(dl, static_cast<uint32>(WIDTH), static_cast<uint32>(HEIGHT));
		b.target->Display();
	}

	/// Les images (i2).
	void SceneImages(NkBench &b, int32 /*tour*/) {
		NkGuiDrawList dl;
		static const float32 scales[] = {0.5f, 0.75f, 1.f, 1.3f, 2.7f};
		float32 x = 4.f;
		for (int32 e = 0; e < 5; ++e) {
			const float32 s = scales[e];
			const float32 w = static_cast<float32>(IMG_L) * s, h = static_cast<float32>(IMG_H) * s;
			dl.AddImage(TEX_IMAGE, NkRect{x, 4.f, w, h}, NkVec2{0.f, 0.f}, NkVec2{1.f, 1.f},
						NkColor{255, 255, 255, 255});
			dl.AddImage(TEX_IMAGE, NkRect{x + 0.37f, 140.f + 0.61f, w, h}, NkVec2{0.f, 0.f}, NkVec2{1.f, 1.f},
						NkColor{200, 120, 60, 180});
			x += w + 6.f;
		}
		// un sous-rectangle agrandi, decale
		dl.AddImage(TEX_IMAGE, NkRect{700.25f, 260.5f, 150.f, 110.f}, NkVec2{0.1f, 0.2f}, NkVec2{0.8f, 0.9f},
					NkColor{255, 255, 255, 255});
		// mode multiplier sur un fond
		dl.AddRectFilled(NkRect{4.f, 290.f, 160.f, 120.f}, NkColor{180, 200, 220, 255});
		dl.PushBlend(NkGuiBlend::NK_GuiBlend_Multiply);
		dl.AddImage(TEX_IMAGE, NkRect{10.5f, 296.25f, 140.f, 100.f}, NkVec2{0.f, 0.f}, NkVec2{1.f, 1.f},
					NkColor{255, 230, 200, 255});
		dl.PopBlend();
		// quads tournes : v varie le long du span
		static const float32 angles[] = {0.2967f, 0.7854f}; // 17 et 45 degres
		for (int32 k = 0; k < 2; ++k) {
			const float32 c = math::NkCos(angles[k]), sn = math::NkSin(angles[k]);
			const float32 cx = 260.f + 150.f * static_cast<float32>(k), cy = 380.f, r = 55.f;
			const NkVec2 corners[4] = {{-r, -r * 0.8f}, {r, -r * 0.8f}, {r, r * 0.8f}, {-r, r * 0.8f}};
			NkVec2 pts[4];
			for (int32 i = 0; i < 4; ++i)
				pts[i] = NkVec2{cx + corners[i].x * c - corners[i].y * sn, cy + corners[i].x * sn + corners[i].y * c};
			const NkVec2 uvs[4] = {{0.f, 0.f}, {1.f, 0.f}, {1.f, 1.f}, {0.f, 1.f}};
			dl.AddImagePolygon(TEX_IMAGE, pts, uvs, 4, NkColor{255, 255, 255, 230});
		}
		// maillage aux couleurs de sommet : la couleur varie le long du span
		const NkVec2 mp[4] = {{560.f, 300.f}, {690.f, 310.f}, {680.f, 450.f}, {570.f, 440.f}};
		const NkVec2 muv[4] = {{0.f, 0.f}, {1.f, 0.f}, {1.f, 1.f}, {0.f, 1.f}};
		const NkColor mc[4] = {{255, 0, 0, 255}, {0, 255, 0, 200}, {0, 0, 255, 255}, {255, 255, 255, 120}};
		const uint32 mi[6] = {0, 1, 2, 0, 2, 3};
		dl.AddMesh(TEX_IMAGE, mp, muv, mc, 4, mi, 6);
		b.target->Clear(renderer::NkColor2D::Black);
		b.backend.Submit(dl, static_cast<uint32>(WIDTH), static_cast<uint32>(HEIGHT));
		b.target->Display();
	}

	/// La render-texture (i3), peinte une fois au debut du banc.
	bool PrepareRT(NkBench &b) {
		if (!b.target->GetRenderer() || !gRT->Create(*b.target->GetRenderer(), 53u, 41u))
			return false;
		gRT->Clear(renderer::NkColor2D{30, 60, 90, 255});
		const renderer::NkVertex tri[6] = {
			{2.f, 2.f, 0.f, 0.f, 255, 40, 0, 255},	  {50.f, 6.f, 0.f, 0.f, 0, 220, 60, 255},
			{20.f, 39.f, 0.f, 0.f, 40, 80, 255, 255}, {30.f, 1.f, 0.f, 0.f, 250, 250, 250, 255},
			{52.f, 40.f, 0.f, 0.f, 120, 0, 160, 255}, {8.f, 30.f, 0.f, 0.f, 255, 200, 0, 180}};
		gRT->Draw(tri, 6u, renderer::NkPrimitiveType::NK_PrimitiveType_Triangles);
		gRT->Display();
		gTexRT->SetGPUId(gRT->GetColorTextureGPUId());
		return gTexRT->IsValid();
	}

	void SceneRT(NkBench &b, int32 /*tour*/) {
		b.target->Clear(renderer::NkColor2D::Black);
		auto quad = [](renderer::NkVertex *v, float32 x, float32 y, float32 w, float32 h, uint8 r, uint8 g, uint8 bl,
					   uint8 a) {
			v[0] = {x, y, 0.f, 0.f, r, g, bl, a};
			v[1] = {x + w, y, 1.f, 0.f, r, g, bl, a};
			v[2] = {x + w, y + h, 1.f, 1.f, r, g, bl, a};
			v[3] = {x, y, 0.f, 0.f, r, g, bl, a};
			v[4] = {x + w, y + h, 1.f, 1.f, r, g, bl, a};
			v[5] = {x, y + h, 0.f, 1.f, r, g, bl, a};
		};
		renderer::NkVertex v[18];
		quad(v, 10.3f, 12.6f, 53.f * 1.9f, 41.f * 1.9f, 255, 255, 255, 255);
		quad(v + 6, 150.f, 20.f, 53.f, 41.f, 210, 160, 255, 200); // 1:1
		// un triangle tourne
		v[12] = {300.f, 30.f, 0.f, 0.f, 255, 255, 255, 255};
		v[13] = {420.f, 70.f, 1.f, 0.f, 255, 255, 255, 255};
		v[14] = {330.f, 160.f, 0.f, 1.f, 255, 255, 255, 255};
		v[15] = {420.f, 70.f, 1.f, 0.f, 200, 255, 255, 255};
		v[16] = {450.f, 190.f, 1.f, 1.f, 255, 200, 255, 255};
		v[17] = {330.f, 160.f, 0.f, 1.f, 255, 255, 200, 255};
		renderer::NkRenderStates st = renderer::NkRenderStates::Default();
		st.texture = gTexRT;
		b.target->Draw(v, 18u, renderer::NkPrimitiveType::NK_PrimitiveType_Triangles, st);
		renderer::NkVertex va[6];
		quad(va, 500.5f, 40.25f, 53.f * 1.37f, 41.f * 1.37f, 255, 255, 255, 160);
		st.blendMode = renderer::NkBlendMode::NK_BlendMode_Add;
		b.target->Draw(va, 6u, renderer::NkPrimitiveType::NK_PrimitiveType_Triangles, st);
		b.target->Display();
	}

	/// Une scene : reference, voie rapide, reference ; rend les octets differents (rapide contre reference), -1 si la
	/// scene est vide ou n'est pas deterministe.
	int32 Judge(NkBench &b, SceneFunction scene, const char *name, int32 round, int32 &worst) {
		SelectPath(PATH_REFERENCE);
		scene(b, round);
		const int32 painted = Read(b, gRef);
		SelectPath(PATH_FAST);
		scene(b, round);
		(void)Read(b, gFast);
		SelectPath(PATH_REFERENCE);
		scene(b, round);
		(void)Read(b, gRef2);
		SelectPath(PATH_FAST);
		int32 worstRef = 0;
		const int32 unstable = Gaps(gRef, gRef2, worstRef);
		const int32 n = Gaps(gRef, gFast, worst);
		if (n != 0 || unstable != 0 || painted < MIN_PAINTED)
			NkPrintfOutput(
				"[bilineaire] %s (tour %d) : %d pixels peints, %d octets differents (pire %d), reference instable "
				"%d\n",
				name, round, painted, n, worst, unstable);
		if (unstable != 0 || painted < MIN_PAINTED)
			return -1;
		return n;
	}

	/// La mesure imprimee : `tours` images, reference, voie rapide et texel le plus proche (la loi d'avant le 23/12) en
	/// alternance ; le meilleur temps de chacune.
	void MeasureScene(NkBench &b, SceneFunction scene, const char *name, int32 rounds) {
		float64 best[3] = {1e9, 1e9, 1e9};
		for (int32 t = 0; t < rounds; ++t)
			for (int32 path = PATH_REFERENCE; path <= PATH_NEAREST; ++path) {
				SelectPath(path);
				NkChrono c;
				scene(b, 0);
				const float64 ms = c.Elapsed().ToSeconds() * 1000.0;
				best[path] = ms < best[path] ? ms : best[path];
			}
		SelectPath(PATH_FAST);
		NkPrintfOutput(
			"[bilineaire] MESURE %s : reference %.2f ms, voie rapide %.2f ms, texel-proche %.2f ms par image "
			"(meilleur de %d, en alternance ; imprime, ne juge pas)\n",
			name, best[PATH_REFERENCE], best[PATH_FAST], best[PATH_NEAREST], rounds);
	}

} // namespace

TEST_CASE(NKCanvasBilinearIdentity, I1_I4_SameBytes) {
	NkBench b;
	ASSERT_TRUE(b.ok);
	// detruits AVANT la fenetre et son dorsal (ordre inverse des declarations)
	renderer::NkRenderTexture rt;
	renderer::NkTexture texRT;
	gRT = &rt;
	gTexRT = &texRT;
	const char *mutation = env::GetEnvVar("NK_SW_MUTATION");
	NkPrintfOutput("[bilineaire] NK_SW_MUTATION=%s\n", mutation ? mutation : "(aucune)");
	for (int32 i = 0; i < 63 && mutation && mutation[i] != 0; ++i) // recopiee : Voie la change puis la remet
		gMutationLaunch[i] = mutation[i];

	// (i1) le texte, 19 tailles
	int32 wrongText = 0, textSizes = 0, worstText = 0, invalid = 0;
	for (float32 px = 11.f; px <= 20.01f; px += 0.5f) {
		NkGuiFont font; // une police neuve par taille, comme test_software_glyphs.cpp
		gFont = &font;
		ASSERT_TRUE(font.LoadEmbedded(NkEmbeddedFontId::NK_EmbeddedFontId_Inter, px));
		ASSERT_TRUE(b.backend.UploadFontGray8(font.TexId(), font.pixels, font.atlasW, font.atlasH));
		gSize = px;
		int32 worst = 0;
		const int32 n = Judge(b, &TextScene, "texte", static_cast<int32>(px * 10.f), worst);
		invalid += n < 0 ? 1 : 0;
		wrongText += n > 0 ? n : 0;
		worstText = worst > worstText ? worst : worstText;
		++textSizes;
		if (px > 19.99f)
			MeasureScene(b, &TextScene, "texte 20 px",
						 60); // la mesure imprimee, tant que la police vit (15 avant 23 h : trop bruite)
		gFont = nullptr;
	}
	NkPrintfOutput("[bilineaire] (i1) texte : %d tailles, %d octets differents (pire %d)\n", textSizes, wrongText,
				   worstText);

	// (i2) les images
	MakeImage();
	ASSERT_TRUE(b.backend.UploadImageRGBA(TEX_IMAGE, gImage, IMG_L, IMG_H));
	int32 worstImages = 0;
	const int32 wrongImages = Judge(b, &SceneImages, "images", 0, worstImages);
	invalid += wrongImages < 0 ? 1 : 0;
	NkPrintfOutput("[bilineaire] (i2) images : %d octets differents (pire %d)\n", wrongImages, worstImages);

	// (i3) la render-texture
	ASSERT_TRUE(PrepareRT(b));
	int32 worstRT = 0;
	const int32 wrongRt = Judge(b, &SceneRT, "render-texture", 0, worstRT);
	invalid += wrongRt < 0 ? 1 : 0;
	NkPrintfOutput("[bilineaire] (i3) render-texture : %d octets differents (pire %d)\n", wrongRt, worstRT);

	// la mesure (imprimee)
	MeasureScene(b, &SceneImages, "images", 60); // (15 avant 23 h : trop bruite sous la charge des compilateurs)

	NkPrintfOutput(
		"[bilineaire] BILAN : texte %d, images %d, render-texture %d octets differents ; %d scene(s) vide(s) ou "
		"instable(s)\n",
		wrongText, wrongImages, wrongRt, invalid);
	texRT.SetGPUId(0u); // la texture n'emprunte que l'identifiant de la render-texture : elle ne le libere pas
	rt.Destroy();
	gRT = nullptr;
	gTexRT = nullptr;
	ASSERT_TRUE(invalid == 0);	   // (i4)
	ASSERT_TRUE(wrongText == 0);   // (i1)
	ASSERT_TRUE(wrongImages == 0); // (i2)
	ASSERT_TRUE(wrongRt == 0);	   // (i3)
}
#else
TEST_CASE(NKCanvasBilinearIdentity, I1_I4_SameBytes) {
	// La fenetre invisible du banc n'est ecrite que pour Windows (NkWindowConfig::noActivate) : ailleurs, rien n'est
	// mesure.
	NkPrintfOutput("[bilineaire] non mesure sur cette plateforme\n");
}
#endif
