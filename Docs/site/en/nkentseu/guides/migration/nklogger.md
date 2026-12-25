---
titre: Migrating NKLogger: former and new names
resume: The former names of NKLogger and their English names, taken from the renaming tables.
ordre: 91
versions: dev
cles: migration renaming former names new names english enumerations headers nklogger
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

The whole guide and the method: [Moving to the English names](@/guides/migration-noms-anglais).

## The names

| Former name | New name | Kind |
|---|---|---|
| `NkAsyncOverflowPolicy::NK_BLOCK` | `NkAsyncOverflowPolicy::NK_AsyncOverflowPolicy_Block` | enum value |
| `NkAsyncOverflowPolicy::NK_DROP_NEWEST` | `NkAsyncOverflowPolicy::NK_AsyncOverflowPolicy_Drop_Newest` | enum value |
| `NkAsyncOverflowPolicy::NK_DROP_OLDEST` | `NkAsyncOverflowPolicy::NK_AsyncOverflowPolicy_Drop_Oldest` | enum value |
| `NkConsoleStream::NK_STD_ERR` | `NkConsoleStream::NK_ConsoleStream_Err` | enum value |
| `NkConsoleStream::NK_STD_OUT` | `NkConsoleStream::NK_ConsoleStream_Out` | enum value |
| `NkLogLevel::NK_CRITICAL` | `NkLogLevel::NK_LogLevel_Critical` | enum value |
| `NkLogLevel::NK_DEBUG` | `NkLogLevel::NK_LogLevel_Debug` | enum value |
| `NkLogLevel::NK_ERROR` | `NkLogLevel::NK_LogLevel_Error` | enum value |
| `NkLogLevel::NK_FATAL` | `NkLogLevel::NK_LogLevel_Fatal` | enum value |
| `NkLogLevel::NK_INFO` | `NkLogLevel::NK_LogLevel_Info` | enum value |
| `NkLogLevel::NK_OFF` | `NkLogLevel::NK_LogLevel_Off` | enum value |
| `NkLogLevel::NK_TRACE` | `NkLogLevel::NK_LogLevel_Trace` | enum value |
| `NkLogLevel::NK_WARN` | `NkLogLevel::NK_LogLevel_Warn` | enum value |
| `NkPatternToken::Type::NK_COLOR_END` | `NkPatternToken::Type::NK_PatternToken_Color_End` | enum value |
| `NkPatternToken::Type::NK_COLOR_START` | `NkPatternToken::Type::NK_PatternToken_Color_Start` | enum value |
| `NkPatternToken::Type::NK_DAY` | `NkPatternToken::Type::NK_PatternToken_Day` | enum value |
| `NkPatternToken::Type::NK_FUNCTION` | `NkPatternToken::Type::NK_PatternToken_Function` | enum value |
| `NkPatternToken::Type::NK_HOUR` | `NkPatternToken::Type::NK_PatternToken_Hour` | enum value |
| `NkPatternToken::Type::NK_LEVEL` | `NkPatternToken::Type::NK_PatternToken_Level` | enum value |
| `NkPatternToken::Type::NK_LEVEL_SHORT` | `NkPatternToken::Type::NK_PatternToken_Level_Short` | enum value |
| `NkPatternToken::Type::NK_LITERAL` | `NkPatternToken::Type::NK_PatternToken_Literal` | enum value |
| `NkPatternToken::Type::NK_LOGGER_NAME` | `NkPatternToken::Type::NK_PatternToken_Logger_Name` | enum value |
| `NkPatternToken::Type::NK_MESSAGE` | `NkPatternToken::Type::NK_PatternToken_Message` | enum value |
| `NkPatternToken::Type::NK_MICROS` | `NkPatternToken::Type::NK_PatternToken_Micros` | enum value |
| `NkPatternToken::Type::NK_MILLIS` | `NkPatternToken::Type::NK_PatternToken_Millis` | enum value |
| `NkPatternToken::Type::NK_MINUTE` | `NkPatternToken::Type::NK_PatternToken_Minute` | enum value |
| `NkPatternToken::Type::NK_MONTH` | `NkPatternToken::Type::NK_PatternToken_Month` | enum value |
| `NkPatternToken::Type::NK_PERCENT` | `NkPatternToken::Type::NK_PatternToken_Percent` | enum value |
| `NkPatternToken::Type::NK_SECOND` | `NkPatternToken::Type::NK_PatternToken_Second` | enum value |
| `NkPatternToken::Type::NK_SOURCE_FILE` | `NkPatternToken::Type::NK_PatternToken_Source_File` | enum value |
| `NkPatternToken::Type::NK_SOURCE_LINE` | `NkPatternToken::Type::NK_PatternToken_Source_Line` | enum value |
| `NkPatternToken::Type::NK_THREAD_ID` | `NkPatternToken::Type::NK_PatternToken_Thread_ID` | enum value |
| `NkPatternToken::Type::NK_THREAD_NAME` | `NkPatternToken::Type::NK_PatternToken_Thread_Name` | enum value |
| `NkPatternToken::Type::NK_YEAR` | `NkPatternToken::Type::NK_PatternToken_Year` | enum value |
