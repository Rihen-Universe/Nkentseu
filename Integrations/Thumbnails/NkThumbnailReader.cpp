/**
 * @file NkThumbnailReader.cpp
 * @brief Lit un fichier de contenu avec les lecteurs du moteur et le donne au studio (voir l'en-tête).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2027 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "Thumbnails/NkThumbnailReader.h"

#include "NKEditorKit/Formats/NkFormatNkGeo.h"
#include "NKFileSystem/NkFile.h"
#include "NKImage/Codecs/SVG/NkSVGCodec.h"
#include "NKImage/Core/NkImage.h"
#include "NKMath/NkFunctions.h"
#include "NKMemory/NkUniquePtr.h"
#include "NKRenderer/Mesh/NkDAELoader.h"
#include "NKRenderer/Mesh/NkFBXLoader.h"
#include "NKRenderer/Mesh/NkGLTFLoader.h"
#include "NKRenderer/Mesh/NkOBJLoader.h"
#include "NKRenderer/Mesh/NkPLYLoader.h"
#include "NKRenderer/Mesh/NkPrimitiveData.h"
#include "NKRenderer/Mesh/NkSTLLoader.h"
#include "NKRenderer/Mesh/NkUSDALoader.h"
#include "NKSerialization/JSON/NkJSONReader.h"
#include "NKSerialization/NkArchive.h"
#include "NKTexture/NkTexDocument.h"
#include "Thumbnails/NkThumbnailStudio.h"

namespace nkentseu {
	namespace thumbnails {

		namespace {
			/// Une scène plus lourde garde son icône : sa vignette prendrait trop de mémoire.
			constexpr usize kMaxTriangles = 12000000u;
			/// Côté des cartes calculées d'une matière procédurale.
			constexpr int32 kComputedSide = 256;

			NkString Extension(const char *path) {
				NkString p(path != nullptr ? path : "");
				const usize dot = p.RFind('.');
				if (dot == NkString::npos) {
					return NkString();
				}
				NkString e = p.SubStr(dot + 1u);
				e.ToLower();
				return e;
			}

			bool IsOneOf(const NkString &word, const char *const *list, usize count) {
				for (usize i = 0; i < count; ++i) {
					if (word == NkString(list[i])) {
						return true;
					}
				}
				return false;
			}

			/// Le dossier d'un fichier, avec sa barre finale.
			NkString FolderOf(const NkString &path) {
				usize cut = NkString::npos;
				for (usize i = 0; i < path.Size(); ++i) {
					if (path[i] == '/' || path[i] == '\\') {
						cut = i;
					}
				}
				return cut == NkString::npos ? NkString() : path.SubStr(0u, cut + 1u);
			}

			/// Une dépendance, une seule fois.
			void Keep(NkVector<NkString> &sources, const NkString &path) {
				for (usize i = 0; i < sources.Size(); ++i) {
					if (sources[i] == path) {
						return;
					}
				}
				sources.PushBack(path);
			}

			// ─── Les images ────────────────────────────────────────────────────

			uint8 ToByte(float32 v) {
				return static_cast<uint8>(v <= 0.f ? 0.f : (v >= 1.f ? 255.f : v * 255.f + 0.5f));
			}

			/// Le triangle d'image `img` ramené à `size` de côté, posé sur un damier s'il a des trous.
			void Shrink(const NkImage &img, int32 size, NkThumbnailImage &out) {
				const int32 w = img.Width();
				const int32 h = img.Height();
				const int32 side = w > h ? w : h;
				const int32 kept = side > size ? size : side;
				out.width = static_cast<int32>(static_cast<int64>(w) * kept / side);
				out.height = static_cast<int32>(static_cast<int64>(h) * kept / side);
				out.width = out.width > 0 ? out.width : 1;
				out.height = out.height > 0 ? out.height : 1;
				out.rgba.Resize(static_cast<usize>(out.width) * static_cast<usize>(out.height) * 4u);

				const int32 channels = img.Channels();
				const bool isLight = img.Format() == NkImagePixelFormat::NK_ImagePixelFormat_RGBA128_F ||
									 img.Format() == NkImagePixelFormat::NK_ImagePixelFormat_RGB96_F;
				NkVector<float32> reduced; // rouge, vert, bleu multipliés par l'opacité, puis l'opacité
				reduced.Resize(static_cast<usize>(out.width) * static_cast<usize>(out.height) * 4u);
				for (int32 y = 0; y < out.height; ++y) {
					const int32 y0 = static_cast<int32>(static_cast<int64>(y) * h / out.height);
					int32 y1 = static_cast<int32>(static_cast<int64>(y + 1) * h / out.height);
					y1 = y1 > y0 ? y1 : y0 + 1;
					for (int32 x = 0; x < out.width; ++x) {
						const int32 x0 = static_cast<int32>(static_cast<int64>(x) * w / out.width);
						int32 x1 = static_cast<int32>(static_cast<int64>(x + 1) * w / out.width);
						x1 = x1 > x0 ? x1 : x0 + 1;
						float32 sum[4] = {0.f, 0.f, 0.f, 0.f};
						for (int32 j = y0; j < y1; ++j) {
							const uint8 *row = img.Pixels() + static_cast<usize>(j) * static_cast<usize>(img.Stride());
							for (int32 i = x0; i < x1; ++i) {
								float32 c[4] = {0.f, 0.f, 0.f, 1.f};
								if (isLight) {
									const float32 *p =
										reinterpret_cast<const float32 *>(row) + static_cast<usize>(i * channels);
									for (int32 k = 0; k < channels; ++k) {
										c[k] = p[k] > 0.f && p[k] < 1e9f ? p[k] : 0.f; // ni négatif ni invalide
									}
									c[3] = c[3] < 1.f ? c[3] : 1.f;
								} else {
									const uint8 *p = row + static_cast<usize>(i * channels);
									const bool isGray = channels < 3;
									c[0] = static_cast<float32>(p[0]) / 255.f;
									c[1] = isGray ? c[0] : static_cast<float32>(p[1]) / 255.f;
									c[2] = isGray ? c[0] : static_cast<float32>(p[2]) / 255.f;
									if (channels == 2 || channels == 4) {
										c[3] = static_cast<float32>(p[channels - 1]) / 255.f;
									}
								}
								sum[0] += c[0] * c[3];
								sum[1] += c[1] * c[3];
								sum[2] += c[2] * c[3];
								sum[3] += c[3];
							}
						}
						const float32 part = 1.f / (static_cast<float32>(x1 - x0) * static_cast<float32>(y1 - y0));
						float32 *o = reduced.Data() + static_cast<usize>(y * out.width + x) * 4u;
						for (int32 k = 0; k < 4; ++k) {
							o[k] = sum[k] * part;
						}
					}
				}

				// Une image de lumière se ramène à l'écran : sa clarté moyenne (en logarithme) devient un gris moyen.
				const usize count = static_cast<usize>(out.width) * static_cast<usize>(out.height);
				float32 exposure = 1.f;
				if (isLight) {
					float32 sum = 0.f;
					for (usize i = 0; i < count; ++i) {
						const float32 *p = reduced.Data() + i * 4u;
						sum += math::NkLog(0.2126f * p[0] + 0.7152f * p[1] + 0.0722f * p[2] + 1e-4f);
					}
					exposure = 0.20f / math::NkExp(sum / static_cast<float32>(count));
				}
				for (usize i = 0; i < count; ++i) {
					const float32 *p = reduced.Data() + i * 4u;
					const int32 x = static_cast<int32>(i % static_cast<usize>(out.width));
					const int32 y = static_cast<int32>(i / static_cast<usize>(out.width));
					const float32 check = ((x * 16 / kept + y * 16 / kept) & 1) != 0 ? 0.44f : 0.62f;
					uint8 *o = out.rgba.Data() + i * 4u;
					for (int32 k = 0; k < 3; ++k) {
						float32 v = p[k];
						if (isLight) {
							v *= exposure;
							v = NkStudioToSrgb(v * (1.f + v / 16.f) / (1.f + v)); // le blanc à quatre fois le gris
						}
						o[k] = ToByte(v + check * (1.f - p[3]));
					}
					o[3] = 255u;
				}
			}

			bool LoadPicture(const NkString &path, const NkString &extension, int32 size, NkImage &out) {
				if (extension == NkString("svg")) {
					out = NkSVGCodec::DecodeFromFile(path.CStr(), size, 0);
					return out.IsValid();
				}
				return out.Load(path.CStr(), 0) && out.IsValid();
			}

			// ─── Les matières ──────────────────────────────────────────────────

			/// La scène en cours, et ce qu'on a déjà lu pour elle.
			struct Building {
					NkStudioScene scene;
					NkVector<NkString> sources;
					NkString folder; ///< celui du projet, avec sa barre
					NkString beside; ///< celui du fichier montré, avec sa barre
					NkString reason;
					const NkAtomicBool *stop = nullptr;
					NkVector<NkString> materialKeys; ///< les matières lues par leur chemin
					NkVector<int32> materialRanks;

					bool Stopped() const {
						return stop != nullptr && stop->Load();
					}
			};

			/// Ajoute une image à la scène ; -1 si elle ne se lit pas.
			int32 AddPicture(Building &b, const NkImage &raw) {
				if (!raw.IsValid()) {
					return -1;
				}
				const bool isReady = raw.Format() == NkImagePixelFormat::NK_ImagePixelFormat_RGBA32;
				const NkImage converted =
					isReady ? NkImage() : raw.Convert(NkImagePixelFormat::NK_ImagePixelFormat_RGBA32);
				const NkImage &img = isReady ? raw : converted;
				NkStudioTexture t;
				if (!img.IsValid() || !t.Set(img.Pixels(), img.Width(), img.Height(), img.Stride())) {
					return -1;
				}
				b.scene.textures.PushBack(traits::NkMove(t));
				return static_cast<int32>(b.scene.textures.Size()) - 1;
			}

			int32 AddPictureFile(Building &b, const NkString &path) {
				if (path.Empty()) {
					return -1;
				}
				Keep(b.sources, path);
				NkImage img;
				return LoadPicture(path, Extension(path.CStr()), NK_STUDIO_TEXTURE_SIDE, img) ? AddPicture(b, img) : -1;
			}

			/// Un chemin écrit dans un fichier du projet : depuis le projet, sinon depuis le dossier courant.
			NkString Resolve(const Building &b, const NkString &path) {
				const NkString inside = b.folder + path;
				if (!b.folder.Empty() && NkFile::Exists(inside.CStr())) {
					return inside;
				}
				// Un fichier venu d'un autre projet garde ses voisins à côté de lui.
				const NkString neighbor = b.beside + path;
				return !b.beside.Empty() && NkFile::Exists(neighbor.CStr()) ? neighbor : path;
			}

			/// Une carte calculée par NKTexture ; `isColor` la rend en sRGB, l'opacité va dans l'alpha.
			int32 AddComputed(Building &b, const textures::NkTexImage &map, const textures::NkTexImage *opacity,
							  bool isColor) {
				if (!map.Valid()) {
					return -1;
				}
				NkVector<uint8> px;
				const usize count = static_cast<usize>(map.w) * static_cast<usize>(map.h);
				px.Resize(count * 4u);
				const bool hasHoles =
					opacity != nullptr && opacity->Valid() && opacity->w == map.w && opacity->h == map.h;
				for (usize i = 0; i < count; ++i) {
					for (int32 k = 0; k < 3; ++k) {
						const int32 channel = k < map.channels ? k : map.channels - 1;
						const float32 v = map.px[i * static_cast<usize>(map.channels) + static_cast<usize>(channel)];
						px[i * 4u + static_cast<usize>(k)] = ToByte(isColor ? NkStudioToSrgb(v) : v);
					}
					px[i * 4u + 3u] =
						hasHoles ? ToByte(opacity->px[i * static_cast<usize>(opacity->channels)]) : uint8(255);
				}
				NkStudioTexture t;
				if (!t.Set(px.Data(), map.w, map.h, map.w * 4)) {
					return -1;
				}
				b.scene.textures.PushBack(traits::NkMove(t));
				return static_cast<int32>(b.scene.textures.Size()) - 1;
			}

			/// Une matière procédurale, par le texte de son graphe.
			bool ReadProcedural(Building &b, const char *text, NkStudioMaterial &out) {
				memory::NkUniquePtr<textures::NkTexDocument> document = memory::NkMakeUnique<textures::NkTexDocument>();
				memory::NkUniquePtr<textures::NkTexMaps> maps = memory::NkMakeUnique<textures::NkTexMaps>();
				if (!document || !maps || !document->Read(text, &b.reason) ||
					!document->Compute(kComputedSide, *maps, &b.reason)) {
					return false;
				}
				out.color = math::NkVec4f{1.f, 1.f, 1.f, 1.f};
				out.roughness = 1.f;
				out.metallic = 1.f;
				out.colorMap = AddComputed(b, maps->color, &maps->opacity, true);
				out.normalMap = AddComputed(b, maps->normal, nullptr, false);
				out.roughMetalMap = AddComputed(b, maps->orm, nullptr, false);
				out.occlusionMap = out.roughMetalMap;
				if (maps->opacity.Valid()) {
					out.alpha = NkStudioAlpha::NK_StudioAlpha_Mask;
				}
				return out.colorMap >= 0;
			}

			math::NkVec3f ReadTriple(const NkArchive &a, const char *key, math::NkVec3f standard) {
				NkArchive v;
				if (!a.GetObject(key, v) || !v.GetFloat32("x", standard.x)) {
					return standard;
				}
				(void)v.GetFloat32("y", standard.y);
				(void)v.GetFloat32("z", standard.z);
				return standard;
			}

			/// Une matière de l'atelier 3D (.nkmat) : des réglages, et des cartes dont les chemins partent du projet.
			bool ReadWorkshopMaterial(Building &b, const NkString &path, NkStudioMaterial &out) {
				NkArchive a;
				const NkString text = NkFile::ReadAllText(path.CStr());
				if (text.Empty() || !NkJSONReader::ReadArchive(NkStringView(text.CStr(), text.Size()), a, &b.reason)) {
					return false;
				}
				const math::NkVec3f color = ReadTriple(a, "albedo", math::NkVec3f{0.7f, 0.7f, 0.7f});
				float32 opacity = 1.f;
				(void)a.GetFloat32("opacite", opacity);
				out.color = math::NkVec4f{color.x, color.y, color.z, opacity};
				out.roughness = 0.85f;
				(void)a.GetFloat32("rugosite", out.roughness);
				(void)a.GetFloat32("metallique", out.metallic);
				(void)a.GetFloat32("relief", out.normalScale);
				float32 strength = 1.f;
				(void)a.GetFloat32("emissifIntensite", strength);
				const math::NkVec3f light = ReadTriple(a, "emissif", math::NkVec3f{0.f, 0.f, 0.f});
				out.emission = math::NkVec3f{light.x * strength, light.y * strength, light.z * strength};
				if (opacity < 0.99f) {
					out.alpha = NkStudioAlpha::NK_StudioAlpha_Blend;
				}
				NkArchive maps;
				if (a.GetObject("cartes", maps)) {
					NkString name;
					const auto picture = [&](const char *key) {
						// Une carte absente du fichier est un texte vide.
						return maps.GetString(key, name) && !name.Empty() ? AddPictureFile(b, Resolve(b, name)) : -1;
					};
					out.colorMap = picture("c0");
					out.normalMap = picture("c1");
					out.roughMetalMap = picture("c2");
					out.emissionMap = picture("c3");
				}
				return true;
			}

			/// Le nombre suivant d'une ligne de texte.
			float32 NextNumber(const NkString &line, usize &at) {
				while (at < line.Size() && (line[at] == ' ' || line[at] == '\t')) {
					++at;
				}
				const usize start = at;
				while (at < line.Size() && line[at] != ' ' && line[at] != '\t') {
					++at;
				}
				return line.SubStr(start, at - start).ToFloat32();
			}

			/// Le texte d'une ligne après son premier mot, si ce mot est `word`.
			bool After(const NkString &line, const char *word, usize &at) {
				usize n = 0u;
				for (; word[n] != '\0'; ++n) {
					if (n >= line.Size() || line[n] != word[n]) {
						return false;
					}
				}
				at = n;
				return n < line.Size() && (line[n] == ' ' || line[n] == '\t');
			}

			/// Appelle `each` pour chaque ligne, sans ses blancs de début et de fin, jusqu'à ce qu'il rende faux.
			template <typename Each> void Lines(const NkString &text, Each each) {
				usize start = 0u;
				while (start < text.Size()) {
					usize end = start;
					while (end < text.Size() && text[end] != '\n') {
						++end;
					}
					usize a = start;
					usize z = end;
					while (a < z && (text[a] == ' ' || text[a] == '\t')) {
						++a;
					}
					while (z > a && (text[z - 1u] == ' ' || text[z - 1u] == '\t' || text[z - 1u] == '\r')) {
						--z;
					}
					if (z > a && !each(text.SubStr(a, z - a))) {
						return;
					}
					start = end + 1u;
				}
			}

			/// La première matière d'un .mtl, lue comme le fait le lecteur de .obj du moteur.
			bool ReadMtl(Building &b, const NkString &path, NkStudioMaterial &out) {
				int32 count = 0;
				out.roughness = 0.8f;
				Lines(NkFile::ReadAllText(path.CStr()), [&](const NkString &line) {
					usize at = 0u;
					if (After(line, "newmtl", at)) {
						return ++count < 2;
					}
					if (After(line, "Kd", at)) {
						out.color.x = NextNumber(line, at);
						out.color.y = NextNumber(line, at);
						out.color.z = NextNumber(line, at);
					} else if (After(line, "Ke", at)) {
						out.emission.x = NextNumber(line, at);
						out.emission.y = NextNumber(line, at);
						out.emission.z = NextNumber(line, at);
					} else if (After(line, "Ns", at)) {
						const float32 shine = NextNumber(line, at);
						out.roughness =
							math::NkSqrt(2.f / ((shine < 0.f ? 0.f : (shine > 1000.f ? 1000.f : shine)) + 2.f));
					} else if (After(line, "d", at)) {
						out.color.w = NextNumber(line, at);
					} else if (After(line, "Tr", at)) {
						out.color.w = 1.f - NextNumber(line, at);
					} else if (After(line, "map_Kd", at)) {
						out.colorMap = AddPictureFile(b, FolderOf(path) + line.SubStr(at + 1u));
					} else if (After(line, "map_Ke", at)) {
						out.emissionMap = AddPictureFile(b, FolderOf(path) + line.SubStr(at + 1u));
					}
					return true;
				});
				if (out.color.w < 0.99f) {
					out.alpha = NkStudioAlpha::NK_StudioAlpha_Blend;
				}
				if (count == 0) {
					b.reason = NkString("aucune matière dans ce fichier");
				}
				return count > 0;
			}

			/// Lit une matière par son nom de contenu (« nktex:bois », « nktexg:chemin », un fichier) et rend son
			/// rang ; -1 si elle ne se lit pas.
			int32 AddMaterial(Building &b, const NkString &name) {
				for (usize i = 0; i < b.materialKeys.Size(); ++i) {
					if (b.materialKeys[i] == name) {
						return b.materialRanks[i];
					}
				}
				NkStudioMaterial m;
				bool isRead = false;
				if (name.StartsWith("nktex:")) {
					const NkString key = name.SubStr(6u);
					for (uint32 i = 0; i < textures::NkTexPresetCount() && !isRead; ++i) {
						const textures::NkTexPreset &preset = textures::NkTexPresetAt(i);
						isRead = key == NkString(preset.key) && ReadProcedural(b, preset.text, m);
					}
				} else {
					const NkString path = Resolve(b, name.StartsWith("nktexg:") ? name.SubStr(7u) : name);
					const NkString extension = Extension(path.CStr());
					Keep(b.sources, path);
					if (extension == NkString("nktexg")) {
						isRead = ReadProcedural(b, NkFile::ReadAllText(path.CStr()).CStr(), m);
					} else if (extension == NkString("mtl")) {
						isRead = ReadMtl(b, path, m);
					} else if (extension == NkString("nkmat")) {
						isRead = ReadWorkshopMaterial(b, path, m);
					}
				}
				int32 rank = -1;
				if (isRead) {
					rank = static_cast<int32>(b.scene.materials.Size());
					b.scene.materials.PushBack(m);
				}
				b.materialKeys.PushBack(name);
				b.materialRanks.PushBack(rank);
				return rank;
			}

			// ─── Les modèles ───────────────────────────────────────────────────

			/// Les fichiers à côté d'un modèle : géométrie, matières, images.
			void KeepNeighbors(Building &b, const NkString &path, const NkString &extension,
							   const renderer::NkGLTFMeshData &data) {
				const NkString folder = FolderOf(path);
				for (usize i = 0; i < data.images.Size(); ++i) {
					const NkString &uri = data.images[i].uri;
					if (!uri.Empty() && !uri.StartsWith("data:") && NkFile::Exists((folder + uri).CStr())) {
						Keep(b.sources, folder + uri);
					}
				}
				if (extension == NkString("gltf")) {
					// Les « "uri": "…" » du texte : le .bin n'apparaît nulle part ailleurs.
					const NkString text = NkFile::ReadAllText(path.CStr());
					usize at = text.Find("\"uri\"");
					while (at != NkString::npos) {
						const usize open = text.Find('"', text.Find(':', at));
						const usize close = open == NkString::npos ? open : text.Find('"', open + 1u);
						if (close == NkString::npos) {
							break;
						}
						if (close - open < 1024u) { // plus long : des données, pas un nom
							const NkString neighbor = folder + text.SubStr(open + 1u, close - open - 1u);
							if (NkFile::Exists(neighbor.CStr())) {
								Keep(b.sources, neighbor);
							}
						}
						at = text.Find("\"uri\"", close);
					}
				} else if (extension == NkString("obj")) {
					Lines(NkFile::ReadAllText(path.CStr()), [&](const NkString &line) {
						usize at = 0u;
						if (After(line, "mtllib", at)) {
							Keep(b.sources, folder + line.SubStr(at + 1u));
						}
						// Le nom du .mtl précède la géométrie.
						return !After(line, "f", at);
					});
				}
			}

			bool ReadModel(const NkString &path, const NkString &extension, renderer::NkGLTFMeshData &data) {
				if (extension == NkString("gltf") || extension == NkString("glb")) {
					return renderer::LoadGLTF(path, data);
				}
				if (extension == NkString("obj")) {
					return renderer::LoadOBJ(path, data);
				}
				if (extension == NkString("stl")) {
					return renderer::LoadSTL(path, data);
				}
				if (extension == NkString("ply")) {
					return renderer::LoadPLY(path, data);
				}
				if (extension == NkString("fbx")) {
					return renderer::LoadFBX(path, data);
				}
				if (extension == NkString("dae")) {
					return renderer::LoadDAE(path, data);
				}
				return renderer::LoadUSDA(path, data);
			}

			/// Les matières d'un modèle ; rend le rang de la première.
			int32 AddModelMaterials(Building &b, const renderer::NkGLTFMeshData &data) {
				const int32 first = static_cast<int32>(b.scene.materials.Size());
				NkVector<int32> ranks;
				ranks.Resize(data.images.Size(), -2);
				const auto picture = [&](int32 image) {
					// Chaque image se réduit une seule fois, et seulement si une matière la montre.
					if (image < 0 || image >= static_cast<int32>(data.images.Size())) {
						return -1;
					}
					int32 &rank = ranks[static_cast<usize>(image)];
					if (rank == -2) {
						rank = AddPicture(b, data.images[static_cast<usize>(image)].decoded);
					}
					return rank;
				};
				for (usize i = 0; i < data.materials.Size(); ++i) {
					const renderer::NkGLTFMaterial &from = data.materials[i];
					NkStudioMaterial m;
					m.color = from.baseColorFactor;
					m.metallic = from.metallicFactor;
					m.roughness = from.roughnessFactor;
					m.emission = math::NkVec3f{from.emissiveFactor.x * from.emissiveStrength,
											   from.emissiveFactor.y * from.emissiveStrength,
											   from.emissiveFactor.z * from.emissiveStrength};
					m.normalScale = from.normalScale;
					m.alphaCutoff = from.alphaCutoff;
					if (from.alphaMode == 1) {
						m.alpha = NkStudioAlpha::NK_StudioAlpha_Mask;
					} else if (from.alphaMode == 2) {
						m.alpha = NkStudioAlpha::NK_StudioAlpha_Blend;
					}
					m.colorMap = picture(from.baseColorImage);
					m.roughMetalMap = picture(from.metallicRoughnessImage);
					m.normalMap = picture(from.normalImage);
					m.emissionMap = picture(from.emissiveImage);
					m.occlusionMap = picture(from.occlusionImage);
					b.scene.materials.PushBack(m);
				}
				return first;
			}

			math::NkVec3f Turned(const math::NkMat4f &m, math::NkVec3f v, float32 w) {
				const math::NkVec4f r = m * math::NkVec4f{v.x, v.y, v.z, w};
				return math::NkVec3f{r.x, r.y, r.z};
			}

			NkStudioVertex VertexOf(const renderer::NkVertex3D &v, const math::NkMat4f &place, float32 tiles) {
				NkStudioVertex s;
				s.position = Turned(place, v.pos, 1.f);
				s.normal = Turned(place, v.normal, 0.f);
				s.uv = math::NkVec2f{v.uv.x * tiles, v.uv.y * tiles};
				const auto channel = [&](int32 shift) {
					return static_cast<float32>((v.color >> shift) & 255u) / 255.f;
				};
				s.color = math::NkVec4f{channel(0), channel(8), channel(16), channel(24)};
				return s;
			}

			/// Pose un modèle lu dans la scène : au repos, dans la pose du fichier, chaque partie à sa place.
			/// `material` remplace les matières du fichier ; -1 les garde.
			void AddModel(Building &b, const renderer::NkGLTFMeshData &data, const math::NkMat4f &place, int32 material,
						  float32 tiles) {
				const int32 firstMaterial = material < 0 ? AddModelMaterials(b, data) : 0;
				NkVector<math::NkMat4f> bones;
				const bool hasBones = data.isSkinned && data.skinnedVertices.Size() == data.vertices.Size() &&
									  renderer::EvaluateGLTFPose(data, -1, 0.f, bones) && !bones.Empty();
				const usize base = b.scene.vertices.Size();
				b.scene.vertices.Resize(base + data.vertices.Size());
				NkVector<uint8> done;
				done.Resize(data.vertices.Size(), uint8(0));

				const auto add = [&](usize part, usize from, usize count, usize shift) {
					// Une partie tenue par des os, une partie posée par son nœud, ou une partie déjà en place.
					const bool isSkinned =
						hasBones && (part >= data.subMeshSkinned.Size() || data.subMeshSkinned[part] != 0u);
					const int32 node = part < data.subMeshNode.Size() ? data.subMeshNode[part] : -1;
					const bool isLoose = !isSkinned && part < data.subMeshBaked.Size() &&
										 data.subMeshBaked[part] == 0u && node >= 0 &&
										 static_cast<usize>(node) < data.nodeWorld.Size();
					const math::NkMat4f whole = isLoose ? place * data.nodeWorld[static_cast<usize>(node)] : place;
					NkStudioTriangle t;
					t.material = material;
					if (material < 0) {
						const int32 own = part < data.subMeshMaterial.Size() ? data.subMeshMaterial[part] : -1;
						const bool isKnown = own >= 0 && own < static_cast<int32>(data.materials.Size());
						t.material = isKnown ? firstMaterial + own : -1;
					}
					for (usize i = from; i + 2u < from + count && i + 2u < data.indices.Size(); i += 3u) {
						bool isWhole = true;
						for (usize k = 0; k < 3u; ++k) {
							const usize v = static_cast<usize>(data.indices[i + k]) + shift;
							if (v >= data.vertices.Size()) {
								isWhole = false;
								break;
							}
							t.corner[k] = static_cast<uint32>(base + v);
							if (done[v] != 0u) {
								continue;
							}
							done[v] = 1u;
							NkStudioVertex &out = b.scene.vertices[base + v];
							if (!isSkinned) {
								out = VertexOf(data.vertices[v], whole, tiles);
								continue;
							}
							const renderer::NkVertexSkinned &s = data.skinnedVertices[v];
							out = VertexOf(s, math::NkMat4f::Identity(), tiles);
							math::NkVec3f at{0.f, 0.f, 0.f};
							math::NkVec3f normal{0.f, 0.f, 0.f};
							float32 total = 0.f;
							for (int32 j = 0; j < 4; ++j) {
								const int32 bone = static_cast<int32>(s.boneIdx[j] + 0.5f);
								const float32 weight = s.boneWeight[j];
								if (!(weight > 0.f) || bone < 0 || static_cast<usize>(bone) >= bones.Size()) {
									continue;
								}
								const math::NkVec3f p = Turned(bones[static_cast<usize>(bone)], s.pos, 1.f);
								const math::NkVec3f n = Turned(bones[static_cast<usize>(bone)], s.normal, 0.f);
								at = math::NkVec3f{at.x + p.x * weight, at.y + p.y * weight, at.z + p.z * weight};
								normal = math::NkVec3f{normal.x + n.x * weight, normal.y + n.y * weight,
													   normal.z + n.z * weight};
								total += weight;
							}
							if (total > 1e-6f) {
								const float32 k1 = 1.f / total;
								out.position = math::NkVec3f{at.x * k1, at.y * k1, at.z * k1};
								out.normal = normal;
							}
							out.position = Turned(place, out.position, 1.f);
							out.normal = Turned(place, out.normal, 0.f);
						}
						if (isWhole) {
							b.scene.triangles.PushBack(t);
						}
					}
				};
				if (data.subMeshes.Empty()) {
					add(0u, 0u, data.indices.Size(), 0u);
				}
				for (usize i = 0; i < data.subMeshes.Size(); ++i) {
					const renderer::NkSubMesh &part = data.subMeshes[i];
					if (part.visible) {
						add(i, part.firstIndex, part.indexCount, part.baseVertex);
					}
				}
			}

			/// Lit un modèle ou une forme de base (« primitive:cube »).
			bool LoadModel(Building &b, const NkString &name, renderer::NkGLTFMeshData &data) {
				if (name.StartsWith("primitive:")) {
					return renderer::NkBuildPrimitiveData(name.CStr() + 10, data.vertices, data.indices);
				}
				const NkString path = Resolve(b, name);
				const NkString extension = Extension(path.CStr());
				if (NkThumbnailKindOf(path.CStr()) != NkThumbnailKind::NK_ThumbnailKind_Model) {
					return false;
				}
				Keep(b.sources, path);
				const bool isRead =
					ReadModel(path, extension, data) && !data.vertices.Empty() && data.indices.Size() > 2u;
				KeepNeighbors(b, path, extension, data);
				return isRead;
			}

			// ─── Les scènes ────────────────────────────────────────────────────

			/// La place d'une entité dans son parent.
			math::NkMat4f PlaceOf(const NkArchive &entity) {
				math::NkVec3f p{0.f, 0.f, 0.f};
				math::NkVec3f s{1.f, 1.f, 1.f};
				float32 q[4] = {0.f, 0.f, 0.f, 1.f};
				NkArchive t;
				if (entity.GetObject("NkTransform", t)) {
					(void)t.GetFloat32("position_x", p.x);
					(void)t.GetFloat32("position_y", p.y);
					(void)t.GetFloat32("position_z", p.z);
					(void)t.GetFloat32("rotation_x", q[0]);
					(void)t.GetFloat32("rotation_y", q[1]);
					(void)t.GetFloat32("rotation_z", q[2]);
					(void)t.GetFloat32("rotation_w", q[3]);
					(void)t.GetFloat32("scale_x", s.x);
					(void)t.GetFloat32("scale_y", s.y);
					(void)t.GetFloat32("scale_z", s.z);
				}
				const float32 xx = q[0] * q[0];
				const float32 yy = q[1] * q[1];
				const float32 zz = q[2] * q[2];
				const float32 xy = q[0] * q[1];
				const float32 xz = q[0] * q[2];
				const float32 yz = q[1] * q[2];
				const float32 wx = q[3] * q[0];
				const float32 wy = q[3] * q[1];
				const float32 wz = q[3] * q[2];
				return math::NkMat4f(
					math::NkVec4f{s.x * (1.f - 2.f * (yy + zz)), s.x * 2.f * (xy + wz), s.x * 2.f * (xz - wy), 0.f},
					math::NkVec4f{s.y * 2.f * (xy - wz), s.y * (1.f - 2.f * (xx + zz)), s.y * 2.f * (yz + wx), 0.f},
					math::NkVec4f{s.z * 2.f * (xz + wy), s.z * 2.f * (yz - wx), s.z * (1.f - 2.f * (xx + yy)), 0.f},
					math::NkVec4f{p.x, p.y, p.z, 1.f});
			}

			/// La forme de base d'un nœud de l'atelier (« nature », « sousType » et leurs réglages) ; faux si ce nœud
			/// n'est pas un maillage.
			bool BuildShape(const NkArchive &node, renderer::NkGLTFMeshData &data) {
				int32 nature = 0;
				int32 kind = 0;
				int32 segments = 32;
				int32 rings = 16;
				float32 thickness = 0.15f;
				(void)node.GetInt32("nature", nature);
				(void)node.GetInt32("sousType", kind);
				NkArchive shape;
				if (node.GetObject("creation", shape)) {
					(void)shape.GetInt32("segments", segments);
					(void)shape.GetInt32("anneaux", rings);
					(void)shape.GetFloat32("aux", thickness);
				}
				const uint32 around = static_cast<uint32>(segments < 3 ? 3 : (segments > 128 ? 128 : segments));
				const uint32 up = static_cast<uint32>(rings < 2 ? 2 : (rings > 64 ? 64 : rings));
				if (nature == 1 && kind == 1) {
					const uint32 cuts = static_cast<uint32>(segments < 1 ? 1 : (segments > 5 ? 5 : segments));
					renderer::NkBuildIcosphereData(cuts, data.vertices, data.indices);
				} else if (nature == 1 && kind == 2) {
					renderer::NkBuildTorusData(around, up, thickness, data.vertices, data.indices);
				} else if (nature == 1 && kind == 3) {
					renderer::NkBuildCapsuleData(around, up, data.vertices, data.indices);
				} else if (nature == 1) {
					renderer::NkBuildSphereData(up, around, data.vertices, data.indices);
				} else if (nature == 2 && kind == 1) {
					renderer::NkBuildCylinderData(around, data.vertices, data.indices);
				} else if (nature == 2 && kind == 2) {
					renderer::NkBuildConeData(around, data.vertices, data.indices);
				} else if (nature == 2) {
					return renderer::NkBuildPrimitiveData("cube", data.vertices, data.indices);
				} else if (nature == 3 && kind != 3) { // 3 : le plan infini, qui écraserait tout le reste
					renderer::NkBuildPlaneData(data.vertices, data.indices);
				}
				return data.indices.Size() > 2u;
			}

			/// La géométrie propre d'un nœud, dans le .nkgeo du même nom ; faux si elle manque ou ne se lit pas.
			bool ReadOwnGeometry(const editorkit::NkGeoFile &geometry, int32 rank, renderer::NkGLTFMeshData &data) {
				const editorkit::NkGeoEntry *entry = editorkit::NkGeoFind(geometry, rank);
				if (entry == nullptr || entry->stride < editorkit::kNkGeoMinStride ||
					entry->icount > kMaxTriangles * 3u) {
					return false;
				}
				const uint8 *from = geometry.bytes.Data() + entry->vOff;
				data.vertices.Resize(entry->vcount);
				for (uint32 i = 0; i < entry->vcount; ++i, from += entry->stride) {
					renderer::NkVertex3D v{};
					v.color = 0xFFFFFFFFu;
					if (entry->stride == sizeof(renderer::NkVertex3D)) {
						memory::NkMemCopy(&v, from, sizeof(v));
					} else {
						memory::NkMemCopy(&v.pos, from + editorkit::kNkGeoPosition, sizeof(v.pos));
						memory::NkMemCopy(&v.normal, from + editorkit::kNkGeoNormal, sizeof(v.normal));
						memory::NkMemCopy(&v.uv, from + editorkit::kNkGeoUV, sizeof(v.uv));
					}
					data.vertices[i] = v;
				}
				data.indices.Resize(entry->icount);
				memory::NkMemCopy(data.indices.Data(), geometry.bytes.Data() + entry->iOff,
								  static_cast<usize>(entry->icount) * sizeof(uint32));
				return data.indices.Size() > 2u;
			}

			/// (02/01/2027) Les nœuds d'un modèle (.nkmesh) ou d'une scène de l'atelier. Chaque nœud porte sa place
			/// dans le monde : ses parents ne se composent pas.
			bool AddWorkshop(Building &b, const NkString &path, const NkArchive &file) {
				NkVector<NkArchive> nodes;
				if (!file.GetObjectArray("noeuds", nodes)) {
					b.reason = NkString("aucun nœud dans ce fichier");
					return false;
				}
				const usize dot = path.RFind('.');
				const NkString beside = path.SubStr(0u, dot) + ".nkgeo";
				editorkit::NkGeoFile geometry;
				NkString trouble;
				if (NkFile::Exists(beside.CStr())) {
					Keep(b.sources, beside);
					(void)editorkit::NkGeoReadFile(beside.CStr(), geometry, &trouble);
				}
				usize missing = 0u;
				for (usize i = 0; i < nodes.Size(); ++i) {
					if (b.Stopped()) {
						return false;
					}
					const NkArchive &node = nodes[i];
					nk_bool isHidden = false;
					nk_bool isLeftOut = false;
					nk_bool isOwn = false;
					(void)node.GetBool("masque", isHidden);
					(void)node.GetBool("horsRendu", isLeftOut);
					(void)node.GetBool("geometriePropre", isOwn);
					if (isHidden || isLeftOut) {
						continue;
					}
					memory::NkUniquePtr<renderer::NkGLTFMeshData> data =
						memory::NkMakeUnique<renderer::NkGLTFMeshData>();
					// Une géométrie propre qui manque ne se remplace pas par un cube : ce serait montrer autre chose.
					const bool isReady = data && (isOwn ? ReadOwnGeometry(geometry, static_cast<int32>(i), *data)
														: BuildShape(node, *data));
					if (!isReady) {
						missing += isOwn ? 1u : 0u;
						continue;
					}
					if (b.scene.triangles.Size() + data->indices.Size() / 3u > kMaxTriangles) {
						b.reason = NkString("modèle trop lourd");
						return false;
					}
					const math::NkVec3f at = ReadTriple(node, "position", math::NkVec3f{0.f, 0.f, 0.f});
					const math::NkVec3f turn = ReadTriple(node, "rotation", math::NkVec3f{0.f, 0.f, 0.f});
					const math::NkVec3f scale = ReadTriple(node, "echelle", math::NkVec3f{1.f, 1.f, 1.f});
					const math::NkMat4f place =
						math::NkMat4f::Translate(at) * math::NkMat4f::RotationZ(math::NkAngle(turn.z)) *
						math::NkMat4f::RotationY(math::NkAngle(turn.y)) *
						math::NkMat4f::RotationX(math::NkAngle(turn.x)) * math::NkMat4f::Scale(scale);
					NkString material;
					(void)node.GetString("materiau", material);
					AddModel(b, *data, place, material.Empty() ? -1 : AddMaterial(b, material), 1.f);
				}
				if (b.scene.triangles.Empty() && missing > 0u) {
					b.reason = trouble.Empty() ? NkString("son fichier .nkgeo manque") : trouble;
				} else {
					b.reason.Clear();
				}
				return !b.scene.triangles.Empty();
			}

			/// Un .nkmesh de l'atelier.
			bool AddWorkshopModel(Building &b, const NkString &path) {
				NkArchive file;
				const NkString text = NkFile::ReadAllText(path.CStr());
				return !text.Empty() &&
					   NkJSONReader::ReadArchive(NkStringView(text.CStr(), text.Size()), file, &b.reason) &&
					   AddWorkshop(b, path, file);
			}

			/// Les maillages posés d'une scène, chacun à sa place et dans sa matière.
			bool AddScene(Building &b, const NkString &path) {
				NkArchive file;
				const NkString text = NkFile::ReadAllText(path.CStr());
				if (text.Empty()) {
					b.reason = NkString("fichier vide ou illisible");
					return false;
				}
				if (!NkJSONReader::ReadArchive(NkStringView(text.CStr(), text.Size()), file, &b.reason)) {
					return false;
				}
				if (file.Has("noeuds")) { // une scène de l'atelier
					return AddWorkshop(b, path, file);
				}

				struct Entity {
						const NkArchive *data = nullptr;
						int64 index = -1;
						int64 parent = -1;
						math::NkMat4f place;
				};

				NkVector<Entity> entities;
				for (usize i = 0; i < file.Entries().Size(); ++i) {
					const NkArchiveEntry &entry = file.Entries()[i];
					if (entry.key.StartsWith("entity_") && entry.node.object != nullptr) {
						Entity e;
						e.data = entry.node.object;
						(void)e.data->GetInt64("id_index", e.index);
						(void)e.data->GetInt64("parent_index", e.parent);
						e.place = PlaceOf(*e.data);
						entities.PushBack(e);
					}
				}
				NkVector<NkString> names; // chaque modèle ne se lit qu'une fois
				NkVector<memory::NkUniquePtr<renderer::NkGLTFMeshData>> models;
				for (usize i = 0; i < entities.Size(); ++i) {
					if (b.Stopped()) {
						return false;
					}
					NkArchive mesh;
					NkString name;
					nk_bool isVisible = true;
					if (!entities[i].data->GetObject("NkMeshComponent", mesh) || !mesh.GetString("meshPath", name) ||
						name.Empty() || (mesh.GetBool("visible", isVisible) && !isVisible)) {
						continue;
					}
					usize model = 0u;
					while (model < names.Size() && !(names[model] == name)) {
						++model;
					}
					if (model == names.Size()) {
						names.PushBack(name);
						models.PushBack(memory::NkMakeUnique<renderer::NkGLTFMeshData>());
						if (models[model] && !LoadModel(b, name, *models[model])) {
							models[model]->vertices.Clear();
						}
					}
					if (!models[model] || models[model]->vertices.Empty() ||
						b.scene.triangles.Size() + models[model]->indices.Size() / 3u > kMaxTriangles) {
						continue;
					}
					math::NkMat4f place = entities[i].place;
					int64 parent = entities[i].parent;
					for (int32 up = 0; parent >= 0 && up < 64; ++up) {
						usize k = 0u;
						while (k < entities.Size() && entities[k].index != parent) {
							++k;
						}
						if (k == entities.Size()) {
							break;
						}
						place = entities[k].place * place;
						parent = entities[k].parent;
					}
					int32 material = -1;
					float32 tiles = 1.f;
					NkArchive slots;
					NkArchive slot;
					if (entities[i].data->GetObject("NkMaterialComponent", slots) && slots.GetObject("slot_0", slot)) {
						NkString key;
						(void)slot.GetString("materialPath", key);
						const usize cut = key.RFind('#'); // « nktex:bois#4 » : quatre tuiles
						if (cut != NkString::npos) {
							tiles = key.SubStr(cut + 1u).ToFloat32(1.f);
							key = key.SubStr(0u, cut);
						}
						if (!key.Empty() && !key.StartsWith("modele:")) {
							material = AddMaterial(b, key);
						}
						if (key.Empty() || (material < 0 && !key.StartsWith("modele:"))) {
							NkStudioMaterial m;
							(void)slot.GetFloat32("albedo_r", m.color.x);
							(void)slot.GetFloat32("albedo_g", m.color.y);
							(void)slot.GetFloat32("albedo_b", m.color.z);
							(void)slot.GetFloat32("albedo_a", m.color.w);
							(void)slot.GetFloat32("metallic", m.metallic);
							(void)slot.GetFloat32("roughness", m.roughness);
							m.alpha = m.color.w < 0.99f ? NkStudioAlpha::NK_StudioAlpha_Blend
														: NkStudioAlpha::NK_StudioAlpha_Opaque;
							material = static_cast<int32>(b.scene.materials.Size());
							b.scene.materials.PushBack(m);
						}
					}
					AddModel(b, *models[model], place, material, tiles);
				}
				b.reason.Clear(); // sans maillage, la scène garde son icône : ce n'est pas une panne
				return !b.scene.triangles.Empty();
			}

		} // namespace

		NkThumbnailKind NkThumbnailKindOf(const char *path) {
			static const char *const images[] = {"png", "jpg", "jpeg", "tga", "bmp", "hdr", "exr",
												 "gif", "svg", "webp", "qoi", "ico", "ppm"};
			static const char *const materials[] = {"nktexg", "nkmat", "mtl"};
			static const char *const models[] = {"gltf", "glb", "obj",	"stl", "ply",
												 "fbx",	 "dae", "usda", "usd", "nkmesh"};
			static const char *const scenes[] = {"nkscene", "nkprefab"};
			const NkString e = Extension(path);
			if (IsOneOf(e, images, 13u)) {
				return NkThumbnailKind::NK_ThumbnailKind_Image;
			}
			if (IsOneOf(e, materials, 3u)) {
				return NkThumbnailKind::NK_ThumbnailKind_Material;
			}
			if (IsOneOf(e, models, 10u)) {
				return NkThumbnailKind::NK_ThumbnailKind_Model;
			}
			return IsOneOf(e, scenes, 2u) ? NkThumbnailKind::NK_ThumbnailKind_Scene
										  : NkThumbnailKind::NK_ThumbnailKind_None;
		}

		bool NkThumbnailMake(const char *path, const char *folder, int32 size, const NkAtomicBool *stop,
							 NkThumbnailResult &out) {
			out = NkThumbnailResult();
			const NkThumbnailKind kind = NkThumbnailKindOf(path);
			if (kind == NkThumbnailKind::NK_ThumbnailKind_None) {
				return false;
			}
			const NkString file(path);
			if (kind == NkThumbnailKind::NK_ThumbnailKind_Image) {
				NkImage img;
				if (!LoadPicture(file, Extension(path), size, img) || img.Width() <= 0 || img.Height() <= 0) {
					out.reason = NkString("image illisible");
					return false;
				}
				Shrink(img, size, out.image);
				return true;
			}
			memory::NkUniquePtr<Building> b = memory::NkMakeUnique<Building>();
			if (!b) {
				out.reason = NkString("mémoire insuffisante");
				return false;
			}
			b->stop = stop;
			b->folder = NkString(folder != nullptr ? folder : "");
			if (!b->folder.Empty() && !b->folder.EndsWith("/")) {
				b->folder = b->folder + "/";
			}
			b->beside = FolderOf(file);
			NkStudioView view;
			view.size = size;
			bool isReady = false;
			if (kind == NkThumbnailKind::NK_ThumbnailKind_Material) {
				const int32 material = AddMaterial(*b, file);
				isReady = material >= 0;
				NkStudioAddSphere(b->scene, material);
				// La boule du navigateur : de face, à peine vue d'en haut.
				view.turn = 0.f;
				view.height = 8.f;
				view.groundShadow = false;
			} else if (Extension(path) == NkString("nkmesh")) {
				isReady = AddWorkshopModel(*b, file);
			} else if (kind == NkThumbnailKind::NK_ThumbnailKind_Model) {
				memory::NkUniquePtr<renderer::NkGLTFMeshData> data = memory::NkMakeUnique<renderer::NkGLTFMeshData>();
				isReady = data && LoadModel(*b, file, *data) && data->indices.Size() / 3u <= kMaxTriangles;
				if (isReady) {
					AddModel(*b, *data, math::NkMat4f::Identity(), -1, 1.f);
				} else {
					b->reason = NkString("modèle illisible ou trop lourd");
				}
			} else {
				isReady = AddScene(*b, file);
				view.height = 30.f;
			}
			if (isReady && !NkStudioDraw(b->scene, view, stop, out.image.rgba)) {
				isReady = false;
				b->reason = NkString(b->Stopped() ? "" : "rien à montrer");
			}
			out.image.width = isReady ? size : 0;
			out.image.height = out.image.width;
			// Le fichier lui-même est déjà suivi par l'appelant.
			for (usize i = 0; i < b->sources.Size(); ++i) {
				if (!(b->sources[i] == file)) {
					out.sources.PushBack(b->sources[i]);
				}
			}
			out.reason = b->reason;
			return isReady;
		}

	} // namespace thumbnails
} // namespace nkentseu
