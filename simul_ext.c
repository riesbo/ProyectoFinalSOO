#include "cabeceras.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

#define LONGITUD_COMANDO 100

void Printbytemaps(EXT_BYTE_MAPS *ext_bytemaps);

int ComprobarComando(char *strcomando, char *orden, char *argumento1,
                     char *argumento2);

void LeeSuperBloque(EXT_SIMPLE_SUPERBLOCK *psup);

int BuscaFich(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, char *nombre);

void Directorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos);

int Renombrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, char *nombreantiguo, char *nombrenuevo);

int Imprimir(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, EXT_DATOS *memdatos, char *nombre);

int Borrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock, char *nombre, FILE *fich);

int Copiar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
           EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,
           EXT_DATOS *memdatos, char *nombreorigen, char *nombredestino,
           FILE *fich);

void Grabarinodosydirectorio(EXT_ENTRADA_DIR *directorio,
                             EXT_BLQ_INODOS *inodos, FILE *fich);

void GrabarByteMaps(EXT_BYTE_MAPS *ext_bytemaps, FILE *fich);

void GrabarSuperBloque(EXT_SIMPLE_SUPERBLOCK *ext_superblock, FILE *fich);

void GrabarDatos(EXT_DATOS *memdatos, FILE *fich);

int main() {
  char *comando[LONGITUD_COMANDO];
  char *orden[LONGITUD_COMANDO];
  char *argumento1[LONGITUD_COMANDO];
  char *argumento2[LONGITUD_COMANDO];

  int i, j;
  unsigned long int m;
  EXT_SIMPLE_SUPERBLOCK ext_superblock;
  EXT_BYTE_MAPS ext_bytemaps;
  EXT_BLQ_INODOS ext_blq_inodos;
  EXT_ENTRADA_DIR directorio[MAX_FICHEROS];
  EXT_DATOS memdatos[MAX_BLOQUES_DATOS];
  EXT_DATOS datosfich[MAX_BLOQUES_PARTICION];
  int entradadir;
  int grabardatos;
  FILE *fent;

  // Lectura del fichero completo de una sola vez
  //...

      fent = fopen("particion.bin", "r+b");
  fread(&datosfich, SIZE_BLOQUE, MAX_BLOQUES_PARTICION, fent);

  memcpy(&ext_superblock, (EXT_SIMPLE_SUPERBLOCK *)&datosfich[0], SIZE_BLOQUE);
  memcpy(&directorio, (EXT_ENTRADA_DIR *)&datosfich[3], SIZE_BLOQUE);
  memcpy(&ext_bytemaps, (EXT_BLQ_INODOS *)&datosfich[1], SIZE_BLOQUE);
  memcpy(&ext_blq_inodos, (EXT_BLQ_INODOS *)&datosfich[2], SIZE_BLOQUE);
  memcpy(&memdatos, (EXT_DATOS *)&datosfich[4],
         MAX_BLOQUES_DATOS * SIZE_BLOQUE);

  // Buce de tratamiento de comandos
  for (;;) {
    do {
      printf(">> ");
      fflush(stdin);
      fgets(comando, LONGITUD_COMANDO, stdin);
    } while (ComprobarComando(comando, orden, argumento1, argumento2) != 0);
    if (strcmp(orden, "dir") == 0) {
      Directorio(&directorio, &ext_blq_inodos);
      continue;
    }
    ...
        // Escritura de metadatos en comandos rename, remove, copy
        Grabarinodosydirectorio(&directorio, &ext_blq_inodos, fent);
    GrabarByteMaps(&ext_bytemaps, fent);
    GrabarSuperBloque(&ext_superblock, fent);
    if (grabardatos)
      GrabarDatos(&memdatos, fent);
    grabardatos = 0;
    // Si el comando es salir se habrán escrito todos los metadatos
    // faltan los datos y cerrar
    if (strcmp(orden, "salir") == 0) {
      GrabarDatos(&memdatos, fent);
      fclose(fent);
      return 0;
    }
  }
}

int BuscaFich(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, char *nombre){
    (void)inodos; //Evita avisos

    if (directorio == NULL || nombre == NULL){
        return -1;
    }

    for (int i = 1; i < MAX_FICHEROS; i++){
        if(directorio[i].dir_inodo != NULL_INODO && directorio[i].dir_nfich[0] != '\0' && strcmp(directorio[i].dir_nfich, nombre) == 0){
            return i;
        }
    }

    return -1;
}

int Imprimir(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, EXT_DATOS *memdatos, char *nombre){

    if (directorio == NULL || nombre == NULL || inodos == NULL || numbre == NULL){
        return -1;
    }

    int idx = BuscaFich(directorio, inodos, nombre);
    if(idx < 0){
        printf("El fichero %s no existe", nombre);
        return -1;
    }

    unsigned short int num_inodo = directorio[idx].dir_inodo;
    if(num_inodo == NULL_INODO || num_inodo >= MAX_INODOS){
        printf("Inodo no válido para %s\n", nombre);
        return -1;
    }

    EXT_SIMPLE_INODE inodo = inodos->inode[num_inodo];
    unsigned int restantes = inodo.size_fichero;

    if (restantes == 0){
        print("\n");
        return 0;
    }

    for (int b = 0; b < MAX_NUMS_BLOQUE_INODO && restantes > 0; b++){
        unsigned short num_bloque = inodo.i_nbloque[b];
        if (num_bloque == NULL_BLOQUE){
            break;
        }

        int idx_datos = (int)num_bloque - 4;
        if(idx_datos < 0 || idx_datos >= MAX_BLOQUES_DATOS){
            return -1;
        }

        unsigned int a_leer;
        if (restantes < SIZE_BLOQUE) {
            a_leer = restantes;
        } else {
            a_leer = SIZE_BLOQUE;
        }
        for(unsigned int i = 0; i < a_leer; i++){
            putchar(mem_datos[idx_datos].dato[i]);
        }
        restantes -= a_leer;
    }

    printf("\n");
    return 0;
}
