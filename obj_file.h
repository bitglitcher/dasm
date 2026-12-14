#ifndef OBJ_FILE_H
#define OBJ_FILE_H

#include <stdbool.h>

typedef struct
{
    int pointer;
    int size;
    char* name;
} RELOC;

typedef struct
{
    int size;
    RELOC* reloc;
} RELOC_TABLE;

typedef struct
{
    RELOC_TABLE reloc_table;
    int size;
    char* binary_data;
} OBJ_FILE;

bool serialize(char* name, OBJ_FILE* obj_file);

#endif
