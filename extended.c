#include <stdio.h>
#include <stdint.h>
#include <string.h>
#pragma pack(push,1)
typedef struct {
    uint8_t bootFlag;
    uint8_t startCHS[3];
    uint8_t partitionType;
    uint8_t endCHS[3];
    uint32_t startLBA;
    uint32_t totalSectors;
} MBRPartitionEntry;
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
#pragma pack(pop)
void getFileSystem(FILE *fp, uint64_t startLBA, char *fs){
    uint8_t bootSector[512];
    strcpy(fs, "Unknown");
    fseek(fp, startLBA * 512ULL, SEEK_SET);
    if (fread(bootSector, 512, 1, fp) != 1)
        return;
    if (memcmp(bootSector + 3, "NTFS    ", 8) == 0)
        strcpy(fs, "NTFS");
    else if (memcmp(bootSector + 3, "EXFAT   ", 8) == 0)
        strcpy(fs, "exFAT");
    else if (memcmp(bootSector + 82, "FAT32", 5) == 0)
        strcpy(fs, "FAT32");
}
void readMBR(FILE *fp){
    MBRPartitionEntry entry;
    printf("\nMBR Partition Table\n");
    fseek(fp, 446, SEEK_SET);
    for (int i = 0; i < 4; i++){
        fread(&entry, sizeof(MBRPartitionEntry), 1, fp);
        if (entry.partitionType == 0x00)
            continue;
        uint64_t endSector = (uint64_t)entry.startLBA + entry.totalSectors - 1;
        char fs[16];
        getFileSystem(fp, entry.startLBA, fs);
        printf("Partition %d\n", i + 1);
        printf("Partition Type : 0x%02X\n", entry.partitionType);
        printf("Start Sector   : %u\n", entry.startLBA);
        printf("End Sector     : %llu\n", endSector);
        printf("File System    : %s\n\n", fs);
        fseek(fp, 446 + (i + 1) * sizeof(MBRPartitionEntry), SEEK_SET);
    }
}
void readGPT(FILE *fp){
    GPTHeader gpt;
    printf("\nGPT Partition Table\n");
    fseek(fp, 512, SEEK_SET);
    if (fread(&gpt, sizeof(GPTHeader), 1, fp) != 1){
        printf("Unable to read GPT header\n");
        return;
    }
    if (memcmp(gpt.signature, "EFI PART", 8) != 0){
        printf("Invalid GPT Header\n");
        return;
    }
    uint64_t partitionTableOffset = gpt.partitionEntryLBA * 512ULL;
    for (uint32_t i = 0; i < gpt.numberOfEntries; i++){
        GPTEntry entry;
        fseek(fp, partitionTableOffset + (uint64_t)i * gpt.sizeOfEntry, SEEK_SET);
        fread(&entry, sizeof(GPTEntry), 1, fp);
        if (entry.firstLBA == 0)
            continue;
        char fs[16];
        getFileSystem(fp, entry.firstLBA, fs);
        printf("Partition %u\n", i + 1);
        printf("Start Sector : %llu\n", entry.firstLBA);
        printf("End Sector   : %llu\n", entry.lastLBA);
        printf("File System  : %s\n\n", fs);
    }
}
int main(){
    FILE *fp = fopen("\\\\.\\PhysicalDrive0", "rb");
    if (!fp){
        printf("Cannot open drive.\n");
        printf("Run as Administrator.\n");
        return 1;
    }
    uint8_t mbr[512];
    if (fread(mbr, 512, 1, fp) != 1){
        printf("Unable to read disk.\n");
        fclose(fp);
        return 1;
    }
    if (mbr[510] != 0x55 || mbr[511] != 0xAA){
        printf("Invalid partition table.\n");
        fclose(fp);
        return 1;
    }
    MBRPartitionEntry *entries = (MBRPartitionEntry *)(mbr + 446);
    int isGPT = 0;
    for (int i = 0; i < 4; i++){
        if (entries[i].partitionType == 0xEE){
            isGPT = 1;
            break;
        }
    }
    if (isGPT){
        printf("Disk Type : GPT\n");
        readGPT(fp);
    }
    else{
        printf("Disk Type : MBR\n");
        readMBR(fp);
    }
    fclose(fp);
}