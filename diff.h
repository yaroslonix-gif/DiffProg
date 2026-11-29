#pragma once

#include "base.h"
#include "tree.h"
#include "eval.h"
#include "diff_dsl.h"

Node* Diff(const Node* node, char var);

Node* DiffTo(const Node* node, char var, FILE* out);

Node* DiffDepth(const Node* node, char var, int depth);

Node* DiffPow(const Node* node, char var, int depth);

Node* Simplify(const Node* node);

Node* TryFoldConst(enum Op_type op, const Node* left, const Node* right);

int IsNegativeVal(const Node* node);

int IsMulWithNegativeVal(const Node* node);