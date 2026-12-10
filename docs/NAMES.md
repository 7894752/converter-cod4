# Where the names come from

Evidence: the linker map and debug symbols of the Modern Warfare 2 engine build of the same tool
(`converter.map`, `converter_d.map`, `converter_d.pdb`, dated 2010-02-08). Function, class and enumerator names
below appear there; the debug symbols carry no local variable names, so locals and parameters are chosen.

## Taken from the map or symbols

| Name in this source | Earlier name in the tree | Note |
|---|---|---|
| `COM_Parse`, `COM_ParseExt`, `COM_RestoreParseSession` | `Com_Parse`, `Com_ParseExt`, `Com_UngetToken` | `q_import.obj` |
| `Com_StringContains` | `Com_stristr` | `q_import.obj` |
| `ProfInit`, `ProfShutdown`, `ProfPrint`, `ProfBegin`, `ProfEnd`, `ProfPause`, `ProfResume`, `RDTSC64` | `Prof_*`, `Prof_GetTime` | `q_import.obj` |
| `PROF_*` enumerators (`profile.h`) | numeric ids | names and order from the symbol file's enumerator list |
| `StringBufferInit`, `StringBufferAppend`, `MakeTabs`, `stringBuffer` | `BufferInit`, `BufferAppend`, `BufferIndent`, `Buffer` | parser |
| `FindBasePath`, `CreateProcessWrapper`, `BuildCommandArgsAndWorkingDir`, `RunCommand`, `NextFileInList` | `InitBaseDir`, `RunProcess`, `FormatBinCommand`, `RunExternalCommand`, `ReadTrimmedLine` | `utils.obj` |
| `InfoForPcAddress`, `StackTrace` | `ResolveSymbol`, `DoStackTrace` | `assertive.obj` |
| `GetVariableName`, `EmitOpEquality`, `EmitOpInequality`, `EmitOpConditional`, `EmitOpLogicalAnd`, `EmitOpLogicalOr`, `EmitConstInt`, `EmitConstNull`, `EmitConstString`, `EmitTypeInteger`, `EmitTypeFloat`, `EmitTypeColor`, `EmitTypeMap`, `EmitTypeString`, `EmitTypeStringDefault`, `EmitTypeData`, `EmitParameterList`, `EmitVariables`, `EmitDef`, `GetParseData`, `EmitObjectInfoList`, `CreateVariable` | `GetSimpleVariableName`, `CreateOp*`, `CreateIntObject`, `CreateNullVariable`, `CreateStringObject`, `CreateType*`, `EmitCommandParams`, `EmitVariableList`, `ParseDefFile`, `GetParsedDefFile`, `EvalInitExpr`, `CreateVariableInScope` | `parser.obj` |
| `Server_Query`, `Server_QueryAffect`, `Server_FindPosInFetchedTargetIdHash`, `Server_AddToFetchedTargetIdHash`, `Server_BuildServerPathFromTargetFileId`, `Server_TouchFile`, `Server_EscapePerforceFilepath`, `Server_GetFileWriteable`, `Server_GetFileCrcAndLength`, `Server_AssetChecksumGet`, `Server_GetSourceFileVersion`, `Server_GetSourceFileVersion_Core`, `Server_CheckSourceFileVersion`, `Server_CheckCachedAssetId`, `Server_TryCachedAssetId`, `Server_FetchCachedAssetId`, `Server_FetchTargetFile`, `Server_AddSourceFile`, `Server_AddCachedAssetSourceFilesToImport`, `Server_GetSourceFileId`, `Server_GetTargetFileId`, `Server_AbortCachingAsset`, `Server_Checksum128ToString`, `Server_StrCpyFixSlashes`, `Server_SelectAsset`, `Server_FetchCachedAsset`, `Server_AddSourceToAsset`, `Server_AddTargetToAsset` | shorter or generic names | `server.obj` |
| `TypeIndirect` (class in `TypeRef.cpp/.h`) | `TypeRef` | the assertion message in the binary already names it |
| `SortStrings`, `ProcessEvent`, `AddBefore`, `Remove`, `SkipBlock`, `SkipParameters`, `InitSet` | `CompareEntries`, `ProcessCommand`, `InsertBefore`, `RemoveFromList`, `SkipBraces`, `SkipParens`, `BuildMap` | methods of `Variable`, `ValueMap`, the lexer |
| `DefFile` | `DefFileEntry` | **not applied**, see below |

The map also contains most other names of the tree already (`newAlloc`, `assertive_fpustate`, the `Value*`
and `Type*` classes, `Server_*`).

## Chosen without evidence

- `prof_compare` (static comparison function of the profile report).
- All local variable and parameter names.
- The files stay named `TypeRef.cpp` / `TypeRef.h`: the assertion file paths stored in the binary say
  `TypeRef.cpp`, while the message text names `TypeIndirect`.

## Names that cannot be changed

Renaming `DefFileEntry` to the map's `DefFile` changes the generated code (an instruction pair in
`ConvertInfo` is scheduled differently), because the type name takes part in the mangled names of the
`std::map` instantiations. The in-tree name is kept.
