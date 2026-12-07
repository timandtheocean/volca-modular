// Pre-analysis setup for the volca modular flash image (STM32F4, flash.bin @ 0x08000000).
// Adds RAM / peripheral memory blocks, labels the vector table and creates
// functions at every vector so auto-analysis finds the code in both the
// bootloader (0x08000000) and the application (0x08010000).
//@category volca
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.data.DWordDataType;
import ghidra.program.model.data.PointerDataType;
import ghidra.program.model.mem.Memory;
import ghidra.program.model.mem.MemoryBlock;
import ghidra.program.model.symbol.SourceType;

public class SetupVolca extends GhidraScript {
    private static final String[] CORE_VECTORS = {
        "initial_sp", "Reset", "NMI", "HardFault", "MemManage", "BusFault",
        "UsageFault", "rsvd7", "rsvd8", "rsvd9", "rsvd10", "SVCall",
        "DebugMon", "rsvd13", "PendSV", "SysTick" };

    private void block(String name, long start, long size, boolean volatil) throws Exception {
        Memory mem = currentProgram.getMemory();
        Address a = toAddr(start);
        if (mem.getBlock(a) != null) return;
        MemoryBlock b = mem.createUninitializedBlock(name, a, size, false);
        b.setRead(true); b.setWrite(true); b.setExecute(false);
        b.setVolatile(volatil);
    }

    @Override
    protected void run() throws Exception {
        // flash is read-only so the decompiler can inline literal-pool constants
        MemoryBlock flash = currentProgram.getMemory().getBlock(toAddr(0x08000000L));
        flash.setName("FLASH");
        flash.setWrite(false);
        flash.setExecute(true);

        block("SRAM", 0x20000000L, 0x10000, false);
        block("PERIPH", 0x40000000L, 0x00080000, true);
        block("PERIPH_BB", 0x42000000L, 0x01000000, true);
        block("SCS", 0xE000E000L, 0x1000, true);

        // whole image is Thumb code (Cortex-M) - the Cortex language already defaults to it
        try {
            currentProgram.getProgramContext().setValue(
                currentProgram.getProgramContext().getRegister("TMode"),
                toAddr(0x08000000L), toAddr(0x0801FFFFL), java.math.BigInteger.ONE);
        } catch (Exception e) {
            println("TMode range not set: " + e.getMessage());
        }

        Address vt = toAddr(0x08000000L);
        int nvec = 16 + 86;  // STM32F401/F411 have <= 86 IRQs
        for (int i = 0; i < nvec; i++) {
            Address slot = vt.add(4L * i);
            String name = i < 16 ? CORE_VECTORS[i] : String.format("IRQ%d", i - 16);
            long v = getInt(slot) & 0xffffffffL;
            clearListing(slot, slot.add(3));
            if (i == 0) { createData(slot, DWordDataType.dataType); createLabel(slot, "vec_initial_sp", true); continue; }
            createData(slot, PointerDataType.dataType);
            createLabel(slot, "vec_" + name, true);
            if ((v & 1) == 1 && v >= 0x08000000L && v < 0x08020000L) {
                Address fn = toAddr(v & ~1L);
                if (getFunctionAt(fn) == null) {
                    disassemble(fn);
                    createFunction(fn, null);
                }
                if (getSymbolAt(fn) == null || getSymbolAt(fn).getSource() == SourceType.DEFAULT) {
                    createLabel(fn, name + "_Handler", true);
                }
            }
        }
        createLabel(toAddr(0x08010000L), "app_header", true);
        println("volca setup done");
    }
}
