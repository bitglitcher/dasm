#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <ctype.h>
#include "preprocessor.h"

char* remove_line_comment(char *str, size_t size)
{
    bool in_block_comment = false;
    for(size_t i = 0; i + 1 < size; i++)
    {
        if(str[i] == '/' && str[i + 1] == '*')
        {
            in_block_comment = true;
            i++;
            continue;
        }
        if(in_block_comment && str[i] == '*' && str[i + 1] == '/')
        {
            in_block_comment = false;
            i++;
            continue;
        }
        if(!in_block_comment && str[i] == '/' && str[i + 1] == '/')
        {
            str[i] = ' ';
            str[i + 1] = ' ';
            i += 2;
            while(i < size && str[i] != '\n')
            {
                str[i] = ' ';
                i++;
            }
        }
    }
    return str;
}

char* remove_gnu_as_comment(char* str, size_t size)
{
    for(size_t i = 0; i < size; i++)
    {
        if(str[i] == '#')
        {
            while(i < size && str[i] != '\n')
            {
                str[i] = ' ';
                i++;
            }
        }
    }
    return str;
}

char *remove_block_comment(char *str, size_t size)
{
    for(size_t i = 0; i + 1 < size; i++)
    {
        if(str[i] == '/' && str[i + 1] == '*')
        {
            str[i] = ' ';
            str[i + 1] = ' ';
            i += 2;
            while(i + 1 < size && (str[i] != '*' || str[i + 1] != '/'))
            {
                if(str[i] != '\n' && str[i] != '\r')
                {
                    str[i] = ' ';
                }
                i++;
            }
            if(i + 1 < size)
            {
                str[i] = ' ';
                str[i + 1] = ' ';
                i++;
            }
            else if(i < size && str[i] != '\n' && str[i] != '\r')
            {
                str[i] = ' ';
            }
        }
    }
    return str;
}

char *cnvrt_schar(char *str, size_t size)
{
    char *copy = malloc(size + 1);
    if(!copy)
    {
        return NULL;
    }
    memcpy(copy, str, size);
    copy[size] = '\0';

    size_t length = size;
    for(size_t i = 0; i + 1 < length; i++)
    {
        if(copy[i] == '\\' && (copy[i + 1] == 'n' || copy[i + 1] == 't'))
        {
            copy[i] = copy[i + 1] == 'n' ? '\n' : '\t';
            memmove(copy + i + 1, copy + i + 2, length - i - 1);
            length--;
        }
    }
    return copy;
}

void init_preprocessor(preprocessor_table_t* preprocessor_table)
{
    preprocessor_table->size = 0;
    preprocessor_table->capacity = INIT_ENTRY_TABLE_SIZE;
    preprocessor_table->define_entry = calloc(preprocessor_table->capacity, sizeof(define_entry_t));
}

void append_define(preprocessor_table_t* preprocessor_table, char* name, char* contents)
{
    if(preprocessor_table->size >= preprocessor_table->capacity)
    {
        preprocessor_table->capacity *= 2;
        define_entry_t* entries = realloc(preprocessor_table->define_entry,
            preprocessor_table->capacity * sizeof(define_entry_t));
        if(!entries)
        {
            return;
        }
        preprocessor_table->define_entry = entries;
    }
    preprocessor_table->define_entry[preprocessor_table->size].name = name;
    preprocessor_table->define_entry[preprocessor_table->size].contents = contents;
    preprocessor_table->size++;
}

define_entry_t* search_define(preprocessor_table_t* preprocessor_table, char* name)
{
    for(size_t i = 0; i < preprocessor_table->size; i++)
    {
        if(strcmp(preprocessor_table->define_entry[i].name, name) == 0)
        {
            return &preprocessor_table->define_entry[i];
        }
    }
    return NULL;
}

static bool identifier_char(char value)
{
    return isalnum((unsigned char)value) || value == '_';
}

static bool whole_identifier_match(const char* buffer, const char* match, size_t search_size)
{
    bool prefix_ok = match == buffer || !identifier_char(match[-1]);
    bool postfix_ok = !identifier_char(match[search_size]);
    return prefix_ok && postfix_ok;
}

char* replace_string(char* buffer, char* string, char* search)
{
    if(!buffer || !string || !search)
    {
        return NULL;
    }
    size_t search_size = strlen(search);
    if(search_size == 0)
    {
        return strdup(buffer);
    }
    
    size_t buffer_size = strlen(buffer);
    size_t replacement_size = strlen(string);
    size_t occurrences = 0;
    for(const char* match = strstr(buffer, search); match; match = strstr(match + search_size, search))
    {
        if(whole_identifier_match(buffer, match, search_size))
        {
            occurrences++;
        }
    }

    size_t result_size = replacement_size >= search_size
        ? buffer_size + occurrences * (replacement_size - search_size)
        : buffer_size - occurrences * (search_size - replacement_size);
    char* result = malloc(result_size + 1);
    if(!result)
    {
        return NULL;
    }

    const char* source = buffer;
    char* destination = result;
    while(*source)
    {
        const char* match = strstr(source, search);
        if(!match)
        {
            strcpy(destination, source);
            destination += strlen(source);
            break;
        }
        size_t prefix_size = match - source;
        memcpy(destination, source, prefix_size);
        destination += prefix_size;
        if(whole_identifier_match(buffer, match, search_size))
        {
            memcpy(destination, string, replacement_size);
            destination += replacement_size;
            source = match + search_size;
        }
        else
        {
            memcpy(destination, search, search_size);
            destination += search_size;
            source = match + search_size;
        }
    }
    *destination = '\0';
    return result;
}

void preprocess_memory(preprocessor_table_t* preprocessor_table, char* memory, size_t size)
{
    for(size_t i = 0; i < preprocessor_table->size; i++)
    {
        define_entry_t* entry = &preprocessor_table->define_entry[i];
        char* replaced = replace_string(memory, entry->contents, entry->name);
        if(!replaced)
        {
            continue;
        }
        size_t replaced_size = strlen(replaced);
        if(replaced_size <= size)
        {
            memcpy(memory, replaced, replaced_size + 1);
            size = replaced_size;
        }
        free(replaced);
    }
}
