// Writes where every function of __text starts, its instruction set, and which bytes are data (literal pools, switch
// tables) for the matching build (tools/matching/build.py). Runs after ApplySymbols, so its functions are included.
//   F <address> <A|T> <name>       function or thunk; A = ARM, T = Thumb
//   D <address> <bytes>            run of bytes that are not instructions
// Args: <output file>
//@category RedAlertDecomp
import java.io.PrintWriter;
import java.math.BigInteger;

import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.lang.Register;
import ghidra.program.model.listing.*;
import ghidra.program.model.mem.MemoryBlock;

public class ExportLayout extends GhidraScript {
    @Override
    protected void run() throws Exception {
        MemoryBlock text = currentProgram.getMemory().getBlock("__text");
        Register tmode = currentProgram.getRegister("TMode");
        int functions = 0;
        try (PrintWriter out = new PrintWriter(getScriptArgs()[0], "UTF-8")) {
            for (Function f : currentProgram.getFunctionManager().getFunctions(new AddressSet(text.getStart(), text.getEnd()), true)) {
                BigInteger t = currentProgram.getProgramContext().getValue(tmode, f.getEntryPoint(), false);
                out.println("F 0x" + f.getEntryPoint() + (t != null && t.intValue() == 1 ? " T " : " A ") + f.getName(true));
                functions++;
            }
            AddressSet code = new AddressSet();
            for (Instruction i : currentProgram.getListing().getInstructions(new AddressSet(text.getStart(), text.getEnd()), true))
                code.add(i.getMinAddress(), i.getMaxAddress());
            for (AddressRange r : new AddressSet(text.getStart(), text.getEnd()).subtract(code))
                out.println("D 0x" + r.getMinAddress() + " " + r.getLength());
        }
        println("ExportLayout: " + functions + " functions and thunks");
    }
}