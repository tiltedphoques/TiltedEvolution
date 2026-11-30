# EVB-ENG-01 · Evidência Ghidra: ID 37175 (STAB-003)

Evidência: Ghidra 12.1.4 headless sobre `SkyrimSE.exe` sha256 `846efccf…1402f` (1.7.104.0), projeto em `D:\tmp\everbound-qa\ghidra-proj` (fora do repo), script `D:\tmp\everbound-qa\ghidra-scripts\DecompileAt.java`. Pseudocódigo de decompilador = leitura, não prova de ABI. Datado 2026-11-28.

## Achados (verificados no decompilado)
1. **ID 37175 (RVA 0x670E20, VA 0x140670E20) é o destrutor de `Actor`, não de `Character`.** Ele grava `Actor::vftable` nos 10 slots de vtable do objeto (offsets 0x0,0x20,0x30,0x38,0xA0,0xB8,0xC0,0xD0,0xD8,0xE0), destrói a critical section, libera membros e chama o destrutor de `TESObjectREFR` (`FUN_1402dd6e0`). Recebe só `this` (RCX); o decompilador listou 4 parâmetros, mas só o primeiro é usado.
2. **Chamadores diretos:** `FUN_14073abc0` (deleting-destructor de `Character`: chama 37175 e depois `operator delete(this, 0x2b8)` se `flags&1`), `FUN_140740690` (destrutor de `PlayerCharacter`, que também chama 37175 pelo caminho 140741342) e o thunk 140768770; mais entradas em tabelas de vtable (DATA 143701e98).
3. **Construtor 40245 (RVA 0x739180)** chama o ctor de `Actor` (`FUN_140670c60`) e então grava `Character::vftable`; tamanho do objeto `Character` = 0x2B8.

## Consequências para STAB-003 / ADR do piloto
- O nome `s_characterDtor`/`HookCharacterDestructor` em `Code/client/Games/Skyrim/Actor.cpp:130,462,1335` é enganoso: o hook, se aplicado, dispara para **todo Actor** destruído (inclusive `PlayerCharacter` e outros descendentes), e as vtables mudam durante o teardown. A entrada do detour precede as escritas de vtable feitas pelo corpo de 37175, mas pode suceder às escritas do destrutor derivado. A extensão deve ser identificada pela proveniência da alocação. O singleton já está zerado no caminho do jogador até 37175. Veja [a auditoria da ordem de teardown](EVB-ENG-01-contratos-nativos.md#proveniência-da-extensão-e-ordem-de-teardown).
- O prólogo (`40 57 41 56 41 57 48 83 ec 30 48 c7 44 24 20 fe`) é um ponto de hook normal (≥5 bytes, sem RIP-relative nos 5 primeiros — instruções `push`/`sub rsp`/`mov [rsp+20h]`), compatível com trampolim de 5–14 bytes.
- **Ainda não verificado:** em qual thread o destrutor roda; se `ActorExtension` é liberado antes/depois deste corpo; reentrada. Isso pede análise dos chamadores de `FUN_14073abc0` (descarga de célula/`BSTaskPool`) ou teste em jogo.
- Recomendação: renomear o símbolo para `ActorDestructor` ao aplicar STAB-003 e registrar no ADR que o piloto de lifecycle atua sobre `Actor`.
