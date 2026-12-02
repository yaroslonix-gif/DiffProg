#include "diffprog.h"
#include "readtree.h"

int main() {
    START_LOGG;

    LOGG("<pre>\n");
    LOGG("<head><style>table {border-collapse: collapse;background-color: #e6f2ff;font-family: Arial, sans-serif;} th, td {border: 1px solid #b3d7ff;padding: 12px; text-align: center;}th {background-color: #cbdff7; font-weight: bold;}</style></head>\n");
    if (CreateDir(DIR_NAME) == -1) {
        STOP_LOGG;
        return 1;
    }

    struct bin_tree tree = {};
    InitTree(&tree);
    DownloadTreeG(&tree, SAVE_FILENAME);
    TreeDump(&tree, "dump\n", NO_VIEW);
    PrintTreePreorder(&tree, stdout);

    WriteDerivativeReportLatex(&tree, 'x', "report.tex");
    if (CompileLatexToPdf("report.tex") != 0) {
        LOGG("Failed to compile pdf!\n");
        DestroyTree(&tree);
        STOP_LOGG;
        return 1;
    }

    STOP_LOGG;
    DestroyTree(&tree);
    printf("ok\n");
    return 0;
}
