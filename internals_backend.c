#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include "internals.h"
#include "libs/arg_table.h"
#include "internals_backend.h"
#include "libs/symbol_table.h"
#include "libs/terminal_colors.h"
#include "build/target.h"
#include "libs/bin_buffer.h"

extern int yylineno;
extern SYMBOL_TABLE symbol_table;

ARG_NODE_TEMPLATE* arg_node_templates[] = ARG_NODES;
INS_NODE_TEMPLATE* instructions[] = INS_TEMPLATE_ARRAY;
int addr;

static bool check_types(ARG_TABLE* arg_table, INS_NODE_TEMPLATE* ins_node)
{
    if(!arg_table || !ins_node || arg_table->size != ins_node->n_templates - 1)
    {
        return false;
    }
    for(int i = 0; i <= arg_table->size; i++)
    {
        bool matched = false;
        for(int x = 0; x <= ins_node->arg_templates[i]->size; x++)
        {
            if(strcmp(arg_table->data[i].domain, ins_node->arg_templates[i]->templates[x]) == 0)
            {
                matched = true;
                break;
            }
        }
        if(!matched)
        {
            return false;
        }
    }
    return true;
}

int instruction_size(char* name, int nargs)
{
    bool mnemonic_found = false;
    for(int i = 0; i < N_INS_TEMPLATES; i++)
    {
        INS_NODE_TEMPLATE* ptr = instructions[i];
        if(strcmp(ptr->name, name) != 0)
        {
            continue;
        }
        mnemonic_found = true;
        if(ptr->n_templates != nargs)
        {
            continue;
        }

        ARG_TABLE args = {0};
        args.size = nargs - 1;
        args.capacity = nargs;
        args.data = calloc(nargs > 0 ? nargs : 1, sizeof(ARG_NODE_TEMPLATE));
        BIN_BUFFER output = {0};
        output.capacity = 8;
        output.data = malloc(output.capacity);
        if(!args.data || !output.data)
        {
            fprintf(stderr, "dasm: fatal error: allocating instruction sizing data\n");
            free(args.data);
            free(output.data);
            exit(EXIT_FAILURE);
        }
        for(int arg = 0; arg < nargs; arg++)
        {
            args.data[arg].name = "";
            args.data[arg].domain = ptr->arg_templates[arg]->templates[0];
        }

        ptr->asm_func(&output, &args, ptr->op);
        int size = output.size;
        free(args.data);
        free(output.data);
        return size;
    }

    if(mnemonic_found)
    {
        fprintf(stderr, ANSI_COLOR_RED "Error:" ANSI_COLOR_RESET " on line %d invalid number of operands for %s\n", yylineno, name);
    }
    else
    {
        fprintf(stderr, ANSI_COLOR_RED "Error:" ANSI_COLOR_RESET " on line %d unknown instruction %s\n", yylineno, name);
    }
    had_error = true;
    return -1;
}

bool assemble_ins(char* name, ARG_TABLE* arg_table)
{
    bool mnemonic_found = false;
    for(int i = 0; i < N_INS_TEMPLATES; i++)
    {
        INS_NODE_TEMPLATE* ptr = instructions[i];
        if(strcmp(ptr->name, name) == 0)
        {
            mnemonic_found = true;
            if(check_types(arg_table, ptr))
            {
                ptr->asm_func(&bin_buffer, arg_table, ptr->op);
                return true;
            }
        }
    }

    if(mnemonic_found)
    {
        fprintf(stderr, ANSI_COLOR_RED "Error:" ANSI_COLOR_RESET " on line %d invalid operands for %s\n", yylineno, name);
    }
    else
    {
        fprintf(stderr, ANSI_COLOR_RED "Error:" ANSI_COLOR_RESET " on line %d unknown instruction %s\n", yylineno, name);
    }
    had_error = true;
    return false;
}

ARG_NODE_TEMPLATE match_args(char* name)
{
    ARG_NODE_TEMPLATE arg_node;
    for(int i = 0; i < N_ARG_NODES; i++)
    {
        if(strcmp(arg_node_templates[i]->name, name) == 0)
        {
            arg_node.domain = arg_node_templates[i]->domain;
            arg_node.name = arg_node_templates[i]->name;
            arg_node.value = arg_node_templates[i]->value;
            return arg_node;
        }
    }

    SYMBOL_NODE* symbol_node = search_symbol(&symbol_table, name, "none");
    if(symbol_node)
    {
        arg_node.value = symbol_node->addr;
        arg_node.name = symbol_node->name;
        arg_node.domain = symbol_node->type == TYPE_LABEL ? "numeric" : symbol_node->domain;
        return arg_node;
    }

    fprintf(stderr, ANSI_COLOR_RED "Error:" ANSI_COLOR_RESET " on line %d unknown argument %s\n", yylineno, name);
    had_error = true;
    arg_node.value = 0;
    arg_node.domain = "invalid";
    arg_node.name = "invalid";
    return arg_node;
}
