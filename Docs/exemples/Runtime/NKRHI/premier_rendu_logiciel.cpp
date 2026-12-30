/**
 * @file premier_rendu_logiciel.cpp
 * @brief Exemple de la documentation (NKRHI) : un premier rendu avec le dorsal logiciel, sans fenêtre ni carte graphique.
 * @details On crée le périphérique, une cible de rendu de 8 x 8 pixels et une passe qui l'efface en gris, puis on relit les
 *          pixels dans un tampon que le CPU peut lire. Les mêmes appels servent pour OpenGL, Vulkan, DirectX et Metal : seule
 *          l'API demandée change. Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à
 *          premier_rendu_logiciel.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRHI/Core/NkIDevice.h"
#include "NKRHI/Commands/NkICommandBuffer.h"
#include "NKLogger/NkLog.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkPrint.h"

int main() {
	using namespace nkentseu;

	// Le dorsal annonce sa création dans le journal : on ne garde que les avertissements et les erreurs.
	NkLog::Instance().SetLevel(NkLogLevel::NK_LogLevel_Warn);

	// 1. Le périphérique logiciel, sans fenêtre : la taille suffit.
	const uint32 w = 8, h = 8;
	NkDeviceInitInfo init;
	init.context = NkContextDesc::MakeSoftware(false); // un seul fil de rendu
	init.api = init.context.api;
	init.width = w;
	init.height = h;
	NkIDevice *device = NkDeviceFactory::CreateForApi(NkGraphicsApi::NK_GraphicsApi_Software, init);
	if (!device) {
		NkPrintln("peripherique logiciel : echec");
		return 1;
	}
	NkPrintln("peripherique : {}", NkGraphicsApiName(device->GetApi()));

	// 2. La cible de rendu, la passe qui l'efface (NK_CLEAR par défaut), et le framebuffer qui les relie.
	NkTextureHandle cible = device->CreateTexture(NkTextureDesc::RenderTarget(w, h, NkGPUFormat::NK_GPUFormat_RGBA8_Unorm));
	NkRenderPassDesc passeDesc;
	passeDesc.AddColor(NkAttachmentDesc::Color(NkGPUFormat::NK_GPUFormat_RGBA8_Unorm));
	NkRenderPassHandle passe = device->CreateRenderPass(passeDesc);
	NkFramebufferDesc fbDesc;
	fbDesc.renderPass = passe;
	fbDesc.colorAttachments.PushBack(cible);
	fbDesc.width = w;
	fbDesc.height = h;
	NkFramebufferHandle fb = device->CreateFramebuffer(fbDesc);

	// 3. Le tampon de relecture : 4 octets par pixel, que le CPU peut lire.
	const uint64 octets = (uint64)w * h * 4u;
	NkBufferDesc relectureDesc;
	relectureDesc.sizeBytes = octets;
	relectureDesc.type = NkBufferType::NK_BufferType_Staging;
	relectureDesc.usage = NkResourceUsage::NK_ResourceUsage_Readback;
	NkBufferHandle relecture = device->CreateBuffer(relectureDesc);

	// 4. Les commandes : effacer en gris moyen, puis copier la cible dans le tampon. Rien ne s'exécute encore.
	NkICommandBuffer *cmd = device->CreateCommandBuffer();
	cmd->Begin();
	cmd->SetClearColor(0.5f, 0.5f, 0.5f, 1.f);
	cmd->BeginRenderPass(passe, fb, NkRect2D(0, 0, (int32)w, (int32)h));
	cmd->EndRenderPass();
	NkBufferTextureCopyRegion region;
	region.width = w;
	region.height = h;
	cmd->CopyTextureToBuffer(cible, relecture, region);
	cmd->End();

	// 5. Soumettre, attendre la fin, relire. Le gris est le même dans l'ordre RGBA et dans l'ordre BGRA.
	device->Submit(&cmd, 1);
	device->WaitIdle();
	NkVector<uint8> pixels;
	pixels.Resize((usize)octets);
	const bool lu = device->ReadBuffer(relecture, pixels.Data(), octets);
	uint32 gris = 0;
	for (uint32 i = 0; i < w * h; ++i) {
		const uint8 *p = pixels.Data() + i * 4u;
		if (p[0] == 127u && p[1] == 127u && p[2] == 127u && p[3] == 255u)
			++gris;
	}
	NkPrintln("relecture : {}", lu ? "ok" : "echec");
	NkPrintln("premier pixel : {} {} {} {}", (uint32)pixels[0], (uint32)pixels[1], (uint32)pixels[2],
			  (uint32)pixels[3]);
	NkPrintln("{} pixels sur {} effaces en gris", gris, w * h);

	// 6. Tout rendre, dans l'ordre inverse de la création.
	device->DestroyCommandBuffer(cmd);
	device->DestroyBuffer(relecture);
	device->DestroyFramebuffer(fb);
	device->DestroyRenderPass(passe);
	device->DestroyTexture(cible);
	NkDeviceFactory::Destroy(device);
	return 0;
}
