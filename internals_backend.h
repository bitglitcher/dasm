#pragma once
#ifndef INTERNALS_BACKEND
#define INTERNALS_BACKEND

#include "internals.h"



/*regiter defenitions*/
extern char* regs [];
extern int reg_addr [];

/*Target Specific Keyword array*/

extern char* target_keywords [];
extern int target_keywords_vals [];

//Instruction template array
extern INS_NODE_TEMPLATE* instructions [];


bool assemble_ins(char* name, ARG_TABLE* arg_table);
int instruction_size(char* name, int nargs);

ARG_NODE_TEMPLATE match_args(char* name);

extern int addr;

extern BIN_BUFFER bin_buffer;

#endif
