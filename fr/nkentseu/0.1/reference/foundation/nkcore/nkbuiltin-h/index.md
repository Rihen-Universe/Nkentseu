# NkBuiltin.h

`#include "NKCore/NkBuiltin.h"`

## Fonctions

### Error

```cpp
inline void Error(const char *msg, const char *file, int line, const char *func)
```

Log de niveau ERROR avec contexte complet

### Warning

```cpp
inline void Warning(const char *msg, const char *file, int line, const char *func)
```

Log de niveau WARNING avec contexte complet

### Info

```cpp
inline void Info(const char *msg, const char *file, int line, const char *func)
```

Log de niveau INFO avec contexte complet

## Macros

### NKENTSEU_BUILTIN_FILE

```cpp
#define NKENTSEU_BUILTIN_FILE
```

Nom du fichier source courant (chemin complet ou relatif)

### NK_BUILTIN_FILE

```cpp
#define NK_BUILTIN_FILE
```

Alias de compatibilité pour NKENTSEU_BUILTIN_FILE

### NKENTSEU_BUILTIN_LINE

```cpp
#define NKENTSEU_BUILTIN_LINE
```

Numéro de ligne courante dans le fichier source

### NK_BUILTIN_LINE

```cpp
#define NK_BUILTIN_LINE
```

Alias de compatibilité pour NKENTSEU_BUILTIN_LINE

### NKENTSEU_BUILTIN_FUNCTION

```cpp
#define NKENTSEU_BUILTIN_FUNCTION
```

Nom de la fonction courante (format dépendant du compilateur)

### NK_BUILTIN_FUNCTION

```cpp
#define NK_BUILTIN_FUNCTION
```



### NKENTSEU_BUILTIN_DATE

```cpp
#define NKENTSEU_BUILTIN_DATE
```

Date de compilation au format "Mmm dd yyyy"

### NK_BUILTIN_DATE

```cpp
#define NK_BUILTIN_DATE
```

Alias de compatibilité pour NKENTSEU_BUILTIN_DATE

### NKENTSEU_BUILTIN_TIME

```cpp
#define NKENTSEU_BUILTIN_TIME
```

Heure de compilation au format "hh:mm:ss"

### NK_BUILTIN_TIME

```cpp
#define NK_BUILTIN_TIME
```

Alias de compatibilité pour NKENTSEU_BUILTIN_TIME

### NKENTSEU_BUILTIN_TIMESTAMP

```cpp
#define NKENTSEU_BUILTIN_TIMESTAMP
```

Timestamp complet de compilation (date + heure)

### NK_BUILTIN_TIMESTAMP

```cpp
#define NK_BUILTIN_TIMESTAMP
```

Alias de compatibilité pour NKENTSEU_BUILTIN_TIMESTAMP

### NKENTSEU_UNIQUE_ID

```cpp
#define NKENTSEU_UNIQUE_ID
```

Identifiant unique basé sur le numéro de ligne

### NK_UNIQUE_ID

```cpp
#define NK_UNIQUE_ID
```

Alias de compatibilité pour NKENTSEU_UNIQUE_ID

### NKENTSEU_CONCAT_IMPL

```cpp
#define NKENTSEU_CONCAT_IMPL(a, b)
```



### NKENTSEU_CONCAT

```cpp
#define NKENTSEU_CONCAT(a, b)
```



### NKENTSEU_STRINGIFY_IMPL

```cpp
#define NKENTSEU_STRINGIFY_IMPL(x)
```



### NKENTSEU_STRINGIFY

```cpp
#define NKENTSEU_STRINGIFY(x)
```



### NKENTSEU_UNIQUE_NAME

```cpp
#define NKENTSEU_UNIQUE_NAME(prefix)
```

Concatène un préfixe avec un identifiant unique

### NK_UNIQUE_NAME

```cpp
#define NK_UNIQUE_NAME(prefix)
```

Alias de compatibilité pour NKENTSEU_UNIQUE_NAME

### NKENTSEU_COMPILE_MESSAGE

```cpp
#define NKENTSEU_COMPILE_MESSAGE(msg)
```

Émet un message personnalisé lors de la compilation

### NKENTSEU_NOTE

```cpp
#define NKENTSEU_NOTE(msg)
```

Ajoute une note informative pour les développeurs

### NKENTSEU_SIMPLE_ASSERT

```cpp
#define NKENTSEU_SIMPLE_ASSERT(condition)
```

Assertion basique avec bloc do-while pour sécurité syntaxique

### NKENTSEU_PROFILE_SCOPE

```cpp
#define NKENTSEU_PROFILE_SCOPE(name)
```

Déclare un scope de profiling nommé

### NKENTSEU_INSTRUMENT_FUNCTION

```cpp
#define NKENTSEU_INSTRUMENT_FUNCTION
```

Instrumente l'entrée et sortie d'une fonction

### NKENTSEU_LOG_ERROR

```cpp
#define NKENTSEU_LOG_ERROR(msg)
```

Log de niveau ERROR avec contexte automatique

### NKENTSEU_LOG_WARNING

```cpp
#define NKENTSEU_LOG_WARNING(msg)
```

Log de niveau WARNING avec contexte automatique

### NKENTSEU_LOG_INFO

```cpp
#define NKENTSEU_LOG_INFO(msg)
```

Log de niveau INFO avec contexte automatique

### NKENTSEU_LOG_ERROR_CONTEXT

```cpp
#define NKENTSEU_LOG_ERROR_CONTEXT(msg, file, line, func)
```

Implémentation réelle du log ERROR avec contexte explicite

### NKENTSEU_LOG_WARNING_CONTEXT

```cpp
#define NKENTSEU_LOG_WARNING_CONTEXT(msg, file, line, func)
```

Implémentation réelle du log WARNING avec contexte explicite

### NKENTSEU_LOG_INFO_CONTEXT

```cpp
#define NKENTSEU_LOG_INFO_CONTEXT(msg, file, line, func)
```

Implémentation réelle du log INFO avec contexte explicite

### NKENTSEU_DECLARE_WITH_CONTEXT

```cpp
#define NKENTSEU_DECLARE_WITH_CONTEXT(type, name, value)
```

Déclare une variable avec suppression de warning "unused"

### NKENTSEU_CHECK_RETURN

```cpp
#define NKENTSEU_CHECK_RETURN(condition, retval)
```

Vérifie une condition et retourne une valeur si échec

### NKENTSEU_CHECK_CONTINUE

```cpp
#define NKENTSEU_CHECK_CONTINUE(condition)
```

Vérifie une condition et continue la boucle si échec

### NKENTSEU_TEST_ASSERT

```cpp
#define NKENTSEU_TEST_ASSERT(condition, msg)
```

Assertion de test avec message d'erreur personnalisé

### NKENTSEU_TEST_EQUAL

```cpp
#define NKENTSEU_TEST_EQUAL(actual, expected, msg)
```

Assertion d'égalité avec affichage des valeurs comparées

### NKENTSEU_CURRENT_FUNCTION

```cpp
#define NKENTSEU_CURRENT_FUNCTION
```

Alias pour NKENTSEU_BUILTIN_FUNCTION (compatibilité)

### NKENTSEU_CURRENT_FILE

```cpp
#define NKENTSEU_CURRENT_FILE
```

Alias pour NKENTSEU_BUILTIN_FILE (compatibilité)

### NKENTSEU_CURRENT_LINE

```cpp
#define NKENTSEU_CURRENT_LINE
```

Alias pour NKENTSEU_BUILTIN_LINE (compatibilité)

