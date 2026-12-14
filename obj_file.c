#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include "obj_file.h"
#include "libs/terminal_colors.h"

static bool write_u32_le(FILE* file, uint32_t value)
{
    unsigned char bytes[] = {
        value & 0xff,
        (value >> 8) & 0xff,
        (value >> 16) & 0xff,
        (value >> 24) & 0xff
    };
    return fwrite(bytes, sizeof(char), sizeof(bytes), file) == sizeof(bytes);
}

static bool write_data(FILE* file, const void* data, size_t size)
{
    return size == 0 || fwrite(data, sizeof(char), size, file) == size;
}

bool serialize(char* name, OBJ_FILE* obj_file)
{
    if(!obj_file || obj_file->size < 0 || obj_file->reloc_table.size < 0 ||
            (obj_file->size > 0 && !obj_file->binary_data))
    {
        return false;
    }

    FILE* file = fopen(name, "wb");
    if(!file)
    {
        fprintf(stderr, "dasm: " ANSI_COLOR_RED "fatal error" ANSI_COLOR_RESET ": creating object file\n");
        return false;
    }

    bool ok = write_u32_le(file, (uint32_t)obj_file->reloc_table.size);
    for(int i = 0; ok && i < obj_file->reloc_table.size; i++)
    {
        RELOC* reloc = &obj_file->reloc_table.reloc[i];
        if(reloc->size < 0 || (reloc->size > 0 && !reloc->name))
        {
            ok = false;
            break;
        }
        ok = write_u32_le(file, (uint32_t)reloc->pointer) &&
            write_u32_le(file, (uint32_t)reloc->size) &&
            write_data(file, reloc->name, reloc->size);
    }
    ok = ok && write_u32_le(file, (uint32_t)obj_file->size) &&
        write_data(file, obj_file->binary_data, obj_file->size);

    if(fclose(file) != 0)
    {
        ok = false;
    }
    if(!ok)
    {
        fprintf(stderr, "dasm: " ANSI_COLOR_RED "fatal error" ANSI_COLOR_RESET ": writing object file\n");
    }
    return ok;
}
