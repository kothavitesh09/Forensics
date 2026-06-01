#include <stdio.h>
#include <stdint.h>

#pragma pack(push,1)

typedef struct {
    uint8_t bootFlag;
    uint8_t startCHS[3];
    uint8_t partitionType;
    uint8_t endCHS[3];
    uint32_t startLBA;
    uint32_t totalSectors;
} PartitionEntry;

#pragma pack(pop)

void printPartitionType(uint8_t type) {

    switch(type) {

        case 0x07:
            printf("NTFS/exFAT");
            break;

        case 0x0B:
        case 0x0C:
            printf("FAT32");
            break;

        case 0x83:
            printf("Linux");
            break;

        default:
            printf("Unknown");
    }
}

int main() {

    FILE *fp = fopen("\\\\.\\PhysicalDrive0", "rb");

    if (!fp) {
        printf("Cannot open drive\n");
        return 1;
    }

    fseek(fp, 446, SEEK_SET);

    PartitionEntry p[4];

    fread(p, sizeof(PartitionEntry), 4, fp);

    int partitionNumber = 0;
    if (p[0].partitionType == 0xEE) {
    printf("GPT Disk Detected\n");
    fclose(fp);
    return 0;
}
    for (int i = 0; i < 4; i++) {

        if (p[i].partitionType == 0x00 ||
            p[i].totalSectors == 0)
            continue;

        partitionNumber++;

        uint32_t start = p[i].startLBA;

        uint32_t end =
            p[i].startLBA +
            p[i].totalSectors - 1;

        printf("Partition : %d\n", partitionNumber);

        printf("Partition Type : ");
        printPartitionType(p[i].partitionType);

        printf("\nStart Sector : %u\n", start);

        printf("End Sector : %u\n\n", end);
    }

    fclose(fp);

    return 0;
}