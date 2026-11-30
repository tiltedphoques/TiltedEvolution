"""EVB-NET-01: generate the protocol catalog from source (opcodes, message fields, handlers, send sites).
Static analysis only. No runtime claims. Usage: python testlab/scripts/protocol_catalog.py > docs-everbound/EVB-NET-01-catalogo-protocolo.md
"""
import io, re, sys

sys.stdout = io.TextIOWrapper(sys.stdout.buffer, encoding="utf-8")
from pathlib import Path

root = Path(__file__).resolve().parents[2]
code = root / "Code"
enc = code / "encoding"

def enum_names(text, name):
    body = re.search(r"enum %s\s*:\s*unsigned char\s*\{(.*?)\};" % name, text, re.S).group(1)
    out = []
    for item in body.split(","):
        item = re.sub(r"//.*", "", item).strip()
        if item and not item.endswith("Max"):
            out.append(item.split("=")[0].strip())
    return out

ops = (enc / "Opcodes.h").read_text(encoding="utf-8", errors="ignore")
client_ops = enum_names(ops, "ClientOpcode")
server_ops = enum_names(ops, "ServerOpcode")

messages = {}
for h in sorted((enc / "Messages").glob("*.h")):
    t = h.read_text(encoding="utf-8", errors="ignore")
    m = re.search(r"struct (\w+) final\s*:\s*(Client|Server)Message", t)
    if not m:
        continue
    name, side = m.group(1), m.group(2)
    opc = re.search(r"Opcode\s*=\s*(\w+)", t)
    tail = t.split("operator==", 1)[-1]
    tail = tail.split(";", 1)[-1] if "operator==" in t else t
    fields = []
    for line in tail.splitlines():
        line = line.strip()
        mm = re.match(r"^([A-Za-z_][\w:<>, ]*?)\s+(\w+)\s*(\{\})?\s*(=\s*[^;]+)?;$", line)
        if mm and "(" not in line and not line.startswith(("return", "using", "static")):
            fields.append(f"{mm.group(1).strip()} {mm.group(2)}")
    messages[name] = dict(side=side, opcode=opc.group(1) if opc else "?", fields=fields, header=h.name)

def grep(pattern, folder):
    rx = re.compile(pattern)
    hits = []
    for p in folder.rglob("*"):
        if p.suffix in (".cpp", ".h") and "Messages" not in p.parts and "encoding" not in p.parts:
            try:
                txt = p.read_text(encoding="utf-8", errors="ignore")
            except OSError:
                continue
            if rx.search(txt):
                hits.append(str(p.relative_to(code)).replace("\\", "/"))
    return sorted(set(hits))

print("# EVB-NET-01 · Catálogo do protocolo (gerado)\n")
print("Gerado por `testlab/scripts/protocol_catalog.py` a partir do código. **Análise estática**: confiabilidade por mensagem, limites e replay não foram medidos em runtime. Direção e arquivos de uso vêm de busca textual pelo nome da mensagem.\n")
print(f"- Opcodes de cliente: {len(client_ops)}. Opcodes de servidor: {len(server_ops)}. Mensagens definidas em `Code/encoding/Messages`: {len(messages)}.")
unmatched_c = [o for o in client_ops if o not in {m['opcode'] for m in messages.values()}]
unmatched_s = [o for o in server_ops if o not in {m['opcode'] for m in messages.values()}]
print(f"- Opcodes de cliente sem struct correspondente: {len(unmatched_c)}. De servidor: {len(unmatched_s)}.")
print("- **Versionamento atual:** o servidor compara `AuthenticationRequest.Version` com `BUILD_COMMIT` por igualdade de string (`GameServer.cpp`). Não há negociação de capacidade nem faixa de compatibilidade.")
print("- **Confiabilidade padrão:** `Player::Send`/`GameServer::Send` usam `kReliable` salvo indicação explícita.\n")
for title, side, names in (("Cliente → servidor", "Client", client_ops), ("Servidor → cliente", "Server", server_ops)):
    print(f"## {title}\n")
    print("| Opcode | Mensagem | Campos | Tratador/uso (arquivos) |")
    print("|---|---|---|---|")
    by_op = {m["opcode"]: (n, m) for n, m in messages.items() if m["side"] == side}
    for op in names:
        if op not in by_op:
            print(f"| {op} | — | — | sem struct em Messages/ |")
            continue
        n, m = by_op[op]
        fields = "; ".join(m["fields"]) or "—"
        if side == "Client":
            use = grep(r"PacketEvent<%s>" % n, code / "server")
            use += ["(envio) " + f for f in grep(r"\b%s\b" % n, code / "client")]
        else:
            use = ["(envio) " + f for f in grep(r"\b%s\b" % n, code / "server")]
            use += grep(r"\b%s\b" % n, code / "client")
        print(f"| {op} | `{n}` | {fields} | {', '.join(use[:4]) or '—'} |")
    print()
