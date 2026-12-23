#include "cabeceras.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>
// #include <type_traits> Dejamos esta libreria comantada porque genera
// problemas

#define LONGITUD_COMANDO 100

void Printbytemaps(EXT_BYTE_MAPS *ext_bytemaps);

int ComprobarComando(char *strcomando, char *orden, char *argumento1,
                     char *argumento2);

void LeeSuperBloque(EXT_SIMPLE_SUPERBLOCK *psup);

int BuscaFich(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
              char *nombre);

void Directorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos);

int Renombrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
              char *nombreantiguo, char *nombrenuevo);

int Imprimir(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
             EXT_DATOS *memdatos, char *nombre);

int Borrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
           EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,
           char *nombre, FILE *fich);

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
  // Eliminamos los * para asi convertirlos en cadenas que almacenen y procesen
  // los comandos del usuario
  char comando[LONGITUD_COMANDO];
  char orden[LONGITUD_COMANDO];
  char argumento1[LONGITUD_COMANDO];
  char argumento2[LONGITUD_COMANDO];

  int i, j;
  unsigned long int m;
  EXT_SIMPLE_SUPERBLOCK ext_superblock;
  EXT_BYTE_MAPS ext_bytemaps;
  EXT_BLQ_INODOS ext_blq_inodos;
  EXT_ENTRADA_DIR directorio[MAX_FICHEROS];
  EXT_DATOS memdatos[MAX_BLOQUES_DATOS];
  EXT_DATOS datosfich[MAX_BLOQUES_PARTICION];
  int entradadir;
  int grabardatos = 0; // Lo igualamos a 0 ya que es la bandera que nos indica
                       // si guaradar los datos
  FILE *fent;

  // Lectura del fichero completo de una055364 sola vez
  fent = fopen("particion.bin", "r+b");
  // Ponemos una comprobacion que nos indicque si el fichero se ha abierto
  // correctamente
  if (fent == NULL) {
    perror(
        "Error al abrir particion.bin"); // perror pertenece a la libreria
                                         // stdio,h y añade informacion al error
                                         // producido podriamos utilizar printf
                                         // pero perror es mejor
    return 1;
  }

  // Hacemos una comprobacion si el numero de bloques leidos es distinto al
  // numero esperado
  //
  if (fread(datosfich, SIZE_BLOQUE, MAX_BLOQUES_PARTICION, fent) !=
      MAX_BLOQUES_PARTICION) {
    printf("Error al leer la particion completa.\n");
    fclose(fent);
    return 1; // con esto evitamos que el programa continue ejecutandose con
              // una particion incompleta
  }

  // mempcy del superbloque
  memcpy(
      &ext_superblock, &datosfich[0],
      sizeof(ext_superblock)); // Modificamos la linea para que copie el
                               // superbloque desde el bloque 0 de la particion
                               //
                               // Quitamos (EXT_SIMPLE_SUPERBLOCK *) porque no
                               // hace falta realizar ninguna conversion
                               // teniendo memcpy()
  // mempcy del directorio
  // Debemos modificarlo porque tal cual esta puesto es posible que ocurra un
  // desbordamiento de memoria
  memcpy(directorio, &datosfich[3],
         sizeof(directorio)); // Eliminamos el & de drectorio proque es un array
                              // y su nombre se puede conbertir en un puntero a
                              // su primer elemnte
                              //
                              // No necesitamos tampoco EXT_ENTRADA_DIR para
                              // utilizar memcpy() Sustiruimos SIZE_BLOQUE por
                              // sizeof(dorectorio)
  // Modificamos el memcpy de los bytemaps
  memcpy(
      &ext_bytemaps, &datosfich[1],
      sizeof(ext_bytemaps)); // Hemos eliminado (EXT_BLQ_INODOS *) porque no lo
                             // necesitamos para ninguna conversion directamnete
                             // Sustituimos SIZE_BLOQUE por sizeof(eto_bytemaps)
                             // para utilizar el tamaño real de la estructura y
                             // asi no utilizar un array
  // Modificamos el memcpy de los inodos
  // Eliminamos la conversion de tipo y usamos sizeof() directamnete para tener
  // el tamaño real de la estructura
  memcpy(&ext_blq_inodos, &datosfich[2], sizeof(ext_blq_inodos));
  // Modificamos el memcpy de los datos
  memcpy(
      &memdatos, &datosfich[4],
      sizeof(
          memdatos)); // Eliminamso (EXT_DATOS *) porque no necesitamos realizar
                      // una conversion de tipo para utilizar memcpy() El codigo
                      // original funcionaba pero he preferido dejarlo en el
                      // mismo formato que las anteriores funciones parq que
                      // teodas tengan la misma estructura

  // Buce de tratamiento de comandos
  for (;;) {
    do {
      printf(">> ");
      fflush(stdout); // vaciamos el buffer de salida
      // sustituimos el fgets porque en caso de que no pueda leer una cadena
      // porque se alcanza el final de la entrada devolvera dara error
      // para ello lo mejor es realizar una comprobacion para evitar procesar un
      // comando que no se haya leido correctamente
      if (fgets(comando, LONGITUD_COMANDO, stdin) == NULL) {
        fclose(fent);
        return 1;
      } // Si la lectura no es correcta cierra el fichero
    } while (ComprobarComando(comando, orden, argumento1, argumento2) != 0);

    if (strcmp(orden, "dir") == 0) {
      Directorio(directorio, &ext_blq_inodos);
      continue;
    }

    // Implemenntamos la llamada al comando que nos va a mostrar la informacion
    // del superbloque
    if (strcmp(orden, "info") == 0) {
      LeeSuperBloque(&ext_superblock);
      continue;
    }

    // Añadimos el comando bytemaps que nos permite consultar que bloques e
    // inodos de la particion estan librez y cuales no
    if (strcmp(orden, "bytemaps") == 0) {
      Printbytemaps(&ext_bytemaps);
      continue;
    }

    // Desarrllamos el comando que muestra el contenido del fichero
    if (strcmp(orden, "imprimir") == 0) {
      Imprimir(directorio, &ext_blq_inodos, memdatos,
               argumento1); //(localizamos el fichero, consultamos su inodo,
                            // accedemos a su contenido, nombre del fichero que
                            // queremos imprimir)
      continue;
    }

    // Añadimos el comando rename
    if (strcmp(orden, "rename") == 0) {
      if (Renombrar(directorio, &ext_blq_inodos, argumento1, argumento2) != 0) {
        continue;
      }
    }

    // Añadimos el comando remove
    if (strcmp(orden, "remove") == 0) {
      if (Borrar(directorio, &ext_blq_inodos, &ext_bytemaps, &ext_superblock,
                 argumento1, fent) != 0) {
        continue;
      }
    }

    // Añadimos el comando copy que nos servira para crear una copia de un
    // fichero existente dentro de nuestra particion
    if (strcmp(orden, "copy") == 0) {
      if (Copiar(directorio, &ext_blq_inodos, &ext_bytemaps, &ext_superblock,
                 memdatos, argumento1, argumento2, fent) != 0) {
        continue;
      }
      grabardatos = 1;
    }

    // Guaramos los metadatos en cuando corresponde
    // Modificamos la escritura de metadatos para que solamente se realice
    // cuando se ejecuten los comandos rename, remove, copy o salir.
    // De esta manera evitamos escrituras innecesarias en la particion
    // si se introduce un comando desconocido que supera la validacion.
    // Mantenemos la bandera grabardatos para guardar el contenido de los
    // bloques de datos cuando se realiza una copia correctamente.
    // Finalmente, volvemos a poner la bandera a 0 para evitar que se
    // vuelvan a guardar los datos al ejecutar el siguiente comando.
    if (strcmp(orden, "rename") == 0 || strcmp(orden, "remove") == 0 ||
        strcmp(orden, "copy") == 0 || strcmp(orden, "salir") == 0) {

      Grabarinodosydirectorio(directorio, &ext_blq_inodos, fent);
      GrabarByteMaps(&ext_bytemaps, fent);
      GrabarSuperBloque(&ext_superblock, fent);
    }

    if (grabardatos) {
      GrabarDatos(memdatos, fent);
    }

    grabardatos = 0;

    // Si el comando es salir se habrán escrito todos los metadatos
    // faltan los datos y cerrar
    if (strcmp(orden, "salir") == 0) {
      GrabarDatos(memdatos, fent);
      fclose(fent);
      return 0;
    }
  }
}

// Comenzamos con el desarrollo y la implementacion de las funcioones

// Desarrllamos la fucnion que se ocupa de de comprobar el comando,
// esta funcion se ocupa de separar y validar los comandos que son introducidos
// por el usuario
int ComprobarComando(char *strcomando, char *orden, char *argumento1,
                     char *argumento2) {
  int numElementos;
  char extra[LONGITUD_COMANDO];
  // Separamos el comando y sus argumentos y almacenamos el numero de elemntos
  // leidias
  numElementos = sscanf(strcomando, "%99s %99s %99s %99s", orden, argumento1,
                        argumento2, extra);

  if (numElementos <= 0) {
    printf("No se ha introducido ningun comando.\n");
    return 1;
  }

  // Comprobamos los comandos que no necesitan argumentos
  if (strcmp(orden, "info") == 0 || strcmp(orden, "bytemaps") == 0 ||
      strcmp(orden, "dir") == 0 || strcmp(orden, "salir") == 0) {

    if (numElementos == 1) {
      return 0;
    } else {
      printf("Este comando no admite argumentos.\n");
      return 1;
    }
  }

  // Comprobamos que los comandos necesitan un argumento
  if (strcmp(orden, "imprimir") == 0 || strcmp(orden, "remove") == 0) {

    if (numElementos == 2) {
      return 0;
    } else {
      printf("Este comando necesita exactamente un argumento.\n");
      return 1;
    }
  }

  // Realizamos una comprobacion de los comandos que necesitan 2 argumentos
  if (strcmp(orden, "rename") == 0 || strcmp(orden, "copy") == 0) {

    if (numElementos == 3) {
      return 0;
    } else {
      printf("El comando requiere 2 argumentos exactos.\n");
      return 1;
    }
  }

  // Informamos al usuario de si ha introducido un comando desconocido
  printf("Comando desconocido.\n");

  return 1;
}

// Vamos a desarrollar la funcion LeeSuperBloque que nos muestra la informacion
// del spuerbloqeu
void LeeSuperBloque(EXT_SIMPLE_SUPERBLOCK *psup) {
  printf("Numero total de inodos: %u\n", psup->s_inodes_count);
  printf("Numero total de bloques: %u\n", psup->s_blocks_count);
  printf("Numero de bloques libres: %u\n", psup->s_free_blocks_count);
  printf("Numero de inodos libres: %u\n", psup->s_free_inodes_count);
  printf("Primer bloque de datos: %u\n", psup->s_first_data_block);
  printf("Tamaño del bloque: %u bytes\n", psup->s_block_size);
}

// Vamos a desarrollar ahora la funcion printBytemaps
// Esta fucnion nos indica que que indoso de nuestra particion estan libre y
// cuales no cuano se intordice el comando bytemaps
void Printbytemaps(EXT_BYTE_MAPS *ext_bytemaps) {

  int i;

  printf("Bytemap de bloques:\n");

  for (i = 0; i < MAX_BLOQUES_PARTICION; i++) {
    printf("%u ", (unsigned int)ext_bytemaps->bmap_bloques[i]);
  }

  printf("\n");

  // Recorremos el bytemap de los inodos
  printf("Bytemap de inodos:\n");

  for (i = 0; i < MAX_INODOS; i++) {
    printf("%u ", (unsigned int)ext_bytemaps->bmap_inodos[i]);
  }

  printf("\n");
}

// Vamos a desarrollar e implementar la funcion direcotrio, la cual nos va a
// servir para que cuando se ejecute el usuario introducxa el comando dir y nos
// muestre loos ficheors guardados en nuestra particion
// se mostrarar tanto el nombre del fichoero como el inodo asociado a este, el
// tamaño en bytes y los bloques de datos que ocupa
// Desarrollamos la funcion que muestra los ficheros del directorio
void Directorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos) {

  int i;
  int j;
  unsigned short int numInodo;

  // Recorremos todas las entradas del directorio
  for (i = 0; i < MAX_FICHEROS; i++) {

    // Comprobamos que la entrada no este libre
    if (directorio[i].dir_inodo != NULL_INODO &&
        directorio[i].dir_inodo < MAX_INODOS) {

      numInodo = directorio[i].dir_inodo; // Con esto obtenemos el numero de
                                          // inodo asociuado al fichero
      printf("Nombre: %s\n",
             directorio[i].dir_nfich); // Mostramos el nombre del fichero
      printf("Inodo: %u\n", (unsigned int)numInodo);
      printf("Tamanhoo: %u bytes\n", inodos->blq_inodos[numInodo].size_fichero);
      printf("Bloques de datos: ");

      for (j = 0; j < MAX_NUMS_BLOQUE_INODO; j++) {
        // Comprobamos que el bloque este asignado al fichero
        if (inodos->blq_inodos[numInodo].i_nbloque[j] != NULL_BLOQUE) {
          printf("%u ",
                 (unsigned int)inodos->blq_inodos[numInodo].i_nbloque[j]);
        }
      }
      printf("\n\n");
    }
  }
}

// Comenzamos a desarrollar la funcion Renombrar()
//  Desarrollamos la funcion que permite cambiar el nombre de un fichero
int Renombrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
              char *nombreantiguo, char *nombrenuevo) {

  int i;             // Con i reocrreremos las entradas del directorio
  int posicion = -1; // Inicializamos la posicion en -1 para indicar que todavia
                     // no lo hemos encontrado
  // Comprobamos que la longitud del nuevo nombre sea valida
  if (strlen(nombrenuevo) >= LEN_NFICH || strlen(nombrenuevo) == 0) {

    printf("El nuevo nombre del fichero no es valido.\n");
    return 1;
  }

  // Buscamos el fichero que queremos renombrar
  for (i = 0; i < MAX_FICHEROS; i++) {
    if (directorio[i].dir_inodo != NULL_INODO &&
        directorio[i].dir_inodo < MAX_INODOS &&
        strcmp(directorio[i].dir_nfich, nombreantiguo) == 0) {

      posicion = i;
      break;
    }
  }

  // Comprobamos si hemos encontrado el fichero
  if (posicion == -1) {
    printf("El fichero no existe.\n");
    return 1;
  }

  // Comprobamos que el nuevo nombre no este siendo utilizado
  for (i = 0; i < MAX_FICHEROS; i++) {

    if (directorio[i].dir_inodo != NULL_INODO &&
        strcmp(directorio[i].dir_nfich, nombrenuevo) == 0) {

      printf("Ya existe un fichero con ese nombre.\n");
      return 1;
    }
  }

  // Cambiamos el nombre antiguo del fichero por el nuevo
  strcpy(directorio[posicion].dir_nfich, nombrenuevo);

  printf("Fichero renombrado correctamente.\n");

  return 0;
}

// Pasamos ahora a desarrollar el comando Borrar() el cual nos permite eliminar
// un fichero de nuestra particion
// Comenzamos a desarrollar la funcion Borrar()
// Esta funcion nos permite eliminar un fichero de nuestra particion
// Pasamos ahora a desarrollar el comando Borrar() el cual nos permite eliminar
// un fichero de nuestra particion
// Comenzamos a desarrollar la funcion Borrar()
// Esta funcion nos permite eliminar un fichero de nuestra particion
int Borrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
           EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,
           char *nombre, FILE *fich) {

  int i;
  int posicion = -1;
  unsigned short int numInodo;
  unsigned short int numBloque;

  // Buscamos el fichero que queremos eliminar
  for (i = 0; i < MAX_FICHEROS; i++) {

    if (directorio[i].dir_inodo != NULL_INODO &&
        directorio[i].dir_inodo < MAX_INODOS &&
        strcmp(directorio[i].dir_nfich, nombre) == 0) {

      posicion = i;
      break;
    }
  }

  // Comprobamos si hemos encontrado el fichero
  if (posicion == -1) {
    printf("El fichero que queremos eliminar no existe.\n");
    return 1;
  }

  // Obtenemos el numero de inodo asociado al fichero
  numInodo = directorio[posicion].dir_inodo;

  // Comprobamos que no sea un inodo reservado
  if (numInodo < 3) {
    printf("No se puede eliminar un inodo reservado.\n");
    return 1;
  }

  // Comprobamos que los bloques asignados sean validos
  for (i = 0; i < MAX_NUMS_BLOQUE_INODO; i++) {

    numBloque = inodos->blq_inodos[numInodo].i_nbloque[i];

    if (numBloque != NULL_BLOQUE &&
        (numBloque < PRIM_BLOQUE_DATOS || numBloque >= MAX_BLOQUES_PARTICION)) {

      printf("El fichero contiene un bloque no valido.\n");
      return 1;
    }
  }

  // Liberamos los bloques de datos asociados al fichero
  for (i = 0; i < MAX_NUMS_BLOQUE_INODO; i++) {

    numBloque = inodos->blq_inodos[numInodo].i_nbloque[i];

    if (numBloque != NULL_BLOQUE) {

      if (ext_bytemaps->bmap_bloques[numBloque] == 1) {

        ext_bytemaps->bmap_bloques[numBloque] = 0;
        ext_superblock->s_free_blocks_count++;
      }
    }
  }

  // Liberamos el inodo asociado al fichero
  if (ext_bytemaps->bmap_inodos[numInodo] == 1) {

    ext_bytemaps->bmap_inodos[numInodo] = 0;
    ext_superblock->s_free_inodes_count++;
  }

  // Ponemos el tamaño del fichero a cero
  inodos->blq_inodos[numInodo].size_fichero = 0;

  // Eliminamos las referencias a los bloques de datos
  for (i = 0; i < MAX_NUMS_BLOQUE_INODO; i++) {

    inodos->blq_inodos[numInodo].i_nbloque[i] = NULL_BLOQUE;
  }

  // Liberamos la entrada del directorio
  directorio[posicion].dir_inodo = NULL_INODO;

  // Eliminamos el nombre del fichero
  memset(directorio[posicion].dir_nfich, 0, LEN_NFICH);

  // Informamos al usuario de que el fichero se ha eliminado
  printf("Fichero eliminado correctamente.\n");

  return 0;
}
