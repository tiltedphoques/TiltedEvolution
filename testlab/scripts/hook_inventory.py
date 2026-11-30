"""EVB-ENG-01: inventory of Address-Library pointers and hooks in Code/client.

Evidence: source code + ID resolved in versionlib-1-7-104-0.bin + first bytes read from SkyrimSE.exe.
Calling convention, layout and threads are NOT verified here (needs IDA/Ghidra).
"""
import pathlib
import re
import sys

sys.path.insert(0, str(pathlib.Path(__file__).parent))
import resolve_ids as R  # noqa: E402

root = pathlib.Path(__file__).resolve().parents[2] / "Code" / "client"
ptr = re.compile(r'POINTER_SKYRIMSE\(\s*([^,]+?)\s*,\s*(\w+)\s*,\s*(\d+)\s*\)')
hook = re.compile(r'TP_HOOK(?:_IMMEDIATE)?\(\s*&(\w+)\s*,\s*(\w+)\s*\)')
asg = re.compile(r'(\w+)\s*=\s*(\w+)\.Get\(\)')
ptrs, hooks, ids = [], [], {}
for p in sorted(root.rglob("*.cpp")):
    rel = p.relative_to(root.parent.parent).as_posix()
    declarations, bindings = {}, {}
    for n, line in enumerate(p.read_text(encoding="utf-8", errors="ignore").splitlines(), 1):
        if line.lstrip().startswith("//"):
            continue
        m = ptr.search(line)
        if m:
            name, address_id = m.group(2), int(m.group(3))
            ptrs.append((rel, n, m.group(1), name, address_id))
            declarations[name] = n
            ids.setdefault(address_id, []).append(f"{name} ({rel}:{n})")
        a = asg.search(line)
        if a:
            bindings[a.group(1)] = declarations.get(a.group(2))
        h = hook.search(line)
        if h:
            hooks.append((rel, n, h.group(1), h.group(2), bindings.get(h.group(1))))

hooks_by_declaration = {}
unmatched = []
for rel, line, original, detour, declaration in hooks:
    if declaration is None:
        unmatched.append((rel, line, original, detour))
    else:
        hooks_by_declaration.setdefault((rel, declaration), []).append(f"{detour} ({rel}:{line})")

_f, _v, DB = R.load_db(R.GAME / "Data/SKSE/Plugins/versionlib-1-7-104-0.bin")
EXE = (R.GAME / "SkyrimSE.exe").read_bytes()
SECS = R.pe_sections(EXE)


def prolog(i):
    if i not in DB:
        return "ID AUSENTE", ""
    rva = DB[i]
    for n, va, vs, rs, raw in SECS:
        if va <= rva < va + max(vs, rs):
            delta = rva - va
            prefix = EXE[raw + delta:raw + min(delta + 12, rs)].hex(" ") if delta < rs else ""
            return f"0x{rva:X} ({n})", prefix
    return f"0x{rva:X} (fora de secao)", ""


out = ["# EVB-ENG-01 · Inventário de ponteiros e hooks (1.7.104)", "",
       "Gerado por `testlab/scripts/hook_inventory.py`. **Evidência: código-fonte + ID resolvido em "
       "`versionlib-1-7-104-0.bin` (formato 5, tabela u32 por ID) + 12 primeiros bytes lidos do `SkyrimSE.exe`.** "
       "A relação de hooks usa declarações e atribuições diretas anteriores no mesmo arquivo.",
       "As instalações condicionais e os casos sem atribuição direta pedem revisão manual.",
       "Convenção de chamada, layout e threads continuam NÃO VERIFICADOS (exigem IDA/Ghidra).", "",
       f"Total: {len(ptrs)} declarações Address Library, {len(hooks)} locais TP_HOOK "
       f"({len(hooks) - len(unmatched)} ligados diretamente, {len(unmatched)} para revisão).", "",
       "| Arquivo:linha | Nome | ID | Tipo | Detour no código | RVA (seção) | Bytes no arquivo | ABI/threads |",
       "|---|---|---|---|---|---|---|---|"]
for rel, n, t, name, i in ptrs:
    detours = hooks_by_declaration.get((rel, n), [])
    hs = ", ".join(detours) if detours else "—"
    rva, pb = prolog(i)
    out.append(f"| {rel}:{n} | {name} | {i} | `{t}` | {hs} | {rva} | `{pb}` | NÃO VERIFICADO |")
dup = {i: n for i, n in ids.items() if len(n) > 1}
out += ["", "## IDs referenciados por mais de um nome", ""]
out += [f"- {i}: {', '.join(n)}" for i, n in dup.items()] or ["- nenhum"]
out += ["", "## Hooks sem ligação direta à Address Library", ""]
out += [f"- {original} → {detour} ({rel}:{line})" for rel, line, original, detour in unmatched] or ["- nenhum"]
pathlib.Path(sys.argv[1]).write_text("\n".join(out) + "\n", encoding="utf-8")
print(len(ptrs), len(hooks), len(dup), len(unmatched))
