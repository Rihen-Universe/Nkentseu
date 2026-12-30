/**
 * @file NkLegacyNamesNKLogger.h
 * @brief Les anciens noms publics du module NKLogger, marqués obsolètes.
 * @details Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
 *          ne pas modifier à la main.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCORE_NKLEGACYNAMESNKLOGGER_H__
#define __NKENTSEU_NKCORE_NKLEGACYNAMESNKLOGGER_H__

#define NK_BLOCK NK_AsyncOverflowPolicy_Block
#define NK_COLOR_END NK_PatternToken_Color_End
#define NK_COLOR_START NK_PatternToken_Color_Start
#define NK_CRITICAL NK_LogLevel_Critical
#define NK_DAY NK_PatternToken_Day
#define NK_DROP_NEWEST NK_AsyncOverflowPolicy_Drop_Newest
#define NK_DROP_OLDEST NK_AsyncOverflowPolicy_Drop_Oldest
#define NK_FATAL NK_LogLevel_Fatal
#define NK_HOUR NK_PatternToken_Hour
#define NK_INFO NK_LogLevel_Info
#define NK_LEVEL NK_PatternToken_Level
#define NK_LEVEL_SHORT NK_PatternToken_Level_Short
#define NK_LOGGER_NAME NK_PatternToken_Logger_Name
#define NK_MESSAGE NK_PatternToken_Message
#define NK_MICROS NK_PatternToken_Micros
#define NK_MILLIS NK_PatternToken_Millis
#define NK_MINUTE NK_PatternToken_Minute
#define NK_MONTH NK_PatternToken_Month
#define NK_OFF NK_LogLevel_Off
#define NK_SECOND NK_PatternToken_Second
#define NK_SOURCE_FILE NK_PatternToken_Source_File
#define NK_SOURCE_LINE NK_PatternToken_Source_Line
#define NK_STD_ERR NK_ConsoleStream_Err
#define NK_STD_OUT NK_ConsoleStream_Out
#define NK_THREAD_ID NK_PatternToken_Thread_ID
#define NK_THREAD_NAME NK_PatternToken_Thread_Name
#define NK_TRACE NK_LogLevel_Trace
#define NK_WARN NK_LogLevel_Warn
#define NK_YEAR NK_PatternToken_Year
#define NkCheminAbsolu NkAbsolutePath
#define NkCheminJournalCourant NkCurrentLogPath
#define NkDossierDesJournaux NkLogsDirectory
#define NkEnvEstFaux NkEnvIsFalse
#define NkEnvEstVrai NkEnvIsTrue
#define NkMemeTexteSansCasse NkTextEqualsIgnoreCase
#define NkNiveauDepuisTexte NkLevelFromText
#define NkStderrEstUneConsole NkStderrIsConsole

#if defined(__clang__)
#pragma clang deprecated(NK_BLOCK, "ancien nom, remplacé par NK_AsyncOverflowPolicy_Block")
#pragma clang deprecated(NK_COLOR_END, "ancien nom, remplacé par NK_PatternToken_Color_End")
#pragma clang deprecated(NK_COLOR_START, "ancien nom, remplacé par NK_PatternToken_Color_Start")
#pragma clang deprecated(NK_CRITICAL, "ancien nom, remplacé par NK_LogLevel_Critical")
#pragma clang deprecated(NK_DAY, "ancien nom, remplacé par NK_PatternToken_Day")
#pragma clang deprecated(NK_DROP_NEWEST, "ancien nom, remplacé par NK_AsyncOverflowPolicy_Drop_Newest")
#pragma clang deprecated(NK_DROP_OLDEST, "ancien nom, remplacé par NK_AsyncOverflowPolicy_Drop_Oldest")
#pragma clang deprecated(NK_FATAL, "ancien nom, remplacé par NK_LogLevel_Fatal")
#pragma clang deprecated(NK_HOUR, "ancien nom, remplacé par NK_PatternToken_Hour")
#pragma clang deprecated(NK_INFO, "ancien nom, remplacé par NK_LogLevel_Info")
#pragma clang deprecated(NK_LEVEL, "ancien nom, remplacé par NK_PatternToken_Level")
#pragma clang deprecated(NK_LEVEL_SHORT, "ancien nom, remplacé par NK_PatternToken_Level_Short")
#pragma clang deprecated(NK_LOGGER_NAME, "ancien nom, remplacé par NK_PatternToken_Logger_Name")
#pragma clang deprecated(NK_MESSAGE, "ancien nom, remplacé par NK_PatternToken_Message")
#pragma clang deprecated(NK_MICROS, "ancien nom, remplacé par NK_PatternToken_Micros")
#pragma clang deprecated(NK_MILLIS, "ancien nom, remplacé par NK_PatternToken_Millis")
#pragma clang deprecated(NK_MINUTE, "ancien nom, remplacé par NK_PatternToken_Minute")
#pragma clang deprecated(NK_MONTH, "ancien nom, remplacé par NK_PatternToken_Month")
#pragma clang deprecated(NK_OFF, "ancien nom, remplacé par NK_LogLevel_Off")
#pragma clang deprecated(NK_SECOND, "ancien nom, remplacé par NK_PatternToken_Second")
#pragma clang deprecated(NK_SOURCE_FILE, "ancien nom, remplacé par NK_PatternToken_Source_File")
#pragma clang deprecated(NK_SOURCE_LINE, "ancien nom, remplacé par NK_PatternToken_Source_Line")
#pragma clang deprecated(NK_STD_ERR, "ancien nom, remplacé par NK_ConsoleStream_Err")
#pragma clang deprecated(NK_STD_OUT, "ancien nom, remplacé par NK_ConsoleStream_Out")
#pragma clang deprecated(NK_THREAD_ID, "ancien nom, remplacé par NK_PatternToken_Thread_ID")
#pragma clang deprecated(NK_THREAD_NAME, "ancien nom, remplacé par NK_PatternToken_Thread_Name")
#pragma clang deprecated(NK_TRACE, "ancien nom, remplacé par NK_LogLevel_Trace")
#pragma clang deprecated(NK_WARN, "ancien nom, remplacé par NK_LogLevel_Warn")
#pragma clang deprecated(NK_YEAR, "ancien nom, remplacé par NK_PatternToken_Year")
#pragma clang deprecated(NkCheminAbsolu, "ancien nom, remplacé par NkAbsolutePath")
#pragma clang deprecated(NkCheminJournalCourant, "ancien nom, remplacé par NkCurrentLogPath")
#pragma clang deprecated(NkDossierDesJournaux, "ancien nom, remplacé par NkLogsDirectory")
#pragma clang deprecated(NkEnvEstFaux, "ancien nom, remplacé par NkEnvIsFalse")
#pragma clang deprecated(NkEnvEstVrai, "ancien nom, remplacé par NkEnvIsTrue")
#pragma clang deprecated(NkMemeTexteSansCasse, "ancien nom, remplacé par NkTextEqualsIgnoreCase")
#pragma clang deprecated(NkNiveauDepuisTexte, "ancien nom, remplacé par NkLevelFromText")
#pragma clang deprecated(NkStderrEstUneConsole, "ancien nom, remplacé par NkStderrIsConsole")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKLOGGER_H__
