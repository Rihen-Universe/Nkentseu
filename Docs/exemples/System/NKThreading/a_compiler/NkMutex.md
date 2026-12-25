<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkMutex.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/System/NKThreading/src/NKThreading/NkMutex.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

**Compilés le 25/12/2026 : `../mutex.cpp`** (sortie vérifiée par `../mutex.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

- `std::vector`, `std::queue`, `std::move` : la bibliothèque standard n'entre pas dans le code Nkentseu ;
  `NkVector` et `traits::NkMove` à la place ;
- exemple 2 : `NKCore/NkLogger.h` n'existe pas, ni `NK_LOG_WARNING` (c'est `NK_LOG_WARN(logger, ...)`, dans
  `NKLogger`) ; l'exemple écrit par `NkPrintln` ;
- exemple 3 : `NkScopedLockMutex` ne prend qu'un `NkMutex` ; pour un `NkRecursiveMutex`, c'est
  `threading::NkScopedLock<NkRecursiveMutex>` (le `threading::` est nécessaire : `NKCore` a aussi un `NkScopedLock`) ;
- exemple 5 : `NkConditionVariable::Wait(verrou, prédicat)` n'existe pas ; c'est `WaitUntil(verrou, prédicat)` ;
- exemple 6 : une configuration CMake, périmée (`NKThreading` se construit par Jenga) ; écartée ;
- les fonctions et types laissés indéfinis (`PerformCriticalOperation`, `NeedsExtendedProcessing`, `Item`, `Data`)
  sont remplacés par de petits corps réels, pour que chaque extrait tourne et dise ce qu'il fait.

```cpp fragment
// ---------------------------------------------------------------------
// Exemple 1 : Protection basique d'une ressource partagée
// ---------------------------------------------------------------------
#include <NKThreading/NkMutex.h>
using namespace nkentseu::threading;

NkMutex dataMutex;
std::vector<int> sharedBuffer;

void Producer(int value)
{
	NkScopedLockMutex lock(dataMutex);
	sharedBuffer.push_back(value);
}

int Consumer()
{
	NkScopedLockMutex lock(dataMutex);
	if (sharedBuffer.empty()) {
		return -1;
	}
	int value = sharedBuffer.back();
	sharedBuffer.pop_back();
	return value;
}

// ---------------------------------------------------------------------
// Exemple 2 : Timeout pour éviter les blocages infinis
// ---------------------------------------------------------------------
#include <NKThreading/NkMutex.h>
#include <NKCore/NkLogger.h>

NkMutex resourceMutex;

bool TryAccessResource(nk_uint32 timeoutMs)
{
	if (!resourceMutex.TryLockFor(timeoutMs)) {
		NK_LOG_WARNING("Timeout acquiring resource lock after {}ms", timeoutMs);
		return false;
	}
	PerformCriticalOperation();
	resourceMutex.Unlock();
	return true;
}

// ---------------------------------------------------------------------
// Exemple 3 : Mutex réentrant pour API imbriquée
// ---------------------------------------------------------------------
#include <NKThreading/NkMutex.h>

class DataProcessor {
public:
	void ProcessBatch(const std::vector<Data>& items)
	{
		NkScopedLockMutex lock(mMutex);
		for (const auto& item : items) {
			ProcessItem(item);
		}
	}

private:
	void ProcessItem(const Data& item)
	{
		NkScopedLockMutex lock(mMutex);
		// Transformation...
	}
	NkRecursiveMutex mMutex;
};

// ---------------------------------------------------------------------
// Exemple 4 : Transfert de propriété de NkScopedLockMutex (move semantics)
// ---------------------------------------------------------------------
#include <NKThreading/NkMutex.h>

void ExtendedCriticalSection(NkMutex& mutex)
{
	NkScopedLockMutex lock(mutex);
	if (NeedsExtendedProcessing()) {
		ContinueProcessing(std::move(lock));
		return;
	}
}

void ContinueProcessing(NkScopedLockMutex&& lock)
{
	PerformExtendedOperation();
}

// ---------------------------------------------------------------------
// Exemple 5 : Intégration avec NkConditionVariable
// ---------------------------------------------------------------------
#include <NKThreading/NkMutex.h>
#include <NKThreading/NkConditionVariable.h>

class ThreadSafeQueue {
public:
	void Push(Item item)
	{
		{
			NkScopedLockMutex lock(mMutex);
			mQueue.push(std::move(item));
		}
		mCondition.NotifyOne();
	}
	Item Pop()
	{
		NkScopedLockMutex lock(mMutex);
		mCondition.Wait(lock, [this]() { return !mQueue.empty(); });
		Item item = std::move(mQueue.front());
		mQueue.pop();
		return item;
	}
private:
	NkMutex mMutex;
	NkConditionVariable mCondition;
	std::queue<Item> mQueue;
};

// ---------------------------------------------------------------------
// Exemple 6 : Configuration CMake pour NKThreading
// ---------------------------------------------------------------------
# CMakeLists.txt - Module NKThreading
add_library(nkthreading
	src/NkMutex.cpp
	src/NkConditionVariable.cpp
	src/NkThreadPool.cpp
)
target_include_directories(nkthreading PUBLIC
	$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
	$<INSTALL_INTERFACE:include>
)
target_link_libraries(nkthreading PUBLIC
	NKCore::NKCore
	NKPlatform::NKPlatform
)
if(BUILD_SHARED_LIBS)
	target_compile_definitions(nkthreading PRIVATE NKENTSEU_THREADING_BUILD_SHARED_LIB)
else()
	target_compile_definitions(nkthreading PRIVATE NKENTSEU_THREADING_STATIC_LIB)
endif()

// ---------------------------------------------------------------------
// Exemple 7 : Bonnes pratiques et anti-patterns
// ---------------------------------------------------------------------
// ✅ BON : RAII avec NkScopedLockMutex
void GoodExample(NkMutex& mutex)
{
	NkScopedLockMutex guard(mutex);
	// Code protégé...
}

// ❌ MAUVAIS : Gestion manuelle risque d'oubli
void BadExample(NkMutex& mutex)
{
	mutex.Lock();
	// Code protégé...
	mutex.Unlock();
}

// ✅ BON : Mutex réentrant uniquement si nécessaire
class RecursiveAPI {
	NkRecursiveMutex mMutex;
};

// ❌ MAUVAIS : Sur-utilisation de mutex réentrant
class SimpleData {
	NkRecursiveMutex mMutex;  // NkMutex suffirait !
};
```
