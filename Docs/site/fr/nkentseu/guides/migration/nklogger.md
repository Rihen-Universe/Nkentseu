---
titre: Migration de NKLogger : anciens et nouveaux noms
resume: Les anciens noms de NKLogger et leurs noms anglais, tirés des tables de renommage.
ordre: 91
versions: dev
cles: migration renommage anciens noms nouveaux noms anglais énumérations en-têtes nklogger
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

Le guide complet et la méthode : [Passer aux noms anglais](@/guides/migration-noms-anglais).

## Les noms

| Ancien nom | Nouveau nom | Genre |
|---|---|---|
| `NkAsyncOverflowPolicy::NK_BLOCK` | `NkAsyncOverflowPolicy::NK_AsyncOverflowPolicy_Block` | valeur d'énumération |
| `NkAsyncOverflowPolicy::NK_DROP_NEWEST` | `NkAsyncOverflowPolicy::NK_AsyncOverflowPolicy_Drop_Newest` | valeur d'énumération |
| `NkAsyncOverflowPolicy::NK_DROP_OLDEST` | `NkAsyncOverflowPolicy::NK_AsyncOverflowPolicy_Drop_Oldest` | valeur d'énumération |
| `NkConsoleStream::NK_STD_ERR` | `NkConsoleStream::NK_ConsoleStream_Err` | valeur d'énumération |
| `NkConsoleStream::NK_STD_OUT` | `NkConsoleStream::NK_ConsoleStream_Out` | valeur d'énumération |
| `NkLogLevel::NK_CRITICAL` | `NkLogLevel::NK_LogLevel_Critical` | valeur d'énumération |
| `NkLogLevel::NK_DEBUG` | `NkLogLevel::NK_LogLevel_Debug` | valeur d'énumération |
| `NkLogLevel::NK_ERROR` | `NkLogLevel::NK_LogLevel_Error` | valeur d'énumération |
| `NkLogLevel::NK_FATAL` | `NkLogLevel::NK_LogLevel_Fatal` | valeur d'énumération |
| `NkLogLevel::NK_INFO` | `NkLogLevel::NK_LogLevel_Info` | valeur d'énumération |
| `NkLogLevel::NK_OFF` | `NkLogLevel::NK_LogLevel_Off` | valeur d'énumération |
| `NkLogLevel::NK_TRACE` | `NkLogLevel::NK_LogLevel_Trace` | valeur d'énumération |
| `NkLogLevel::NK_WARN` | `NkLogLevel::NK_LogLevel_Warn` | valeur d'énumération |
| `NkPatternToken::Type::NK_COLOR_END` | `NkPatternToken::Type::NK_PatternToken_Color_End` | valeur d'énumération |
| `NkPatternToken::Type::NK_COLOR_START` | `NkPatternToken::Type::NK_PatternToken_Color_Start` | valeur d'énumération |
| `NkPatternToken::Type::NK_DAY` | `NkPatternToken::Type::NK_PatternToken_Day` | valeur d'énumération |
| `NkPatternToken::Type::NK_FUNCTION` | `NkPatternToken::Type::NK_PatternToken_Function` | valeur d'énumération |
| `NkPatternToken::Type::NK_HOUR` | `NkPatternToken::Type::NK_PatternToken_Hour` | valeur d'énumération |
| `NkPatternToken::Type::NK_LEVEL` | `NkPatternToken::Type::NK_PatternToken_Level` | valeur d'énumération |
| `NkPatternToken::Type::NK_LEVEL_SHORT` | `NkPatternToken::Type::NK_PatternToken_Level_Short` | valeur d'énumération |
| `NkPatternToken::Type::NK_LITERAL` | `NkPatternToken::Type::NK_PatternToken_Literal` | valeur d'énumération |
| `NkPatternToken::Type::NK_LOGGER_NAME` | `NkPatternToken::Type::NK_PatternToken_Logger_Name` | valeur d'énumération |
| `NkPatternToken::Type::NK_MESSAGE` | `NkPatternToken::Type::NK_PatternToken_Message` | valeur d'énumération |
| `NkPatternToken::Type::NK_MICROS` | `NkPatternToken::Type::NK_PatternToken_Micros` | valeur d'énumération |
| `NkPatternToken::Type::NK_MILLIS` | `NkPatternToken::Type::NK_PatternToken_Millis` | valeur d'énumération |
| `NkPatternToken::Type::NK_MINUTE` | `NkPatternToken::Type::NK_PatternToken_Minute` | valeur d'énumération |
| `NkPatternToken::Type::NK_MONTH` | `NkPatternToken::Type::NK_PatternToken_Month` | valeur d'énumération |
| `NkPatternToken::Type::NK_PERCENT` | `NkPatternToken::Type::NK_PatternToken_Percent` | valeur d'énumération |
| `NkPatternToken::Type::NK_SECOND` | `NkPatternToken::Type::NK_PatternToken_Second` | valeur d'énumération |
| `NkPatternToken::Type::NK_SOURCE_FILE` | `NkPatternToken::Type::NK_PatternToken_Source_File` | valeur d'énumération |
| `NkPatternToken::Type::NK_SOURCE_LINE` | `NkPatternToken::Type::NK_PatternToken_Source_Line` | valeur d'énumération |
| `NkPatternToken::Type::NK_THREAD_ID` | `NkPatternToken::Type::NK_PatternToken_Thread_ID` | valeur d'énumération |
| `NkPatternToken::Type::NK_THREAD_NAME` | `NkPatternToken::Type::NK_PatternToken_Thread_Name` | valeur d'énumération |
| `NkPatternToken::Type::NK_YEAR` | `NkPatternToken::Type::NK_PatternToken_Year` | valeur d'énumération |
