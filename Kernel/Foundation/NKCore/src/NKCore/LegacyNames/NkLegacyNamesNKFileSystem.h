/**
 * @file NkLegacyNamesNKFileSystem.h
 * @brief Les anciens noms publics du module NKFileSystem, marqués obsolètes.
 * @details Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
 *          ne pas modifier à la main.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCORE_NKLEGACYNAMESNKFILESYSTEM_H__
#define __NKENTSEU_NKCORE_NKLEGACYNAMESNKFILESYSTEM_H__

#define NK_ALL_DIRECTORIES NK_SearchOption_All_Directories
#define NK_APFS NK_FileSystemType_APFS
#define NK_APPEND NK_FileMode_Append
#define NK_APPEND_BINARY NK_FileMode_Append_Binary
#define NK_ATTRIBUTE_CHANGED NK_FileChangeType_Attribute_Changed
#define NK_BEGIN NK_SeekOrigin_Begin
#define NK_CURRENT NK_SeekOrigin_Current
#define NK_DELETED NK_FileChangeType_Deleted
#define NK_DirProbe_NotEmpty NK_DirProbe_Not_Empty
#define NK_EXFAT NK_FileSystemType_ExFAT
#define NK_EXT3 NK_FileSystemType_Ext3
#define NK_EXT4 NK_FileSystemType_Ext4
#define NK_FAILED NK_CreateExclusiveResult_Failed
#define NK_FAT32 NK_FileSystemType_FAT32
#define NK_HFS NK_FileSystemType_HFS
#define NK_MODIFIED NK_FileChangeType_Modified
#define NK_NETWORK NK_FileSystemType_Network
#define NK_NTFS NK_FileSystemType_NTFS
#define NK_READ NK_FileMode_Read
#define NK_READ_APPEND NK_FileMode_Read_Append
#define NK_READ_APPEND_BINARY NK_FileMode_Read_Append_Binary
#define NK_READ_BINARY NK_FileMode_Read_Binary
#define NK_READ_WRITE NK_FileMode_Read_Write
#define NK_READ_WRITE_BINARY NK_FileMode_Read_Write_Binary
#define NK_RENAMED NK_FileChangeType_Renamed
#define NK_TOP_DIRECTORY_ONLY NK_SearchOption_Top_Directory_Only
#define NK_TRUNCATE NK_FileMode_Truncate
#define NK_UNKNOW NK_FileSystemType_Unknown
#define NK_WRITE NK_FileMode_Write
#define NK_WRITE_BINARY NK_FileMode_Write_Binary
#define NK_WRITE_READ NK_FileMode_Write_Read
#define NK_WRITE_READ_BINARY NK_FileMode_Write_Read_Binary
#define NkDossierSpecialUtf8 NkSpecialFolderUtf8
#define NkFeEgal NkFeEqual
#define NkFeNonAtomique NkFeNonAtomic
#define NkFsPointOuPoints NkFsIsDotOrDotDot
#define NkFsVersUtf8 NkFsToUtf8
#define NkTcaContient NkTcaContains
#define NkTcaDossier NkTcaFolder
#define NkTcaRacine NkTcaRoot
#define NkTcaTemoin NkTcaWitness
#define NkTceMemesOctets NkTceSameBytes
#define NkTceRacine NkTceRoot
#define NkTfPanne NkTfFault
#define NkTvPanne NkTvFault

#if defined(__clang__)
#pragma clang deprecated(NK_ALL_DIRECTORIES, "ancien nom, remplacé par NK_SearchOption_All_Directories")
#pragma clang deprecated(NK_APFS, "ancien nom, remplacé par NK_FileSystemType_APFS")
#pragma clang deprecated(NK_APPEND, "ancien nom, remplacé par NK_FileMode_Append")
#pragma clang deprecated(NK_APPEND_BINARY, "ancien nom, remplacé par NK_FileMode_Append_Binary")
#pragma clang deprecated(NK_ATTRIBUTE_CHANGED, "ancien nom, remplacé par NK_FileChangeType_Attribute_Changed")
#pragma clang deprecated(NK_BEGIN, "ancien nom, remplacé par NK_SeekOrigin_Begin")
#pragma clang deprecated(NK_CURRENT, "ancien nom, remplacé par NK_SeekOrigin_Current")
#pragma clang deprecated(NK_DELETED, "ancien nom, remplacé par NK_FileChangeType_Deleted")
#pragma clang deprecated(NK_DirProbe_NotEmpty, "ancien nom, remplacé par NK_DirProbe_Not_Empty")
#pragma clang deprecated(NK_EXFAT, "ancien nom, remplacé par NK_FileSystemType_ExFAT")
#pragma clang deprecated(NK_EXT3, "ancien nom, remplacé par NK_FileSystemType_Ext3")
#pragma clang deprecated(NK_EXT4, "ancien nom, remplacé par NK_FileSystemType_Ext4")
#pragma clang deprecated(NK_FAILED, "ancien nom, remplacé par NK_CreateExclusiveResult_Failed")
#pragma clang deprecated(NK_FAT32, "ancien nom, remplacé par NK_FileSystemType_FAT32")
#pragma clang deprecated(NK_HFS, "ancien nom, remplacé par NK_FileSystemType_HFS")
#pragma clang deprecated(NK_MODIFIED, "ancien nom, remplacé par NK_FileChangeType_Modified")
#pragma clang deprecated(NK_NETWORK, "ancien nom, remplacé par NK_FileSystemType_Network")
#pragma clang deprecated(NK_NTFS, "ancien nom, remplacé par NK_FileSystemType_NTFS")
#pragma clang deprecated(NK_READ, "ancien nom, remplacé par NK_FileMode_Read")
#pragma clang deprecated(NK_READ_APPEND, "ancien nom, remplacé par NK_FileMode_Read_Append")
#pragma clang deprecated(NK_READ_APPEND_BINARY, "ancien nom, remplacé par NK_FileMode_Read_Append_Binary")
#pragma clang deprecated(NK_READ_BINARY, "ancien nom, remplacé par NK_FileMode_Read_Binary")
#pragma clang deprecated(NK_READ_WRITE, "ancien nom, remplacé par NK_FileMode_Read_Write")
#pragma clang deprecated(NK_READ_WRITE_BINARY, "ancien nom, remplacé par NK_FileMode_Read_Write_Binary")
#pragma clang deprecated(NK_RENAMED, "ancien nom, remplacé par NK_FileChangeType_Renamed")
#pragma clang deprecated(NK_TOP_DIRECTORY_ONLY, "ancien nom, remplacé par NK_SearchOption_Top_Directory_Only")
#pragma clang deprecated(NK_TRUNCATE, "ancien nom, remplacé par NK_FileMode_Truncate")
#pragma clang deprecated(NK_UNKNOW, "ancien nom, remplacé par NK_FileSystemType_Unknown")
#pragma clang deprecated(NK_WRITE, "ancien nom, remplacé par NK_FileMode_Write")
#pragma clang deprecated(NK_WRITE_BINARY, "ancien nom, remplacé par NK_FileMode_Write_Binary")
#pragma clang deprecated(NK_WRITE_READ, "ancien nom, remplacé par NK_FileMode_Write_Read")
#pragma clang deprecated(NK_WRITE_READ_BINARY, "ancien nom, remplacé par NK_FileMode_Write_Read_Binary")
#pragma clang deprecated(NkDossierSpecialUtf8, "ancien nom, remplacé par NkSpecialFolderUtf8")
#pragma clang deprecated(NkFeEgal, "ancien nom, remplacé par NkFeEqual")
#pragma clang deprecated(NkFeNonAtomique, "ancien nom, remplacé par NkFeNonAtomic")
#pragma clang deprecated(NkFsPointOuPoints, "ancien nom, remplacé par NkFsIsDotOrDotDot")
#pragma clang deprecated(NkFsVersUtf8, "ancien nom, remplacé par NkFsToUtf8")
#pragma clang deprecated(NkTcaContient, "ancien nom, remplacé par NkTcaContains")
#pragma clang deprecated(NkTcaDossier, "ancien nom, remplacé par NkTcaFolder")
#pragma clang deprecated(NkTcaRacine, "ancien nom, remplacé par NkTcaRoot")
#pragma clang deprecated(NkTcaTemoin, "ancien nom, remplacé par NkTcaWitness")
#pragma clang deprecated(NkTceMemesOctets, "ancien nom, remplacé par NkTceSameBytes")
#pragma clang deprecated(NkTceRacine, "ancien nom, remplacé par NkTceRoot")
#pragma clang deprecated(NkTfPanne, "ancien nom, remplacé par NkTfFault")
#pragma clang deprecated(NkTvPanne, "ancien nom, remplacé par NkTvFault")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKFILESYSTEM_H__
