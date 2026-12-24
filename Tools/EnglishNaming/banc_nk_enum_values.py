# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
"""
Banc de nk_enum_values.py : la règle des valeurs d'énumération (CONVENTIONS_CODE.md § 5.1).

Trois familles de cas, sans compilateur :
  - les propositions : chaque forme d'origine (PascalCase, UPPER_SNAKE, NK_XXX, NK_<TYPE>_XXX,
    kXxx) donne le nom attendu, sigles compris ;
  - la conformité : une valeur conforme ne bouge pas, une valeur fautive est refusée ;
  - l'idempotence : toute proposition est conforme.

Usage : banc_nk_enum_values.py [--tool chemin/nk_enum_values.py]   (rend 0 si tout passe)
Contre-épreuve : une copie mutée de l'outil, passée par --tool, doit faire échouer le banc.
"""

import argparse
import importlib.util
import os
import sys

# (type, [valeurs], {ancienne: nouvelle attendue})
PROPOSALS = [
    ("NkSocketDir", ["Input", "Output"], {"Input": "NK_SocketDir_Input", "Output": "NK_SocketDir_Output"}),
    ("NkKeyType", ["LeftShift", "F1", "Value0"],
     {"LeftShift": "NK_KeyType_Left_Shift", "F1": "NK_KeyType_F1", "Value0": "NK_KeyType_Value_0"}),
    ("NkEncodingType", ["NK_ASCII", "NK_UTF8", "NK_UTF16"],
     {"NK_ASCII": "NK_EncodingType_ASCII", "NK_UTF8": "NK_EncodingType_UTF8", "NK_UTF16": "NK_EncodingType_UTF16"}),
    ("NkGraphicsApi", ["OpenGL", "DX11", "DX12", "Vulkan", "Metal", "WebGPU", "OpenGLES"],
     {"OpenGL": "NK_GraphicsApi_OpenGL", "DX11": "NK_GraphicsApi_DX11", "DX12": "NK_GraphicsApi_DX12",
      "Vulkan": "NK_GraphicsApi_Vulkan", "Metal": "NK_GraphicsApi_Metal", "WebGPU": "NK_GraphicsApi_WebGPU",
      "OpenGLES": "NK_GraphicsApi_OpenGLES"}),
    ("NkExrCompression", ["Rle", "Zips", "Piz", "Pxr24", "B44", "B44A", "Dwaa"],
     {"Rle": "NK_ExrCompression_RLE", "Zips": "NK_ExrCompression_ZIPS", "Piz": "NK_ExrCompression_PIZ",
      "Pxr24": "NK_ExrCompression_PXR24", "B44": "NK_ExrCompression_B44", "B44A": "NK_ExrCompression_B44A",
      "Dwaa": "NK_ExrCompression_DWAA"}),
    ("NkImageFormat", ["Ppm", "Qoi", "Ico", "Exr"],
     {"Ppm": "NK_ImageFormat_PPM", "Qoi": "NK_ImageFormat_QOI", "Ico": "NK_ImageFormat_ICO",
      "Exr": "NK_ImageFormat_EXR"}),
    ("NkPropertyKind", ["Vec2", "MAT4", "Int32", "BBone"],
     {"Vec2": "NK_PropertyKind_Vec2", "MAT4": "NK_PropertyKind_Mat4", "Int32": "NK_PropertyKind_Int32",
      "BBone": "NK_PropertyKind_BBone"}),
    ("NkEncodingType", ["NK_UTF16LE", "NK_UTF32BE"],
     {"NK_UTF16LE": "NK_EncodingType_UTF16_LE", "NK_UTF32BE": "NK_EncodingType_UTF32_BE"}),
    ("NkFontKind", ["VectorCff", "DejaVuSansMono"],
     {"VectorCff": "NK_FontKind_Vector_CFF", "DejaVuSansMono": "NK_FontKind_DejaVu_Sans_Mono"}),
    ("NkKey", ["NK_KEY_A", "NK_KEY_LEFT_SHIFT", "NK_KEY_F12"],
     {"NK_KEY_A": "NK_Key_A", "NK_KEY_LEFT_SHIFT": "NK_Key_Left_Shift", "NK_KEY_F12": "NK_Key_F12"}),
    ("NkLogLevel", ["NK_LOG_TRACE", "NK_LOG_INFO", "NK_LOG_ERROR"],
     {"NK_LOG_TRACE": "NK_LogLevel_Trace", "NK_LOG_INFO": "NK_LogLevel_Info", "NK_LOG_ERROR": "NK_LogLevel_Error"}),
    ("NkPixelFormat", ["RGBA8Unorm", "R8G8B8A8_UNORM", "BC7", "Depth24Stencil8"],
     {"RGBA8Unorm": "NK_PixelFormat_RGBA8_Unorm", "R8G8B8A8_UNORM": "NK_PixelFormat_R8G8B8A8_Unorm",
      "BC7": "NK_PixelFormat_BC7", "Depth24Stencil8": "NK_PixelFormat_Depth_24_Stencil_8"}),
    ("NkTextureType", ["Texture2D", "Texture2DArray", "TEXTURE_3D", "Cube"],
     {"Texture2D": "NK_TextureType_Texture_2D", "Texture2DArray": "NK_TextureType_Texture_2D_Array",
      "TEXTURE_3D": "NK_TextureType_Texture_3D", "Cube": "NK_TextureType_Cube"}),
    ("NkSolver", ["kIKSolver", "kFKChain", "GpuSkinning", "UiLayer", "Id"],
     {"kIKSolver": "NK_Solver_IK_Solver", "kFKChain": "NK_Solver_FK_Chain", "GpuSkinning": "NK_Solver_GPU_Skinning",
      "UiLayer": "NK_Solver_UI_Layer", "Id": "NK_Solver_ID"}),
    ("State", ["IDLE", "RUNNING"], {"IDLE": "NK_State_Idle", "RUNNING": "NK_State_Running"}),
    # NK_Flux_Erreur est déjà conforme : pas de proposition (« (absente) »).
    ("NkFlux", ["Nk_Flux_Sortie", "NK_Flux_Erreur"], {"Nk_Flux_Sortie": "NK_Flux_Sortie", "NK_Flux_Erreur": "(absente)"}),
    ("NkAlias", ["Left", "LEFT"], {"Left": None, "LEFT": None}),
]

# (type, valeur, conforme attendu)
CONFORMITY = [
    ("NkKeyType", "NK_KeyType_Left_Shift", True),
    ("NkKeyType", "NK_KeyType_F1", True),
    ("NkKeyType", "NK_KeyType_Value_0", True),
    ("NkGraphicsApi", "NK_GraphicsApi_OpenGL", True),
    ("NkBoneDisplay", "NK_BoneDisplay_BBone", True),
    ("NkPropertyKind", "NK_PropertyKind_Vec_2", True),
    ("NkPixelFormat", "NK_PixelFormat_RGBA8_Unorm", True),
    ("NkTextureType", "NK_TextureType_Texture_2D_Array", True),
    ("NkKeyType", "LeftShift", False),
    ("NkKeyType", "NK_KEY_TYPE_LEFT_SHIFT", False),
    ("NkKeyType", "NK_KeyType_LeftShift", False),
    ("NkKeyType", "NK_KeyType_LEFT", False),
    ("NkKeyType", "NK_KeyType_", False),
    ("NkKeyType", "NK_Key_Left", False),
    ("NkGraphicsApi", "NK_GraphicsApi_Opengl", False),
    ("NkGraphicsApi", "NK_GraphicsApi_Dx11", False),
    ("NkSolver", "NK_Solver_Id", False),
]


def load(path):
    """
    @brief Charge l'outil comme module Python.
    @param path Chemin de nk_enum_values.py.
    @return Le module chargé.
    """
    spec = importlib.util.spec_from_file_location("nk_enum_values_banc", path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def main():
    parser = argparse.ArgumentParser(description="Banc de nk_enum_values.py")
    parser.add_argument("--tool", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "nk_enum_values.py"))
    options = parser.parse_args()
    tool = load(options.tool)

    faults = []
    checked = 0
    for type_name, values, expected in PROPOSALS:
        result = tool.propose(type_name, values)
        for value, wanted in expected.items():
            checked += 1
            got = result.get(value, ("(absente)", ""))[0]
            if got != wanted:
                faults.append(f"{type_name}::{value} : {got} au lieu de {wanted}")
            if got is not None and got != "(absente)" and not tool.is_conform(got, type_name):
                faults.append(f"{type_name}::{value} : la proposition {got} n'est pas conforme")

    for type_name, value, wanted in CONFORMITY:
        checked += 1
        got = tool.is_conform(value, type_name)
        if got != wanted:
            faults.append(f"conformité de {type_name}::{value} : {got} au lieu de {wanted}")

    # Une valeur conforme ne bouge pas : propose ne lui donne pas de ligne.
    checked += 1
    result = tool.propose("NkKeyType", ["NK_KeyType_Left_Shift", "RightShift"])
    if "NK_KeyType_Left_Shift" in result:
        faults.append("une valeur conforme reçoit une proposition")

    for fault in faults:
        print("ÉCHEC", fault)
    print(f"banc nk_enum_values : {checked} contrôles, {len(faults)} faute(s)")
    return 1 if faults else 0


if __name__ == "__main__":
    sys.exit(main())
