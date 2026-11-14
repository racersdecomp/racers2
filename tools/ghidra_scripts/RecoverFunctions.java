// Recover functions that auto-analysis missed in a 32-bit x86 PE (written for an MSVC 6 C++
// binary without RTTI), and detect vtables / function-pointer tables.
//
// Methods, applied in this order (each new function is recorded with the method that made it):
//   data_ptr     targets of pointer-sized values in the non-executable initialized blocks
//                (.rdata/.data) that point into executable memory outside any function body.
//                Runs of consecutive pointers are treated as tables; isolated pointers need a
//                plausible function start (see plausibleStart).
//   code_ref     targets of non-flow (data) references from instructions, e.g. "push offset fn"
//                (callbacks, EH handlers) or "mov eax, offset fn". For data_ptr and code_ref a
//                lone "ret"/"ret n" followed by padding is accepted (empty callbacks).
//   orphan_code  already-disassembled instructions that belong to no function, at a "head":
//                not reached by fall-through, preceded by padding or a ret/jmp, and not a switch
//                case (no references from jump tables, computed jumps or conditional jumps).
//   gap_sweep    undisassembled bytes on a 16-byte boundary right after 0x90/0xCC padding or a ret,
//                that pseudo-disassemble to a well-formed subroutine (PseudoDisassembler
//                checkValidSubroutine: terminates, no bad instructions, no overlap with existing
//                code/data, no offcut references).
//   thunk_target direct jmp target of a new entry that is a lone jmp (e.g. the static-initializer
//                thunks listed in the CRT initializer table), made by this script or by Ghidra's
//                thunk resolution.
//   analysis     anything else Ghidra's auto-analysis created meanwhile (call targets etc.).
// orphan_code and gap_sweep are repeated (with auto-analysis in between) until nothing changes.
//
// Conservative rules: a target must not lie in an existing function body or in defined data, must
// not itself look like a jump table (>= 2 consecutive code pointers), and the function body Ghidra
// would compute must not intersect any existing function body; otherwise it is skipped. Each batch
// of candidates is validated first, then all entries get placeholder functions, and only then are
// bodies computed, so a new body stops at the next entry instead of swallowing it (see createAll).
// Undisassembled candidates (gap_sweep) and orphan heads without call references are also rejected
// when a nearby jcc/short jmp encodes a branch to them (likely a label inside another function).
// For data_ptr targets blocked only by orphan instructions that are out of sync with the target's
// own disassembly (garbage from a coincidental pointer), those instructions and the data
// references to offcut addresses are removed; the amount is reported.
//
// Tables: after recovery, consecutive 4-aligned pointers to function entry points in .rdata/.data
// form runs; a run is split wherever a slot is referenced (from code or data), since without RTTI
// adjacent vtables are otherwise contiguous. Tables in read-only blocks are labelled vtable_<addr>,
// tables in writable blocks ftable_<addr>; single-slot tables are kept only when referenced from code
// and in a read-only block. Slots get pointer data types where the bytes were undefined.
//
// Modifies the program: run headless WITHOUT -readOnly so changes are saved.
// Args: <output dir>  (writes recovered.csv, rejected.csv, vtables.csv, functables.csv and
//                      recover_summary.txt; vtables.csv/functables.csv: address,slots,functions
//                      with the slot targets separated by ';')
// Running it again on an already-recovered program is safe; it only finds what is left.
//@category LR2
import java.io.File;
import java.io.PrintWriter;
import java.util.ArrayList;
import java.util.Collections;
import java.util.HashSet;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.Set;
import java.util.TreeMap;
import java.util.TreeSet;

import ghidra.app.cmd.disassemble.DisassembleCommand;
import ghidra.app.cmd.function.CreateFunctionCmd;
import ghidra.app.script.GhidraScript;
import ghidra.app.util.PseudoDisassembler;
import ghidra.app.util.PseudoFlowProcessor;
import ghidra.app.util.PseudoInstruction;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressRange;
import ghidra.program.model.address.AddressSet;
import ghidra.program.model.address.AddressSetView;
import ghidra.program.model.data.PointerDataType;
import ghidra.program.model.listing.CodeUnit;
import ghidra.program.model.listing.Data;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.FunctionIterator;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.listing.InstructionIterator;
import ghidra.program.model.listing.Listing;
import ghidra.program.model.mem.Memory;
import ghidra.program.model.mem.MemoryBlock;
import ghidra.program.model.symbol.FlowType;
import ghidra.program.model.symbol.RefType;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.ReferenceManager;
import ghidra.program.model.symbol.SourceType;
import ghidra.program.model.symbol.Symbol;

public class RecoverFunctions extends GhidraScript {

	private static final int MAX_ROUNDS = 6;

	private Memory mem;
	private Listing listing;
	private ReferenceManager refs;
	private PseudoDisassembler pdis;
	private AddressSet exec;
	private List<MemoryBlock> dataBlocks;
	private AddressSet funcBodies;
	private Set<Long> codeImmediates;
	private final Map<Address, String> created = new TreeMap<>();
	private final Map<String, Integer> rejects = new LinkedHashMap<>();
	private final List<String> rejectRows = new ArrayList<>();
	private final AddressSet bogusCleared = new AddressSet();
	private final Set<Address> entriesBefore = new HashSet<>();
	private final Map<Address, AddressSet> bodiesBefore = new TreeMap<>();
	private int restoredBodies;
	private int removedSplits;

	@Override
	public void run() throws Exception {
		String[] args = getScriptArgs();
		File outDir = new File(args.length > 0 ? args[0] : "ghidra_out2");
		outDir.mkdirs();
		mem = currentProgram.getMemory();
		listing = currentProgram.getListing();
		refs = currentProgram.getReferenceManager();
		pdis = new PseudoDisassembler(currentProgram);
		pdis.setRespectExecuteFlag(true);

		exec = new AddressSet();
		dataBlocks = new ArrayList<>();
		for (MemoryBlock b : mem.getBlocks()) {
			if (!b.isInitialized() || b.isOverlay()) {
				continue;
			}
			if (b.isExecute()) {
				exec.addRange(b.getStart(), b.getEnd());
			}
			else if (b.isRead()) {
				dataBlocks.add(b);
			}
		}
		int before = countFunctions();
		FunctionIterator fi = currentProgram.getFunctionManager().getFunctions(true);
		while (fi.hasNext()) {
			Function f = fi.next();
			entriesBefore.add(f.getEntryPoint());
			bodiesBefore.put(f.getEntryPoint(), new AddressSet(f.getBody()));
		}
		println("functions before: " + before);
		recomputeBodies();
		codeImmediates = scanCodeImmediates();

		// 1. pointers in data blocks
		Map<Address, List<Address>> slotsByTarget = collectDataPointers();
		TreeSet<Address> cand = new TreeSet<>();
		for (Map.Entry<Address, List<Address>> e : slotsByTarget.entrySet()) {
			Address t = e.getKey();
			boolean inRun = false;
			for (Address slot : e.getValue()) {
				inRun |= isCodePtr(slot.subtract(4)) || isCodePtr(slot.add(4));
			}
			if (inRun || plausibleStart(t)) {
				cand.add(t);
			}
			else {
				reject("data_ptr: isolated pointer, implausible start", t);
			}
		}
		createAll(cand, "data_ptr");
		analyze("data_ptr");

		// 2. data references from instructions
		createAll(collectCodeDataRefTargets(), "code_ref");
		analyze("code_ref");

		// 3/4. orphan instruction heads and gap sweep, until fixpoint
		for (int round = 0; round < MAX_ROUNDS; round++) {
			int n = created.size();
			createAll(collectOrphanHeads(), "orphan_code");
			analyze("orphan_code");
			createAll(collectGapCandidates(), "gap_sweep");
			analyze("gap_sweep");
			println("round " + round + ": +" + (created.size() - n));
			if (created.size() == n) {
				break;
			}
		}

		// 5. auto-analysis may have split pre-existing functions (e.g. SEH filter/handler blocks
		//    referenced from scope tables); undo that so existing bodies stay as they were
		restoreCarvedBodies();

		// 6. tables
		recomputeBodies();
		List<Table> tables = findTables();
		labelTables(tables);

		int after = countFunctions();
		writeOutputs(outDir, tables, before, after);
	}

	// ---------------------------------------------------------------- candidates

	/** target -> slot addresses, for 4-aligned dwords in data blocks pointing into exec gaps. */
	private Map<Address, List<Address>> collectDataPointers() throws Exception {
		Map<Address, List<Address>> m = new TreeMap<>();
		for (MemoryBlock b : dataBlocks) {
			Address p = alignUp(b.getStart(), 4);
			while (p.add(3).compareTo(b.getEnd()) <= 0) {
				Address t = ptrAt(p);
				if (t != null && exec.contains(t) && !funcBodies.contains(t)) {
					m.computeIfAbsent(t, k -> new ArrayList<>()).add(p);
				}
				p = p.add(4);
			}
		}
		println("data pointers into exec gaps: " + m.size() + " distinct targets");
		return m;
	}

	private TreeSet<Address> collectCodeDataRefTargets() throws Exception {
		TreeSet<Address> out = new TreeSet<>();
		InstructionIterator it = listing.getInstructions(exec, true);
		while (it.hasNext()) {
			Instruction in = it.next();
			for (Reference r : in.getReferencesFrom()) {
				RefType rt = r.getReferenceType();
				if (rt.isFlow() || !r.isMemoryReference()) {
					continue;
				}
				Address t = r.getToAddress();
				if (!exec.contains(t) || funcBodies.contains(t)) {
					continue;
				}
				if (in.getFlowType().isComputed() && in.getFlowType().isJump()) {
					continue; // jmp [table + reg*4]: the table itself
				}
				if (plausibleStart(t)) {
					out.add(t);
				}
				else {
					reject("code_ref: implausible start", t);
				}
			}
		}
		return out;
	}

	private TreeSet<Address> collectOrphanHeads() throws Exception {
		TreeSet<Address> out = new TreeSet<>();
		AddressSet orphan = exec.subtract(funcBodies);
		InstructionIterator it = listing.getInstructions(orphan, true);
		while (it.hasNext()) {
			Instruction in = it.next();
			Address x = in.getAddress();
			if (funcBodies.contains(x) || !isHead(x)) {
				continue;
			}
			boolean called = false;
			for (Reference r : refs.getReferencesTo(x)) {
				called |= r.getReferenceType().isCall();
			}
			// A data reference alone is not enough: coincidental (e.g. unaligned) values in data
			// can make Ghidra disassemble garbage at offcut addresses.
			if (called || prevIsPadding(x) || (x.getOffset() % 16 == 0 && prevIsRet(x))) {
				if (!called && nearbyBranchTo(x)) {
					reject("orphan_code: nearby branch targets it", x);
					continue;
				}
				out.add(x);
			}
		}
		return out;
	}

	private TreeSet<Address> collectGapCandidates() throws Exception {
		TreeSet<Address> out = new TreeSet<>();
		AddressSet gaps = exec.subtract(funcBodies);
		for (AddressRange r : gaps.getAddressRanges()) {
			Address x = alignUp(r.getMinAddress(), 16);
			while (x.compareTo(r.getMaxAddress()) <= 0) {
				if (listing.getInstructionContaining(x) == null &&
					listing.getDefinedDataContaining(x) == null &&
					(prevIsPadding(x) || prevIsRet(x))) {
					if (nearbyBranchTo(x)) {
						reject("gap_sweep: nearby branch targets it", x);
					}
					else {
						out.add(x);
					}
				}
				x = x.add(16);
			}
		}
		return out;
	}

	// ---------------------------------------------------------------- creation

	/**
	 * Create functions for a batch of candidates in four steps, so that no new body can swallow
	 * another new entry point: (1) validate every candidate against the current listing (pseudo-
	 * disassembly only), (2) disassemble the accepted ones and add direct targets of entries that
	 * are a lone jmp (thunks), (3) create every function with a one-instruction placeholder body,
	 * (4) compute the real bodies, now bounded by all entries, dropping any that would overlap an
	 * existing or another new body.
	 */
	private void createAll(TreeSet<Address> cands, String method) throws Exception {
		Map<Address, String> ok = new TreeMap<>();
		for (Address t : cands) {
			if (monitor.isCancelled()) {
				return;
			}
			if (validate(t, method)) {
				ok.put(t, method);
			}
		}
		for (Address t : new ArrayList<>(ok.keySet())) {
			if (listing.getInstructionAt(t) == null) {
				DisassembleCommand dc = new DisassembleCommand(t, null, true);
				dc.enableCodeAnalysis(false);
				dc.applyTo(currentProgram, monitor);
				if (listing.getInstructionAt(t) == null) {
					ok.remove(t);
					reject(method + ": disassembly failed", t);
				}
			}
		}
		// thunks: entry is a single direct jmp to code that is not yet a function
		List<Address> jmpFirst = new ArrayList<>();
		for (Address t : new ArrayList<>(ok.keySet())) {
			Address j = directJmpTarget(listing.getInstructionAt(t));
			if (j == null) {
				continue;
			}
			jmpFirst.add(t);
			if (!ok.containsKey(j) && exec.contains(j) && !funcBodies.contains(j) &&
				listing.getInstructionAt(j) != null &&
				currentProgram.getFunctionManager().getFunctionAt(j) == null && isHead(j)) {
				ok.put(j, "thunk_target");
			}
		}
		// placeholders: non-thunks first so thunk resolution finds its target already made
		List<Address> order = new ArrayList<>();
		for (Address t : ok.keySet()) {
			if (!jmpFirst.contains(t)) {
				order.add(t);
			}
		}
		order.addAll(jmpFirst);
		List<Address> placed = new ArrayList<>();
		for (Address t : order) {
			if (currentProgram.getFunctionManager().getFunctionAt(t) != null) {
				continue;
			}
			Instruction in = listing.getInstructionAt(t);
			CreateFunctionCmd cmd = new CreateFunctionCmd(null, t,
				new AddressSet(t, in.getMaxAddress()), SourceType.DEFAULT);
			if (cmd.applyTo(currentProgram, monitor) && cmd.getFunction() != null) {
				placed.add(t);
			}
			else {
				reject(ok.get(t) + ": CreateFunctionCmd failed", t);
			}
		}
		// real bodies
		AddressSet newBodies = new AddressSet();
		int n = 0;
		Collections.sort(placed);
		for (Address t : placed) {
			Function f = currentProgram.getFunctionManager().getFunctionAt(t);
			if (f == null) {
				continue;
			}
			AddressSetView body = f.isThunk() ? f.getBody()
					: CreateFunctionCmd.getFunctionBody(currentProgram, t, false, monitor);
			if (body.intersects(funcBodies) || body.intersects(newBodies)) {
				currentProgram.getFunctionManager().removeFunction(t);
				reject(ok.get(t) + ": body would overlap existing function", t);
				continue;
			}
			try {
				if (!f.isThunk()) {
					f.setBody(body);
				}
			}
			catch (Exception e) {
				currentProgram.getFunctionManager().removeFunction(t);
				reject(ok.get(t) + ": setBody failed", t);
				continue;
			}
			newBodies.add(f.getBody());
			created.put(t, ok.get(t));
			n++;
		}
		// mark single-jmp functions as thunks of their (now existing) target
		for (Address t : jmpFirst) {
			Function f = currentProgram.getFunctionManager().getFunctionAt(t);
			Address j = directJmpTarget(listing.getInstructionAt(t));
			if (f == null || f.isThunk() || j == null || f.getBody().getNumAddresses() !=
				listing.getInstructionAt(t).getLength()) {
				continue;
			}
			Function g = currentProgram.getFunctionManager().getFunctionAt(j);
			if (g != null) {
				f.setThunkedFunction(g);
			}
		}
		funcBodies.add(newBodies);
		println(method + ": " + cands.size() + " candidates, " + ok.size() + " accepted, " + n +
			" functions created");
	}

	/** Remove new functions whose entry lies inside a pre-existing body and restore that body. */
	private void restoreCarvedBodies() throws Exception {
		for (Map.Entry<Address, AddressSet> e : bodiesBefore.entrySet()) {
			Function f = currentProgram.getFunctionManager().getFunctionAt(e.getKey());
			AddressSet orig = e.getValue();
			if (f == null || f.getBody().equals(orig)) {
				continue;
			}
			FunctionIterator it = currentProgram.getFunctionManager().getFunctions(orig, true);
			List<Address> splits = new ArrayList<>();
			while (it.hasNext()) {
				Address g = it.next().getEntryPoint();
				if (!entriesBefore.contains(g)) {
					splits.add(g);
				}
			}
			for (Address g : splits) {
				currentProgram.getFunctionManager().removeFunction(g);
				created.remove(g);
				removedSplits++;
			}
			try {
				f.setBody(orig);
				restoredBodies++;
			}
			catch (Exception ex) {
				println("could not restore body of " + f.getEntryPoint() + ": " + ex.getMessage());
			}
		}
		println("restored " + restoredBodies + " pre-existing bodies, removed " + removedSplits +
			" functions that split them");
	}

	private Address directJmpTarget(Instruction in) {
		if (in == null) {
			return null;
		}
		FlowType ft = in.getFlowType();
		if (!ft.isJump() || ft.isConditional() || ft.isComputed()) {
			return null;
		}
		Address[] flows = in.getFlows();
		return flows.length == 1 ? flows[0] : null;
	}

	/** Checks a candidate entry against the current listing without changing it (except for
	 *  clearing out-of-sync orphan code in front of a data_ptr target, see clearBogusOrphans). */
	private boolean validate(Address t, String method) throws Exception {
		if (currentProgram.getFunctionManager().getFunctionAt(t) != null) {
			return false;
		}
		if (funcBodies.contains(t)) {
			reject(method + ": inside existing function", t);
			return false;
		}
		if (listing.getDefinedDataContaining(t) != null) {
			reject(method + ": in defined data", t);
			return false;
		}
		int b0 = mem.getByte(t) & 0xff;
		if (b0 == 0x90 || b0 == 0xcc || b0 == 0) {
			reject(method + ": starts with padding/zero", t);
			return false;
		}
		if (pointerRun(t) >= 2) {
			reject(method + ": looks like a jump table", t);
			return false;
		}
		if (!refsAllowEntry(t, method.equals("data_ptr") || method.equals("code_ref"))) {
			reject(method + ": switch case / branch target", t);
			return false;
		}
		Instruction at = listing.getInstructionAt(t);
		if (at == null) {
			if (listing.getInstructionContaining(t) != null) {
				reject(method + ": offcut into existing instruction", t);
				return false;
			}
			boolean referenced = method.equals("data_ptr") || method.equals("code_ref");
			if (!pdis.checkValidSubroutine(t, false, true, false) &&
				!(referenced && isLoneRet(t))) {
				// A table-referenced target may be blocked only by garbage instructions that
				// Ghidra disassembled out of sync (from a coincidental pointer); clear those.
				if (!method.equals("data_ptr") || !clearBogusOrphans(t)) {
					reject(method + ": not a valid subroutine", t);
					return false;
				}
			}
		}
		else if (!isHead(t)) {
			reject(method + ": reached by fall-through", t);
			return false;
		}
		return true;
	}

	/** Reject entries that are switch cases or targets of intra-procedural branches. With
	 *  strongEvidence (the address is taken in data or code) a jmp from orphan code is allowed:
	 *  that is typically a this-adjusting thunk tail-jumping to the target. */
	private boolean refsAllowEntry(Address t, boolean strongEvidence) {
		for (Reference r : refs.getReferencesTo(t)) {
			Address from = r.getFromAddress();
			RefType rt = r.getReferenceType();
			if (!from.isMemoryAddress()) {
				continue;
			}
			if (exec.contains(from)) {
				CodeUnit cu = listing.getCodeUnitContaining(from);
				if (cu instanceof Data) {
					return false; // jump table embedded in code
				}
				if (cu instanceof Instruction) {
					FlowType ft = ((Instruction) cu).getFlowType();
					if (rt.isComputed() && rt.isJump() || ft.isJump() && ft.isComputed()) {
						return false;
					}
					if (rt.isJump() && rt.isConditional()) {
						return false;
					}
					if (!strongEvidence && rt.isJump() && !funcBodies.contains(from) && !isHead(from)) {
						return false; // unconditional jump from orphan code that is not a thunk
					}
				}
			}
		}
		return true;
	}

	/** An instruction start not reached by fall-through from the preceding instruction. */
	private boolean isHead(Address x) {
		Address p = x.previous();
		if (p == null) {
			return true;
		}
		Instruction prev = listing.getInstructionContaining(p);
		if (prev == null) {
			return true;
		}
		if (prev.getFlowType().isCall()) {
			return false; // code after a (presumed no-return) call belongs to the caller
		}
		Address ft = prev.getFallThrough();
		return ft == null || !ft.equals(x);
	}

	/** Plausible function start for a pointer target: aligned, or after padding/ret/jmp. */
	private boolean plausibleStart(Address t) throws Exception {
		if (t.getOffset() % 16 == 0 || prevIsPadding(t) || prevIsRet(t)) {
			return true;
		}
		Instruction prev = listing.getInstructionContaining(t.previous());
		if (prev != null) {
			return !prev.hasFallthrough() && !prev.getFlowType().isCall() &&
				prev.getMaxAddress().next().equals(t);
		}
		// undisassembled: short or near jmp right before
		return byteAt(t, -2) == 0xeb || byteAt(t, -5) == 0xe9;
	}

	/**
	 * Inter-function padding right before x: two 0x90/0xCC bytes, or one after a ret. (A single
	 * 0xCC/0x90 byte is often the tail of an instruction, e.g. d9 cc = fxch st(4).)
	 */
	private boolean prevIsPadding(Address x) throws Exception {
		int b = byteAt(x, -1);
		if (b != 0x90 && b != 0xcc) {
			return false;
		}
		int b2 = byteAt(x, -2);
		return b2 == b || b2 == 0xc3 || (byteAt(x, -4) == 0xc2 && b2 == 0);
	}

	/** A trivial function: a lone ret / ret n followed by padding (e.g. empty atexit callbacks). */
	private boolean isLoneRet(Address t) throws Exception {
		int b = byteAt(t, 0);
		int len = b == 0xc3 ? 1 : b == 0xc2 ? 3 : 0;
		if (len == 0 || listing.getInstructionContaining(t.add(len - 1)) != null) {
			return false;
		}
		int n = byteAt(t, len);
		return (n == 0x90 || n == 0xcc) && (t.getOffset() % 16 == 0 || prevIsPadding(t));
	}

	private boolean prevIsRet(Address x) throws Exception {
		return byteAt(x, -1) == 0xc3 || (byteAt(x, -3) == 0xc2 && byteAt(x, -1) == 0);
	}

	// ---------------------------------------------------------------- tables

	private static class Table {
		Address addr;
		boolean readOnly;
		List<Address> slots = new ArrayList<>();
	}

	private List<Table> findTables() throws Exception {
		List<Table> out = new ArrayList<>();
		for (MemoryBlock b : dataBlocks) {
			Address p = alignUp(b.getStart(), 4);
			List<Address> run = new ArrayList<>();
			List<Address> runSlots = new ArrayList<>();
			while (true) {
				boolean end = p.add(3).compareTo(b.getEnd()) > 0;
				Address t = end ? null : ptrAt(p);
				boolean ok = t != null && currentProgram.getFunctionManager().getFunctionAt(t) != null;
				if (ok) {
					runSlots.add(p);
					run.add(t);
				}
				else {
					if (!run.isEmpty()) {
						splitRun(b, runSlots, run, out);
					}
					run = new ArrayList<>();
					runSlots = new ArrayList<>();
				}
				if (end) {
					break;
				}
				p = p.add(4);
			}
		}
		return out;
	}

	private void splitRun(MemoryBlock b, List<Address> slots, List<Address> targets,
			List<Table> out) {
		boolean ro = !b.isWrite();
		int runLen = slots.size();
		Table cur = null;
		for (int i = 0; i < slots.size(); i++) {
			Address s = slots.get(i);
			boolean referenced = isReferenced(s);
			if (cur == null || referenced) {
				if (cur != null) {
					addTable(cur, runLen, out);
				}
				cur = new Table();
				cur.addr = s;
				cur.readOnly = ro;
			}
			cur.slots.add(targets.get(i));
		}
		addTable(cur, runLen, out);
	}

	private void addTable(Table t, int runLen, List<Table> out) {
		if (t.slots.size() >= 2 || (runLen >= 2 && isReferenced(t.addr))) {
			out.add(t);
		}
		else if (t.readOnly && isReferencedFromCode(t.addr)) {
			out.add(t);
		}
	}

	private boolean isReferenced(Address a) {
		return refs.hasReferencesTo(a) || codeImmediates.contains(a.getOffset());
	}

	private boolean isReferencedFromCode(Address a) {
		if (codeImmediates.contains(a.getOffset())) {
			return true;
		}
		for (Reference r : refs.getReferencesTo(a)) {
			if (exec.contains(r.getFromAddress())) {
				return true;
			}
		}
		return false;
	}

	private void labelTables(List<Table> tables) throws Exception {
		for (Table t : tables) {
			String name = String.format("%s_%08x", t.readOnly ? "vtable" : "ftable", t.addr.getOffset());
			Symbol prim = currentProgram.getSymbolTable().getPrimarySymbol(t.addr);
			boolean makePrimary = prim == null || prim.getSource() == SourceType.DEFAULT ||
				prim.getName().startsWith("vtable_") || prim.getName().startsWith("ftable_");
			if (prim == null || !prim.getName().equals(name)) {
				currentProgram.getSymbolTable().createLabel(t.addr, name, SourceType.ANALYSIS);
				if (makePrimary) {
					Symbol s = currentProgram.getSymbolTable().getGlobalSymbol(name, t.addr);
					if (s != null) {
						s.setPrimary();
					}
				}
			}
			for (int i = 0; i < t.slots.size(); i++) {
				Address slot = t.addr.add(4L * i);
				Data d = listing.getDataAt(slot);
				if (d != null && !d.isDefined() &&
					listing.getDefinedDataContaining(slot.add(3)) == null &&
					listing.getInstructionContaining(slot) == null) {
					try {
						listing.createData(slot, PointerDataType.dataType);
					}
					catch (Exception e) {
						// leave as is
					}
				}
			}
		}
	}

	// ---------------------------------------------------------------- helpers

	private void analyze(String phase) {
		int n0 = countFunctions();
		analyzeChanges(currentProgram);
		recomputeBodies();
		int n1 = countFunctions();
		println("  analysis after " + phase + ": " + n0 + " -> " + n1 + " functions");
	}

	private void recomputeBodies() {
		funcBodies = new AddressSet();
		FunctionIterator it = currentProgram.getFunctionManager().getFunctions(true);
		while (it.hasNext()) {
			Function f = it.next();
			if (!f.isExternal()) {
				funcBodies.add(f.getBody());
			}
		}
	}

	private int countFunctions() {
		int n = 0;
		FunctionIterator it = currentProgram.getFunctionManager().getFunctions(true);
		while (it.hasNext()) {
			if (!it.next().isExternal()) {
				n++;
			}
		}
		return n;
	}

	/** Every unaligned dword in executable memory whose value falls in a data block. */
	private Set<Long> scanCodeImmediates() throws Exception {
		Set<Long> s = new HashSet<>();
		for (AddressRange r : exec.getAddressRanges()) {
			int len = (int) r.getLength();
			byte[] buf = new byte[len];
			mem.getBytes(r.getMinAddress(), buf);
			for (int i = 0; i + 3 < len; i++) {
				long v = (buf[i] & 0xffL) | (buf[i + 1] & 0xffL) << 8 | (buf[i + 2] & 0xffL) << 16 |
					(buf[i + 3] & 0xffL) << 24;
				for (MemoryBlock b : dataBlocks) {
					if (v >= b.getStart().getOffset() && v <= b.getEnd().getOffset()) {
						s.add(v);
						break;
					}
				}
			}
		}
		return s;
	}

	private Address ptrAt(Address p) {
		try {
			long v = mem.getInt(p) & 0xffffffffL;
			return p.getNewAddress(v);
		}
		catch (Exception e) {
			return null;
		}
	}

	private boolean isCodePtr(Address slot) {
		Address t = ptrAt(slot);
		return t != null && exec.contains(t);
	}

	/** Consecutive 4-aligned dwords from a that point into executable memory. */
	private int pointerRun(Address a) {
		if (a.getOffset() % 4 != 0) {
			return 0;
		}
		int n = 0;
		Address p = a;
		while (n < 4 && isCodePtr(p)) {
			n++;
			p = p.add(4);
		}
		return n;
	}

	private int byteAt(Address a, int delta) {
		try {
			return mem.getByte(a.add(delta)) & 0xff;
		}
		catch (Exception e) {
			return -1;
		}
	}

	private static Address alignUp(Address a, int n) {
		long r = a.getOffset() % n;
		return r == 0 ? a : a.add(n - r);
	}

	private void reject(String why, Address a) {
		rejects.merge(why, 1, Integer::sum);
		rejectRows.add(a + "," + why);
	}

	/**
	 * True if a short/near conditional jump or a short jmp within +-512 bytes encodes a branch to
	 * x: then x is most likely a label inside some (unrecovered) function, not an entry point.
	 * Raw byte scan, so it may also reject real entries by coincidence (which is the safe side).
	 */
	private boolean nearbyBranchTo(Address x) {
		long xo = x.getOffset();
		for (long p = xo - 512; p < xo + 512; p++) {
			Address a;
			try {
				a = x.getNewAddress(p);
			}
			catch (Exception e) {
				continue;
			}
			if (!exec.contains(a)) {
				continue;
			}
			int b = byteAt(a, 0);
			if ((b >= 0x70 && b <= 0x7f) || b == 0xeb) {
				int rel = (byte) byteAt(a, 1);
				if (p + 2 + rel == xo) {
					return true;
				}
			}
			else if (b == 0x0f) {
				int b1 = byteAt(a, 1);
				if (b1 >= 0x80 && b1 <= 0x8f) {
					int rel = byteAt(a, 2) | byteAt(a, 3) << 8 | byteAt(a, 4) << 16 |
						byteAt(a, 5) << 24;
					if (p + 6 + rel == xo) {
						return true;
					}
				}
			}
		}
		return false;
	}

	/**
	 * For a target t whose pseudo-disassembled body collides only with orphan instructions (in no
	 * function) that are out of sync with it, clear those instructions. Returns true if t then
	 * passes the strict subroutine check.
	 */
	private boolean clearBogusOrphans(Address t) throws Exception {
		Set<Address> starts = new HashSet<>();
		boolean[] bad = { false };
		boolean[] ret = { false };
		AddressSet body = pdis.followSubFlows(t, 4000, new PseudoFlowProcessor() {
			@Override
			public boolean process(PseudoInstruction instr) {
				if (instr == null) {
					bad[0] = true;
					return false;
				}
				starts.add(instr.getAddress());
				ret[0] |= instr.getMnemonicString().toUpperCase().startsWith("RET");
				return true;
			}

			@Override
			public boolean followFlows(PseudoInstruction instr) {
				return true;
			}
		});
		if (bad[0] || !ret[0] || body.isEmpty() || body.intersects(funcBodies) ||
			listing.getDefinedData(body, true).hasNext()) {
			return false;
		}
		AddressSet bogus = new AddressSet();
		InstructionIterator it = listing.getInstructions(body, true);
		while (it.hasNext()) {
			Instruction in = it.next();
			if (!starts.contains(in.getAddress()) || !body.contains(in.getMaxAddress())) {
				bogus.add(in.getMinAddress(), in.getMaxAddress());
			}
		}
		Instruction first = listing.getInstructionContaining(body.getMinAddress());
		if (first != null && !first.getAddress().equals(body.getMinAddress())) {
			bogus.add(first.getMinAddress(), first.getMaxAddress());
		}
		if (bogus.isEmpty() || bogus.intersects(funcBodies)) {
			return false;
		}
		// clear everything Ghidra disassembled inside the body; it is redone from t
		AddressSet clearSet = new AddressSet(bogus);
		it = listing.getInstructions(body, true);
		while (it.hasNext()) {
			Instruction in = it.next();
			clearSet.add(in.getMinAddress(), in.getMaxAddress());
		}
		if (clearSet.intersects(funcBodies)) {
			return false;
		}
		clearListing(clearSet, true, false, false, false, false, false, false, false, false,
			false, false, false);
		bogusCleared.add(clearSet);
		// references from data to offcut addresses of the real code are coincidental values
		for (Address a : body.getAddresses(true)) {
			if (starts.contains(a)) {
				continue;
			}
			for (Reference r : refs.getReferencesTo(a)) {
				if (!exec.contains(r.getFromAddress())) {
					refs.delete(r);
				}
			}
		}
		if (pdis.checkValidSubroutine(t, false, true, false)) {
			return true;
		}
		// restore: re-disassemble from the starts of what was cleared
		for (AddressRange r : clearSet.getAddressRanges()) {
			disassemble(r.getMinAddress());
		}
		bogusCleared.delete(clearSet);
		return false;
	}

	private void writeOutputs(File outDir, List<Table> tables, int before, int after)
			throws Exception {
		Map<Address, String> all = new TreeMap<>(created);
		FunctionIterator it = currentProgram.getFunctionManager().getFunctions(true);
		Map<String, Integer> perMethod = new LinkedHashMap<>();
		for (String m : new String[] { "data_ptr", "code_ref", "orphan_code", "gap_sweep",
			"thunk_target", "analysis" }) {
			perMethod.put(m, 0);
		}
		Set<Address> thunkTargets = new HashSet<>();
		FunctionIterator ti = currentProgram.getFunctionManager().getFunctions(true);
		while (ti.hasNext()) {
			Function f = ti.next();
			if (f.isThunk() && f.getThunkedFunction(false) != null) {
				thunkTargets.add(f.getThunkedFunction(false).getEntryPoint());
			}
		}
		try (PrintWriter w = new PrintWriter(new File(outDir, "recovered.csv"), "UTF-8")) {
			w.println("address,size,method");
			while (it.hasNext()) {
				Function f = it.next();
				if (f.isExternal() || entriesBefore.contains(f.getEntryPoint())) {
					continue;
				}
				String m = all.get(f.getEntryPoint());
				if (m == null) {
					// made by Ghidra while/after we worked: thunk resolution or auto-analysis
					m = thunkTargets.contains(f.getEntryPoint()) ? "thunk_target" : "analysis";
				}
				w.printf("%s,%d,%s%n", f.getEntryPoint(), f.getBody().getNumAddresses(), m);
				perMethod.merge(m, 1, Integer::sum);
			}
		}
		try (PrintWriter w = new PrintWriter(new File(outDir, "rejected.csv"), "UTF-8")) {
			w.println("address,reason");
			for (String r : rejectRows) {
				w.println(r);
			}
		}
		writeTables(new File(outDir, "vtables.csv"), tables, true);
		writeTables(new File(outDir, "functables.csv"), tables, false);

		TreeMap<Integer, Integer> hist = new TreeMap<>();
		int vt = 0;
		long slots = 0;
		for (Table t : tables) {
			if (t.readOnly) {
				vt++;
				slots += t.slots.size();
				hist.merge(t.slots.size(), 1, Integer::sum);
			}
		}
		StringBuilder sb = new StringBuilder();
		sb.append(String.format("functions: %d -> %d (+%d)%n", before, after, after - before));
		for (Map.Entry<String, Integer> e : perMethod.entrySet()) {
			sb.append(String.format("  %-12s %d%n", e.getKey(), e.getValue()));
		}
		sb.append(String.format("vtables (read-only blocks): %d, %d slots%n", vt, slots));
		sb.append("  slot-count histogram: ").append(hist).append('\n');
		sb.append(String.format("function tables (writable blocks): %d%n", tables.size() - vt));
		sb.append(String.format("out-of-sync orphan instructions cleared: %d bytes%n",
			bogusCleared.getNumAddresses()));
		sb.append(String.format("pre-existing bodies restored: %d (removed %d splitting functions)%n",
			restoredBodies, removedSplits));
		sb.append("rejected candidates by reason:\n");
		List<String> keys = new ArrayList<>(rejects.keySet());
		Collections.sort(keys);
		for (String k : keys) {
			sb.append(String.format("  %-55s %d%n", k, rejects.get(k)));
		}
		println("\n" + sb);
		try (PrintWriter w = new PrintWriter(new File(outDir, "recover_summary.txt"), "UTF-8")) {
			w.print(sb);
		}
	}

	private void writeTables(File f, List<Table> tables, boolean readOnly) throws Exception {
		try (PrintWriter w = new PrintWriter(f, "UTF-8")) {
			w.println("address,slots,functions");
			for (Table t : tables) {
				if (t.readOnly != readOnly) {
					continue;
				}
				StringBuilder s = new StringBuilder();
				for (Address a : t.slots) {
					if (s.length() > 0) {
						s.append(';');
					}
					s.append(a);
				}
				w.printf("%s,%d,%s%n", t.addr, t.slots.size(), s);
			}
		}
	}
}
