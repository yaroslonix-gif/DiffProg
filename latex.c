#include "latex.h"

//================================= Печать поддерева =================================//
static void latex_node(strbuf* buf, const Node* node);

static void latex_child(strbuf* buf, const Node* parent, const Node* child, int is_right);

static int needs_brackets(const Node* parent, const Node* child, int is_right);

//================================= Приоритеты =================================//
static int OpPrec(enum Op_type op);

static int NodePrec(const Node* node);

//================================= STRBUF =================================//
static void strbuf_init(strbuf* buf);

static void strbuf_free(strbuf* buf);

static void strbuf_reserve(strbuf* buf, size_t need);

static void strbuf_append(strbuf* buf, const char* str);

static char* strbuf_take(strbuf* buf);

//================================= Печать листьев =================================//
static void latex_val(strbuf* buf, node_elem_t val);

static void latex_var(strbuf* buf, char name);

/////////////////////////////////////////////////////////// Приоритеты ///////////////////////////////////////////////////////////
static int OpPrec(enum Op_type op) {
    switch (op) {
        case ADD: return 10;
        case SUB: return 10;
        case MUL: return 20;
        case DIV: return 20;
        case POW: return 30;
        case LN:  return 40;
        case EXP: return 40;
        case SIN: return 40;
        case COS: return 40;
        case TAN: return 40;
        case TG:  return 40;
        default:  return 0;
    }
}

static int NodePrec(const Node* node) {
    if (node == NULL) return 100;

    if (node->type != TYPE_OP) return 100;

    return OpPrec(node->value.op_type);
}

static void strbuf_init(strbuf* buf) {
    HARD_ASSERT(buf != NULL, NULL_ERROR);

    buf->cap = 256;
    buf->len = 0;
    buf->data = (char*)malloc(buf->cap);
    HARD_VERIFY(buf->data != NULL, NULL_ERROR);
    buf->data[0] = '\0';
}

static void strbuf_free(strbuf* buf) {
    HARD_ASSERT(buf != NULL, NULL_ERROR);

    free(buf->data);
    buf->data = NULL;
    buf->len = 0;
    buf->cap = 0;
}

static void strbuf_reserve(strbuf* buf, size_t need) {
    HARD_ASSERT(buf != NULL, NULL_ERROR);

    if (buf->len + need + 1 <= buf->cap) return;

    while (buf->len + need + 1 > buf->cap)
        buf->cap *= 2;
    
    char* new_data = (char*)realloc(buf->data, buf->cap);
    HARD_VERIFY(new_data != NULL, NULL_ERROR);
    buf->data = new_data;
}

static void strbuf_append(strbuf* buf, const char* str) {
    HARD_ASSERT(buf != NULL, NULL_ERROR);
    HARD_ASSERT(str != NULL, NULL_ERROR);

    size_t str_len = strlen(str);
    strbuf_reserve(buf, str_len);
    memcpy(buf->data + buf->len, str, str_len);
    buf->len += str_len;
    buf->data[buf->len] = '\0';
}

static char* strbuf_take(strbuf* buf) {
    HARD_ASSERT(buf != NULL, NULL_ERROR);

    char* s = buf->data;
    buf->data = NULL;
    buf->len = 0;
    buf->cap = 0;
    return s;
}

static void latex_val(strbuf* buf, node_elem_t val) {
    HARD_ASSERT(buf != NULL, NULL_ERROR);

    char tmp[32] = "";

    if (isfinite(val) && (trunc(val) == val) && (LLONG_MIN <= val) && (val <= LLONG_MAX))
        snprintf(tmp, sizeof(tmp), "%lld", (long long)val);
    else
        snprintf(tmp, sizeof(tmp), "%g", val);
    
    strbuf_append(buf, tmp);
}

static void latex_var(strbuf* buf, char name) {
    HARD_ASSERT(buf != NULL, NULL_ERROR);

    char tmp[2] = {name, '\0'};
    strbuf_append(buf, tmp);
}

static void latex_node(strbuf* buf, const Node* node) {
    if (node == NULL) {
        strbuf_append(buf, "?");
        return;
    }

    if (node->type == TYPE_VAL) {
        latex_val(buf, node->value.val);
        return;
    }

    if (node->type == TYPE_VAR) {
        latex_var(buf, node->value.var_name);
        return;
    }

    if (node->type != TYPE_OP) {
        strbuf_append(buf, "?");
        return;
    }

    switch (node->value.op_type) {
        case ADD:
            latex_child(buf, node, node->left, 0);
            strbuf_append(buf, " + ");
            latex_child(buf, node, node->right, 1);
            break;

        case SUB:
            latex_child(buf, node, node->left, 0);
            strbuf_append(buf, " - ");
            latex_child(buf, node, node->right, 1);
            break;

        case MUL:
            if (node->left->type == TYPE_VAL && node->left->value.val < 0) {
                strbuf_append(buf, "-");
                if (node->left->value.val != -1) {
                    latex_val(buf, -node->left->value.val);
                    strbuf_append(buf, " \\cdot ");
                }
                latex_child(buf, node, node->right, 1);
            } else if (node->right->type == TYPE_VAL && node->right->value.val < 0) {
                strbuf_append(buf, "-");
                if (node->right->value.val != -1) {
                    latex_val(buf, -node->right->value.val);
                    strbuf_append(buf, " \\cdot ");
                }
                latex_child(buf, node, node->left, 0);
            } else {
                latex_child(buf, node, node->left, 0);
                strbuf_append(buf, " \\cdot ");
                latex_child(buf, node, node->right, 1);
            }
            break;
        
        case DIV:
            strbuf_append(buf, "\\frac{");
            latex_node(buf, node->left);
            strbuf_append(buf, "}{");
            latex_node(buf, node->right);
            strbuf_append(buf, "}");
            break;

        case POW:
            latex_child(buf, node, node->left, 0);
            strbuf_append(buf, "^{");
            latex_node(buf, node->right);
            strbuf_append(buf, "}");
            break;

        case LN:
            strbuf_append(buf, "\\ln\\left(");
            latex_node(buf, node->left);
            strbuf_append(buf, "\\right)");
            break;

        case EXP:
            strbuf_append(buf, "\\exp\\left(");
            latex_node(buf, node->left);
            strbuf_append(buf, "\\right)");
            break;

        case SIN:
            strbuf_append(buf, "\\sin\\left(");
            latex_node(buf, node->left);
            strbuf_append(buf, "\\right)");
            break;

        case COS:
            strbuf_append(buf, "\\cos\\left(");
            latex_node(buf, node->left);
            strbuf_append(buf, "\\right)");
            break;

        case TAN:
        case TG:
            strbuf_append(buf, "\\tan\\left(");
            latex_node(buf, node->left);
            strbuf_append(buf, "\\right)");
            break;

        default:
            strbuf_append(buf, "?");
            break;
    }
}

static void latex_child(strbuf* buf, const Node* parent, const Node* child, int is_right) {
    if (needs_brackets(parent, child, is_right)) {
        strbuf_append(buf, "\\left(");
        latex_node(buf, child);
        strbuf_append(buf, "\\right)");
    } else {
        latex_node(buf, child);
    }
}

static int needs_brackets(const Node* parent, const Node* child, int is_right) {
    if (child == NULL) return 0;

    if (child->type != TYPE_OP) {
        if (parent->value.op_type == POW && is_right == 0 && child->type == TYPE_VAL && child->value.val < 0)
            return 1; //(negative val) ^ ...
        
        return 0;
    }

    if (parent->value.op_type == POW && is_right == 0)
        return 1;
    
    int ch_prec = NodePrec(child);
    int p_prec = OpPrec(parent->value.op_type);

    if (ch_prec < p_prec) return 1;
    if (ch_prec > p_prec) return 0;

    enum Op_type operator = parent->value.op_type;

    if (operator == SUB && is_right) return 1;
    if (operator == ADD && is_right) return 0;
    if (operator == MUL)             return 0;
    if (operator == DIV)             return 0;
    if (operator == POW)             return 1;
    if (operator == LN || operator == EXP) return 0;

    return 0;
}

char* NodeToLatex(const Node* node) {
    strbuf buf = {};
    strbuf_init(&buf);
    latex_node(&buf, node);

    return strbuf_take(&buf);
}

void PrintTreeLatex(const struct bin_tree* tree, FILE* out) {
    HARD_ASSERT(tree != NULL, NULL_ERROR);
    HARD_ASSERT(out != NULL, NULL_ERROR);

    char* str = NodeToLatex(tree->root);
    fprintf(out, "%s\n", str);
    free(str);
}

void PrintDerivativeLatex(const struct bin_tree* tree, char var, FILE* out) {
    HARD_ASSERT(tree != NULL, NULL_ERROR);
    HARD_ASSERT(out != NULL, NULL_ERROR);

    Node* der = Diff(tree->root, var);
    Node* simp = Simplify(der);

    char* orig = NodeToLatex(tree->root);
    char* der_s = NodeToLatex(der);
    char* simp_s = NodeToLatex(simp);

    fprintf(out, "\\frac{d}{d%c}\\left(%s\\right) = %s = %s\n", var, orig, der_s, simp_s);

    free(orig);
    free(der_s);
    free(simp_s);
    _DestroySubTree(der);
    _DestroySubTree(simp);
}

int CompileLatexToPdf(const char* tex_filename) {
    HARD_ASSERT(tex_filename != NULL, NULL_ERROR);
    
    char cmd[512] = "";
    snprintf(cmd, sizeof(cmd), "pdflatex -interaction=nonstopmode -halt-on-error \"%s\"" "> NUL 2>&1", tex_filename);

    int rc = system(cmd);
    if (rc != 0)
        LOGG("pdflatex failed with code %d\n", rc);
    
    return rc;
}

void WriteDerivativeReportLatex(const struct bin_tree* tree, char var, const char* tex_filename) {
    HARD_ASSERT(tree != NULL, NULL_ERROR);
    HARD_ASSERT(tex_filename != NULL, NULL_ERROR);

    FILE* tex = fopen(tex_filename, "w");
    if (tex == NULL) {
        LOGG("WriteDerivativeReportLatex: can't open %s\n", tex_filename);
        return;
    }

    LatexBeginReport(tex);
    LatexAddSection(tex, "Derivative report");

    char* orig = NodeToLatex(tree->root);
    char formula_buf[FORMULA_LIMIT] = "";
    snprintf(formula_buf, sizeof(formula_buf), "f(%c) = %s", var, orig);
    LatexAddFormula(tex, formula_buf);

    LatexAddSubsection(tex, "Step-by-step derivation");
    fprintf(tex, "\\[\n\\begin{aligned}\n");
    Node* der = DiffTo(tree->root, var, tex);
    fprintf(tex, "\\end{aligned}\n\\]\n\n");

    Node* simp = Simplify(der);
    char* der_s = NodeToLatex(der);
    char* simp_s = NodeToLatex(simp);

    LatexAddSubsection(tex, "Result");
    snprintf(formula_buf, sizeof(formula_buf), "\\frac{d}{d%c}\\left(%s\\right) = %s = %s", var, orig, der_s, simp_s);
    LatexAddFormula(tex, formula_buf);

    WritePlotSection(tex, tree->root, simp);

    WriteEvaluationSection(tex, simp, var);

    WriteTaylorSection(tex, tree->root, var, 3);

    LatexEndReport(tex);
    fclose(tex);

    free(orig);
    free(der_s);
    free(simp_s);
    _DestroySubTree(der);
    _DestroySubTree(simp);
}

void LatexBeginReport(FILE* tex) {
    HARD_ASSERT(tex != NULL, NULL_ERROR);

    fprintf(tex, "\\documentclass[12pt]{article}\n");
    fprintf(tex, "\\usepackage[utf8]{inputenc}\n");
    fprintf(tex, "\\usepackage{amsmath}\n");
    fprintf(tex, "\\usepackage[margin=2cm]{geometry}\n");
    fprintf(tex, "\\usepackage{graphicx}\n");
    fprintf(tex, "\\begin{document}\n\n");
}

void LatexEndReport(FILE* tex) {
    HARD_ASSERT(tex != NULL, NULL_ERROR);
    fprintf(tex, "\\end{document}\n");
}

void LatexAddSection(FILE* tex, const char* title) {
    HARD_ASSERT(tex != NULL, NULL_ERROR);
    fprintf(tex, "\\section*{%s}\n", title);
}

void LatexAddSubsection(FILE* tex, const char* title) {
    HARD_ASSERT(tex != NULL, NULL_ERROR);
    fprintf(tex, "\\subsection*{%s}\n", title);
}

void LatexAddFormula(FILE* tex, const char* formula) {
    HARD_ASSERT(tex != NULL, NULL_ERROR);
    fprintf(tex, "\\[ %s \\]\n\n", formula);
}

void WritePlotSection(FILE* tex, const Node* orig, const Node* der) {
    HARD_ASSERT(tex != NULL, NULL_ERROR);
    
    LatexAddSubsection(tex, "Plot of function and derivative");
    
    struct bin_tree t_orig = (struct bin_tree){.root = (Node*)orig};
    struct bin_tree t_der = (struct bin_tree){.root = (Node*)der};
    
    GeneratePlotImage(&t_orig, &t_der);
    
    fprintf(tex, "\\begin{center}\n");
    fprintf(tex, "\\includegraphics[width=0.8\\textwidth]{plot.png}\n");
    fprintf(tex, "\\end{center}\n\n");
}

void WriteEvaluationSection(FILE* tex, const Node* node, char var) {
    HARD_ASSERT(tex != NULL, NULL_ERROR);

    LatexAddSubsection(tex, "Evaluation");

    eval_context ctx = {};
    FindNeededVars(node, &ctx);

    if (CheckContextCompleted(&ctx) != EVAL_OK) {
        printf("\n--- LaTeX report is awaiting data ---\n");
        ScanVariablesInteractive(node, &ctx); 
    }

    node_elem_t result = 0;
    enum eval_status status = EvalTree(node, &ctx, &result);

    if (status == EVAL_OK) {
        fprintf(tex, "Value at the given point:\n");
        fprintf(tex, "\\[ f'(%c) = %g \\]\n\n", var, result);
    } else {
        fprintf(tex, "Cannot evaluate function at this point (Math error or undefined).\n\n");
    }
}

void WriteTaylorSection(FILE* tex, const Node* node, char var, int order) {
    HARD_ASSERT(tex != NULL, NULL_ERROR);
    HARD_ASSERT(node != NULL, NULL_ERROR);

    LatexAddSubsection(tex, "Taylor Series Expansion");

    printf("\n--- Taylor series expansion ---\n");
    printf("Enter point %c0 for decomposition: ", var);
    fflush(stdout);
    node_elem_t x0 = 0;
    if (scanf("%lf", &x0) != 1) {
        printf("Invalid input. Using %c0 = 0.\n", var);
        x0 = 0;
        SkipForEOS(stdin);
    }

    eval_context ctx = {};
    FindNeededVars(node, &ctx);
    SetVar(&ctx, var, x0);

    if (CheckContextCompleted(&ctx) != EVAL_OK) {
        ScanVariablesInteractive(node, &ctx);
    }

    fprintf(tex, "Expansion around $%c = %g$:\n", var, x0);
    fprintf(tex, "\\[ T_{%d}(%c) = ", order, var);

    Node* current_der = CopySubTree(node);
    node_elem_t fact = 1.0;
    int printed_terms = 0;

    for (int k = 0; k <= order; k++) {
        node_elem_t val = 0;
        enum eval_status st = EvalTree(current_der, &ctx, &val);

        if (st != EVAL_OK) {
            LOGG("Taylor: failed to evaluate derivative k=%d at x0=%g (error %d)\n", k, x0, st);
            fprintf(tex, "\\text{Error computing derivative} %d", k);
            _DestroySubTree(current_der);
            fprintf(tex, "\\]\n\n");
            return;
        }

        node_elem_t coef = val / fact;

        if (coef != 0.0 || k == 0) {
            if (printed_terms > 0) {
                if (coef > 0) {
                    fprintf(tex, " + ");
                } else {
                    fprintf(tex, " - ");
                    coef = -coef;
                }
            } else {
                if (coef < 0) {
                    fprintf(tex, "-");
                    coef = -coef;
                }
            }

            int print_coef = 1;
            if (coef == 1.0 && k > 0) {
                print_coef = 0;
            }
            
            if (print_coef) {
                fprintf(tex, "%g", coef);
            }

            if (k > 0) {
                if (print_coef) {
                    fprintf(tex, " \\cdot ");
                }
                
                if (x0 == 0) {
                    fprintf(tex, "%c", var);
                } else if (x0 > 0) {
                    fprintf(tex, "(%c - %g)", var, x0);
                } else {
                    fprintf(tex, "(%c + %g)", var, -x0);
                }
                
                if (k > 1) fprintf(tex, "^{%d}", k);
            }
            printed_terms++;
        }

        Node* next_der = Simplify(Diff(current_der, var));
        if (next_der == NULL) {
            LOGG("next_der is NULL\n");
            break;
        }
        _DestroySubTree(current_der);
        current_der = next_der;
        fact *= (k + 1);
    }
    
    if (printed_terms == 0) fprintf(tex, "0");
    fprintf(tex, "\\]\n\n");

    _DestroySubTree(current_der);
}