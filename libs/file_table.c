#include "file_table.h"
#include "terminal_colors.h"
#include "../preprocessor/preprocessor.h"

void init_file_table(FILE_TABLE* file_table)
{
    file_table->capacity = FILE_TABLE_INIT_CP;
    file_table->size = 0;
    file_table->wait_slot = true;
    file_table->data = malloc(sizeof(FILE_NODE) * FILE_TABLE_INIT_CP);
    if(!file_table->data)
    {
        fprintf(stderr, "dasm: fatal error: allocating file table\n");
        exit(EXIT_FAILURE);
    }
}

void append_file(FILE_TABLE* file_table, char* name)
{
    if(file_table->wait_slot)
    {
        file_table->wait_slot = false;
    }
    else
    {
        file_table->size++;
    }    
    if(file_table->size >= file_table->capacity)
    {
        file_table->capacity *= 2;
        FILE_NODE* data = realloc(file_table->data, sizeof(FILE_NODE) * file_table->capacity);
        if(!data)
        {
            fprintf(stderr, "dasm: fatal error: growing file table\n");
            exit(EXIT_FAILURE);
        }
        file_table->data = data;
    }

    FILE* file_ptr = fopen(name, "rb");
    if(!file_ptr)
    {
        fprintf(stderr, "dasm: " ANSI_COLOR_RED "error" ANSI_COLOR_RESET ": cannot open %s\n", name);
        exit(EXIT_FAILURE);
    }
    if(fseek(file_ptr, 0, SEEK_END) != 0)
    {
        fprintf(stderr, "dasm: " ANSI_COLOR_RED "error" ANSI_COLOR_RESET ": reading file\n");
        fclose(file_ptr);
        exit(EXIT_FAILURE);
    }
    long file_size = ftell(file_ptr);
    if(file_size < 0 || fseek(file_ptr, 0, SEEK_SET) != 0)
    {
        fprintf(stderr, "dasm: " ANSI_COLOR_RED "error" ANSI_COLOR_RESET ": reading file\n");
        fclose(file_ptr);
        exit(EXIT_FAILURE);
    }

    char* mem_block = malloc((size_t)file_size + 1);
    if(!mem_block)
    {
        fprintf(stderr, "dasm: " ANSI_COLOR_RED "error" ANSI_COLOR_RESET ": allocating memory\n");
        fclose(file_ptr);
        exit(EXIT_FAILURE);
    }
    size_t read_bytes = fread(mem_block, sizeof(char), file_size, file_ptr);
    fclose(file_ptr);
    if(read_bytes != (size_t)file_size)
    {
        fprintf(stderr, "dasm: " ANSI_COLOR_RED "error" ANSI_COLOR_RESET ": reading file\n");
        free(mem_block);
        exit(EXIT_FAILURE);
    }
    mem_block[file_size] = '\0';
        
    remove_line_comment(mem_block, file_size);
    remove_block_comment(mem_block, file_size);
    remove_gnu_as_comment(mem_block, file_size);
        
    file_table->data[file_table->size].size = (size_t)file_size;
    file_table->data[file_table->size].data = mem_block;
    file_table->data[file_table->size].name = strdup(name);
}

FILE_NODE* search_file(FILE_TABLE* file_table, char* name)
{
    if(!file_table || file_table->wait_slot)
    {
        return NULL;
    }
    for(int i = 0; i <= file_table->size; i++)
    {
        if(file_table->data[i].name && strcmp(file_table->data[i].name, name) == 0)
        {
            return file_table->data + i;
        }
    }
    return NULL;
}

void delete_table(FILE_TABLE* file_table)
{
    if(!file_table)
    {
        return;
    }
    if(!file_table->wait_slot)
    {
        for(int i = 0; i <= file_table->size; i++)
        {
            free(file_table->data[i].data);
            free(file_table->data[i].name);
        }
    }
    free(file_table->data);
    file_table->data = NULL;
}
