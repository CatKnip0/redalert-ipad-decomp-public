// Applies config/symbols.txt to the program: creates missing functions, splits functions that Ghidra merged
// through a tail call (see splitMerged), sets names and class namespaces, gives methods the __thiscall
// convention (so `this` takes the class struct from include/ra), labels data and named points inside functions.
// Names the binary already provides (imported symbols, Obj-C) are never overwritten.
// Args: <symbols.txt> <report file>
//@category RedAlertDecomp
import java.io.PrintWriter;
import java.math.BigInteger;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.*;

import ghidra.app.cmd.disassemble.DisassembleCommand;
import ghidra.app.cmd.function.CreateFunctionCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.lang.Register;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;

public class ApplySymbols extends GhidraScript {

    private Namespace getNs(String path, boolean asClass) throws Exception {
        SymbolTable st = currentProgram.getSymbolTable();
        Namespace ns = currentProgram.getGlobalNamespace();
        String[] parts = path.split("::");
        for (int i = 0; i < parts.length; i++) {
            Namespace next = st.getNamespace(parts[i], ns);
            if (next == null) {
                if (asClass && i == parts.length - 1) next = st.createClass(ns, parts[i], SourceType.USER_DEFINED);
                else next = st.createNameSpace(ns, parts[i], SourceType.USER_DEFINED);
            }
            else if (asClass && i == parts.length - 1 && !(next instanceof GhidraClass)) {
                next = ghidra.app.util.NamespaceUtils.convertNamespaceToClass(next);
            }
            ns = next;
        }
        return ns;
    }

    private boolean isOurs(Symbol s) {
        if (s == null) return true;
        SourceType t = s.getSource();
        return t == SourceType.DEFAULT || t == SourceType.ANALYSIS || t == SourceType.USER_DEFINED;
    }

    // --- tail calls ---------------------------------------------------------------------------------------
    // gcc ends a function with a plain `b other` when its last act is a call. If nothing else calls `other`,
    // Ghidra's analysis takes the branch for a jump and swallows `other` into the caller's body.

    private Instruction[] jumpsTo(Address t) {
        List<Instruction> out = new ArrayList<>();
        for (ghidra.program.model.symbol.Reference r : getReferencesTo(t)) {
            if (!r.getReferenceType().isJump()) continue;
            Instruction i = getInstructionAt(r.getFromAddress());
            if (i != null) out.add(i);
        }
        return out.toArray(new Instruction[0]);
    }

    /** true when the code just before `a` runs on into `a` */
    private boolean fallsInto(Address a) {
        Instruction prev = getInstructionBefore(a);
        return prev != null && a.equals(prev.getFallThrough());
    }

    /** Marks jumps to function entry `t` coming from other functions as call + return. */
    private int markTailCalls(Address t, Function owner) {
        int n = 0;
        for (Instruction i : jumpsTo(t)) {
            if (i.getFlowOverride() != FlowOverride.NONE) continue;
            Function from = getFunctionContaining(i.getAddress());
            if (from != null && from.equals(owner)) continue;
            i.setFlowOverride(FlowOverride.CALL_RETURN);
            n++;
        }
        return n;
    }

    /** Makes `t`, now inside `c`, a function of its own. */
    private Function splitOut(Function c, Address t) throws Exception {
        for (Instruction i : jumpsTo(t))
            if (i.getFlowOverride() == FlowOverride.NONE && (i.getAddress().compareTo(t) < 0) == (c.getEntryPoint().compareTo(t) < 0))
                i.setFlowOverride(FlowOverride.CALL_RETURN);
        AddressSet body = new AddressSet(CreateFunctionCmd.getFunctionBody(currentProgram, c.getEntryPoint(), true, monitor));
        if (body.contains(t)) return null;   // still reached without a jump: not a separate function
        body = body.intersect(c.getBody());
        c.setBody(body);
        return createFunction(t, null);
    }

    /** Entry point merged into `f` by a tail call, or null: a jump target that lies before f's entry with no
     *  fall-through into the entry, or behind another function that sits in between. */
    private Address mergedEntry(Function f) {
        FunctionManager fm = currentProgram.getFunctionManager();
        Address e = f.getEntryPoint();
        for (Instruction i : currentProgram.getListing().getInstructions(f.getBody(), true)) {
            if (!i.getFlowType().isJump() || i.getFlowOverride() != FlowOverride.NONE || !i.getFlowType().isUnConditional()) continue;
            for (Address t : i.getFlows()) {
                if (t.equals(e) || !f.getBody().contains(t)) continue;
                if (t.compareTo(e) < 0) {
                    if (!fallsInto(e) && i.getAddress().compareTo(e) >= 0) return t;
                }
                else if (i.getAddress().compareTo(t) < 0) {
                    FunctionIterator it = fm.getFunctions(e.next(), true);
                    if (it.hasNext() && it.next().getEntryPoint().compareTo(t) < 0) {
                        Function g = getFunctionAfter(f);
                        if (g != null && g.getEntryPoint().compareTo(i.getAddress()) > 0) return t;
                    }
                }
            }
        }
        return null;
    }

    private int splitMerged(PrintWriter rep) throws Exception {
        int split = 0;
        Set<Address> given = new HashSet<>();
        boolean again = true;
        while (again) {
            again = false;
            List<Function> all = new ArrayList<>();
            for (Function f : currentProgram.getFunctionManager().getFunctions(true)) all.add(f);
            for (Function f : all) {
                Address t = f.isThunk() ? null : mergedEntry(f);
                if (t == null || !given.add(t)) continue;
                Function g = splitOut(f, t);
                rep.println((g == null ? "NOSPLIT 0x" : "SPLIT 0x") + t + " from 0x" + f.getEntryPoint());
                if (g != null) { split++; again = true; }
            }
        }
        return split;
    }

    private Function create(Address a, Register tmode) throws Exception {
        if (getInstructionAt(a) == null) {
            if (tmode != null) {
                Function prev = getFunctionBefore(a);
                BigInteger v = prev == null ? BigInteger.ZERO
                    : currentProgram.getProgramContext().getValue(tmode, prev.getEntryPoint(), false);
                if (v == null) v = BigInteger.ZERO;
                currentProgram.getProgramContext().setValue(tmode, a, a, v);
            }
            DisassembleCommand cmd = new DisassembleCommand(a, null, true);
            cmd.applyTo(currentProgram, monitor);
        }
        return createFunction(a, null);
    }

    // --- switch statements --------------------------------------------------------------------------------
    // Ghidra's import recovers jump tables with the decompiler, under a time limit. LoadLevelStage jumps into the
    // 44 KB LoadMeshes, so on a slower PC that limit is hit and both functions are cut off at their switch.
    // gcc's table is plain to read: cmp rX, #N; addls pc, pc, rX, lsl #2; b default; b case 0; ... b case N.

    private int recoverSwitches(PrintWriter rep) throws Exception {
        int n = 0;
        for (boolean again = true; again; ) {
            again = false;
            List<Instruction> open = new ArrayList<>();
            for (Instruction i : currentProgram.getListing().getInstructions(true)) {
                if (!i.toString().matches("addls pc,pc,r\\d+, ?lsl #0x2")) continue;
                boolean known = false;
                for (ghidra.program.model.symbol.Reference r : i.getReferencesFrom()) known |= r.getReferenceType().isJump();
                if (!known) open.add(i);
            }
            for (Instruction i : open) {
                Function f = getFunctionContaining(i.getAddress());
                Instruction c = i.getPrevious();
                for (int k = 0; k < 4 && c != null && !c.getMnemonicString().equals("cmp"); k++) c = c.getPrevious();
                if (f == null || c == null || !c.getMnemonicString().equals("cmp") || c.getScalar(1) == null
                    || !i.toString().contains("," + c.getDefaultOperandRepresentation(0) + ",")) continue;
                long before = f.getBody().getNumAddresses(), last = c.getScalar(1).getUnsignedValue();
                if (last > 1000) continue;
                for (long k = 0; k <= last; k++) {
                    Address t = i.getAddress().add(8 + 4 * k);
                    if (getInstructionAt(t) == null) new DisassembleCommand(t, null, true).applyTo(currentProgram, monitor);
                    currentProgram.getReferenceManager().addMemoryReference(i.getAddress(), t, RefType.CONDITIONAL_COMPUTED_JUMP, SourceType.ANALYSIS, 0);
                }
                CreateFunctionCmd.fixupFunctionBody(currentProgram, f, monitor);
                rep.println("SWITCH 0x" + i.getAddress() + " in 0x" + f.getEntryPoint() + ": " + (last + 1) + " cases, " + before + " -> " + f.getBody().getNumAddresses() + " bytes");
                n++; again = true;
            }
        }
        return n;
    }

    @Override
    protected void run() throws Exception {
        String[] args = getScriptArgs();
        Register tmode = currentProgram.getRegister("TMode");
        FunctionManager fm = currentProgram.getFunctionManager();
        int split = 0, tails = 0, switches = 0;
        int created = 0, renamed = 0, kept = 0, inside = 0, failed = 0, labels = 0;
        try (PrintWriter rep = new PrintWriter(args[1], "UTF-8")) {
            // first make every documented entry point a function, then undo the tail-call merges, then name
            for (String line : Files.readAllLines(Paths.get(args[0]), StandardCharsets.UTF_8)) {
                line = line.strip();
                if (line.isEmpty() || line.startsWith("#")) continue;
                String[] p = line.split("\\s+", 5);
                if (!p[2].equals("func") && !p[2].equals("method") && !p[2].equals("vfunc")) continue;
                Address a = toAddr(Long.parseLong(p[0].substring(2), 16));
                if (fm.getFunctionAt(a) != null) continue;
                Function c = fm.getFunctionContaining(a);
                if (c == null) {
                    if (create(a, tmode) != null) { created++; rep.println("CREATED " + p[0] + " " + p[1]); }
                }
                else if (splitOut(c, a) != null) { split++; rep.println("SPLIT " + p[0] + " " + p[1] + " from 0x" + c.getEntryPoint()); }
            }
            switches = recoverSwitches(rep);
            split += splitMerged(rep);
            for (Function f : fm.getFunctions(true)) tails += markTailCalls(f.getEntryPoint(), f);
            for (String line : Files.readAllLines(Paths.get(args[0]), StandardCharsets.UTF_8)) {
                line = line.strip();
                if (line.isEmpty() || line.startsWith("#")) continue;
                String[] p = line.split("\\s+", 5);
                Address a = toAddr(Long.parseLong(p[0].substring(2), 16));
                String full = p[1], kind = p[2];
                String nsPath = full.contains("::") ? full.substring(0, full.lastIndexOf("::")) : null;
                String name = full.contains("::") ? full.substring(full.lastIndexOf("::") + 2) : full;
                try {
                    if (kind.equals("data") || kind.equals("vtable") || kind.equals("label")) {
                        Namespace ns = nsPath == null ? currentProgram.getGlobalNamespace() : getNs(nsPath, false);
                        Symbol prim = currentProgram.getSymbolTable().getPrimarySymbol(a);
                        if (prim != null && !isOurs(prim) && !prim.getName().startsWith("DAT_")) { kept++; rep.println("KEEP " + p[0] + " " + prim.getName(true) + " (wanted " + full + ")"); continue; }
                        Symbol s = createLabel(a, name, ns, true, SourceType.USER_DEFINED);
                        if (s != null) labels++;
                        continue;
                    }
                    Function f = fm.getFunctionAt(a);
                    if (f == null) {
                        Function c = fm.getFunctionContaining(a);
                        if (c != null) { inside++; rep.println("INSIDE " + p[0] + " " + full + " is inside " + c.getName(true) + " @ " + c.getEntryPoint()); continue; }
                        failed++;
                        rep.println("FAILED " + p[0] + " " + full + " (could not create a function)");
                        continue;
                    }
                    Symbol fs = f.getSymbol();
                    String cur = fs.getName();
                    boolean placeholder = cur.startsWith("FUN_") || cur.startsWith("thunk_FUN_");
                    if (!placeholder && fs.getSource() != SourceType.USER_DEFINED) { kept++; rep.println("KEEP " + p[0] + " " + f.getName(true) + " (wanted " + full + ")"); continue; }
                    boolean method = kind.equals("method") || kind.equals("vfunc");
                    Namespace ns = nsPath == null ? currentProgram.getGlobalNamespace() : getNs(nsPath, method);
                    f.setParentNamespace(ns);
                    f.setName(name, SourceType.USER_DEFINED);
                    if (method && ns instanceof GhidraClass)
                        f.setCallingConvention("__thiscall");
                    renamed++;
                }
                catch (Exception e) {
                    failed++;
                    rep.println("FAILED " + p[0] + " " + full + ": " + e.getMessage());
                }
            }
            rep.println(String.format("created %d, split from a neighbour %d, tail calls marked %d, named %d, labels %d, kept binary names %d, inside other functions %d, failed %d",
                created, split, tails, renamed, labels, kept, inside, failed));
        }
        println("ApplySymbols: switch tables read " + switches);
        println(String.format("ApplySymbols: created %d, split %d, tail calls %d, named %d, labels %d, kept %d, inside %d, failed %d",
            created, split, tails, renamed, labels, kept, inside, failed));
    }
}
