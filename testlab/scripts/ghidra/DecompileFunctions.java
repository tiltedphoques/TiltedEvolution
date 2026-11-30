// Decompile the functions containing the given VAs and list who calls them. Read-only.
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.program.model.listing.Function;
import ghidra.program.model.symbol.Reference;
import java.io.PrintWriter;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;

public class DecompileFunctions extends GhidraScript {
    @Override
    protected void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length < 2) throw new IllegalArgumentException("Usage: DecompileFunctions.java <report> <VA>...");
        DecompInterface ifc = new DecompInterface();
        ifc.openProgram(currentProgram);
        try (PrintWriter out = new PrintWriter(Files.newBufferedWriter(Path.of(args[0]), StandardCharsets.UTF_8))) {
            for (int i = 1; i < args.length; ++i) {
                Function f = getFunctionContaining(toAddr(args[i]));
                out.printf("%n==== %s -> %s%n", args[i], f == null ? "no function" : f.getName() + " @ " + f.getEntryPoint());
                if (f == null) continue;
                int n = 0;
                for (Reference r : getReferencesTo(f.getEntryPoint())) {
                    if (n++ < 12) out.printf("  caller %s%n", r.getFromAddress());
                }
                out.printf("  caller_count=%d%n", n);
                DecompileResults res = ifc.decompileFunction(f, 60, monitor);
                out.println(res.decompileCompleted() ? res.getDecompiledFunction().getC() : "decompile failed: " + res.getErrorMessage());
            }
        }
    }
}
