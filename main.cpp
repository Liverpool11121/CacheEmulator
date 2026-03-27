#define _CRT_SECURE_NO_WARNINGS

#include <iostream>
#include <string>
#include <fstream>
#include <vector>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>

// variant 1

// bytes
const int CACHE_LINE_SIZE = 64; // given
const int MEMORY_SIZE = 131072; // 2^ADDRESS_LEN bytes
const int CACHE_SIZE = 4096; // CACHE_LINE_SIZE * CACHE_LINE_COUNT

// bits
const int ADDRESS_LEN = 17; // given
const int CACHE_OFFSET_LEN = 6; // log2(CACHE_LINE_SIZE)
const int CACHE_INDEX_LEN = 4; // given
const int CACHE_TAG_LEN = ADDRESS_LEN - CACHE_INDEX_LEN - CACHE_OFFSET_LEN;

const int CACHE_LINE_COUNT = 64; // given
const int CACHE_SET_COUNT = (1 << CACHE_INDEX_LEN); // 16
const int CACHE_WAY = (CACHE_LINE_COUNT / CACHE_SET_COUNT); // 4

// Instr - 12/13
// Data - 3/8

static std::vector<uint8_t> Mem(MEMORY_SIZE);

struct CacheLine {
    uint8_t tagAddr;
    uint8_t store[CACHE_LINE_SIZE];
    bool wasUpd = false;
    size_t tm = 0;
    bool flag = false;
};

struct LRUBlock {
    size_t sz = 0;
    CacheLine lines[CACHE_WAY];

    void Load(size_t ind, uint32_t addr) {
        lines[ind].tagAddr = addr >> (CACHE_INDEX_LEN + CACHE_OFFSET_LEN);
        uint32_t adr = (addr >> CACHE_OFFSET_LEN) << CACHE_OFFSET_LEN;
        for (int i = 0; i < CACHE_LINE_SIZE; i++) {
            lines[ind].store[i] = Mem[adr + i];
        }
        lines[ind].wasUpd = false;
    }

    void Store(size_t indLine, size_t setInd) {
        uint32_t adr = (((uint32_t)lines[indLine].tagAddr << CACHE_INDEX_LEN) | setInd) << CACHE_OFFSET_LEN;
        for (int i = 0; i < CACHE_LINE_SIZE; i++) {
            Mem[adr + i] = lines[indLine].store[i];
        }
        lines[indLine].wasUpd = false;
    }

    size_t Replace(uint32_t addr, size_t setInd) {
        size_t mmax = 0;
        size_t indMmax = 0;
        for (int i = 0; i < CACHE_WAY; i++) {
            if (lines[i].tm > mmax) {
                mmax = lines[i].tm;
                indMmax = i;
            }
        }
        if (lines[indMmax].wasUpd) {
            Store(indMmax, setInd);
        }
        return indMmax;
    }

    void Reset(size_t ind) {
        for (int i = 0; i < sz; i++) {
            lines[i].tm++;
        }
        lines[ind].tm = 0;
    }

    uint8_t Read(uint32_t addr, bool& hit) {
        uint8_t tag = addr >> (CACHE_INDEX_LEN + CACHE_OFFSET_LEN);
        size_t setInd = (addr >> CACHE_OFFSET_LEN) & ((1u << CACHE_INDEX_LEN) - 1);
        size_t offset = addr & ((1u << CACHE_OFFSET_LEN) - 1);

        for (int i = 0; i < sz; i++) {
            if (lines[i].tagAddr == tag) {
                Reset(i);
                hit = true;
                return lines[i].store[offset];
            }
        }
        hit = false;
        size_t way;
        if (sz < CACHE_WAY) {
            way = sz++;
        }
        else {
            way = Replace(addr, setInd);
        }
        Reset(way);
        Load(way, addr);
        return lines[way].store[offset];
    }

    void Write(uint32_t addr, uint8_t byte, bool& hit) {
        uint8_t tag = addr >> (CACHE_INDEX_LEN + CACHE_OFFSET_LEN);
        size_t setInd = (addr >> CACHE_OFFSET_LEN) & ((1u << CACHE_INDEX_LEN) - 1);
        size_t offset = addr & ((1u << CACHE_OFFSET_LEN) - 1);

        for (int i = 0; i < sz; i++) {
            if (lines[i].tagAddr == tag) {
                Reset(i);
                lines[i].store[offset] = byte;
                lines[i].wasUpd = true;
                hit = true;
                return;
            }
        }

        hit = false;
        size_t way;
        if (sz < CACHE_WAY) {
            way = sz++;
        }
        else {
            way = Replace(addr, setInd);
        }
        Reset(way);
        Load(way, addr);
        lines[way].store[offset] = byte;
        lines[way].wasUpd = true;
    }
};

struct bitpLRUBlock {
    size_t sz = 0;
    CacheLine lines[CACHE_WAY];

    void Load(size_t ind, uint32_t addr) {
        lines[ind].tagAddr = addr >> (CACHE_INDEX_LEN + CACHE_OFFSET_LEN);
        uint32_t adr = (addr >> CACHE_OFFSET_LEN) << CACHE_OFFSET_LEN;
        for (int i = 0; i < CACHE_LINE_SIZE; i++) {
            lines[ind].store[i] = Mem[adr + i];
        }
        lines[ind].wasUpd = false;
        lines[ind].flag = false;
    }

    void Store(size_t indLine, size_t setInd) {
        uint32_t adr = (((uint32_t)lines[indLine].tagAddr << CACHE_INDEX_LEN) | setInd) << CACHE_OFFSET_LEN;
        for (int i = 0; i < CACHE_LINE_SIZE; i++) {
            Mem[adr + i] = lines[indLine].store[i];
        }
        lines[indLine].wasUpd = false;
    }

    size_t Replace(uint32_t addr, size_t setInd) {
        for (int i = 0; i < sz; i++) {
            if (!lines[i].flag) {
                if (lines[i].wasUpd) {
                    Store(i, setInd);
                }
                return i;
            }
        }

        for (int i = 0; i < CACHE_WAY; i++) {
            lines[i].flag = false;
        }
        lines[0].flag = true;
        if (lines[0].wasUpd)
            Store(0, setInd);

        return 0;
    }

    void Reset(size_t ind) {
        lines[ind].flag = true;
        if (sz == CACHE_WAY) {
            bool all = true;
            for (int i = 0; i < CACHE_WAY; i++)
                all &= lines[i].flag;

            if (all) {
                for (int i = 0; i < CACHE_WAY; i++)
                    lines[i].flag = false;

                lines[ind].flag = true;
            }
        }
    }

    uint8_t Read(uint32_t addr, bool& hit) {
        uint8_t tag = addr >> (CACHE_INDEX_LEN + CACHE_OFFSET_LEN);
        size_t setInd = (addr >> CACHE_OFFSET_LEN) & ((1u << CACHE_INDEX_LEN) - 1);
        size_t offset = addr & ((1u << CACHE_OFFSET_LEN) - 1);
        for (int i = 0; i < sz; i++) {
            if (lines[i].tagAddr == tag) {
                Reset(i);
                hit = true;
                return lines[i].store[offset];
            }
        }
        hit = false;
        size_t way;
        if (sz < CACHE_WAY) {
            way = sz++;
        }
        else {
            way = Replace(addr, setInd);
        }
        Reset(way);
        Load(way, addr);
        return lines[way].store[offset];
    }

    void Write(uint32_t addr, uint8_t byte, bool& hit) {
        uint8_t tag = addr >> (CACHE_INDEX_LEN + CACHE_OFFSET_LEN);
        size_t setInd = (addr >> CACHE_OFFSET_LEN) & ((1u << CACHE_INDEX_LEN) - 1);
        size_t offset = addr & ((1u << CACHE_OFFSET_LEN) - 1);
        for (int i = 0; i < sz; i++) {
            if (lines[i].tagAddr == tag) {
                Reset(i);
                lines[i].store[offset] = byte;
                lines[i].wasUpd = true;
                hit = true;
                return;
            }
        }
        hit = false;
        size_t way;
        if (sz < CACHE_WAY) {
            way = sz++;
        }
        else {
            way = Replace(addr, setInd);
        }
        Reset(way);
        Load(way, addr);
        lines[way].store[offset] = byte;
        lines[way].wasUpd = true;
    }
};

struct Param {
    const char* fileNameIn = nullptr;

    bool hasOut = false;
    const char* fileNameOut = nullptr;
    uint32_t beginOfAddr = 0;
    size_t sz = 0;
};

int32_t GetSignedBits(uint32_t val, int bits) {
    int shift = 32 - bits;
    return (int32_t(val) << shift) >> shift;
}

struct Instr {
    uint8_t opcode;
    uint8_t rd;
    uint8_t r1;
    uint8_t r2;
    int32_t imm;

    uint8_t func3;
    uint8_t func7;

    Instr(uint32_t bits) {
        opcode = bits & 0x7F;
        rd = (bits >> 7) & 0x1F;
        func3 = (bits >> 12) & 0x07;
        r1 = (bits >> 15) & 0x1F;
        r2 = (bits >> 20) & 0x1F;
        func7 = (bits >> 25) & 0x7F;

        imm = 0;

        switch (opcode) {
        case 0x03: // load
        case 0x13: // opp imm
        case 0x67: // jalr
            imm = GetSignedBits((bits >> 20) & 0xFFF, 12);
            break;
        case 0x23: { // store
            uint32_t lo = (bits >> 7) & 0x1F;
            uint32_t hi = (bits >> 25) & 0x7F;
            imm = GetSignedBits((hi << 5) | lo, 12);
            break;
        }
        case 0x63: { // branch
            uint32_t b0 = (bits >> 7) & 0x1;
            uint32_t b1 = (bits >> 8) & 0xF;
            uint32_t b2 = (bits >> 25) & 0x3F;
            uint32_t b3 = (bits >> 31) & 0x1;
            imm = GetSignedBits((b3 << 12) | (b0 << 11) | (b2 << 5) | (b1 << 1), 13);
            break;
        }
        case 0x17: // auipc
        case 0x37: // lui
            imm = int32_t(bits & 0xFFFFF000);
            break;
        case 0x6F: { // jal
            uint32_t j0 = (bits >> 31) & 0x1;
            uint32_t j1 = (bits >> 21) & 0x3FF;
            uint32_t j2 = (bits >> 20) & 0x1;
            uint32_t j3 = (bits >> 12) & 0xFF;
            imm = GetSignedBits((j0 << 20) | (j3 << 12) | (j2 << 11) | (j1 << 1), 21);
            break;
        }
        default:
            break;
        }
    }
};
class RISC_V_Emulator {
public:
    RISC_V_Emulator(Param& param)
        : param_(param)
    {
        printf("replacement\thit rate\thit rate (inst)\thit rate (data)\n");
        GetData();
        Simulate(true);
        GetData();
        Simulate(false);
        OutData();
    }

private:
    uint32_t pc_;
    Param param_;
    uint32_t regs[32];
    LRUBlock LRUblocks[CACHE_SET_COUNT];
    bitpLRUBlock pLRUblocks[CACHE_SET_COUNT];

    bool isLRU_;

    double LRUInstHit = 0, bpLRUInstHit = 0, instCnt = 0;
    double LRUDataHit = 0, bpLRUDataHit = 0, dataCnt = 0;

    void GetData() {
        std::fill(Mem.begin(), Mem.end(), 0);
        FILE* inputFile = std::fopen(param_.fileNameIn, "rb");
        if (!inputFile) {
            std::cerr << "Error in input file\n"; return;
        }

        std::fread(&pc_, 4, 1, inputFile);
        regs[0] = 0;
        for (int i = 1; i < 32; i++) {
            std::fread(&regs[i], 4, 1, inputFile);
        }

        uint32_t addr, sz;
        while (std::fread(&addr, 4, 1, inputFile) == 1) {
            std::fread(&sz, 4, 1, inputFile);
            std::fread(&Mem[addr], 1, sz, inputFile);
        }
        std::fclose(inputFile);
    }

    void OutData() {
        if (!param_.hasOut) {
            return;
        }
        FILE* outputFile = std::fopen(param_.fileNameOut, "wb");
        if (!outputFile) {
            std::cerr << "Error in output file\n";
            return;
        }
        uint32_t now = pc_;
        std::fwrite(&now, 4, 1, outputFile);
        for (int i = 1; i < 32; i++) {
            now = regs[i];
            std::fwrite(&now, 4, 1, outputFile);
        }
        std::fwrite(&param_.beginOfAddr, 4, 1, outputFile);
        std::fwrite(&param_.sz, 4, 1, outputFile);
        std::fwrite(&Mem[param_.beginOfAddr], 1, param_.sz, outputFile);
        std::fclose(outputFile);
    }

    uint32_t Read(uint32_t addr, size_t size, bool isInst) {
        if (isInst)
            instCnt++;
        else
            dataCnt++;

        bool LRUhit = true, PLRUhit = true;
        uint32_t ret = 0;
        std::vector<uint8_t> tmp1, tmp2;
        for (size_t i = 0; i < size; i++) {
            uint32_t adr = addr + i;
            size_t setInd = (adr >> CACHE_OFFSET_LEN) & ((1u << CACHE_INDEX_LEN) - 1);
            bool fl;
            tmp1.push_back(LRUblocks[setInd].Read(adr, fl));
            if (!fl) {
                LRUhit = false;
            }
            tmp2.push_back(pLRUblocks[setInd].Read(adr, fl));
            if (!fl) {
                PLRUhit = false;
            }
        }
        if (isInst) {
            if (LRUhit)
                LRUInstHit++;
            if (PLRUhit)
                bpLRUInstHit++;
        }
        else {
            if (LRUhit)
                LRUDataHit++;
            if (PLRUhit)
                bpLRUDataHit++;
        }
        for (int i = (int)tmp1.size() - 1; i >= 0; i--) {
            ret <<= 8;
            ret += (isLRU_ ? tmp1[i] : tmp2[i]);
        }
        return ret;
    }

    void Write(uint32_t addr, uint32_t bytes, size_t size, bool isInst) {
        dataCnt++;
        bool LRUhit = true, PLRUhit = true;
        for (size_t i = 0; i < size; i++) {
            uint32_t adr = addr + i;
            uint8_t byte = (bytes >> (8 * i)) & 0xFF;
            size_t setInd = (adr >> CACHE_OFFSET_LEN) & ((1u << CACHE_INDEX_LEN) - 1);
            bool fl;
            LRUblocks[setInd].Write(adr, byte, fl);
            if (!fl) {
                LRUhit = false;
            }
            pLRUblocks[setInd].Write(adr, byte, fl);
            if (!fl) {
                PLRUhit = false;
            }
        }
        if (isInst) {
            if (LRUhit)
                LRUInstHit++;
            if (PLRUhit)
                bpLRUInstHit++;
        }
        else {
            if (LRUhit)
                LRUDataHit++;
            if (PLRUhit)
                bpLRUDataHit++;
        }
    }

    void LoadCacheToMem() {
        for (int i = 0; i < CACHE_SET_COUNT; i++) {
            for (int j = 0; j < CACHE_WAY; j++) {
                if (LRUblocks[i].lines[j].wasUpd)
                    LRUblocks[i].Store(j, i);
                if (pLRUblocks[i].lines[j].wasUpd)
                    pLRUblocks[i].Store(j, i);
            }
        }
    }

    void Clear() {
        for (int i = 0; i < CACHE_SET_COUNT; i++) {
            LRUblocks[i].sz = 0;
            pLRUblocks[i].sz = 0;
        }
        LRUInstHit = 0, bpLRUInstHit = 0, instCnt = 0;
        LRUDataHit = 0, bpLRUDataHit = 0, dataCnt = 0;
    }
    static void FormatRate(char* buffer, size_t size, double hits, double cnt) {
        if (cnt == 0) {
            std::snprintf(buffer, size, "nan%%");
            return;
        }
        std::snprintf(buffer, size, "%3.5f%%", hits / cnt * 100.0);
    }
    
    void PrintStats(const char* label, double instHits, double dataHits) {
        char totalBuf[32];
        char instBuf[32];
        char dataBuf[32];

        FormatRate(totalBuf, sizeof(totalBuf), instHits + dataHits, instCnt + dataCnt);
        FormatRate(instBuf, sizeof(instBuf), instHits, instCnt);
        FormatRate(dataBuf, sizeof(dataBuf), dataHits, dataCnt);

        printf("%s	%s	%s	%s\n", label, totalBuf, instBuf, dataBuf);
    }
    void Simulate(bool type) {
        isLRU_ = type;
        uint32_t endAddr = regs[1];
        while (true) {
            uint32_t bits = Read(pc_, 4, true);
            Instr instr(bits);
            uint32_t memPc = pc_;
            uint32_t newPc = pc_ + 4;

            if (instr.opcode == 0x73)
                break;
            
            uint32_t res = 0;
            switch (instr.opcode) {
            case 0x13: {
                int32_t now = regs[instr.r1];
                switch (instr.func3) {
                case 0:
                    res = now + instr.imm; break;
                case 1:
                    res = now << (instr.imm & 0x1F); break;
                case 2:
                    res = (now < instr.imm); break;
                case 3:
                    res = (uint32_t(now) < uint32_t(instr.imm)); break;
                case 4:
                    res = now ^ instr.imm; break;
                case 5:
                    if ((instr.imm >> 10) & 1)
                        res = now >> (instr.imm & 0x1F);
                    else
                        res = uint32_t(now) >> (instr.imm & 0x1F);
                    break;
                case 6:
                    res = now | instr.imm; break;
                case 7:
                    res = now & instr.imm; break;
                }
                regs[instr.rd] = res;
                break;
            }
            case 0x33: {
                int32_t now1 = regs[instr.r1], now2 = regs[instr.r2];
                if (instr.func7 == 0x01) {
                    int64_t a = now1, b = now2;
                    switch (instr.func3) {
                    case 0:
                        res = int32_t(a * b); break;
                    case 1:
                        res = int32_t((a * b) >> 32); break;
                    case 2:
                        res = int32_t((a * uint64_t(b)) >> 32); break;
                    case 3:
                        res = int32_t((uint64_t(a) * uint64_t(b)) >> 32); break;
                    case 4:
                        res = (b == 0 ? -1 : int32_t(a / b)); break;
                    case 5:
                        res = (b == 0 ? -1 : int32_t(uint64_t(a) / uint64_t(b))); break;
                    case 6:
                        res = (b == 0 ? int32_t(a) : int32_t(a % b)); break;
                    case 7:
                        res = (b == 0 ? int32_t(a) : int32_t(uint64_t(a) % uint64_t(b))); break;
                    }
                }
                else {
                    switch (instr.func3) {
                    case 0:
                        res = (instr.func7 == 0 ? now1 + now2 : now1 - now2); break;
                    case 1:
                        res = now1 << (now2 & 0x1F); break;
                    case 2:
                        res = (now1 < now2); break;
                    case 3:
                        res = (uint32_t(now1) < uint32_t(now2)); break;
                    case 4:
                        res = now1 ^ now2; break;
                    case 5:
                        res = (instr.func7 == 0 ? uint32_t(now1) >> (now2 & 0x1F) : now1 >> (now2 & 0x1F)); break;
                    case 6:
                        res = now1 | now2; break;
                    case 7:
                        res = now1 & now2; break;
                    }
                }
                regs[instr.rd] = res;
                break;
            }
            case 0x03: {
                uint32_t addr = regs[instr.r1] + instr.imm;
                switch (instr.func3) {
                case 0:
                    res = GetSignedBits(Read(addr, 1, false), 8);  break;
                case 1:
                    res = GetSignedBits(Read(addr, 2, false), 16); break;
                case 2:
                    res = Read(addr, 4, false); break;
                case 4:
                    res = Read(addr, 1, false); break;
                case 5:
                    res = Read(addr, 2, false); break;
                }
                regs[instr.rd] = res;
                break;
            }
            case 0x23: {
                uint32_t addr = regs[instr.r1] + instr.imm;
                uint32_t now1 = regs[instr.r2];
                switch (instr.func3) {
                case 0:
                    Write(addr, now1, 1, false); break;
                case 1:
                    Write(addr, now1, 2, false); break;
                case 2:
                    Write(addr, now1, 4, false); break;
                }
                break;
            }
            case 0x63: {
                bool flag = false;
                int32_t now1 = regs[instr.r1], now2 = regs[instr.r2];
                switch (instr.func3) {
                case 0:
                    flag = (now1 == now2); break;
                case 1:
                    flag = (now1 != now2); break;
                case 4:
                    flag = (now1 < now2); break;
                case 5:
                    flag = (now1 >= now2); break;
                case 6:
                    flag = (uint32_t(now1) < uint32_t(now2)); break;
                case 7:
                    flag = (uint32_t(now1) >= uint32_t(now2)); break;
                }
                if (flag)
                    newPc = memPc + instr.imm;
                break;
            }
            case 0x6F: {
                regs[instr.rd] = newPc;
                newPc = memPc + instr.imm;
                break;
            }
            case 0x67: {
                uint32_t tmp = newPc;
                newPc = (regs[instr.r1] + instr.imm) & ~1u;
                regs[instr.rd] = tmp;
                break;
            }
            case 0x17:
                regs[instr.rd] = memPc + instr.imm;
                break;
            case 0x37:
                regs[instr.rd] = instr.imm;
                break;
            default:
                break;
            }
            pc_ = newPc;
            if (pc_ == endAddr) {
                break;
            }
            regs[0] = 0;
        }
        LoadCacheToMem();
        PrintStats(
            isLRU_ ? "        LRU" : "      bpLRU",
            isLRU_ ? LRUInstHit : bpLRUInstHit,
            isLRU_ ? LRUDataHit : bpLRUDataHit
        );
        Clear();
    }
};

bool parse(int argc, char* argv[], Param& param) {
    for (int i = 1; i < argc; i++) {
        std::string s(argv[i]);
        if (s == "-i") {
            if (i++ == argc)
                return false;

            param.fileNameIn = argv[i];
        }
        else if (s == "-o") {
            param.hasOut = true;
            if (i++ == argc)
                return false;

            param.fileNameOut = argv[i];
            if (i++ == argc)
                return false;

            param.beginOfAddr = std::stoul(argv[i], nullptr, 0);
            if (i++ == argc)
                return false;

            param.sz = std::stoul(argv[i], nullptr, 0);
        }
        else {
            return false;
        }
    }
    if (param.fileNameIn == nullptr)
        return false;
    return true;
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cerr << "Wrong number of arguments\n";
        return 1;
    }

    Param param;
    if (!parse(argc, argv, param)) {
        std::cerr << "Wrong input\n";
        return 2;
    }

    RISC_V_Emulator emulator(param);
    return 0;
}
