#pragma once

#include "base.h"
#include "tree.h"


typedef struct {
    const char* src;
    size_t pos;
    int err_cnt;
} Parser;

void DownloadTreeG(struct bin_tree* tree, const char* filename);

Node* GetG(Parser* ps);
Node* GetE(Parser* ps);
Node* GetT(Parser* ps);
Node* GetDeg(Parser* ps);
Node* GetP(Parser* ps);
Node* GetF(Parser* ps);
Node* GetVar(Parser* ps, char* func_str);
Node* GetN(Parser* ps);

char* ReadFunc(Parser* ps);
void SkipEmptyChars(Parser* ps);
void SyntaxError(Parser* ps, const char* msg);
void InitParser(Parser* ps, const char* src);