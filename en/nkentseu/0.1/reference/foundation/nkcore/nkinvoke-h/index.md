# NkInvoke.h

`#include "NKCore/NkInvoke.h"`

## Types

- [nkentseu::NkIsInvocable](../nkentseu-nkisinvocable/index.md)

## Functions

### NkInvoke

```cpp
template <typename F, typename... Args, typename traits::NkEnableIf_t<!std::is_member_function_pointer_v<traits::NkRemoveReference_t<F>> && !std::is_member_object_pointer_v<traits::NkRemoveReference_t<F>>, int> = 0> constexpr decltype(auto) NkInvoke(F &&function, Args &&...args) noexcept(noexcept(traits::NkForward<F>(function)(traits::NkForward<Args>(args)...)))
```

Calls a non-member callable (function, lambda, functor)

### NkInvoke

```cpp
template < typename MemFn, typename Obj, typename... Args, typename traits::NkEnableIf_t<std::is_member_function_pointer_v<traits::NkRemoveReference_t<MemFn>>, int> = 0> constexpr decltype(auto) NkInvoke(MemFn &&memberFunction, Obj &&object, Args &&...args) noexcept(noexcept( (detail::NkInvokeObject(traits::NkForward<Obj>(object)).*memberFunction)(traits::NkForward<Args>(args)...)))
```

Calls a pointer to a member function, on a target object

### NkInvoke

```cpp
template < typename MemObj, typename Obj, typename traits::NkEnableIf_t<std::is_member_object_pointer_v<traits::NkRemoveReference_t<MemObj>>, int> = 0> constexpr decltype(auto) NkInvoke(MemObj &&memberObject, Obj &&object) noexcept(noexcept(detail::NkInvokeObject(traits::NkForward<Obj>(object)).*memberObject))
```

Reads a pointer to a data member, on a target object

## Aliases

### NkInvokeResult_t

```cpp
template <typename F, typename... Args> using NkInvokeResult_t = decltype(NkInvoke(traits::NkDeclval<F>(), traits::NkDeclval<Args>()...))
```

Alias of the return type of NkInvoke<F, Args...>

## Variables

### NkIsInvocable_v

```cpp
template <typename F, typename... Args> inline constexpr nk_bool NkIsInvocable_v = NkIsInvocable<F, Args...>::value
```

Variable template for NkIsInvocable (short syntax, C++17 and later)

