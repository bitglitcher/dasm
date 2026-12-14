#include <argp.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "libs/terminal_colors.h"
#include "libs/file_table.h"
#include "libs/symbol_table.h"
#include "internals.h"
#include "obj_file.h"

const char *argp_program_version = "dasm";
const char *argp_program_bug_address = "<bitglitcher@github.com>";
static char doc[] = "DASM a portable Assembler.";
static char args_doc[] = "[FILENAME]";

static struct argp_option options[] = { 
    { "output", 'o', "FILE", 0, "Place output file as <file>.", 0},
    { "raw", 'r', 0, 0, "Output raw bytes.", 0},
    { "table", 't', 0, 0, "Display symbol table.", 0},

    { 0 } 
};

struct arguments {
    char* output_file;
    char* input_file;
    bool table_display;
    bool raw;
};

static error_t parse_opt(int key, char *arg, struct argp_state *state)
{
    struct arguments *arguments = state->input;
    switch (key) {
        case 'o':
            arguments->output_file = strdup(arg);
            break;
        case 't':
            arguments->table_display = true;
            break;
        case 'r':
            arguments->raw = true;
            break;
        case ARGP_KEY_ARG:
            if(arguments->input_file)
            {
                argp_error(state, "only one input file may be specified");
            }
            arguments->input_file = strdup(arg);
            break;
        default:
            return ARGP_ERR_UNKNOWN;
    }   
    return 0;
}

static struct argp argp = { options, parse_opt, args_doc, doc, 0, 0, 0 };

extern int yyparse(void);
extern int yy_scan_bytes(const char *, int);
extern int yylex_destroy(void);

FILE_TABLE file_table;
SYMBOL_TABLE symbol_table;
bool dry_run = true;
bool had_error = false;
BIN_BUFFER bin_buffer;

void print_symbol_table(SYMBOL_TABLE* symbol_table)
{
    printf("\n\n------------SYMBOL_TABLE------------\n");
    printf("size: %d\n", symbol_table->size);
    printf("capacity: %d\n", symbol_table->capacity);
    printf("wait_slot: %d\n", symbol_table->wait_slot);
    if(symbol_table->wait_slot)
    {
        return;
    }
    for(int i = 0; i <= symbol_table->size; i++)
    {
        printf("NODE: 0x%x\n", i);
        printf("\taddr %d\n", symbol_table->data[i].addr);
        printf("\tdomain %s\n", symbol_table->data[i].domain);
        printf("\tname %s\n", symbol_table->data[i].name);
        printf("\ttype %d\n", symbol_table->data[i].type);
    }
}

int main(int argc, char *argv[])
{
    struct arguments arguments = {0};
    int status = EXIT_FAILURE;

    argp_parse(&argp, argc, argv, 0, 0, &arguments);

    if(!arguments.input_file)
    {
        fprintf(stderr, "dasm: " ANSI_COLOR_RED "fatal error" ANSI_COLOR_RESET ": no input file\n");
        return EXIT_FAILURE;
    }
            
    printf("Input File %s\n", arguments.input_file);
    if(!arguments.output_file)
    {
        arguments.output_file = arguments.raw ? "ROM.bin" : "obj.o";
        printf("Using default output -> %s\n", arguments.output_file);
    }
    else
    {
        printf("Using specified output -> %s\n", arguments.output_file);
    }

    init_file_table(&file_table);
    init_symbol_table(&symbol_table);
    bin_buffer.size = 0;
    bin_buffer.capacity = 8;
    bin_buffer.wait_slot = false;
    bin_buffer.data = malloc(sizeof(char) * bin_buffer.capacity);
    if(!bin_buffer.data)
    {
        fprintf(stderr, "dasm: " ANSI_COLOR_RED "fatal error" ANSI_COLOR_RESET ": allocating output buffer\n");
        return EXIT_FAILURE;
    }

    append_file(&file_table, arguments.input_file);
    FILE_NODE* file_node = search_file(&file_table, arguments.input_file);
    if(!file_node)
    {
        fprintf(stderr, "dasm: " ANSI_COLOR_RED "fatal error" ANSI_COLOR_RESET ": reading input file\n");
        goto cleanup;
    }

    dry_run = true;
    yy_scan_bytes(file_node->data, file_node->size);
    if(yyparse() != 0)
    {
        had_error = true;
    }
    yylex_destroy();

    if(!had_error)
    {
        dry_run = false;
        yy_scan_bytes(file_node->data, file_node->size);
        if(yyparse() != 0)
        {
            had_error = true;
        }
        yylex_destroy();
    }

    if(arguments.table_display)
    {
        print_symbol_table(&symbol_table);
    }
    if(had_error)
    {
        fprintf(stderr, "dasm: assembly failed; no output written\n");
        goto cleanup;
    }

    printf("Size of Bin_buffer %d\n", bin_buffer.size);
    printf("Contents of Bin_Buffer:\n\n");
    for(int i = 0; i < bin_buffer.size; i++)
    {
        printf("0x%02x ", bin_buffer.data[i] & 0xff);
        if((i + 1) % 4 == 0)
        {
            printf("\n");
        }
    }
    printf("\n");

    if(arguments.raw)
    {
        FILE* raw_output = fopen(arguments.output_file, "wb");
        if(!raw_output)
        {
            fprintf(stderr, "dasm: " ANSI_COLOR_RED "fatal error" ANSI_COLOR_RESET ": creating output file\n");
            goto cleanup;
        }
        bool write_ok = fwrite(bin_buffer.data, sizeof(char), bin_buffer.size, raw_output) == (size_t)bin_buffer.size;
        if(fclose(raw_output) != 0)
        {
            write_ok = false;
        }
        if(!write_ok)
        {
            fprintf(stderr, "dasm: " ANSI_COLOR_RED "fatal error" ANSI_COLOR_RESET ": writing output file\n");
            goto cleanup;
        }
    }
    else
    {
        OBJ_FILE obj = {0};
        obj.size = bin_buffer.size;
        obj.binary_data = bin_buffer.data;
        if(!serialize(arguments.output_file, &obj))
        {
            goto cleanup;
        }
    }

    status = EXIT_SUCCESS;

cleanup:
    free(bin_buffer.data);
    delete_table(&file_table);
    return status;
}
