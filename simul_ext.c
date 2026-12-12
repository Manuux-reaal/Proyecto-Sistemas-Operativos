#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "cabeceras.h"

#define LONGITUD_COMANDO 100

int main()
{
    char comando[LONGITUD_COMANDO];

    EXT_SIMPLE_SUPERBLOCK ext_superblock;
    EXT_BYTE_MAPS ext_bytemaps;
    EXT_BLQ_INODOS ext_blq_inodos;
    EXT_ENTRADA_DIR directorio[MAX_FICHEROS];
    EXT_DATOS memdatos[MAX_BLOQUES_DATOS];
    EXT_DATOS datosfich[MAX_BLOQUES_PARTICION];

    FILE *fent;

    // Apertura de la particion
    fent = fopen("particion.bin", "r+b");

    if (fent == NULL)
    {
        printf("Error al abrir particion.bin\n");
        return 1;
    }

    // Lectura de la particion completa
    if (fread(datosfich, SIZE_BLOQUE,
              MAX_BLOQUES_PARTICION, fent) != MAX_BLOQUES_PARTICION)
    {
        printf("Error al leer la particion\n");
        fclose(fent);
        return 1;
    }

    // Carga de las estructuras
    memcpy(&ext_superblock, &datosfich[0], SIZE_BLOQUE);
    memcpy(&ext_bytemaps, &datosfich[1], SIZE_BLOQUE);
    memcpy(&ext_blq_inodos, &datosfich[2], SIZE_BLOQUE);
    memcpy(directorio, &datosfich[3], sizeof(directorio));
    memcpy(memdatos, &datosfich[4],
           sizeof(memdatos));

    printf("Particion cargada correctamente.\n");

    // Bucle de comandos
    while (1)
    {
        printf(">> ");

        if (fgets(comando, LONGITUD_COMANDO, stdin) == NULL)
        {
            break;
        }

        comando[strcspn(comando, "\r\n")] = '\0';
        // Comando info: muestra la informacion del superbloque
        if (strcmp(comando, "info") == 0)
        {
            printf("Tamano de bloque: %u\n", ext_superblock.s_block_size);
            printf("Numero de inodos: %u\n", ext_superblock.s_inodes_count);
            printf("Inodos libres: %u\n", ext_superblock.s_free_inodes_count);
            printf("Numero de bloques: %u\n", ext_superblock.s_blocks_count);
            printf("Bloques libres: %u\n", ext_superblock.s_free_blocks_count);
            printf("Primer bloque de datos: %u\n", ext_superblock.s_first_data_block);
            continue;
        }
        
        // Comando bytemaps: muestra los mapas de ocupacion
        if (strcmp(comando, "bytemaps") == 0)
        {

            printf("Bytemap de inodos:\n");

            for (int i = 0; i < MAX_INODOS; i++)
            {
                printf("%u ", ext_bytemaps.bmap_inodos[i]);
            }

            printf("\n");

            printf("Bytemap de bloques:\n");

            for (int i = 0; i < 25; i++)
            {
                printf("%u ", ext_bytemaps.bmap_bloques[i]);
            }

            printf("\n");

            continue;
        }
        printf("Comando no reconocido.\n");
    }

    fclose(fent);
    return 0;
}