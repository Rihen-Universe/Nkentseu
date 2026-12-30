// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file DemoTexturesPBR.cpp
 * @brief LA SCENE QUI CHARGE VRAIMENT DES TEXTURES
 * @details Elle existe pour une raison precise, et c'est une raison de MESURE.
 *
 *          `renderdemo --demo=2` ne charge qu'UN PNG de 256x256 : 1 ms. Mesurer le format
 *          d'actif sur lui aurait donne « le gain est negligeable » — un chiffre juste sur
 *          le mauvais sujet. La charge reelle du moteur, c'est un materiau PBR complet ou
 *          un modele importe : dix cartes, 2048 et 4096 pixels de cote, 55 Mo de disque.
 *          Cette demo charge exactement ça, par le chemin NORMAL du moteur
 *          (`NkTextureLibrary::Load`), et imprime ce que ça a coute.
 *
 *            renderdemo --demo=20                      # cache actif (defaut)
 *            NK_TEX_CACHE=0 renderdemo --demo=20       # sans cache : le « avant »
 *            NK_MAXFRAMES=8 renderdemo --demo=20       # course courte, sortie propre
 *
 *          La ligne « [TexturesPBR] CHARGEMENT » est le chiffre du lot : c'est le meme
 *          binaire, la meme scene, le meme GPU des deux cotes — seul l'interrupteur
 *          change. Les compteurs touches/manques/refus disent POURQUOI le chiffre est ce
 *          qu'il est : un cache sature et un cache jamais consulte ont le meme temps de
 *          service, et sans eux on ne saurait pas lequel on regarde.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "DemoCommon.h"

#include "NKRenderer/Core/NkTextureCache.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"
#include "NKTime/NkChrono.h"

#include <cstdlib> // getenv : NK_TEX_BC1

namespace nkentseu {
	namespace demo {

		namespace {

			struct Carte {
					const char *chemin;
					bool couleur; // sRGB pour l'albedo, lineaire pour les donnees
			};

			// Le corpus reel du depot. Cinq cartes d'un materiau PBR (2048) et
			// cinq d'un modele importe (4096) : c'est ce qu'une scene de Noge
			// charge des qu'elle porte autre chose qu'une couleur unie.
			const Carte kCartes[] = {
				{"Resources/Textures/PBR/rusted_iron/albedo.png", true},
				{"Resources/Textures/PBR/rusted_iron/normal.png", false},
				{"Resources/Textures/PBR/rusted_iron/metallic.png", false},
				{"Resources/Textures/PBR/rusted_iron/roughness.png", false},
				{"Resources/Textures/PBR/rusted_iron/ao.png", false},
				{"Resources/Models/backpack/diffuse.jpg", true},
				{"Resources/Models/backpack/normal.png", false},
				{"Resources/Models/backpack/specular.jpg", false},
				{"Resources/Models/backpack/roughness.jpg", false},
				{"Resources/Models/backpack/ao.jpg", false},
			};
			constexpr int kNbCartes = (int)(sizeof(kCartes) / sizeof(kCartes[0]));

		} // namespace

		struct DemoTexturesPBRState {
				NkTexHandle textures[kNbCartes];
				int chargees = 0;
				float64 msChargement = 0.0;
				nk_uint32 touches = 0, manques = 0, refus = 0;
				float64 msLecture = 0.0, msDecodage = 0.0, msTelev = 0.0;
				nk_uint64 octetsLus = 0;
				bool cacheActif = true;
				bool bc1 = false;
				NkString resume;
				uint32 erreursGpu = 0;
				uint64 vramEstimee = 0;
		};

		bool DemoTexturesPBR_Init(DemoCtx &ctx) {
			auto *st = new DemoTexturesPBRState();
			ctx.userData = st;

			auto *texLib = ctx.renderer->GetTextures();
			if (!texLib) {
				logger.Errorf("[TexturesPBR] TextureLibrary manquant\n");
				delete st;
				ctx.userData = nullptr;
				return false;
			}

			st->cacheActif = NkTextureCache::Active();
			NkTextureCache::RemettreCompteursAZero();

			// NK_TEX_BC1=1 : cuire en BC1. Ce n'est PAS le defaut, et ça ne peut
			// pas l'etre — BC1 est avec perte et sans alpha. Sur une carte de
			// normales il laisse des facettes visibles ; on le demande carte par
			// carte, ou ici pour la mesure.
			{
				const char *v = std::getenv("NK_TEX_BC1");
				st->bc1 = (v && v[0] == '1');
			}

			logger.Info("[TexturesPBR] cache d'actifs : {0}\n", st->cacheActif ? "ACTIF" : "COUPE (NK_TEX_CACHE=0)");
			logger.Info("[TexturesPBR] compression demandee : {0}\n",
						st->bc1 ? "BC1 FORCE (NK_TEX_BC1=1)" : "AUTO — le four regarde chaque image et decide");

			// Le chronometre entoure EXACTEMENT ce qu'on veut mesurer : les dix
			// appels a `Load`. Ni la creation du device, ni la fenetre, ni les
			// shaders — sinon le chiffre melangerait ce que le lot change avec ce
			// qu'il ne touche pas.
			NkChrono c;
			for (int i = 0; i < kNbCartes; ++i) {
				NkLoadOptions opts;
				opts.srgb = kCartes[i].couleur;
				opts.genMipmaps = true;
				if (st->bc1)
					opts.compression = kCartes[i].couleur ? uint32(NK_TexFormatCode_BC1_RGB_SRGB)
														  : uint32(NK_TexFormatCode_BC1_RGB_Unorm);
				st->textures[i] = texLib->Load(NkString(kCartes[i].chemin), opts);
				if (st->textures[i].IsValid())
					++st->chargees;
				else
					logger.Warnf("[TexturesPBR] absente ou illisible : %s\n", kCartes[i].chemin);
			}
			st->msChargement = c.Elapsed().ToMilliseconds();

			st->touches = NkTextureCache::Hits();
			st->manques = NkTextureCache::Manques();
			st->refus = NkTextureCache::Refusal();
			st->msLecture = NkTextureCache::MsRead();
			st->msDecodage = NkTextureCache::MsDecodage();
			st->msTelev = NkTextureCache::MsTeleversement();
			st->octetsLus = NkTextureCache::BytesRead();
			st->resume = NkTextureCache::Resume();
			// 🔴 LE VERDICT DU PILOTE. Le 2026-09-05, vingt-cinq televersements
			// compresses ont ete refuses et le chiffre de chargement s'ameliorait
			// quand meme : les textures restaient noires. Un chargement rapide
			// avec des textures noires est pire qu'un chargement lent.
			if (auto *dev = ctx.renderer->GetDevice())
				st->erreursGpu = dev->GetCompressedUploadErrors();
			st->vramEstimee = texLib->GetEstimatedVRAMBytes();

			logger.Info("[TexturesPBR] CHARGEMENT : {0} ms pour {1}/{2} cartes\n", st->msChargement, st->chargees,
						kNbCartes);
			logger.Info("[TexturesPBR] cache : {0} touche(s), {1} manque(s), {2} refus\n", st->touches, st->manques,
						st->refus);
			logger.Info("[TexturesPBR] VRAM estimee : {0} octets\n", (unsigned long long)st->vramEstimee);
			// Le PARTAGE, sans lequel le total ne designe personne.
			logger.Info("[TexturesPBR] POSTES : lecture {0} ms | decodage {1} ms | televersement {2} ms | {3} o lus\n",
						st->msLecture, st->msDecodage, st->msTelev, (unsigned long long)st->octetsLus);
			logger.Info("[TexturesPBR] {0}\n", st->resume.CStr());
			if (st->erreursGpu > 0)
				logger.Errorf("[TexturesPBR] %u TELEVERSEMENT(S) COMPRESSE(S) REFUSE(S) par le pilote : les textures "
							  "concernees sont NOIRES\n",
							  (unsigned)st->erreursGpu);
			else
				logger.Info("[TexturesPBR] televersement GPU : 0 erreur\n");

			return st->chargees > 0;
		}

		void DemoTexturesPBR_Frame(DemoCtx &ctx, float32 dt) {
			auto *st = (DemoTexturesPBRState *)ctx.userData;
			if (!st)
				return;

			if (!ctx.renderer->BeginFrame())
				return;

			auto *r2d = ctx.renderer->GetRender2D();
			if (r2d) {
				r2d->Begin(ctx.renderer->GetCmd(), ctx.width, ctx.height);
				// Une grille : les dix cartes, vraiment echantillonnees par le
				// GPU. Une texture chargee mais jamais dessinee ne prouverait pas
				// qu'elle est televersable.
				const float32 taille = 160.f;
				const float32 marge = 14.f;
				const int parLigne = 5;
				const float32 largeurTotale = parLigne * taille + (parLigne - 1) * marge;
				const float32 x0 = ((float32)ctx.width - largeurTotale) * 0.5f;
				const float32 y0 = 150.f;
				for (int i = 0; i < kNbCartes; ++i) {
					if (!st->textures[i].IsValid())
						continue;
					const int col = i % parLigne;
					const int lig = i / parLigne;
					NkRectF r = {x0 + col * (taille + marge), y0 + lig * (taille + marge), taille, taille};
					r2d->DrawSprite(r, st->textures[i]);
				}
				r2d->End();
			}

			if (auto *overlay = ctx.renderer->GetOverlay()) {
				overlay->BeginOverlay(ctx.renderer->GetCmd(), ctx.width, ctx.height);
				overlay->DrawStats(ctx.renderer->GetStats());
				overlay->DrawText({20.f, 35.f}, "DemoTexturesPBR — 10 cartes reelles  |  API : %s",
								  NkGraphicsApiName(ctx.api));
				overlay->DrawText({20.f, 55.f}, "cache : %s   demande : %s",
								  st->cacheActif ? "ACTIF" : "COUPE (NK_TEX_CACHE=0)", st->bc1 ? "BC1 force" : "AUTO");
				overlay->DrawText({20.f, 75.f}, "CHARGEMENT : %.1f ms  (%d/%d cartes)", st->msChargement, st->chargees,
								  kNbCartes);
				// LE RESUME, a l'ecran : c'est lui qui dit si le cache a servi.
				overlay->DrawText({20.f, 175.f}, "%s", st->resume.CStr());
				overlay->DrawText({20.f, 195.f}, "televersement GPU : %s",
								  st->erreursGpu == 0 ? "0 erreur"
													  : "REFUS DU PILOTE — textures NOIRES (voir le journal)");
				overlay->DrawText({20.f, 95.f}, "cache : %u touche(s), %u manque(s), %u refus", st->touches,
								  st->manques, st->refus);
				overlay->DrawText({20.f, 115.f}, "VRAM estimee : %.1f Mo", double(st->vramEstimee) / 1048576.0);
				overlay->DrawText({20.f, 135.f}, "postes : lecture %.0f  decodage %.0f  televersement %.0f (ms)",
								  st->msLecture, st->msDecodage, st->msTelev);
				overlay->DrawText({20.f, 155.f}, "FPS : %.0f", dt > 1e-5f ? 1.f / dt : 0.f);
				overlay->EndOverlay();
			}

			ctx.renderer->Present();
			ctx.renderer->EndFrame();
		}

		void DemoTexturesPBR_Shutdown(DemoCtx &ctx) {
			auto *st = (DemoTexturesPBRState *)ctx.userData;
			if (!st)
				return;
			// Le recapitulatif est REIMPRIME a la sortie : sur une course courte
			// (`NK_MAXFRAMES`), la ligne d'init peut etre noyee dans le journal du
			// demarrage, et c'est elle qu'on vient lire.
			logger.Info("[TexturesPBR] === RECAPITULATIF ===\n");
			// ⚠️ On imprime la DECISION du four, pas la demande : « aucune »
			// s'affichait meme quand `AUTO` compressait tout, et c'est ce genre de
			// libelle qui fait croire qu'il ne se passe rien.
			logger.Info("[TexturesPBR] cache {0} | demande {1} | chargement {2} ms | {3} touche(s) {4} "
						"manque(s) {5} refus | VRAM {6} o\n",
						st->cacheActif ? "ACTIF" : "COUPE", st->bc1 ? "BC1 force" : "AUTO", st->msChargement,
						st->touches, st->manques, st->refus, (unsigned long long)st->vramEstimee);
			logger.Info("[TexturesPBR] POSTES : lecture {0} ms | decodage {1} ms | televersement {2} ms | {3} o lus\n",
						st->msLecture, st->msDecodage, st->msTelev, (unsigned long long)st->octetsLus);
			delete st;
			ctx.userData = nullptr;
		}

	} // namespace demo
} // namespace nkentseu
