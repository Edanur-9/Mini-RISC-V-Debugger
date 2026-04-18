#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <stdexcept>

using namespace std;

// STRUCT
struct Instruction {
    string op;
    int rd = 0, rs1 = 0, rs2 = 0;
    int imm = 0;
};

// REGISTERS
int reg[32] = { 0 };

void resetRegisters() {
    for (int i = 0; i < 32; i++) reg[i] = 0;
}

void printRegisters() {
    cout << "Registers: ";
    for (int i = 0; i < 8; i++)
        cout << "x" << i << "=" << reg[i] << " ";
    cout << endl;
}

// MEMORY 
int memory[1024] = { 0 };

void resetMemory() {
    for (int i = 0; i < 1024; i++) memory[i] = 0;
}

int memRead(int addr) {
    if (addr < 0 || addr >= 1024) {
        cout << "Memory read error\n";
        return 0;
    }
    return memory[addr];
}

void memWrite(int addr, int value) {
    if (addr < 0 || addr >= 1024) {
        cout << "Memory write error\n";
        return;
    }
    memory[addr] = value;
}

// PARSER 
static string stripComma(string s) {
    if (!s.empty() && s.back() == ',') s.pop_back();
    return s;
}

static int parseReg(const string& s) {
    if (s.size() < 2 || s[0] != 'x')
        throw runtime_error("Invalid register");

    int r = stoi(s.substr(1));
    if (r < 0 || r >= 32)
        throw runtime_error("Register out of range");

    return r;
}

static void parseOffset(const string& token, int& imm, int& rs1) {
    auto p1 = token.find('(');
    auto p2 = token.find(')');

    if (p1 == string::npos || p2 == string::npos)
        throw runtime_error("Invalid memory format");

    imm = stoi(token.substr(0, p1));
    rs1 = parseReg(token.substr(p1 + 1, p2 - p1 - 1));
}

Instruction parse(const string& line) {
    Instruction inst{};
    istringstream ss(line);
    ss >> inst.op;

    if (inst.op == "add" || inst.op == "sub") {
        string rd, rs1, rs2;
        ss >> rd >> rs1 >> rs2;
        inst.rd = parseReg(stripComma(rd));
        inst.rs1 = parseReg(stripComma(rs1));
        inst.rs2 = parseReg(stripComma(rs2));
    }
    else if (inst.op == "addi") {
        string rd, rs1, imm;
        ss >> rd >> rs1 >> imm;
        inst.rd = parseReg(stripComma(rd));
        inst.rs1 = parseReg(stripComma(rs1));
        inst.imm = stoi(stripComma(imm));
    }
    else if (inst.op == "lw") {
        string rd, addr;
        ss >> rd >> addr;
        inst.rd = parseReg(stripComma(rd));
        parseOffset(addr, inst.imm, inst.rs1);
    }
    else if (inst.op == "sw") {
        string rs2, addr;
        ss >> rs2 >> addr;
        inst.rs2 = parseReg(stripComma(rs2));
        parseOffset(addr, inst.imm, inst.rs1);
    }
    
    else if (inst.op == "beq" || inst.op == "bne") {
        string rs1, rs2, imm;
        ss >> rs1 >> rs2 >> imm;
        inst.rs1 = parseReg(stripComma(rs1));
        inst.rs2 = parseReg(stripComma(rs2));
        inst.imm = stoi(imm);
    }
    else {
        throw runtime_error("Unknown instruction");
    }

    return inst;
}

// EXECUTOR 

int execute(const Instruction& inst, int pc) {
    if (inst.op == "add") {
        reg[inst.rd] = reg[inst.rs1] + reg[inst.rs2];
    }
    else if (inst.op == "sub") {
        reg[inst.rd] = reg[inst.rs1] - reg[inst.rs2];
    }
    else if (inst.op == "addi") {
        reg[inst.rd] = reg[inst.rs1] + inst.imm;
    }
    else if (inst.op == "lw") {
        int addr = (reg[inst.rs1] + inst.imm) / 4;
        reg[inst.rd] = memRead(addr);
    }
    else if (inst.op == "sw") {
        int addr = (reg[inst.rs1] + inst.imm) / 4;
        memWrite(addr, reg[inst.rs2]);
    }
    
    else if (inst.op == "beq") {
        if (reg[inst.rs1] == reg[inst.rs2])
            return pc + inst.imm;
    }
    else if (inst.op == "bne") {
        if (reg[inst.rs1] != reg[inst.rs2])
            return pc + inst.imm;
    }

    reg[0] = 0;
    return pc + 1;
}

// DEBUGGER 

void debug(const vector<string>& program) {
    int pc = 0;

    vector<int> breakpoints = { 3 }; 

    while (pc < program.size()) {
        cout << "\n[PC=" << pc << "] " << program[pc] << endl;

        // breakpoint
        for (int bp : breakpoints) {
            if (pc == bp)
                cout << "*** BREAKPOINT ***\n";
        }

        try {
            Instruction inst = parse(program[pc]);
            pc = execute(inst, pc); 
        }
        catch (const exception& e) {
            cout << "Error: " << e.what() << endl;
            pc++;
        }

        printRegisters();

       
        cout << "Press ENTER...";
        cin.get();
    }
}

// MAIN
int main() {
    cout << "\n=== RISC-V Mini Debugger (User Input) ===\n";

    vector<string> program;
    string line;

    cout << "Komutlari gir (bitirmek icin 'done' yaz):\n";

    while (true) {
        cout << "> ";
        getline(cin, line);

        if (line == "done")
            break;

        if (!line.empty())
            program.push_back(line);
    }

    if (program.empty()) {
        cout << "Program bos!\n";
        return 0;
    }

    resetRegisters();
    resetMemory();
    debug(program);

    return 0;
}