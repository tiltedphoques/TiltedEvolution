"""EVB-NET-01 N5: send forged packets to a REAL dedicated server over loopback and record whether it survives.
No Skyrim, no game. Needs testlab/headless built (xmake -P testlab/headless).
Usage: python scripts/net_forge.py --label current --build build/windows/x64/releasedbg --out reports/net-forge
       python scripts/net_forge.py --label v184 --build reports/engine-qa-v02a/bin-v184 --out reports/net-forge
"""
import argparse, json, subprocess, sys, time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from lab.server import DedicatedServer  # noqa: E402

CLIENT = Path(__file__).resolve().parents[1] / "headless/build/windows/x64/releasedbg/everbound_headless.exe"


def run_client(port, password, mode, offset=0, timeout_ms=4000):
    cmd = [str(CLIENT), "--host", "127.0.0.1", "--port", str(port), "--password", password, "--mode", mode,
           "--timeout-ms", str(timeout_ms)]
    if mode == "forge-auth":
        cmd += ["--forge-offset", str(offset)]
    p = subprocess.run(cmd, capture_output=True, text=True, timeout=30)
    return p.returncode, p.stdout


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--label", required=True)
    ap.add_argument("--build", type=Path, required=True)
    ap.add_argument("--out", type=Path, required=True)
    ap.add_argument("--max-offset", type=int, default=90)
    a = ap.parse_args()
    out = a.out / a.label
    out.mkdir(parents=True, exist_ok=True)
    results = {"label": a.label, "build": str(a.build), "cases": [], "server_deaths": []}
    gen = 0

    def new_server():
        nonlocal gen
        gen += 1
        srv = DedicatedServer(out / f"server{gen}", build_dir=a.build.resolve())
        srv.start()
        return srv

    def case(name, mode, offset=0):
        nonlocal srv
        rc, text = run_client(srv.port, srv.password, mode, offset)
        time.sleep(0.4)
        alive = srv.proc.poll() is None
        accepted = "kAccepted" in text
        entry = {"case": name, "client_rc": rc, "accepted": accepted, "server_alive_after": alive}
        if not alive:
            entry["server_exit_code"] = srv.proc.returncode
            results["server_deaths"].append(name)
            srv = new_server()
        results["cases"].append(entry)
        print(json.dumps(entry), flush=True)

    srv = new_server()
    try:
        case("control-valid", "valid")
        case("forge-anim (RequestActionEvents, 2^35 booleans)", "forge-anim")
        for off in range(0, a.max_offset):
            case(f"forge-auth offset={off}", "forge-auth", off)
        case("control-valid-after", "valid")
    finally:
        srv.stop()
    (out / "result.json").write_text(json.dumps(results, indent=1), "utf-8")
    print(f"\n{a.label}: {len(results['cases'])} cases, server deaths: {len(results['server_deaths'])}")
    for d in results["server_deaths"]:
        print("  DIED:", d)


if __name__ == "__main__":
    main()
