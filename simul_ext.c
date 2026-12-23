#include "cabeceras.h"
#include <stdio.h>
#include <string.h>

int BuscaFich(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
              char *nombre);
int Imprimir(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
             EXT_DATOS *memdatos, char *nombre);
int Copiar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
           EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,
           EXT_DATOS *memdatos, char *nombreorigen, char *nombredestino,
           FILE *fich);
void Grabarinodosydirectorio(EXT_ENTRADA_DIR *directorio,
                             EXT_BLQ_INODOS *inodos, FILE *fich);
void GrabarByteMaps(EXT_BYTE_MAPS *ext_bytemaps, FILE *fich);
void GrabarSuperBloque(EXT_SIMPLE_SUPERBLOCK *ext_superblock, FILE *fich);
void GrabarDatos(EXT_DATOS *memdatos, FILE *fich);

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

//Copia un fichero. Primero comprueba todo y despues modifica los datos
int Copiar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
           EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,
           EXT_DATOS *memdatos, char *nombreorigen, char *nombredestino,
           FILE *fich) {
  (void)fich;

  int entrada_libre = -1;
  int inodo_libre = -1;
  int necesarios = 0;
  int encontrados = 0;
  int bloques_libres[MAX_NUMS_BLOQUE_INODO];

  int origen = BuscaFich(directorio, inodos, nombreorigen);
  if (origen < 0) {
    printf("El fichero %s no existe\n", nombreorigen);
    return -1;
  }
  if (directorio[origen].dir_inodo >= MAX_INODOS) {
    printf("Inodo no valido para %s\n", nombreorigen);
    return -1;
  }

  if (strlen(nombredestino) == 0 || strlen(nombredestino) >= LEN_NFICH) {
    printf("El nombre del fichero destino no es valido\n");
    return -1;
  }
  if (strcmp(nombredestino, ".") == 0 ||
      BuscaFich(directorio, inodos, nombredestino) >= 0) {
    printf("El fichero %s ya existe\n", nombredestino);
    return -1;
  }

  //Primera entrada libre del directorio
  for (int i = 1; i < MAX_FICHEROS && entrada_libre == -1; i++) {
    if (directorio[i].dir_inodo == NULL_INODO) {
      entrada_libre = i;
    }
  }
  if (entrada_libre == -1) {
    printf("No quedan entradas libres en el directorio\n");
    return -1;
  }

  //Primer inodo libre (0, 1 y 2 estan reservados)
  for (int i = 3; i < MAX_INODOS && inodo_libre == -1; i++) {
    if (ext_bytemaps->bmap_inodos[i] == 0) {
      inodo_libre = i;
    }
  }
  if (inodo_libre == -1 || ext_superblock->s_free_inodes_count == 0) {
    printf("No quedan inodos libres\n");
    return -1;
  }

  EXT_SIMPLE_INODE *inodo_origen =
      &inodos->blq_inodos[directorio[origen].dir_inodo];
  EXT_SIMPLE_INODE *inodo_destino = &inodos->blq_inodos[inodo_libre];

  //Cuenta los bloques del original
  for (int b = 0; b < MAX_NUMS_BLOQUE_INODO; b++) {
    int num_bloque = inodo_origen->i_nbloque[b];
    if (num_bloque == NULL_BLOQUE) {
      continue;
    }
    if (num_bloque < PRIM_BLOQUE_DATOS || num_bloque >= MAX_BLOQUES_PARTICION) {
      printf("El fichero %s contiene un bloque no valido\n", nombreorigen);
      return -1;
    }
    necesarios++;
  }

  //Busca los bloques libres para la copia
  for (int i = PRIM_BLOQUE_DATOS;
       i < MAX_BLOQUES_PARTICION && encontrados < necesarios; i++) {
    if (ext_bytemaps->bmap_bloques[i] == 0) {
      bloques_libres[encontrados] = i;
      encontrados++;
    }
  }
  if (encontrados < necesarios ||
      ext_superblock->s_free_blocks_count < (unsigned int)necesarios) {
    printf("No quedan bloques libres suficientes\n");
    return -1;
  }

  //A partir de aqui se modifican los datos
  ext_bytemaps->bmap_inodos[inodo_libre] = 1;
  ext_superblock->s_free_inodes_count--;
  inodo_destino->size_fichero = inodo_origen->size_fichero;

  int usados = 0;
  for (int b = 0; b < MAX_NUMS_BLOQUE_INODO; b++) {
    if (inodo_origen->i_nbloque[b] == NULL_BLOQUE) {
      inodo_destino->i_nbloque[b] = NULL_BLOQUE;
      continue;
    }

    int nuevo = bloques_libres[usados];
    usados++;
    memcpy(&memdatos[nuevo - PRIM_BLOQUE_DATOS],
           &memdatos[inodo_origen->i_nbloque[b] - PRIM_BLOQUE_DATOS],
           SIZE_BLOQUE);
    inodo_destino->i_nbloque[b] = nuevo;
    ext_bytemaps->bmap_bloques[nuevo] = 1;
    ext_superblock->s_free_blocks_count--;
  }

  memset(directorio[entrada_libre].dir_nfich, 0, LEN_NFICH);
  strcpy(directorio[entrada_libre].dir_nfich, nombredestino);
  directorio[entrada_libre].dir_inodo = inodo_libre;

  printf("Fichero copiado correctamente.\n");
  return 0;
}

//Guarda los inodos (bloque 2) y el directorio (bloque 3)
void Grabarinodosydirectorio(EXT_ENTRADA_DIR *directorio,
                             EXT_BLQ_INODOS *inodos, FILE *fich) {
  if (fseek(fich, 2 * SIZE_BLOQUE, SEEK_SET) != 0 ||
      fwrite(inodos, sizeof(EXT_BLQ_INODOS), 1, fich) != 1 ||
      fflush(fich) != 0) {
    perror("Error al guardar los inodos");
  }

  //El directorio ocupa 400 bytes, no el bloque entero
  if (fseek(fich, 3 * SIZE_BLOQUE, SEEK_SET) != 0 ||
      fwrite(directorio, sizeof(EXT_ENTRADA_DIR), MAX_FICHEROS, fich) !=
          MAX_FICHEROS ||
      fflush(fich) != 0) {
    perror("Error al guardar el directorio");
  }
}

//Guarda los bytemaps (bloque 1)
void GrabarByteMaps(EXT_BYTE_MAPS *ext_bytemaps, FILE *fich) {
  if (fseek(fich, SIZE_BLOQUE, SEEK_SET) != 0 ||
      fwrite(ext_bytemaps, sizeof(EXT_BYTE_MAPS), 1, fich) != 1 ||
      fflush(fich) != 0) {
    perror("Error al guardar los bytemaps");
  }
}

//Guarda el superbloque (bloque 0)
void GrabarSuperBloque(EXT_SIMPLE_SUPERBLOCK *ext_superblock, FILE *fich) {
  if (fseek(fich, 0, SEEK_SET) != 0 ||
      fwrite(ext_superblock, sizeof(EXT_SIMPLE_SUPERBLOCK), 1, fich) != 1 ||
      fflush(fich) != 0) {
    perror("Error al guardar el superbloque");
  }
}

//Guarda los bloques de datos (del 4 al 99)
void GrabarDatos(EXT_DATOS *memdatos, FILE *fich) {
  if (fseek(fich, PRIM_BLOQUE_DATOS * SIZE_BLOQUE, SEEK_SET) != 0 ||
      fwrite(memdatos, SIZE_BLOQUE, MAX_BLOQUES_DATOS, fich) !=
          MAX_BLOQUES_DATOS ||
      fflush(fich) != 0) {
    perror("Error al guardar los bloques de datos");
  }
}
