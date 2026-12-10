# Constructs that look unusual and are kept

Each item was removed or rewritten in a natural form and the program rebuilt; every variant changed the
generated code, so the shape in the tree is the one that reproduces the shipped binary.

## Unused `std::string` locals (`converter.cpp`)

`LoadCacheFiles`, `DeleteFileWildcard`, `AddRefToTargetFilesInternal` (two), `FilterTargetFiles`,
`RemoveRefToTargetFiles` and `DoConvertPass` each declare a `std::string` that is never read. Removing any one
of them, or all of them, changes the exception-handling state numbering and the constructor/destructor sequence
of the function. They are ordinary leftovers of the original source: a `std::string` has a non-trivial
constructor and destructor, so the compiler cannot discard it. A macro that compiles to nothing was looked for
and ruled out (the `assert` family in `assertive.h`, the profiler calls and the assertion headers of the sibling
tools declare no string).

The names are the ones the IW4 debug build (`converter_d.pdb`, a later, Debug build of the same program) gives
to locals of the same functions: `relfilename` (`LoadCacheFiles`), `reltrgfilename` (`DeleteFileWildcard`,
`FilterTargetFiles`, `RemoveRefToTargetFiles`, and the first in `AddRefToTargetFilesInternal`), `cachefilename`
(second in `AddRefToTargetFilesInternal`) and `cacheFilename` (`DoConvertPass`). The CoD4 binary has no local
names, so which of these strings the CoD4 source declared is an inference from the IW4 names; local names do not
change the generated code, and every rename was rebuilt and compared.

## Empty first branch in `ConvertValueImpl::RecordTargetFile`

```
if (ceIter == g_convertEntries.end()) {
	// not a known convert entry: nothing to update, it still counts as a conflict
} else {
	unsigned char state = ceIter->second;
	if (state != 0) {
		continue;
	}
	ceIter->second = 2;
}
conflict = true;
```

An empty first arm followed by `else` is a common idiom in Perforce's own source (for example
`if( !*s ) { /* no port given */ } else ...`), used to spell out the "nothing to do" case before the
interesting one. It is the shape the shipped binary has: the branch layout is reproduced only by this form.
Rewritten variants that were built and differ from the shipped binary: `!=` with the body in the first branch,
with and without a temporary; two separate `if` statements; `if (!= end) { if (second == 0) second = 2; else
continue; }`; `if (!= end) { if (second != 0) continue; second = 2; }`; the second `if` combined with
`second == 0` in its condition.

## `Mem_ClearFreeList` / `Mem_ResetFreeList` (`converter.cpp`)

These functions are never called and the linker discards them, so they add no bytes. Without them the
compiler does not treat `g_freeEntryHead` as address-taken and generates different code in the allocator
functions and in one function that uses the free list head. They are a reconstruction of dead code; the
original source of that code is not known. The comment above them in the source says so.

## Type name `DefFileEntry`

The CoD4 symbol file and the IW4 debug build (`converter_d.pdb`) both name the type `DefFile` (it appears as
`std::map<std::string, DefFile *>`). Using that name here changes the scheduling of two instructions in
`ConvertInfo`: the name is part of the mangled `std::map` instantiations and so of the order in which the
compiler emits them. The tree keeps `DefFileEntry`. The IW4 name is a later build and is not proof of the CoD4
name.

## Inline assembly

`__asm { int 3 }` in `assertive.h` and `rdtsc` in `q_import.c`: the compiler has no `__debugbreak` or
`__rdtsc` intrinsic. See `standards_exceptions.json`.
