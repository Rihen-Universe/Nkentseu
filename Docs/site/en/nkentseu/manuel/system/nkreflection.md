---
titre: NKReflection: read and change your classes without knowing them
resume: Make a class visible at run time, list its members, read and write them by name, call a method, create an object from a name, name the values of an enumeration.
ordre: 80
versions: dev
cles: reflection introspection type class property method variant inspector enumeration enum registry factory
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## What it is for

In C++, a class only exists while the program is compiled. Once the program runs, nobody knows that `Monstre` has a member `vie`. NKReflection keeps this information. With it, your program can:

- **list** the members of a class and tell their type;
- **read and write** a member from its name, written in a text;
- **call** a method from its name;
- **create** an object from the name of its class;
- **name** the values of an enumeration.

This is what you need for an edit panel (the inspector of an editor), to save an object without writing the code by hand (this is the job of [NKSerialization](@/manuel/system/nkserialization)), or to plug in a script language.

The price to pay: you must say yourself which classes and which members are visible. NKReflection does not read your code. It reads what you declare to it with a few macros.

## When to use it

- You write an editor and you want to show the settings of an object without writing one panel per class: the inspector.
- You want to save or load objects: NKSerialization is built on NKReflection.
- You want a data file to say "create a `Monstre`": the factory.

To link it, one line in your `.jenga`:

```jenga
nkentseudependson(["NKReflection"])
```

In a C++ file, one header gives the main part. The next three are for values, the inspector and enumerations:

```cpp fragment
#include "NKReflection/NkReflection.h"        // types, classes, properties, methods, registry, macros
#include "NKReflection/NkReflectVariant.h"    // NkReflectVariant, a value without a fixed type
#include "NKReflection/NkInspector.h"         // list and change properties by name
#include "NKReflection/NkEnumDescriptor.h"    // NKENTSEU_REFLECT_ENUM, NkEnumToString

using namespace nkentseu;
using namespace nkentseu::reflection;   // NkType, NkClass, NkProperty, NkMethod, NkRegistry...
```

The types of NKReflection live in `nkentseu::reflection`. The macros have no namespace.

## Types and values

A [[NkType]] is the card of a type: its size (`GetSize()`), its alignment (`GetAlignment()`) and its category (`GetCategory()`), a value of [[NkTypeCategory]] such as `NK_INT32`, `NK_FLOAT32`, `NK_STRING` or `NK_CLASS`. `NkTypeOf<T>()` gives the card of `T`. `IsPrimitive()`, `IsClass()`, `IsEnum()`, `IsPointer()`, `IsReference()` and `IsArray()` answer yes or no.

{{extrait:System/NKReflection/types_et_valeurs#types}}

The registry, [[NkRegistry]], keeps these cards. `NkRegistry::Get()` gives the one registry of the program. `GetType<T>()` gives the card of `T`, and `FindType(name)` looks it up by its name.

{{extrait:System/NKReflection/types_et_valeurs#registre}}

### NkReflectVariant: a value without a fixed type

A [[NkReflectVariant]] keeps a value and its category. Use it when you do not know the type in advance, for example to read a member when you only know its name.

- `NkReflectVariant::From<T>(value)` creates it.
- `Get<T>(out)` returns `true` and fills `out` if the type is right.
- `GetOr<T>(default)` returns the value, or your default if the type does not fit.
- `ToInt64()`, `ToFloat64()`, `ToBool()` and `ToString()` convert.
- `IsValid()` tells if it holds a value. `Clear()` empties it.

{{extrait:System/NKReflection/types_et_valeurs#variant}}

Copying a variant is a deep copy: changing or emptying the source does not touch the copy.

{{extrait:System/NKReflection/types_et_valeurs#chaine}}

{{exemple:System/NKReflection/types_et_valeurs}}

## Making a class visible

Three macros are enough.

- `NKENTSEU_REFLECT_CLASS(Class)` goes at the start of the class. It adds `GetStaticClass()` (the card of the class) and `GetClass()` (the same, but virtual, so it is right even through a base reference).
- `NKENTSEU_REFLECT_PROPERTY(member)` goes right after the declaration of a member. `NKENTSEU_PROPERTY(Type, member)` does both at once: it declares the member and makes it visible.
- `NKENTSEU_REGISTER_CLASS(Class)` puts the class in the registry. Write it in a `.cpp` file, never in a header.

> [!attention] Write `public:` again after each macro
> `NKENTSEU_REFLECT_CLASS` ends with `private:`. Write `public:` before each member, as in the example.

> [!attention] A clang warning to silence around the class
> `NKENTSEU_REFLECT_CLASS` adds a virtual method. The class is no longer of "standard layout", and clang writes the warning `-Winvalid-offsetof` for each member you make visible. Put `NKENTSEU_DISABLE_WARNING_PUSH` and `NKENTSEU_DISABLE_WARNING_CLANG("-Winvalid-offsetof")` before the class, and `NKENTSEU_DISABLE_WARNING_POP` after it. The offsets stay right for a class without a virtual base.

{{extrait:System/NKReflection/classes_et_proprietes#classe}}

Once the class is registered, you find it by its name with `NkRegistry::Get().FindClass("Monstre")`. An unknown class gives a null pointer: always test before you use it. A [[NkClass]] gives its name (`GetName()`), its size (`GetSize()`), the number of its properties (`GetPropertyCount()`) and each of them (`GetPropertyAt(i)`, or `GetProperty("name")`).

{{extrait:System/NKReflection/classes_et_proprietes#liste}}

A [[NkProperty]] knows its name (`GetName()`), its type (`GetType()`) and its place in the object (`GetOffset()`). To read or write without knowing the type, use a variant: `GetValueGeneric(&object)` gives the value, `SetValueGeneric(&object, variant)` writes it and returns `true` if the write happened. A number written into a member of another number type is converted.

{{extrait:System/NKReflection/classes_et_proprietes#valeurs}}

### Inheritance

A derived class only declares its own members. For it to know its base, call `SetBaseClass` once. After that, `GetProperty` also looks in the base, `GetTotalPropertyCount()` counts everything, and `IsSubclassOf` answers the question "is it a kind of?".

> [!attention] The card of a class is constant
> `GetStaticClass()` returns a constant reference. To call `SetBaseClass`, `AddMethod`, `SetConstructor` or `SetDestructor`, you must remove the `const` with `const_cast<NkClass&>(...)`, as in the examples. Do it at the start of the program, before other threads read the class.

{{extrait:System/NKReflection/classes_et_proprietes#heritage}}

{{exemple:System/NKReflection/classes_et_proprietes}}

## Calling a method by its name

A [[NkMethod]] describes a method: its name, the type it returns (`GetReturnType()`), its parameters (`GetParameterCount()`, `GetParameterType(i)`) and whether it is constant (`IsConst()`).

`NkMethod::MakeFromClassMember(&Class::Method, "Name", NkTypeOf<Type>())` creates it, bound to the class. One method then serves all objects: you give the object at each call. For a method that returns nothing, the third argument is `NkTypeOf<void>()`.

To call it:

- `Invoke(&object, arguments)` takes an array of pointers to the arguments and returns a raw pointer to the result (or `nullptr`). You must know which type it points to.
- `InvokeVariant(&object, variants, count)` takes and returns [[NkReflectVariant]] values. It is the safest, and it is what scripts use.

{{extrait:System/NKReflection/methodes_et_usine#methodes}}

{{extrait:System/NKReflection/methodes_et_usine#variant}}

To find a method by its name, put it in its class with `AddMethod`, then search with `GetMethod("Name")`. An unknown name gives `nullptr`.

> [!attention] Keep the method alive
> `AddMethod` keeps the address of your [[NkMethod]]. It does not copy it. Declare it `static`, as in the example, or keep it in a variable that lives as long as the program.

{{extrait:System/NKReflection/methodes_et_usine#dans_la_classe}}

## Creating an object from a name

For `CreateInstanceByName("Vie")` to work, give the class a constructor and a destructor with `SetConstructor` and `SetDestructor`. Each one is a small function: one returns a `void*` to a new object, the other destroys an object. `DestroyInstanceByName(name, object)` destroys with the destructor of the class. An unknown name gives `nullptr`.

{{extrait:System/NKReflection/methodes_et_usine#usine}}

{{exemple:System/NKReflection/methodes_et_usine}}

A few control functions exist too: `Initialize()` (optional: the registry prepares itself), `GetRegisteredClassCount()`, `GetRegisteredTypeCount()`, `ValidateRegistry()` which checks that the registry is consistent, and `DumpRegistry()` which writes it to the log.

## The inspector: list and change by name

The functions of `NkInspector.h` are made for editors. `EnumerateEditableProperties(object)` returns, for each visible property of the object (and of its bases), a [[NkEditableProperty]]: the name (`name`), the display name (`displayName`), the category, a copy of the value (`value`), and the details a panel needs: `hasRange` with `rangeMin` and `rangeMax`, `tooltip`, `group`, `readOnly`, `hidden`.

The details come from flags, values of [[NkReflectMeta]] that you pass with `NKENTSEU_PROPERTY_FLAGS(Type, name, flags)`, for example `NK_REFLECT_RANGE`, `NK_REFLECT_READONLY` or `NK_REFLECT_HIDE_EDITOR`. You set the range, the help text and the display name on the card of the property, with `SetRange`, `SetTooltip` and `SetDisplayName`. You get the card with `Class::Get<name>Property()`: for a member `volume`, it is `Class::GetvolumeProperty()`.

{{extrait:System/NKReflection/inspecteur_et_enums#classe}}

{{extrait:System/NKReflection/inspecteur_et_enums#details}}

The list does not contain the properties marked `NK_REFLECT_HIDE_EDITOR`.

{{extrait:System/NKReflection/inspecteur_et_enums#lister}}

To read and write by name: `GetPropertyByName(object, "name")` returns a variant (invalid if the name is unknown), `SetPropertyByName(object, "name", variant)` and `SetPropertyValue(object, "name", value)` return `true` if the write happened. An unknown or read-only property returns `false` and changes nothing. For a read-only property, a warning is also written to the log.

{{extrait:System/NKReflection/inspecteur_et_enums#modifier}}

## Enumerations

You make an enumeration visible with `NKENTSEU_REFLECT_ENUM(Type, value1, value2, ...)`, in a `.cpp` file. The list goes up to 16 values. `NkEnumToString(value)` returns the name (or `nullptr` if the value is unknown), `NkEnumFromString("name", out)` does the opposite and returns `true` if the name exists. The [[NkEnumDescriptor]] of the enumeration, given by `NkEnumRegistry::Get().FindFor<Type>()`, lists the values with `GetCount()` and `GetEntryAt(i)`.

{{extrait:System/NKReflection/inspecteur_et_enums#enums}}

{{exemple:System/NKReflection/inspecteur_et_enums}}

## To go further

- The tutorial [Your first program with NKReflection](@/apprendre/nkreflection-premiers-pas) builds a program step by step.
- All the complete examples are in [The NKReflection examples](@/guides/exemples-nkreflection).
- The [NKReflection reference](@/reference/system/nkreflection) lists every type and every function, with its signature.
