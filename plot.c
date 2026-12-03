#include "plot.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void print_gnuplot_node(FILE* fp, const Node* node);
static void print_gnu_plot_unary_op(FILE* fp, enum Op_type op);
static void print_gnu_plot_binary_op(FILE* fp, enum Op_type op);


static void print_gnuplot_node(FILE* fp, const Node* node) {
    HARD_ASSERT(fp != NULL, NULL_ERROR);
    if (node == NULL) return;

    if (node->type == TYPE_VAL) {
        if (isfinite(node->value.val) && trunc(node->value.val) == node->value.val && LLONG_MIN <= node->value.val && node->value.val <= LLONG_MAX)
            fprintf(fp, "%lld", (long long)node->value.val);
        else
            fprintf(fp, "%g", node->value.val);
        return;
    }

    if (node->type == TYPE_VAR) {
        fprintf(fp, "%c", node->value.var_name);
        return;
    }

    if (node->type == TYPE_OP) {
        if (GetCntOpOperands(node->value.op_type) == 1) {
            print_gnu_plot_unary_op(fp, node->value.op_type);
            print_gnuplot_node(fp, node->left);
            fprintf(fp, ")");
            return;
        }

        fprintf(fp, "(");
        print_gnuplot_node(fp, node->left);
        
        print_gnu_plot_binary_op(fp, node->value.op_type);
        
        print_gnuplot_node(fp, node->right);
        fprintf(fp, ")");
    }
}

static void print_gnu_plot_unary_op(FILE* fp, enum Op_type op) {
    HARD_ASSERT(fp != NULL, NULL_ERROR);

    switch (op) {
        case LN:  fprintf(fp, "log("); break;
        case EXP: fprintf(fp, "exp("); break;
        case SIN: fprintf(fp, "sin("); break;
        case COS: fprintf(fp, "cos("); break;
        case TAN: case TG: fprintf(fp, "tan("); break;
        default: break;
    }
}

static void print_gnu_plot_binary_op(FILE* fp, enum Op_type op) {
    HARD_ASSERT(fp != NULL, NULL_ERROR);

    switch (op) {
        case ADD: fprintf(fp, " + "); break;
        case SUB: fprintf(fp, " - "); break;
        case MUL: fprintf(fp, " * "); break;
        case DIV: fprintf(fp, " / "); break;
        case POW: fprintf(fp, " ** "); break;
        default:  fprintf(fp, " ? "); break;
    }
}

void GeneratePlotImage(const struct bin_tree* orig_tree, const struct bin_tree* der_tree, const struct bin_tree* taylor_tree, const struct bin_tree* tangent_tree) {
    FILE* plt = fopen("plot.plt", "w");
    if (plt == NULL) {
        LOGG("Failed to create plot.plt\n");
        return;
    }

    fprintf(plt, "set terminal pngcairo size 800,600 enhanced font 'Verdana,12'\n");
    fprintf(plt, "set output 'plot.png'\n");
    fprintf(plt, "set title 'Function and its Derivative'\n");
    fprintf(plt, "set xlabel 'x'\n");
    fprintf(plt, "set ylabel 'y'\n");
    fprintf(plt, "set grid\n");
    fprintf(plt, "set key right top box\n");
    
    fprintf(plt, "set xrange [-10:10]\n");
    fprintf(plt, "set yrange [-10:10]\n");

    int first = 1;
    fprintf(plt, "plot ");

    if (orig_tree && orig_tree->root) {
        print_gnuplot_node(plt, orig_tree->root);
        fprintf(plt, " title 'f(x)' with lines lw 2 lc 'blue'");
        first = 0;
    }

    if (der_tree && der_tree->root) {
        if (!first) fprintf(plt, ", ");
        print_gnuplot_node(plt, der_tree->root);
        fprintf(plt, " title 'f''(x)' with lines lw 2 lc 'red' dt 2");
        first = 0;
    }

    if (taylor_tree && taylor_tree->root) {
        if (!first) fprintf(plt, ", ");
        print_gnuplot_node(plt, taylor_tree->root);
        fprintf(plt, " title 'T(x)' with lines lw 2 lc 'green' dt 3");
        first = 0;
    }

    if (tangent_tree && tangent_tree->root) {
        if (!first) fprintf(plt, ", ");
        print_gnuplot_node(plt, tangent_tree->root);
        fprintf(plt, " title 'g(x)' with lines lw 2 lc 'orange' dt 4");
        first = 0;
    }

    if (first) fprintf(plt, "NaN title ''\n");
    else       fprintf(plt, "\n");

    fclose(plt);
    if (system("gnuplot plot.plt") != 0) LOGG("Gnuplot failed!\n");
}