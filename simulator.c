#include "coursework.h"

/* ============================ HARDWARE: BEGIN ============================
 * Your CPU's hardware: every register, flag, buffer and cache that keeps
 * its value from one cycle to the next. At every Level, put ALL global
 * and static variables between these two lines. Types used here must be
 * defined here too.
 *
 * Level99 only: everything defined here is your design's area, which
 * `make check` reports. For Levels 0-4 you can ignore the area.
 * ========================================================================= */

 // The instruction cache has 16 slots with 8 instructions per slot. A line is the block of 8 consecutive instruction words.
#define BYTES_PER_WORD 4
#define WORDS_PER_LINE 8
#define SLOTS 16
#define BYTES_PER_LINE 32
uint32_t cache_line[SLOTS]; // cache_line[12] = 0x00000010 means the line at slot 12 starts at address 0x00000010
uint32_t cache_instructions[SLOTS][WORDS_PER_LINE]; // cache_instructions[12][2] = 0x00000010 means word 2 in slot 12 contains the instruction 0x00000010
uint8_t slot_assigned[SLOTS]; // slot_assigned[12] = 1 means slot 12 has been assigned a line, but its words can still be on their way
uint8_t cache_pending[SLOTS]; // cache_pending[12] = 00000100 means word 2 (only bit 2 from the right is 1) in slot 12 is on its way
uint8_t cache_ready[SLOTS]; // cache_ready[12] = 00100100 means words 2 and 5 in slot 12 is the only word ready to be used


/* The CPU is a multicycle machine. In this starter every instruction moves
 * through all five states in order, and the next IF starts only after its
 * WB. IF and MEM wait for memory; a state with nothing to do for an
 * instruction (MEM for an add, WB for a store) simply takes its one cycle.
 * Each cycle, the code sets next_state; at the next clock edge it becomes
 * state. If next_state is not changed, the CPU stays in the same state.
 * This simple machine is all that Levels 0-4 need. */
enum CpuState { // states happen in this order
    STATE_IF,   /* fetch: ask memory for the instruction at pc and wait */
    STATE_ID,   /* decode the instruction                              */
    STATE_EX,   /* execute: ALU work, branch decisions, addresses      */
    STATE_MEM,  /* load/store: ask memory and wait (others: nothing)   */
    STATE_WB    /* write the result to a register (if any)             */
};
enum CpuState state;       /* the state register: this cycle's state       */
enum CpuState next_state;  /* the state to enter at the next clock edge   */

uint32_t registers[32], pc, hi, lo, status, cause, epc, config;
uint32_t branch_pending, branch_target, in_delay_slot, delay_slot_target, pc_changed;
uint32_t instruction, opcode, rs, rt, rd, shamt, funct, immediate, jump_index;
uint32_t decoded_operation, decoded_valid;
uint32_t instruction_start;  /* 1 between two instructions                */
uint32_t mem_address;        /* address used by STATE_MEM                  */
uint32_t result, result_register; /* value and destination for STATE_WB  */

/* ============================= HARDWARE: END ============================= */

/* Named instruction kinds; decode() selects one of these values. */
enum MipsOperation {
 MIPS_INVALID=0, MIPS_SLL, MIPS_SRL, MIPS_SRA, MIPS_SLLV, MIPS_SRLV,
 MIPS_JR, MIPS_JALR, MIPS_MOVZ, MIPS_MFHI, MIPS_MTHI, MIPS_MFLO, MIPS_MTLO,
 MIPS_MULT, MIPS_MULTU, MIPS_ADDU, MIPS_SUBU,
 MIPS_AND, MIPS_OR, MIPS_XOR, MIPS_NOR, MIPS_SLT, MIPS_SLTU,
 MIPS_J, MIPS_JAL, MIPS_BEQ, MIPS_BNE, MIPS_BLEZ, MIPS_BGTZ, MIPS_BLTZ, MIPS_BGEZ,
 MIPS_ADDIU, MIPS_SLTI, MIPS_SLTIU, MIPS_ANDI, MIPS_ORI, MIPS_XORI, MIPS_LUI,
 MIPS_LB, MIPS_LBU, MIPS_LH, MIPS_LHU, MIPS_LW, MIPS_SB, MIPS_SH, MIPS_SW,
 MIPS_MFC0, MIPS_MTC0, MIPS_ERET, MIPS_MUL
};

/* Provided conversion for 16-bit instruction offsets; no changes needed. */
// sign-extends a 16-bit offset to 32 bits
static uint32_t signed_offset(uint32_t value) 
{
    value &= 0xffffu; // keeps only the lowest 16 bits
    if (value & 0x8000u) value |= 0xffff0000u;  // fill the upper 16 bits with ones if (value |= 0xffff0000u) == 1, otherwise they stay 0
    return value;
}

// Sign extends an 8-bit value to 32-bits 
static uint32_t sign_offset_byte(uint32_t value) {
    value &= 0xffu; // keeps only the lowest 8 bits
    if (value & 0x80u) value |= 0xffffff00u;
    return value;
     
}

static uint32_t memory_address(uint32_t base, uint32_t offset)
{
    return base + signed_offset(offset);
}

void decode(void)
{
    next_state = STATE_EX; /* decoding takes one cycle, valid or not */
    opcode = instruction >> 26;
    rs = (instruction >> 21) & 31;
    rt = (instruction >> 16) & 31;
    rd = (instruction >> 11) & 31;
    shamt = (instruction >> 6) & 31;
    funct = instruction & 63;
    immediate = instruction & 0xffff;
    jump_index = instruction & 0x03ffffff;
    decoded_operation = MIPS_INVALID;
    decoded_valid = 0;

    /* Only six instruction kinds are provided for the Level0 example.
     * Add the instructions required by later levels to these switches. */

    /* To save opcode numbers, MIPS give all R-type instructions the same opcode 0, then it uses the func field to specific what instruction it is.
    So the outer `switch(opcode)` filters the instruction type, and if the opcode is 0, the inner `switch(funct)` identifies the type of R-instruction.
    Every other opcode has its own case in the outer `switch(opcode)` since I and J-type instructions don't have `func`
    */
    switch (opcode) {
    case 0: /* R-type instructions: funct selects the operation. */
        switch (funct) {
        case 0:
            if(rs != 0) return; 
            decoded_operation = MIPS_SLL;
            break;     
        case 2:
            if(rs != 0) return; 
            decoded_operation = MIPS_SRL;
            break;    
        case 3:
            if(rs != 0) return; 
            decoded_operation = MIPS_SRA;
            break;    
        case 4:
            if(shamt != 0) return; 
            decoded_operation = MIPS_SLLV;
            break; 
        case 6:
            if(shamt != 0) return; 
            decoded_operation = MIPS_SRLV;
            break; 
        case 8:
            if(shamt != 0 || rt != 0 || rd != 0) return; 
            decoded_operation = MIPS_JR;
            break;  
        case 9:
            if (rt != 0 || shamt != 0) return;
            decoded_operation = MIPS_JALR;
            break;
        case 10:
            if(shamt != 0) return; 
            decoded_operation = MIPS_MOVZ;
            break; 
        case 16:
            if (rt != 0 || rs != 0 || shamt != 0) return;
            decoded_operation = MIPS_MFHI;
            break;
        case 17:
            if (rt != 0 || rd != 0 || shamt != 0) return;
            decoded_operation = MIPS_MTHI;
            break;
        case 18:
            if (rt != 0 || rs != 0 || shamt != 0) return;
            decoded_operation = MIPS_MFLO;
            break;
        case 19:
            if (rt != 0 || rd != 0 || shamt != 0) return;
            decoded_operation = MIPS_MTLO;
            break;
        case 24:
            if (rd != 0 || shamt != 0) return;
            decoded_operation = MIPS_MULT;
            break;
        case 25:
            if (rd != 0 || shamt != 0) return;
            decoded_operation = MIPS_MULTU;
            break;
        case 33: /* addu requires a zero shamt field. */
            if (shamt != 0) return;
            decoded_operation = MIPS_ADDU;
            break; 
        case 35: // turns out the case number matter!
            if(shamt != 0) return; /* subu requires a zero shamt field. */
            decoded_operation = MIPS_SUBU;
            break;
        case 36:
            if(shamt != 0) return; 
            decoded_operation = MIPS_AND;
            break;
        case 37:
            if(shamt != 0) return; 
            decoded_operation = MIPS_OR;
            break;       
        case 38:
            if(shamt != 0) return; 
            decoded_operation = MIPS_XOR;
            break;
        case 39:
            if(shamt != 0) return; 
            decoded_operation = MIPS_NOR;
            break;
        case 42:
            if(shamt != 0) return; 
            decoded_operation = MIPS_SLT;
            break;
        case 43:
            if(shamt != 0) return; 
            decoded_operation = MIPS_SLTU;
            break;
        default:
            return;
        }
        break;
    case 1: 
        if (rt == 1) {
            decoded_operation = MIPS_BGEZ;
        }
        else if (rt == 0) {
            decoded_operation = MIPS_BLTZ;
        }
        else return;
        break;
    case 2: /* j: the Level0 startup jumps to the compiled program. */
        decoded_operation = MIPS_J;
        break;
    case 3: 
        decoded_operation = MIPS_JAL;
        break;  
    case 4: 
        decoded_operation = MIPS_BEQ;
        break;  
    case 5: 
        decoded_operation = MIPS_BNE;
        break;  
    case 6:
        if(rt != 0) return; 
        decoded_operation = MIPS_BLEZ;
        break; 
    case 7:
        if(rt != 0) return; 
        decoded_operation = MIPS_BGTZ;
        break;   
    case 9: /* addiu */
        decoded_operation = MIPS_ADDIU;
        break;
    case 10: 
        decoded_operation = MIPS_SLTI;
        break;
    case 11: 
        decoded_operation = MIPS_SLTIU;
        break;
    case 12:
        decoded_operation = MIPS_ANDI;
        break;
    case 13:
        decoded_operation = MIPS_ORI;
        break;
    case 14:
        decoded_operation = MIPS_XORI;
        break;       
    case 15: /* lui */
        if (rs != 0) return;
        decoded_operation = MIPS_LUI;
        break;
    case 16:
        /* 
        MIPS_ERET has opcode 16 because opcode = instruction >> 26
        It has the 32-bit encoding (ubstruction) 0x42000018, the first 6 bits is the opcode, which is 010000 = 16
        */
        if (instruction == 0x42000018) {
            decoded_operation = MIPS_ERET;
            break;
        }
        // Bits 10-0: shamt = bits 10-6; func = bits 5-0
        if (shamt != 0 || funct != 0) return;
        if (rd != 12 && rd != 13 && rd != 14 && rd != 16) return;
        switch(rs) {
        case 0:
            decoded_operation = MIPS_MFC0;
            break;
        case 4:
            decoded_operation = MIPS_MTC0;
            break;
        default: return;
        }
        break;
    case 28:
        if (funct != 2 || shamt != 0) return;
        decoded_operation = MIPS_MUL;
        break;
    case 32:
        decoded_operation = MIPS_LB;
        break;
    case 33:
        decoded_operation = MIPS_LH;
        break;
    case 35: /* lw: load a 32-bit word. */
        decoded_operation = MIPS_LW;
        break;
    case 36:
        decoded_operation = MIPS_LBU;
        break;
    case 37:
        decoded_operation = MIPS_LHU;
        break;
    case 40:
        decoded_operation = MIPS_SB;
        break;
    case 41:
        decoded_operation = MIPS_SH;
        break;
    case 43: /* sw: store a 32-bit word. */
        decoded_operation = MIPS_SW;
        break;
    default:
        return;
    }
    decoded_valid = 1;

    /* Level1: add the other arithmetic and logic cases above.
     * Check reserved fields and set decoded_operation.
     * Implement their behaviour in execute() too. */
}


/*
Level 99 Improvement 2 - instruction cache
Currently the processor has no memory of instructions it has already fetched. And according to coursework.h, each memory request takes 50 cycles to answer.
So this improvement keeps copies of fetched instructions in the cache when they arrive from memory so that next time pc wants an address, the processor will look at the cache first.
- If a hit: no memory access, so no waiting 
- If a miss: access memory and wait, then copy the instruction into cache when it arrives

How sequential prefetch works: 
- Assuming instructions are mostly used in order, you'll most likely need 0x100 then 0x104 then 0x108...
- and since each instruction is 4 bytes: when the CPU needs 0x100, it also starts requesting for 0x104, 0x108, etc. (8 in total)
- the group of eight instructions counts as one "line"
- so on a miss, you don't just fetch one instruction, you fetch a whole "line" consisting of 8 neighbouring instructions

I decided to have 8 instructions per "line" because MEM_MAX_IN_FLIGHT = 16 (the max memory requests that can be waiting at once ), since the processor now fetches the current and next line, 2 lines x 8 words = 16 requests


Example:
Instruction  Fetch one at a time      Sequential prefetch
1            Arrive 51 cycles later   Arrive 51 cycles later
2            Arrive 101 cycles later  Arrive 52 cycles later
3            Arrive 151 cycles later  Arrive 53 cycles later

*/

/*
Helper functions
e.g. pc = 40, we need to work out its its line's start address, its cache slot, word index in the slot, implemented by helper functions in the order below:
- get_line_start_address
- get_slot_index
- get_word_index
*/
static uint32_t get_line_start_address(uint32_t address) {
    return address - address % BYTES_PER_LINE;
}

static uint32_t get_slot_index(uint32_t address) {
    return (address / BYTES_PER_LINE) % SLOTS;
}

static uint32_t get_word_index(uint32_t address) {
    return (address % BYTES_PER_LINE) / BYTES_PER_WORD;
}

// Check that the slot has been assigned and that it holds the line containing this address
static int slot_holds_address_line(uint32_t slot, uint32_t address) {
    return slot_assigned[slot] && cache_line[slot] == get_line_start_address(address);
}

// Keep the line if it's already in the slot. Otherwise, assign the slot to the new line once any old memory requests have finished
// e.g ensure...(1,32) assigns slot 1 to the line starting at address 32
static int ensure_slot_holds_line(uint32_t slot, uint32_t start_address) {
    if (slot_holds_address_line(slot, start_address)) return 1;
    if (cache_pending[slot] != 0) return 0; // still waiting for some old memory requests 
    cache_line[slot] = start_address;
    slot_assigned[slot] = 1;
    cache_ready[slot] = 0;
    return 1;
}  

/* Decides which instruction in this line should the processor ask memory for.
E.g.
1st cycle: word 1 has been requested -> ask memory for word 1 -> if accepted, word 2 = pending
Next cycle: word 2 is pending, so skip it and ask memory for word 3
Next next cycle: words 2 and 3 are pending -> skip them and ask for word 4

This allows the processor to prefetch the 7 other consecutive instructions while waiting for a request.
*/
static int try_request_one_word(uint32_t slot, uint32_t first_word) {
    uint32_t known_words = cache_pending[slot] | cache_ready[slot]; // words that are already in the slot or waiting to be fetched, don't choose them
    for (uint32_t index = 0; index < WORDS_PER_LINE; index++) {
        uint32_t word = (first_word + index) % WORDS_PER_LINE;
        uint32_t word_mask = 1u << word; // e.g. word = 2, word_mask = 0100 this represents word 2, so it skip word 2
        if (known_words & word_mask) continue; // e.g. if known_words = 1110 (words 1-3 are known, and word_mask = 0100, applying bitwise AND will result 0100. This shows that word 2 is is pending/ready, so skip it.
        uint32_t address = cache_line[slot] + BYTES_PER_WORD * word;
        if (state == STATE_MEM && ((mem_address & ~3u) == address)) continue; // skips the word if MEM is already using it
        if (request_mem_read(address)) { // try to read this address, if successful, see this word as "pending" 
            cache_pending[slot] |= word_mask;
        }
        return 1;
    }
    return 0;
}

// When memory response arrives, it saves it, this function reads before any CPU stages
static void collect_arrived_words(void) {
    for (uint32_t slot = 0; slot < SLOTS; slot++) {
        if (cache_pending[slot] == 0) continue; // response not arrived yet

        for (uint32_t word = 0; word < WORDS_PER_LINE; word++) {
            uint32_t word_mask = 1u << word;
            if ((cache_pending[slot] & word_mask) == 0) continue; // word is not pending (already arrived)
            
            uint32_t address = cache_line[slot] + BYTES_PER_WORD * word;
            // checks whether the read has completed, i.e. if the memory has assigned the fetched value into cache_instructions[slot][word]
            if (ack_mem_read(address, &cache_instructions[slot][word])) { 
                cache_pending[slot] &= ~word_mask; //clears this word's pending bit because the instruction has been fetched, so no longer pending
                cache_ready[slot] |= word_mask; // goes from pending -> ready, the cached instruction is available to use
            }
        }
    }
}


/*
According to coursework.h:
 * Device addresses (0x?FFF0000 to 0x?FFF000C) are not memory: a store to a
 * device must be acknowledged before the CPU continues (no other request may
 * be sent meanwhile), and device reads must not be cached.

STATE_MEM is the stage that handles loads and stores, a store to a device will go through this stage

Three conditions:
1. pause if CPU currently loading/storing (state == STATE_MEM?)
2. pause if destination is a device
3. pause for a store operation, write is ok
*/
static int pause_prefetcher(void) {
    uint32_t masked_address = mem_address & 0x0ffffff0u; // clears the first and last bits
    if ((state != STATE_MEM) || (masked_address != 0x0fff0000u)) return 0; // check conditions 1 and 2
    switch (decoded_operation) { // check condition 3
    case MIPS_SW:
    case MIPS_SB:
    case MIPS_SH:
        return 1;
    default:
        return 0;
    }
}

/*
Choose the pc's line first and attempt a read using try_request_one_word(). If there's no eligible word in that line, try the next sequential line
P.S. choose_line...() picks a line, then try_request...() scans the words inside that line, if start from word 6, order: 6 - 7 - 8 - 0 - 1 - ...
No eligible word means try_request...() scanned all eight words and skipped every one, if so it returns 0, and choose_line...() tries next line
Skips if: word is pending, already in the cache, memory is using the word
*/
static void choose_line_prefetch(void) {
    if (pause_prefetcher()) return; // no prefetching
    
    uint32_t start_address = get_line_start_address(pc);
    uint32_t slot = get_slot_index(start_address);
    if (!ensure_slot_holds_line(slot, start_address)) return; // no prefetching if waiting for old fectch requests

    // Start with the word the CPU needs, ie. at pc
    uint32_t word = get_word_index(pc);
    if (try_request_one_word(slot, word)) return;

    // If no eligible word at the current line, try next line
    // update base and slot
    start_address += BYTES_PER_LINE;
    slot = get_slot_index(start_address);
    if (ensure_slot_holds_line(slot, start_address)) {
        try_request_one_word(slot, 0);
    }
}

/*
E.g.
The cache asks memory for address 40. Before memory replies, lw also asks for address 40.
The memory sees the second request and says, “I’m already getting address 40.” 

But it only sends back one reply. After the cache takes that reply, memory marks the request as finished.
Now the lw has no reply of its own to pick up.

This function makes the lw wait before asking. The cache gets its reply first. 
Then the lw asks for address 40 and gets a separate reply from memory.
*/
static uint32_t try_read_data(uint32_t start_address, uint32_t *value) {
    uint32_t slot = get_slot_index(start_address);
    uint32_t word_mask = 1u << get_word_index(start_address);

    // If the cache requested this word first, let it collect its response first
    if (slot_holds_address_line(slot, start_address) && (cache_pending[slot] & word_mask)) return 0;
    return request_mem_read(start_address) && ack_mem_read(start_address, value);
}






/* Called every cycle, whatever state the CPU is in. */
static void interrupt(uint32_t interrupt_signal)
{
    /* Level4: interrupt_signal holds this cycle's external interrupt
     * requests (bits 0..4); show them in Cause. The CPU may take an
     * interrupt only between two instructions (instruction_start is set)
     * and never just before a delay-slot instruction (branch_pending is
     * set). When Status allows it, save EPC, update Cause and Status and
     * change pc to the interrupt vector. This keeps interrupts precise. */
    cause = (cause & ~0x7c00u) | ((interrupt_signal & 0x1fu) << 10);
    // To accept the interrupt request, must meet all these three conditions
    //1st condition
    // instruction_start = 1 if between two instructions
    // branch_pending = 1 if not clear
    if (!instruction_start || branch_pending) return;
    // 2nd condition
    // 0x7u is the lowest three bits, i.e. 2-0 bits
    if ((status & 0x7u) != 0x1u) return;
    // 3rd condition
    if ((status & cause & 0xff00u) == 0 ) return;
    // If reached this line, all three conditions are met
    epc = pc;
    // 0x80000000u is bit 31
    // bits 6-2 is 0111 1100 = 0x7c
    cause &= ~(0x80000000u | 0x7cu);
    // EXL at bit 1 of status (0010 = 0x2u), set that bit 1 to 1, other bits the same, so use or mask
    status |= 0x2u;
    pc = 0xbfc00380u;
}

/* Worked example: memory answers many cycles later. Ask every cycle; the
 * request is sent once, and the instruction is used when it has arrived. */
static void fetch(void)
{
    uint32_t slot = get_slot_index(pc);
    uint32_t word = get_word_index(pc);
    uint32_t word_mask = 1u << word;

    if (instruction_start) {
        instruction_start = 0;
        in_delay_slot = branch_pending;
        delay_slot_target = branch_target;
        branch_pending = 0;
    }

    /* Level 99 update: Check for cache hit
    - check that the slot contains the line that includes pc
    - check whether a particular word is ready
    */
    if (slot_holds_address_line(slot, pc) && (cache_ready[slot] & word_mask)) {
        instruction = cache_instructions[slot][word]; // if yes, assign the full instruction into instruction which will be decoded
        next_state = STATE_ID;
    }
    /*
    Before level99
    if (request_mem_read(pc) && ack_mem_read(pc, &instruction))
        next_state = STATE_ID;
    */

    /* Otherwise it has not arrived yet: stay in IF and ask again next cycle. */
} 

static void execute(void)
{
    /* An instruction decode() does not know yet: stop and report it. The
     * test output then names the instruction to add. */
    if (!decoded_valid) simulation_error(pc, instruction, SIM_UNSUPPORTED_INSTRUCTION);
    result_register = 0; /* no register is written unless set below */
    switch (decoded_operation) {
    /* Level 0 instructions: provided */
    case MIPS_ADDU:
        /* Unsigned addition wraps to 32 bits; no overflow exception. */
        result = registers[rs] + registers[rt];
        result_register = rd;
        break;
    case MIPS_SUBU:
        result = registers[rs] - registers[rt];
        result_register = rd;
        break;
    case MIPS_ADDIU:
        result = registers[rs] + signed_offset(immediate);
        result_register = rt;
        break;
    case MIPS_LUI:
        result = immediate << 16;
        result_register = rt;
        break;
    case MIPS_LW:
    case MIPS_SW:
    /* Level3: LB/LBU/LH/LHU/SB/SH compute mem_address here too. */
    case MIPS_LB:
    case MIPS_LBU:
    case MIPS_LH:
    case MIPS_LHU:
    case MIPS_SB:
    case MIPS_SH:
        mem_address = memory_address(registers[rs], immediate);
        break;
    case MIPS_J:
        if (in_delay_slot)
            simulation_error(pc, instruction, SIM_INVALID_DELAY_SLOT);
        branch_pending = 1;
        branch_target = ((pc + 4) & 0xf0000000u) | (jump_index << 2);
        break;

    /* Level1: add execution cases for the remaining arithmetic and logic
     * instructions, as well as their cases in decode(). */
    case MIPS_AND:
        result = registers[rs] & registers[rt];
        result_register = rd;
        break;
    case MIPS_ANDI:
        result = registers[rs] & immediate;
        result_register = rt;
        break;
    case MIPS_ORI:
        result = registers[rs] | immediate;
        result_register = rt;
        break; 
    case MIPS_XOR:
        result = registers[rs] ^ registers[rt];
        result_register = rd;
        break;        
    case MIPS_XORI:
        result = registers[rs] ^ immediate;
        result_register = rt;
        break; 
    case MIPS_NOR:
        result = ~(registers[rs] | registers[rt]);
        result_register = rd;
        break;   
    case MIPS_SLL:
        result = registers[rt] << shamt;
        result_register = rd;
        break; 
    case MIPS_SRL:
        result = registers[rt] >> shamt;
        result_register = rd;
        break;    
    case MIPS_SRA:
        result = (uint32_t)((int32_t)registers[rt] >> shamt);
        result_register = rd;
        break;      
    case MIPS_SLLV:
        result = registers[rt] << (registers[rs] & 31);
        result_register = rd;
        break;   
    case MIPS_SRLV:
        result = registers[rt] >> (registers[rs] & 31);
        result_register = rd;
        break;   
    case MIPS_SLT:
        result = ((int32_t)registers[rs] < (int32_t)registers[rt]) ? 1 : 0;
        result_register = rd;
        break; 
    case MIPS_SLTI:
        result = ((int32_t)registers[rs] < (int32_t)(signed_offset(immediate))) ? 1 : 0;
        result_register = rt;
        break; 
    case MIPS_OR:
        result = registers[rs] | registers[rt];
        result_register = rd;
        break;   
    case MIPS_SLTU:
        result = (registers[rs] < registers[rt]) ? 1 : 0;
        result_register = rd;
        break; 
    case MIPS_MOVZ:
        if (registers[rt] == 0) {
            result = registers[rs];
            result_register = rd;
        }
        break;
    case MIPS_SLTIU:
        result = (registers[rs] < (signed_offset(immediate))) ? 1 : 0;
        result_register = rt;
        break;
    
    /* Level2: conditional branches and other jumps. Set branch_pending = 1
        * and branch_target to the destination, including a non-taken
        * branch. Reject a branch inside a delay slot. */
    case MIPS_BEQ:
        if (in_delay_slot)
            simulation_error(pc, instruction, SIM_INVALID_DELAY_SLOT);
        branch_pending = 1;
        if (registers[rs] == registers[rt]) {
            branch_target = pc + 4 + (signed_offset(immediate) << 2);      
        }
        else {
            branch_target = pc + 8; // because pc + 4 is the delay slot 'nop'
        }
        break;  
    case MIPS_BNE:
        if (in_delay_slot)
            simulation_error(pc, instruction, SIM_INVALID_DELAY_SLOT);
        branch_pending = 1;
        if (registers[rs] != registers[rt]) {
            branch_target = pc + 4 + (signed_offset(immediate) << 2);      
        }
        else {
            branch_target = pc + 8;
        }
        break; 
    case MIPS_BGEZ:
        if (in_delay_slot)
            simulation_error(pc, instruction, SIM_INVALID_DELAY_SLOT);
        branch_pending = 1;
        if ((int32_t)(registers[rs]) >= 0) {
            branch_target = pc + 4 + (signed_offset(immediate) << 2);    
        }
        else {
            branch_target = pc + 8;
        }
        break;    
    case MIPS_BLTZ:
        if (in_delay_slot)
            simulation_error(pc, instruction, SIM_INVALID_DELAY_SLOT);
        branch_pending = 1;
        if ((int32_t)(registers[rs]) < 0) {
            branch_target = pc + 4 + (signed_offset(immediate) << 2);      
        }
        else {
            branch_target = pc + 8;
        }
        break;       
    case MIPS_BGTZ:
        if (in_delay_slot)
            simulation_error(pc, instruction, SIM_INVALID_DELAY_SLOT);
        branch_pending = 1;
        if ((int32_t)(registers[rs]) > 0) {
            branch_target = pc + 4 + (signed_offset(immediate) << 2);      
        }
        else {
            branch_target = pc + 8;
        }
        break;       
    case MIPS_BLEZ:
        if (in_delay_slot)
            simulation_error(pc, instruction, SIM_INVALID_DELAY_SLOT);
        branch_pending = 1;
        if ((int32_t)(registers[rs]) <= 0) {
            branch_target = pc + 4 + (signed_offset(immediate) << 2);      
        }
        else {
            branch_target = pc + 8;
        }
        break;   
    case MIPS_JAL:
        if (in_delay_slot)
            simulation_error(pc, instruction, SIM_INVALID_DELAY_SLOT);
        branch_pending = 1;
        branch_target = ((pc + 4) & 0xf0000000u) | (jump_index << 2);
        result = pc + 8;
        result_register = 31;
        break;  
    case MIPS_JR:
        if (in_delay_slot)
            simulation_error(pc, instruction, SIM_INVALID_DELAY_SLOT);
        branch_pending = 1;
        branch_target = registers[rs];
        break;   
    
    /* Level4: CP0 Config/Status/Cause/EPC and ERET. For a direct PC
    * replacement, set pc to the destination and pc_changed = 1 (no
    * delay slot). */
    case MIPS_JALR:
        if (in_delay_slot)
            simulation_error(pc, instruction, SIM_INVALID_DELAY_SLOT);
        // jumps to R[rs] after delay slot
        branch_pending = 1;
        branch_target = registers[rs];
        result = pc + 8;
        result_register = rd;
        break;
    case MIPS_MFC0: //R[rt] = CPO[rd]
        switch(rd) {
        case 12:
            result = status;
            break;
        case 13:
            result = cause;
            break;
        case 14:
            result = epc;
            break;
        default: // 16
            result = config;
            break;
        }
        result_register = rt;
        break;
    case MIPS_MTC0: //CPO[rd] = R[rt]
        switch(rd) {
        case 12:
            status = registers[rt];
            break;
        case 13:
            cause = (cause & ~0x300u) | (registers[rt] & 0x300u);
            break;
        case 14: 
            epc = registers[rt];
            break;
        default: // 16
            config = (config & ~0x7u) | (registers[rt] & 0x7u);
            break;
        }
        break;
    case MIPS_MFHI:
        result = hi;
        result_register = rd;
        break;
    case MIPS_MFLO:
        result = lo;
        result_register = rd;
        break;
    case MIPS_MTHI:
        hi = registers[rs];
        break;
    case MIPS_MTLO:
        lo = registers[rs];
        break;

    // MULT writes the full 64-bit product to hi and lo
    case MIPS_MULT: {
        // Calculate 64-bit products, but MIPS stores it in two 32-bit registers
        // MULT casts each operand to signed (operands initially unsigned 32 bit values), then multiply in int64_t
        int64_t product = (int64_t)(int32_t)registers[rs] * (int64_t)(int32_t)registers[rt];
        // lo = bits 31-0; hi = bits 63-32, so product is int64_t
        lo = (uint32_t)product; // keeps the lowest 32 bits, others discarded
        hi =  (uint32_t)((uint64_t)product >> 32); // shift the upper 32 bits to the lowest 32 bits, then apply uint32_t to only keep the lowest 32 bits, which is now the original upper 32 bits
        break;
    }
    case MIPS_MULTU: {
        uint64_t product = (uint64_t)registers[rs] * (uint64_t)registers[rt];
        lo = (uint32_t)product;
        hi = (uint32_t)(product >> 32); 
        break;   
    }
    // MUL writes the low 32 bits of the product to a specific register
    case MIPS_MUL:
        // both operands are already 32 bits, so result will be too
        result = registers[rs] * registers[rt];
        result_register = rd;
        break;

    case MIPS_ERET:
        if (in_delay_slot)
            simulation_error(pc, instruction, SIM_INVALID_DELAY_SLOT);
        status &= ~0x2u; // clear (set to 0) EXL (bit 1 (0010) in status)
        pc = epc;
        pc_changed = 1;
        break;
    default:
        simulation_error(pc, instruction, SIM_UNSUPPORTED_INSTRUCTION);
    }
    next_state = STATE_MEM;
}

static void memory(void)
{
    /* Level3: reads always return the whole aligned word, so a byte or
     * halfword load requests (mem_address & ~3u) and extracts its part.
     * Byte and halfword stores pass size 1 or 2 to request_mem_write. */
    switch (decoded_operation) {
    case MIPS_LW: 
        // if (request_mem_read(mem_address) && ack_mem_read(mem_address, &result)) 
        // Level 99 update
        if (try_read_data(mem_address, &result)) {
            result_register = rt;
            next_state = STATE_WB;
        }
        return;
    case MIPS_LB: // rt = sext(byte at rs + sext(imm)) ===== load one byte from memory, sign-extend it to 32 bits, and put it in rt
        // if (request_mem_read(mem_address & ~3u) && ack_mem_read(mem_address & ~3u, &result)) { // mem_address is the byte's exact address
        // Level99 update
        if (try_read_data(mem_address & ~3u, &result)) {
            result = sign_offset_byte((result >> ((mem_address & 3u) * 8)) & 0xffu); 
            /*
            - mem_address & 3u gives the byte's position in the word
            - 8 turns that into a bit position
            - result >> moves the byte down to bits 0-7
            - & 0xffu keeps only those 8 bits 
            */
            result_register = rt;
            next_state = STATE_WB;
        }
        return;
    case MIPS_LBU: // rt = zext(byte at rs + sext(imm))
        // if (request_mem_read(mem_address & ~3u) && ack_mem_read(mem_address & ~3u, &result)) {
        // Level99 update
        if (try_read_data(mem_address & ~3u, &result)) {
            result = (result >> ((mem_address & 3u) * 8)) & 0xffu; 
            result_register = rt;
            next_state = STATE_WB;
        }
        return;
    case MIPS_LH: // rt = sext(half at rs + sext(imm))
        // if (request_mem_read(mem_address & ~3u) && ack_mem_read(mem_address & ~3u, &result)) {
        // Level99 update
        if (try_read_data(mem_address & ~3u, &result)) {
            result = signed_offset(result >> ((mem_address & 3u) * 8)); 
            result_register = rt;
            next_state = STATE_WB;
        }
        return;
    case MIPS_LHU: // rt = zext(half at rs + sext(imm))
        // if (request_mem_read(mem_address & ~3u) && ack_mem_read(mem_address & ~3u, &result)) {
        // Level99 update
        if (try_read_data(mem_address & ~3u, &result)) {
            result = (result >> ((mem_address & 3u) * 8)) & 0xffffu; 
            result_register = rt;
            next_state = STATE_WB;
        }
        return;
    case MIPS_SW:
        if (request_mem_write(mem_address, registers[rt], 4) && ack_mem_write(mem_address))
            next_state = STATE_WB;        
        return;
    case MIPS_SB: // low 8 bits of rt = byte at rs + sext(imm)
        if (request_mem_write(mem_address, registers[rt], 1) && ack_mem_write(mem_address)) {
            next_state = STATE_WB;
        }
        return;
    case MIPS_SH: // low 16 bits of rt = half at rs + sext(imm)
        if (request_mem_write(mem_address, registers[rt], 2) && ack_mem_write(mem_address)) {
            next_state = STATE_WB;
        }    
        return;
    default:
        next_state = STATE_WB; /* nothing to load or store */
    }
}

/* Every instruction ends here: write the result, move pc on, back to IF. */
static void write_back(void)
{
    registers[result_register] = result; /* register 0 means none */
    registers[0] = 0;
    if (!pc_changed) pc = in_delay_slot ? delay_slot_target : pc + 4;
    pc_changed = 0;
    instruction_start = 1;
    next_state = STATE_IF;
}

void simulate(void)
{
    for (uint32_t i = 0; i < 32; ++i) registers[i] = 0;
    pc = 0xbfc00000u;
    hi = lo = cause = epc = 0;
    status = 0x00400004u;
    config = 0x80000080u;
    branch_pending = branch_target = in_delay_slot = pc_changed = 0;
    instruction_start = 1;
    state = next_state = STATE_IF;

    // Level99 update: Start the simulation with an empty cache
    for (uint32_t slot = 0; slot < SLOTS; slot++) {
        cache_line[slot] = 0;
        slot_assigned[slot] = 0;
        cache_pending[slot] = 0;
        cache_ready[slot] = 0;

        for (uint32_t word = 0; word < WORDS_PER_LINE; word++) {
            cache_instructions[slot][word] = 0;
        }
    } 

    /* ===== Clock: provided, do not modify. One loop iteration = one cycle. ===== */
    while (!simulation_finished()) {
        uint32_t interrupt_signal = next_cycle();
        state = next_state; /* clock edge: the state register takes next_state */
    /* ========================================================================= */

        /* 
        Level99 improvement 1:

        Before change:
        cycle 1: IF ; cycle 2: ID ; cycle 3: EX ; cycle 4: MEM ; cycle 5: WB
        Since ID, EX and Wb doesn't involve the memory, and provided that computation is free for this simulator, they don't need cycles of their own.
        
        After change:
        cycle 1: IF -> ID -> EX -> MEM -> WB -> IF (next instruction fetched from memory, so wait now)
        The processor will keep traversing through states within the same cycle until it reaches a state where it has to wait for memory
        */
        interrupt(interrupt_signal);

        // Level 99 update: Make newly arrived instructions available to fetch() in this cycle
        collect_arrived_words();

        int max_steps = 1000; // Level99 update: to prevent programs without loops to be stuck in one cycle forever

        // Level99 update: so that it won't start a new fetch when simulation is finished
        while (!simulation_finished() && max_steps > 0) { 
            max_steps--;
            switch (state) {
            case STATE_IF: 
                fetch();
                break;
            case STATE_ID:
                decode();
                break;
            case STATE_EX:
                execute();
                break;
            case STATE_MEM:
                memory();
                break;
            case STATE_WB:
                write_back();
                break;
            }
            /*Each cycle, the code sets next_state; at the next clock edge it becomes state. If next_state is not changed, the CPU stays in the same state.
            STATE_IF -> STATE_ID only when the instruction has arrived, otherwise stay in STATE_IF and ask again next cycle
            STATE_ID -> STATE_EX
            STATE_EX -> STATE_MEM
            STATE_MEM -> for a load/store: STATE_WB only when memory has answered
            STATE_WB -> back to STATE_IF
            */
            if (next_state == state) break; 
            state = next_state;
            /* A interrupt can only happen between two instructions (ending the old one and starting a new one), that is when instruction = 1
            write_back() sets instruction = 1 as the old instruction is done, and fetch() sets instruction = 0 as the new instruction has started
            write_back() and fetch() runs in different cycles, and interrupt() runs at the start of each cycle, so an interrupt will only be accepted between this gap

            The problem: due to Level99 improvement 1, this "gap" is now closed as WB and IF are in the same cycle now, so interrupt will never be accpeted
            The fix: Call interrupt() manually here right after WB and right before IF to give interrupt a chance to be accepted
            */
            if (state == STATE_IF) {
                interrupt(interrupt_signal);
            }
        }
        /* Level99 update: the simulator asks memory for an instruction hat isn't in the cache yet
        it runs once at the end of each cycle, after the CPU stages loop */
        choose_line_prefetch();
    }
}
