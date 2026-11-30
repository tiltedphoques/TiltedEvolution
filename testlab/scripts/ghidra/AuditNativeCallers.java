// Write decoded caller and return windows for selected native function entries.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.symbol.Reference;
import java.io.PrintWriter;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;

public class AuditNativeCallers extends GhidraScript {
    private void printInstructions(PrintWriter output, Instruction instruction, int count) {
        for (int i = 0; instruction != null && i < count; ++i) {
            output.printf("  %s  %s%n", instruction.getAddress(), instruction);
            instruction = instruction.getNext();
        }
    }

    private Instruction previous(Instruction instruction, int count) {
        for (int i = 0; i < count && instruction.getPrevious() != null; ++i) {
            instruction = instruction.getPrevious();
        }
        return instruction;
    }

    @Override
    protected void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length < 2) {
            throw new IllegalArgumentException("Usage: AuditNativeCallers.java <report path> <entry VA>...");
        }

        try (PrintWriter output = new PrintWriter(Files.newBufferedWriter(Path.of(args[0]), StandardCharsets.UTF_8))) {
            for (int i = 1; i < args.length; ++i) {
                monitor.checkCancelled();
                Function function = getFunctionAt(toAddr(args[i]));
                if (function == null) {
                    output.printf("%n%s: no function at entry%n", args[i]);
                    continue;
                }

                output.printf("%n%s %s%n", function.getEntryPoint(), function.getName());
                int calls = 0;
                int tailTransfers = 0;
                int otherReferences = 0;
                for (Reference reference : getReferencesTo(function.getEntryPoint())) {
                    if (!reference.getReferenceType().isCall()) {
                        ++otherReferences;
                        continue;
                    }
                    Instruction call = getInstructionAt(reference.getFromAddress());
                    if (call != null) {
                        boolean jump = call.getMnemonicString().equalsIgnoreCase("JMP");
                        if (jump) {
                            ++tailTransfers;
                        } else {
                            ++calls;
                        }
                        Function caller = getFunctionContaining(call.getAddress());
                        output.printf("%s %s %s%n", jump ? "tail transfer" : "call", call.getAddress(),
                                      caller == null ? "(unknown caller)" : caller.getName());
                        printInstructions(output, previous(call, 5), 11);
                    }
                }
                output.printf("calls=%d tail transfers=%d other references=%d%n", calls, tailTransfers, otherReferences);

                var instructions = currentProgram.getListing().getInstructions(function.getBody(), true);
                while (instructions.hasNext()) {
                    monitor.checkCancelled();
                    Instruction instruction = instructions.next();
                    if (instruction.getMnemonicString().equalsIgnoreCase("RET")) {
                        output.printf("return %s%n", instruction.getAddress());
                        printInstructions(output, previous(instruction, 12), 13);
                    }
                }
            }
            if (output.checkError()) {
                throw new java.io.IOException("Could not write instruction windows.");
            }
        }
    }
}
