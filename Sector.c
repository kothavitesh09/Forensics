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

int main() {

    FILE *fp = fopen("D:\\Windows-11_2024-03-21-2.0V.dd", "rb");

    if (!fp) {
        printf("Cannot open image\n");
        return 1;
    }

    fseek(fp, 446, SEEK_SET);

    PartitionEntry p[4];

    fread(p, sizeof(PartitionEntry), 4, fp);

    for (int i = 0; i < 4; i++) {

        if (p[i].totalSectors == 0)
            continue;

        uint32_t start = p[i].startLBA;
        uint32_t end =
            p[i].startLBA + p[i].totalSectors - 1;

        printf("Partition %d\n", i + 1);
        printf("Start Sector : %u\n", start);
        printf("End Sector   : %u\n", end);
        printf("Total Sectors: %u\n\n",
               p[i].totalSectors);
    }

    fclose(fp);

    return 0;
}