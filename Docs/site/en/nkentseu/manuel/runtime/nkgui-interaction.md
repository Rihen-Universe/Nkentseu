---
titre: NKGui: what runs in a .nkgui document
resume: Interaction brings a mounted document to life. Appearance states (Hover, Pressed, Disabled…) are painted by a fixed priority, behavior blocks are evaluated in a small language (set, if, Callback), Callback reaches the application, and bind links a widget to data the application owns.
ordre: 70
versions: dev
cles: nkgui interaction state appearance hover pressed focus disabled behavior evaluator set if else callback bind model data priority
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## The sentence that opened the work

"You can draw an interface. You cannot yet place a button that does something." On the morning of September 14th,
2026, it was exact: the [mounter](@/manuel/runtime/nkgui-monteur) read the non-resting appearance states, counted
them, and never painted them, because without interaction none of them could be reached. `NkGuiInteraction.h` opens
that interaction, and the states come with it. It adds four things: the reached appearance state, the evaluated
behaviour, the called `Callback`, and the `bind` link to live data.

## What already existed

Before writing, we opened the files. The input machine (`NkGuiInput.h`), the state machine (`hotId`, `activeId`,
`ButtonBehavior`…), the repaint hook (`ctx.styleFn`) and the hexadecimal conversion already existed. What was really
missing: a widget did change colour on hover, but towards `theme.buttonHover`, **never towards what the document
declared**. A document that wrote `appearance(Hover) { fill { color = #3A8894 } }` went unheard.

## The priority of the states

It is not chosen here, it is quoted from `exemples/valides/10_etats_apparence.nkgui`:

```text
Disabled > Pressed > Hover > FocusVisible > Focus > Normal
```

with its reason: "stacking would allow producing a rendering nobody drew". `NkGuiResolveState` applies that order, and
nothing else.

## The behaviour language

The specification (document 2, § 4) gives it in EBNF:

```text
statement     := assign_stmt | if_stmt | call_stmt
assign_stmt   := "set" Identifier '=' expr
if_stmt       := "if" expr '{' statement* '}' ("else" '{' statement* '}')?
call_stmt     := callback_call
callback_call := "Callback" String '(' arg_list? ')'
expr          := literal | Identifier | expr op expr | '(' expr ')'
op            := '+'|'-'|'*'|'/'|'>'|'<'|'>='|'<='|'=='|'&&'|'||'
literal       := String | Number | Color | "true" | "false"
```

`NkGuiEvaluator` implements this grammar entirely, `else` included, with one addition: `!=` joined the operator list
on September 27th. Its absence was not harmless: `a != b` read as `!` then `=`, a negation followed by an assignment in
the middle of an expression.

What stays outside the language, and is said:

- a string or a colour in an expression gives a **token**: tokens compare by equality, they do not add up;
- **event parameters** (a variable not declared by `set` that would come from the event): no event carries any yet. An
  unresolved variable gives a token of its own name, false as a number and visible as a token, rather than a silent
  zero.

Node graphs (`behavior "x" graph { … }`) are not evaluated separately: they are
[compiled to this same language](@/manuel/runtime/nkgui-graphe-images). And the moment a `behavior` runs is chosen by
[an event in parentheses](@/manuel/runtime/nkgui-evenements); without a parenthesis, the host runs it on every frame,
**after** mounting, so that `n1.value` is the value the widget just had and not that of the previous frame.

## `bind` and the model

The mounter already keeps the edited value of a widget, stored under its `bind`. But that value was born from the file
and stayed there. `NkGuiTemplate` is the data **the application owns**: it writes it (the bound widget moves) and reads
it back (the widget changed it). Without a model, `bind` is only a storage name.

## Where it lives

Like the mounter, it is **header only**, not compiled: `NKGui.jenga` compiles `src/**.cpp`, and NKGui gains no
dependency on NKSerialization. The application that includes it declares it.
