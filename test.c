#include <stdio.h>
#include <stdint.h>
#pragma pack(1)
typedef struct {
    char signature[8];
    uint32_t revision; 
    uint32_t headerSize; 
    uint32_t crc32; 
    uint32_t reserved; 
    uint64_t currentLBA; 
    uint64_t backupLBA;
    uint64_t firstUsableLBA;    
    uint64_t lastUsableLBA;
    uint8_t diskGUID[16]; 
    uint64_t partitionEntryLBA;
    uint32_t numberOfEntries;
    uint32_t sizeOfEntry;
} GPTHeader;
typedef struct {
    uint8_t partitionTypeGUID[16];
    uint8_t uniqueGUID[16];
    uint64_t firstLBA;
    uint64_t lastLBA;
    uint64_t attributes;
    char partitionName[72];
} GPTEntry;

int main() {
    FILE *fp = fopen("\\\\.\\PhysicalDrive0", "rb");
    if (!fp) {
        printf("Cannot open drive\n");
        return 1;
    }
    GPTHeader gpt;
    fseek(fp, 512, SEEK_SET);
    fread(&gpt, sizeof(GPTHeader), 1, fp);
    GPTEntry entry;
    uint64_t offset = gpt.partitionEntryLBA * 512;
    fseek(fp, offset, SEEK_SET);
    for (uint32_t i = 0; i < gpt.numberOfEntries; i++) {
        fread(&entry, sizeof(GPTEntry), 1, fp);
        if (entry.firstLBA == 0)
            continue;
        printf("Partition %u\n", i + 1);
        printf("Start Sector: %llu\n", entry.firstLBA);
        printf("End Sector: %llu\n\n", entry.lastLBA);
    }
    fclose(fp);
    return 0;
}