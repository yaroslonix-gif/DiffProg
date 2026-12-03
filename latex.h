#pragma once

#include "tree.h"
#include "diff.h"
#include "plot.h"
#include "strbuf.h"

#define FORMULA_LIMIT 1024

void LatexBeginReport(FILE* tex);

void LatexEndReport(FILE* tex);

void LatexAddSection(FILE* tex, const char* title);

void LatexAddSubsection(FILE* tex, const char* title);

void LatexAddFormula(FILE* tex, const char* formula);


char* NodeToLatex(const Node* node);

void PrintTreeLatex(const struct bin_tree* tree, FILE* out);

void PrintDerivativeLatex(const struct bin_tree* tree, char var, FILE* out);

void WriteDerivativeReportLatex(const struct bin_tree* tree, char var, const char* tex_filename);

int CompileLatexToPdf(const char* tex_filename);

void WritePlotSection(FILE* tex, const Node* orig, const Node* der, const Node* taylor, const Node* tangent);

void WriteEvaluationSection(FILE* tex, const Node* node, char var, node_elem_t x0);

void WriteTaylorSection(FILE* tex, const Node* taylor, char var, node_elem_t x0, int order);

void WriteTangentSection(FILE* tex, const Node* tangent, char var, node_elem_t x0);