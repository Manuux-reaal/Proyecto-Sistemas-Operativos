#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "cabeceras.h"

#define LONGITUD_COMANDO 100
// Copia un fichero de uno o varios bloques
int Copiar(const char *origen, const char *destino,
           EXT_SIMPLE_SUPERBLOCK *superblock,
           EXT_BYTE_MAPS *bytemaps,
           EXT_BLQ_INODOS *inodos,
           EXT_ENTRADA_DIR directorio[],
           EXT_DATOS memdatos[])
{
    int inodoOrigen = -1;
    int inodoDestino = -1;
    int entradaLibre = -1;
    unsigned int bloquesNecesarios = 0;
    unsigned int bloquesLibres = 0;

    // Buscar el origen y comprobar que el destino no existe
    for (int i = 1; i < MAX_FICHEROS; i++)
    {
        if (directorio[i].dir_inodo != NULL_INODO)
        {
            if (strcmp(directorio[i].dir_nfich, origen) == 0)
            {
                inodoOrigen = directorio[i].dir_inodo;
            }

            if (strcmp(directorio[i].dir_nfich, destino) == 0)
            {
                printf("Error: el fichero destino ya existe.\n");
                return 0;
            }
        }
        else if (entradaLibre == -1)
        {
            entradaLibre = i;
        }
    }

    if (inodoOrigen < 3 || inodoOrigen >= MAX_INODOS)
    {
        printf("Error: fichero origen no valido o inexistente.\n");
        return 0;
    }

    if (strlen(destino) >= LEN_NFICH || strcmp(destino, ".") == 0)
    {
        printf("Error: nombre de destino no valido.\n");
        return 0;
    }

    // Buscar el primer inodo libre
    for (int i = 3; i < MAX_INODOS; i++)
    {
        if (bytemaps->bmap_inodos[i] == 0)
        {
            inodoDestino = i;
            break;
        }
    }

    if (inodoDestino == -1 || entradaLibre == -1)
    {
        printf("Error: no hay espacio para otro fichero.\n");
        return 0;
    }

    // Contar los bloques del fichero original
    for (int i = 0; i < MAX_NUMS_BLOQUE_INODO; i++)
    {
        int bloque = inodos->blq_inodos[inodoOrigen].i_nbloque[i];

        if (bloque != NULL_BLOQUE)
        {
            if (bloque < PRIM_BLOQUE_DATOS ||
                bloque >= (MAX_BLOQUES_PARTICION) ||
                bytemaps->bmap_bloques[bloque] != 1)
            {
                printf("Error: bloque de origen no valido.\n");
                return 0;
            }

            bloquesNecesarios++;
        }
    }

    // Comprobar que existen suficientes bloques libres
    for (int i = PRIM_BLOQUE_DATOS;
         i < (MAX_BLOQUES_PARTICION); i++)
    {
        if (bytemaps->bmap_bloques[i] == 0)
        {
            bloquesLibres++;
        }
    }

    if (bloquesLibres < bloquesNecesarios ||
        superblock->s_free_blocks_count < bloquesNecesarios ||
        superblock->s_free_inodes_count == 0)
    {
        printf("Error: espacio insuficiente.\n");
        return 0;
    }

    // Copiar el tamano del fichero
    inodos->blq_inodos[inodoDestino].size_fichero =
        inodos->blq_inodos[inodoOrigen].size_fichero;

    // Inicializar los punteros del nuevo inodo
    for (int i = 0; i < MAX_NUMS_BLOQUE_INODO; i++)
    {
        inodos->blq_inodos[inodoDestino].i_nbloque[i] =
            NULL_BLOQUE;
    }

    // Copiar los bloques en el orden original
    for (int i = 0; i < MAX_NUMS_BLOQUE_INODO; i++)
    {
        int bloqueOrigen =
            inodos->blq_inodos[inodoOrigen].i_nbloque[i];

        if (bloqueOrigen == NULL_BLOQUE)
        {
            continue;
        }

        for (int j = PRIM_BLOQUE_DATOS;
             j < (MAX_BLOQUES_PARTICION); j++)
        {
            if (bytemaps->bmap_bloques[j] == 0)
            {
                memcpy(
                    memdatos[j - PRIM_BLOQUE_DATOS].dato,
                    memdatos[bloqueOrigen - PRIM_BLOQUE_DATOS].dato,
                    SIZE_BLOQUE);

                inodos->blq_inodos[inodoDestino].i_nbloque[i] = j;

                bytemaps->bmap_bloques[j] = 1;
                superblock->s_free_blocks_count--;

                break;
            }
        }
    }

    // Actualizar el mapa de inodos y el superbloque
    bytemaps->bmap_inodos[inodoDestino] = 1;
    superblock->s_free_inodes_count--;

    // Crear la nueva entrada del directorio
    strcpy(directorio[entradaLibre].dir_nfich, destino);
    directorio[entradaLibre].dir_inodo = inodoDestino;

    return 1;
}

//Funcion Dir, muestra los ficheros del directorio y sus inodos y bloques asociados
void Dir(const EXT_BLQ_INODOS *inodos, const EXT_ENTRADA_DIR directorio[])
{
    for (int i = 1; i < MAX_FICHEROS; i++) //empieza en 1 para saltar el directorio raiz
    {
        unsigned short int numInodo = directorio[i].dir_inodo; //guarda el numero de inodo de la entrada del directorio

        if (numInodo != NULL_INODO && directorio[i].dir_nfich[0] != '\0') //comprueba que la entrada del directorio no esta vacia y que el nombre del fichero no es nulo
        {
            if (numInodo < MAX_INODOS) //evita que el numero de inodo sea mayor que el maximo permitido
            {
                const EXT_SIMPLE_INODE *inodo = &inodos->blq_inodos[numInodo]; //apunta al inodo correspondiente al numero de inodo de la entrada del directorio

                printf("%s\n", directorio[i].dir_nfich); //imprime el nombre del fichero
                printf("  tamano: %u\n", inodo->size_fichero); //imprime el tamaño del fichero
                printf("  inodo: %u\n", numInodo); //imprime el numero de inodo
                printf("  bloques:"); //imprime los bloques asociados al inodo

                for (int b = 0; b < MAX_NUMS_BLOQUE_INODO; b++) //recorre los bloques del inodo
                {
                    if (inodo->i_nbloque[b] != NULL_BLOQUE) //se encarga de imprimir solo los bloques asignados al inodo, evitando imprimir bloques nulos
                    {
                        printf(" %u", inodo->i_nbloque[b]); //imprime cada numero de bloque ocupado en la misma linea.
                    }
                }

                printf("\n"); //cierra la linea
            }
        }
    }
}

// Renombra un fichero en el directorio si existe y el nuevo nombre esta libre
int Rename(const char *nombreActual, const char *nombreNuevo, EXT_ENTRADA_DIR directorio[])
{
    int posActual = -1; //guarda el indice de la entrada del directorio que contiene el nombre actual del fichero a renombrar
                        //inicializa a -1 para indicar que no se ha encontrado la entrada del directorio correspondiente al nombre actual del fichero

    // Validar longitud y que no sea vacio ni '.'
    if (nombreActual[0] == '\0' || nombreNuevo[0] == '\0' || strlen(nombreNuevo) >= LEN_NFICH || strcmp(nombreNuevo, ".") == 0)
    {
        printf("Error: nombre de fichero no valido.\n");
        return 0;
    }

    // Buscar el fichero actual y comprobar que el nuevo nombre no exista
    for (int i = 1; i < MAX_FICHEROS; i++)
    {
        if (directorio[i].dir_inodo != NULL_INODO && directorio[i].dir_nfich[0] != '\0')
        {
            if (strcmp(directorio[i].dir_nfich, nombreActual) == 0) // Si coincide con el nombre actual, guarda 1
            {
                posActual = i;
            }

            if (strcmp(directorio[i].dir_nfich, nombreNuevo) == 0) // Si ya existe un fichero con el nuevo nombre, muestra error y retorna 0
            {
                printf("Error: ya existe un fichero con ese nombre.\n");
                return 0;
            }
        }
    }

    if (posActual == -1) //Si termina el bucle y no se ha encontrado el fichero a renombrar, muestra error y retorna 0
    {
        printf("Error: el fichero a renombrar no existe.\n");
        return 0;
    }

    // Cambiar el nombre manteniendo el mismo inodo y bloques
    strcpy(directorio[posActual].dir_nfich, nombreNuevo);
    return 1;
}

int Remove(const char *nombre, //Parametros de entrada: nombre del fichero a eliminar, punteros a las estructuras del sistema de archivos
           EXT_SIMPLE_SUPERBLOCK *superblock, 
           EXT_BYTE_MAPS *bytemaps,
           EXT_BLQ_INODOS *inodos,
           EXT_ENTRADA_DIR directorio[])
{
    int posDir = -1; // Almacena la posición de la entrada del directorio que contiene el nombre del fichero a eliminar. Inicializa a -1 para indicar que no se ha encontrado la entrada correspondiente al nombre del fichero.
    unsigned short int numInodo = NULL_INODO; // Almacena el número de inodo del fichero a eliminar. Inicializa a NULL_INODO para indicar que no se ha encontrado el inodo correspondiente al nombre del fichero.

    if (nombre[0] == '\0' || strcmp(nombre, ".") == 0) //Si el nombre del fichero es vacío o igual a ".", muestra error y retorna 0
    {
        printf("Error: nombre de fichero no valido.\n");
        return 0;
    }

    // Buscar el fichero en el directorio (saltando '.' en indice 0)
    for (int i = 1; i < MAX_FICHEROS; i++)
    {
        if (directorio[i].dir_inodo != NULL_INODO && strcmp(directorio[i].dir_nfich, nombre) == 0) // Si coincide con el nombre del fichero a eliminar, guarda la posición y el número de inodo
        {
            posDir = i;
            numInodo = directorio[i].dir_inodo;
            break;
        }
    }

    if (posDir == -1 || numInodo < 3 || numInodo >= MAX_INODOS) //Si no se encuentra el fichero en el directorio o el número de inodo es inválido, muestra error y retorna 0
    {
        printf("Error: el fichero no existe.\n");
        return 0;
    }

    // Liberar los bloques ocupados por el inodo
    EXT_SIMPLE_INODE *inodo = &inodos->blq_inodos[numInodo]; // puntero al inodo correspondiente al número de inodo del fichero a eliminar

    for (int b = 0; b < MAX_NUMS_BLOQUE_INODO; b++) // Recorre los bloques del inodo y libera los bloques ocupados, actualizando el mapa de bloques y el contador de bloques libres en el superbloque
    {
        unsigned short int bloque = inodo->i_nbloque[b]; // Almacena el número de bloque correspondiente al bloque b del inodo

        if (bloque != NULL_BLOQUE) // Si el bloque no es nulo, libera el bloque y actualiza el mapa de bloques y el contador de bloques libres en el superbloque
        {
            if (bloque >= PRIM_BLOQUE_DATOS && bloque < MAX_BLOQUES_PARTICION)
            {
                if (bytemaps->bmap_bloques[bloque] == 1)
                {
                    bytemaps->bmap_bloques[bloque] = 0;
                    superblock->s_free_blocks_count++;
                }
            }

            inodo->i_nbloque[b] = NULL_BLOQUE;
        }
    }

    // Liberar el inodo y actualizar contadores
    inodo->size_fichero = 0;
    bytemaps->bmap_inodos[numInodo] = 0;
    superblock->s_free_inodes_count++;

    // Liberar la entrada del directorio
    directorio[posDir].dir_inodo = NULL_INODO;
    directorio[posDir].dir_nfich[0] = '\0';

    return 1;
}

// Muestra por pantalla el contenido de un fichero a partir de su inodo y bloques
int Imprimir(const char *nombre,
             const EXT_BLQ_INODOS *inodos,
             const EXT_ENTRADA_DIR directorio[],
             const EXT_DATOS memdatos[])
{
    unsigned short int numInodo = NULL_INODO; // mismo comentario que en Remove, pero para el fichero a imprimir

    if (nombre[0] == '\0' || strcmp(nombre, ".") == 0) // Si el nombre del fichero es vacío o igual a ".", muestra error y retorna 0
    {
        printf("Error: nombre de fichero no valido.\n");
        return 0;
    }

    // Buscar el fichero en el directorio (omitiendo '.' en indice 0)
    for (int i = 1; i < MAX_FICHEROS; i++) // Recorre las entradas del directorio desde el índice 1 (saltando la entrada del directorio raíz) para buscar el fichero con el nombre especificado
    {
        if (directorio[i].dir_inodo != NULL_INODO && // Si la entrada del directorio no está vacía y coincide con el nombre del fichero a imprimir, guarda el número de inodo y sale del bucle
            strcmp(directorio[i].dir_nfich, nombre) == 0)
        {
            numInodo = directorio[i].dir_inodo;
            break;
        }
    }

    if (numInodo == NULL_INODO || numInodo >= MAX_INODOS) // Si no se encuentra el fichero en el directorio o el número de inodo es inválido, muestra error y retorna 0
    {
        printf("Error: el fichero no existe.\n");
        return 0;
    }

    const EXT_SIMPLE_INODE *inodo = &inodos->blq_inodos[numInodo]; // Puntero al inodo correspondiente al número de inodo del fichero a imprimir
    unsigned int bytesRestantes = inodo->size_fichero; // Almacena el número de bytes restantes por imprimir, inicializado al tamaño del fichero

    // Recorrer los bloques asignados al inodo sin exceder size_fichero
    for (int b = 0; b < MAX_NUMS_BLOQUE_INODO && bytesRestantes > 0; b++)
    {
        unsigned short int bloque = inodo->i_nbloque[b];

        if (bloque == NULL_BLOQUE) // Si el bloque es nulo, no hay más bloques asignados al inodo, por lo que se sale del bucle
        {
            break;
        }

        if (bloque < PRIM_BLOQUE_DATOS || bloque >= MAX_BLOQUES_PARTICION) // Si el bloque está fuera del rango válido, muestra error y retorna 0
        {
            printf("\nError: bloque fuera de rango (%u).\n", bloque);
            return 0;
        }

        const unsigned char *datosBloque = memdatos[bloque - PRIM_BLOQUE_DATOS].dato; // Puntero a los datos del bloque correspondiente al número de bloque del inodo, ajustando el índice para acceder al arreglo memdatos
        unsigned int aImprimir = (bytesRestantes < SIZE_BLOQUE) ? bytesRestantes : SIZE_BLOQUE; // Calcula el número de bytes a imprimir en este bloque, que será el mínimo entre los bytes restantes y el tamaño del bloque

        for (unsigned int j = 0; j < aImprimir; j++) // Imprime byte por byte los datos del bloque, convirtiendo cada byte a unsigned char para evitar problemas de signo al imprimir caracteres
        {
            putchar((unsigned char)datosBloque[j]);
        }

        bytesRestantes -= aImprimir; // Actualiza el número de bytes restantes por imprimir, restando los bytes que se acaban de imprimir
    }

    printf("\n"); // Cierre de linea después de imprimir el contenido del fichero
    return 1;
}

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
        // Comando salir: termina la ejecucion
        if (strcmp(comando, "salir") == 0)
        {
            break;
        }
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

        
        if (strcmp(comando, "dir") == 0)    //Llamada a la funcion Dir para mostrar los ficheros del directorio y sus inodos y bloques asociados
            {
                Dir(&ext_blq_inodos, directorio);
                continue;
            }

        // Comando copy
        char origen[LONGITUD_COMANDO];
        char destino[LONGITUD_COMANDO];
        char extra;

        if (strncmp(comando, "copy", 4) == 0 &&
            (comando[4] == '\0' ||
             isspace((unsigned char)comando[4])))
        {
            if (sscanf(comando, "copy %99s %99s %c",
                       origen, destino, &extra) != 2)
            {
                printf("Uso: copy origen destino\n");
                continue;
            }

            if (Copiar(origen, destino,
                       &ext_superblock,
                       &ext_bytemaps,
                       &ext_blq_inodos,
                       directorio,
                       memdatos))
            {
                // Actualizar la particion en memoria
                memcpy(&datosfich[0], &ext_superblock, SIZE_BLOQUE);
                memcpy(&datosfich[1], &ext_bytemaps, SIZE_BLOQUE);
                memcpy(&datosfich[2], &ext_blq_inodos, SIZE_BLOQUE);
                memcpy(&datosfich[3], directorio, sizeof(directorio));
                memcpy(&datosfich[4], memdatos, sizeof(memdatos));

                // Guardar los cambios en el fichero binario
                if (fseek(fent, 0, SEEK_SET) != 0 ||
                    fwrite(datosfich, SIZE_BLOQUE,
                           MAX_BLOQUES_PARTICION, fent) != (MAX_BLOQUES_PARTICION) ||
                    fflush(fent) != 0)
                {
                    printf("Error al guardar la particion.\n");
                    fclose(fent);
                    return 1;
                }

                printf("Fichero copiado correctamente.\n");
            }
            continue;
        }
        // Comando rename: cambia el nombre de un fichero existente
        char actual[LONGITUD_COMANDO]; //buffer para almacenar el nombre actual del fichero a renombrar
        char nuevo[LONGITUD_COMANDO];  //buffer para almacenar el nuevo nombre del fichero a renombrar
        char extraRename; //variable para detectar si hay argumentos adicionales en el comando rename

        if (strncmp(comando, "rename", 6) == 0 && //comprueba si el comando ingresado comienza con "rename" y si el siguiente caracter es un espacio o el final de la cadena
            (comando[6] == '\0' ||
             isspace((unsigned char)comando[6])))
        {
            if (sscanf(comando, "rename %99s %99s %c", //intenta leer dos cadenas de caracteres (nombre actual y nuevo) y un caracter adicional del comando ingresado. Si no se leen exactamente dos cadenas, muestra un mensaje de uso correcto del comando
                       actual, nuevo, &extraRename) != 2)
            {
                printf("Uso: rename nombre_actual nombre_nuevo\n");
                continue;
            }

            if (Rename(actual, nuevo, directorio))
            {
                // Actualizar el bloque del directorio en datosfich y guardar en disco
                memcpy(&datosfich[3], directorio, sizeof(directorio));

                if (fseek(fent, 0, SEEK_SET) != 0 ||
                    fwrite(datosfich, SIZE_BLOQUE,  //reutiliza el mismo patrón de guardado seguro en particion.bin que ya tiene main en copy
                           MAX_BLOQUES_PARTICION, fent) != MAX_BLOQUES_PARTICION ||
                    fflush(fent) != 0)
                {
                    printf("Error al guardar la particion.\n");
                    fclose(fent);
                    return 1;
                }

                printf("Fichero renombrado correctamente.\n");
            }

            continue; //regresa al prompt >>
        }

        // Comando remove: elimina un fichero y libera sus recursos
        char nombreBorrar[LONGITUD_COMANDO];
        char extraRemove;

        if (strncmp(comando, "remove", 6) == 0 && //comprueba si el comando ingresado comienza con "remove" y si el siguiente caracter es un espacio o el final de la cadena
            (comando[6] == '\0' || isspace((unsigned char)comando[6])))
        {
            if (sscanf(comando, "remove %99s %c", nombreBorrar, &extraRemove) != 1) // Si no se lee exactamente un nombre de fichero, muestra un mensaje de uso correcto del comando
            {
                printf("Uso: remove nombre_fichero\n");
                continue;
            }

            if (Remove(nombreBorrar, &ext_superblock, &ext_bytemaps, &ext_blq_inodos, directorio))
            {
                // Actualizar bloques de superbloque, bytemaps, inodos y directorio
                memcpy(&datosfich[0], &ext_superblock, SIZE_BLOQUE); // Copia el superbloque actualizado en el primer bloque de datos de la partición
                memcpy(&datosfich[1], &ext_bytemaps, SIZE_BLOQUE); // Copia los mapas de bytes actualizados en el segundo bloque de datos de la partición
                memcpy(&datosfich[2], &ext_blq_inodos, SIZE_BLOQUE); // Copia los bloques de inodos actualizados en el tercer bloque de datos de la partición
                memcpy(&datosfich[3], directorio, sizeof(directorio)); // Copia el directorio actualizado en el cuarto bloque de datos de la partición

                if (fseek(fent, 0, SEEK_SET) != 0 || fwrite(datosfich, SIZE_BLOQUE, // Si hay un error al guardar la partición, muestra un mensaje de error y cierra el archivo
                           MAX_BLOQUES_PARTICION, fent) != MAX_BLOQUES_PARTICION ||
                    fflush(fent) != 0)
                {
                    printf("Error al guardar la particion.\n");
                    fclose(fent);
                    return 1;
                }

                printf("Fichero eliminado correctamente.\n");
            }

            continue;
        }        
        

        // Comando imprimir: muestra el contenido de un fichero
        char nombreImprimir[LONGITUD_COMANDO]; // Array para almacenar el nombre del fichero a imprimir
        char extraImprimir; // Variable para detectar si hay argumentos adicionales en el comando imprimir

        if (strncmp(comando, "imprimir", 8) == 0 && // Comprueba si el comando ingresado comienza con "imprimir" y si el siguiente caracter es un espacio o el final de la cadena
            (comando[8] == '\0' || isspace((unsigned char)comando[8])))
        {
            if (sscanf(comando, "imprimir %99s %c", nombreImprimir, &extraImprimir) != 1) // Lee el nombre del fichero a imprimir y un caracter adicional del comando ingresado. Si no se lee exactamente un nombre de fichero, muestra un mensaje de uso correcto del comando
            {
                printf("Uso: imprimir nombre_fichero\n");
                continue;
            }

            Imprimir(nombreImprimir, &ext_blq_inodos, directorio, memdatos); // Llamada a la función Imprimir para mostrar el contenido del fichero especificado
            continue;
        }
        printf("Comando no reconocido.\n");
    }
    
    fclose(fent);

    return 0;
}