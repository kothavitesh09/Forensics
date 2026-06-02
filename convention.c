#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <inttypes.h>

#define SECTOR_SIZE            512U
#define MBR_PARTITION_OFFSET   446U
#define MBR_SIGNATURE_OFFSET   510U
#define GPT_PROTECTIVE_TYPE    0xEE
#define FILESYSTEM_NAME_SIZE   16U

#pragma pack(push, 1)

typedef struct
{
    uint8_t  bootFlag;
    uint8_t  startCHS[3];
    uint8_t  partitionType;
    uint8_t  endCHS[3];
    uint32_t startLBA;
    uint32_t totalSectors;
} MBRPartitionEntry;

typedef struct
{
    char     signature[8];
    uint32_t revision;
    uint32_t headerSize;
    uint32_t crc32;
    uint32_t reserved;
    uint64_t currentLBA;
    uint64_t backupLBA;
    uint64_t firstUsableLBA;
    uint64_t lastUsableLBA;
    uint8_t  diskGUID[16];
    uint64_t partitionEntryLBA;
    uint32_t numberOfEntries;
    uint32_t sizeOfEntry;
} GPTHeader;

typedef struct
{
    uint8_t  partitionTypeGUID[16];
    uint8_t  uniqueGUID[16];
    uint64_t firstLBA;
    uint64_t lastLBA;
    uint64_t attributes;
    char     partitionName[72];
} GPTPartitionEntry;

#pragma pack(pop)

void getFileSystem(FILE *fp, uint64_t startLBA, char *fs)
{
    uint8_t bootSector[SECTOR_SIZE];

    strcpy(fs, "Unknown");

    fseek(fp, startLBA * SECTOR_SIZE, SEEK_SET);

    if (fread(bootSector, SECTOR_SIZE, 1, fp) != 1)
    {
        return;
    }

    if (memcmp(bootSector + 3, "NTFS    ", 8) == 0)
    {
        strcpy(fs, "NTFS");
    }
    else if (memcmp(bootSector + 3, "EXFAT   ", 8) == 0)
    {
        strcpy(fs, "exFAT");
    }
    else if (memcmp(bootSector + 82, "FAT32", 5) == 0)
    {
        strcpy(fs, "FAT32");
    }
}

void readMbr(FILE *fp)
{
    MBRPartitionEntry entry;

    printf("\nMBR Partition Table\n");

    fseek(fp, MBR_PARTITION_OFFSET, SEEK_SET);

    for (int i = 0; i < 4; i++)
    {
        if (fread(&entry, sizeof(MBRPartitionEntry), 1, fp) != 1)
        {
            printf("Unable to read partition entry.\n");
            return;
        }

        if (entry.partitionType == 0x00)
        {
            continue;
        }

        uint64_t endSector =
            (uint64_t)entry.startLBA + entry.totalSectors - 1;

        char fs[FILESYSTEM_NAME_SIZE];

        getFileSystem(fp, entry.startLBA, fs);

        printf("Partition %d\n", i + 1);
        printf("Partition Type : 0x%02X\n", entry.partitionType);
        printf("Start Sector   : %u\n", entry.startLBA);
        printf("End Sector     : %" PRIu64 "\n", endSector);
        printf("File System    : %s\n\n", fs);

        fseek(fp,
              MBR_PARTITION_OFFSET +
              (i + 1) * sizeof(MBRPartitionEntry),
              SEEK_SET);
    }
}

void readGpt(FILE *fp)
{
    GPTHeader gpt;

    printf("\nGPT Partition Table\n");

    fseek(fp, SECTOR_SIZE, SEEK_SET);

    if (fread(&gpt, sizeof(GPTHeader), 1, fp) != 1)
    {
        printf("Unable to read GPT header.\n");
        return;
    }

    if (memcmp(gpt.signature, "EFI PART", 8) != 0)
    {
        printf("Invalid GPT header.\n");
        return;
    }

    uint64_t partitionTableOffset =
        gpt.partitionEntryLBA * SECTOR_SIZE;

    for (uint32_t i = 0; i < gpt.numberOfEntries; i++)
    {
        GPTPartitionEntry entry;

        fseek(fp,
              partitionTableOffset +
              ((uint64_t)i * gpt.sizeOfEntry),
              SEEK_SET);

        if (fread(&entry, sizeof(GPTPartitionEntry), 1, fp) != 1)
        {
            continue;
        }

        if (entry.firstLBA == 0)
        {
            continue;
        }

        char fs[FILESYSTEM_NAME_SIZE];

        getFileSystem(fp, entry.firstLBA, fs);

        printf("Partition %u\n", i + 1);
        printf("Start Sector : %" PRIu64 "\n", entry.firstLBA);
        printf("End Sector   : %" PRIu64 "\n", entry.lastLBA);
        printf("File System  : %s\n\n", fs);
    }
}

int main(void)
{
    FILE *fp = fopen("\\\\.\\PhysicalDrive0", "rb");

    if (fp == NULL)
    {
        printf("Cannot open drive.\n");
        printf("Run as Administrator.\n");
        return 1;
    }

    uint8_t mbr[SECTOR_SIZE];

    if (fread(mbr, SECTOR_SIZE, 1, fp) != 1)
    {
        printf("Unable to read disk.\n");
        fclose(fp);
        return 1;
    }

    if (mbr[MBR_SIGNATURE_OFFSET] != 0x55 ||
        mbr[MBR_SIGNATURE_OFFSET + 1] != 0xAA)
    {
        printf("Invalid partition table.\n");
        fclose(fp);
        return 1;
    }

    MBRPartitionEntry *entries =
        (MBRPartitionEntry *)(mbr + MBR_PARTITION_OFFSET);

    int isGpt = 0;

    for (int i = 0; i < 4; i++)
    {
        if (entries[i].partitionType == GPT_PROTECTIVE_TYPE)
        {
            isGpt = 1;
            break;
        }
    }

    if (isGpt)
    {
        printf("Disk Type : GPT\n");
        readGpt(fp);
    }
    else
    {
        printf("Disk Type : MBR\n");
        readMbr(fp);
    }

    fclose(fp);

    return 0;
}