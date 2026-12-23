#include "cabeceras.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

#define LONGITUD_COMANDO 100

void Printbytemaps(EXT_BYTE_MAPS *ext_bytemaps);
int ComprobarComando(char *strcomando, char *orden, char *argumento1,
                     char *argumento2);
void LeeSuperBloque(EXT_SIMPLE_SUPERBLOCK *psup);
int BuscaFich(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
              char *nombre);
void Directorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos);
int Imprimir(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
             EXT_DATOS *memdatos, char *nombre);

int main(void) {
  char comando[LONGITUD_COMANDO];
  char orden[LONGITUD_COMANDO];
  char argumento1[LONGITUD_COMANDO];
  char argumento2[LONGITUD_COMANDO];

  EXT_SIMPLE_SUPERBLOCK ext_superblock;
  EXT_BYTE_MAPS ext_bytemaps;
  EXT_BLQ_INODOS ext_blq_inodos;
  EXT_ENTRADA_DIR directorio[MAX_FICHEROS];
  EXT_DATOS memdatos[MAX_BLOQUES_DATOS];
  EXT_DATOS datosfich[MAX_BLOQUES_PARTICION];

  FILE *fent = fopen("particion.bin", "r+b");
  if (fent == NULL) {
    perror("Error al abrir particion.bin");
    return 1;
  }

  if (fread(datosfich, SIZE_BLOQUE, MAX_BLOQUES_PARTICION, fent) !=
      MAX_BLOQUES_PARTICION) {
    printf("Error al leer la particion completa.\n");
    fclose(fent);
    return 1;
  }

  memcpy(&ext_superblock, &datosfich[0], sizeof(ext_superblock));
  memcpy(&ext_bytemaps, &datosfich[1], sizeof(ext_bytemaps));
  memcpy(&ext_blq_inodos, &datosfich[2], sizeof(ext_blq_inodos));
  memcpy(directorio, &datosfich[3], sizeof(directorio));
  memcpy(memdatos, &datosfich[4], sizeof(memdatos));

  for (;;) {
    do {
      printf(">> ");
      if (fgets(comando, LONGITUD_COMANDO, stdin) == NULL) {
        fclose(fent);
        return 0;
      }
    } while (ComprobarComando(comando, orden, argumento1, argumento2) != 0);

    if (strcmp(orden, "dir") == 0) {
      Directorio(directorio, &ext_blq_inodos);
      continue;
    }
    if (strcmp(orden, "info") == 0) {
      LeeSuperBloque(&ext_superblock);
      continue;
    }
    if (strcmp(orden, "bytemaps") == 0) {
      Printbytemaps(&ext_bytemaps);
      continue;
    }
    if (strcmp(orden, "imprimir") == 0) {
      Imprimir(directorio, &ext_blq_inodos, memdatos, argumento1);
      continue;
    }
    if (strcmp(orden, "salir") == 0) {
      fclose(fent);
      return 0;
    }

    printf("Comando no reconocido.\n");
  }
}

int BuscaFich(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
              char *nombre) {
  (void)inodos;

  //Posibles errores
  if (directorio == NULL || nombre == NULL) {
    return -1;
  }

  for (int i = 1; i < MAX_FICHEROS; i++) {
    if (directorio[i].dir_inodo != NULL_INODO &&
        directorio[i].dir_nfich[0] != '\0' &&
        strcmp(directorio[i].dir_nfich, nombre) == 0) {
      return i;
    }
  }

  return -1;
}

int Imprimir(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
             EXT_DATOS *memdatos, char *nombre) {
  if (directorio == NULL || inodos == NULL || memdatos == NULL ||
      nombre == NULL) {
    return -1;
  }

  int idx = BuscaFich(directorio, inodos, nombre);
  if (idx < 0) {
    printf("El fichero %s no existe\n", nombre);
    return -1;
  }

  unsigned short int num_inodo = directorio[idx].dir_inodo;
  if (num_inodo == NULL_INODO || num_inodo >= MAX_INODOS) {
    printf("Inodo no valido para %s\n", nombre);
    return -1;
  }

  EXT_SIMPLE_INODE inodo = inodos->blq_inodos[num_inodo];
  unsigned int restantes = inodo.size_fichero;

  //Fichero vacío
  if (restantes == 0) {
    printf("\n");
    return 0;
  }
  //Recorre los bloques
  for (int b = 0; b < MAX_NUMS_BLOQUE_INODO && restantes > 0; b++) {
    unsigned short num_bloque = inodo.i_nbloque[b];
    if (num_bloque == NULL_BLOQUE) {
      break;
    }

    int idx_datos = (int)num_bloque - PRIM_BLOQUE_DATOS;
    if (idx_datos < 0 || idx_datos >= MAX_BLOQUES_DATOS) {
      return -1;
    }

    unsigned int a_leer = (restantes < SIZE_BLOQUE) ? restantes : SIZE_BLOQUE;
    for (unsigned int i = 0; i < a_leer; i++) {
      putchar(memdatos[idx_datos].dato[i]);
    }
    restantes -= a_leer;
  }

  printf("\n");
  return 0;
}

//Divide el comando en hasta dos argumentos
int ComprobarComando(char *strcomando, char *orden, char *argumento1,
                     char *argumento2) {
  orden[0] = '\0';
  argumento1[0] = '\0';
  argumento2[0] = '\0';
  int n = sscanf(strcomando, "%99s %99s %99s", orden, argumento1, argumento2); //%99s para evitar desbordamientos de buffer
  return (n >= 1) ? 0 : -1;
}
//Mostrar bytemaps
void Printbytemaps(EXT_BYTE_MAPS *ext_bytemaps) {
    if (ext_bytemaps == NULL) {
        return;
    }

    printf("Bytemap inodos %d: \n", MAX_INODOS);
    for(int i = 0; i < MAX_INODOS; i++){
        printf("%u", ext_bytemaps->bmap_inodos[i]);
    }
    printf("\n");

    printf("Bytemap bloques %d: \n", MAX_BLOQUES_PARTICION);
    for (int i = 0; i < MAX_BLOQUES_PARTICION; i++){
        printf("%u", ext_bytemaps->bmap_bloques[i]);
        if((i+1) % 16 == 0){
            printf("\n");
        }
    }
    if (MAX_BLOQUES_PARTICION % 16 != 0) {
        printf("\n");
    }
}
//Mostrar metadatos principales del superbloque
void LeeSuperBloque(EXT_SIMPLE_SUPERBLOCK *psup) {
    if(psup == NULL){
        return;
    }
    printf("Inodos totales: %d\n", psup->s_inodes_count);
    printf("Bloques totales: %d\n", psup->s_blocks_count);
    printf("Bloques lires: %d\n", psup->s_free_blocks_count);
    printf("Inodos libres: %d\n", psup->s_free_inodes_count);
    printf("Primer bloque: %d\n", psup->s_first_data_block);
    printf("Tamano del bloque: %d\n", psup->s_block_size);

}

//Listar entradas activas del directorio y tamaño del inoso asociado
void Directorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos) {
  if (directorio == NULL || inodos == NULL) {
    return;
  }

  printf("%-20s %-8s %-10s\n", "NOMBRE", "INODO", "TAMANO");
  for (int i = 1; i < MAX_FICHEROS; i++) {
      unsigned short num_inodo = directorio[i].dir_inodo;
      if (num_inodo != NULL_INODO && num_inodo < MAX_INODOS && directorio[i].dir_nfich[0] != '\0') {
          printf("%-20s %-8u %-10u\n", directorio[i].dir_nfich, num_inodo, inodos->blq_inodos[num_inodo].size_fichero);
    }
  }
}
