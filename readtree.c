#include "readtree.h"

void DownloadTreeG(struct bin_tree* tree, const char* filename) {
    HARD_ASSERT(tree != NULL, NULL_ERROR);
    HARD_ASSERT(filename != NULL, NULL_ERROR);

    FILE* source = fopen(filename, "r");
    if (source == NULL) {
        LOGG("CAN'T OPEN FILE\n");
        DefaultTree(tree);
        return;
    }

    char* save = read_line(source);
    fclose(source);
    if (save == NULL) {
        DefaultTree(tree);
        return;
    }

    Parser ps = {};
    InitParser(&ps, save);
    tree->root = GetG(&ps);
    free(save);

    if (tree->root == NULL) {
        DefaultTree(tree);
        return;
    }
}


Node* GetG(Parser* ps) {
    SkipEmptyChars(ps);
    Node* node = GetE(ps);

    if (ps->src[ps->pos] != '$') SyntaxError(ps, "'$' not found");
    else ps->pos++;

    if (ps->err_cnt) {
        _DestroySubTree(node);
        return NULL;
    }
    
    return node;
}

Node* GetE(Parser* ps) {
    Node* node = GetT(ps);

    while (ps->src[ps->pos] == '+' || ps->src[ps->pos] == '-') {
        char op = ps->src[ps->pos];
        ps->pos++;
        SkipEmptyChars(ps);
        Node* node2 = GetT(ps);
        Node* node_op = MakeOpNode(ADD, node, node2);
        if (op == '-') node_op->value.op_type = SUB;
        node = node_op;
    }

    SkipEmptyChars(ps);
    return node;
}

Node* GetT(Parser* ps) {
    Node* node = GetDeg(ps);
    while (ps->src[ps->pos] == '*' || ps->src[ps->pos] == '/') {
        char op = ps->src[ps->pos];
        ps->pos++;
        SkipEmptyChars(ps);
        Node* node2 = GetDeg(ps);
        Node* node_op = MakeOpNode(MUL, node, node2);
        if (op == '/') node_op->value.op_type = DIV;
        node = node_op;
    }
    SkipEmptyChars(ps);
    return node;
}

Node* GetDeg(Parser* ps) {
    Node* node = GetP(ps);

    while (ps->src[ps->pos] == '^') {
        ps->pos++;
        SkipEmptyChars(ps);
        Node* node2 = GetP(ps);
        Node* node_op = MakeOpNode(POW, node, node2);
        node = node_op;
    }

    SkipEmptyChars(ps);
    return node;
}

Node* GetP(Parser* ps) {
    if (ps->src[ps->pos] == '(') {
        ps->pos++;
        SkipEmptyChars(ps);
        Node* node = GetE(ps);

        if (ps->src[ps->pos] == ')') ps->pos++;
        else SyntaxError(ps, "expected ')' after parenthetical expression");

        SkipEmptyChars(ps);
        return node;
    }

    if (('a' <= ps->src[ps->pos] && ps->src[ps->pos] <= 'z') || ('A' <= ps->src[ps->pos] && ps->src[ps->pos] <= 'Z')) {
        SkipEmptyChars(ps);
        return GetF(ps);
    }

    SkipEmptyChars(ps);
    return GetN(ps);
}

Node* GetF(Parser* ps) {
    char* func_str = ReadFunc(ps);
    enum Op_type opcode = CheckIsOp(func_str);
    SkipEmptyChars(ps);
    if ((int)opcode == 0)
        return GetVar(ps, func_str);

    Node* node = MakeOpNode(opcode, NULL, NULL);
    if (ps->src[ps->pos] == '(') {
        ps->pos++;
        SkipEmptyChars(ps);
        node->left = GetE(ps);

        if (ps->src[ps->pos] == ')') ps->pos++;
        else SyntaxError(ps, "expected ')' after function argument");
    } else {
        SkipEmptyChars(ps);
        node->left = GetE(ps);
    }
    SkipEmptyChars(ps);
    return node;
}

Node* GetVar(Parser* ps, char* func_str) {
    size_t func_str_len = strlen(func_str);
    if (func_str_len != 1) {
        ps->pos -= (func_str_len + 1);
        SyntaxError(ps, "unknown var_name");
        ps->pos += (func_str_len + 1);
        return NULL;
    }

    Node* node = MakeVarNode(func_str[0]);
    SkipEmptyChars(ps);
    return node;
}

Node* GetN(Parser* ps) {
    node_elem_t val = 0;
    size_t start_p = ps->pos;

    while ('0' <= ps->src[ps->pos] && ps->src[ps->pos] <= '9') {
        val = val * 10 + ps->src[ps->pos] - '0';
        ps->pos++;
    }

    if (ps->src[ps->pos] == '.') {
        ps->pos++;
        double pow10 = 1;
        while ('0' <= ps->src[ps->pos] && ps->src[ps->pos] <= '9') {
            val = val * 10 + (ps->src[ps->pos] - '0') / pow10;
            pow10 *= 10;
            ps->pos++;
        }
    }
    if (start_p == ps->pos) {
        char msg[64] = {};
        char c = ps->src[ps->pos];
        if (c == '\0')
            snprintf(msg, sizeof(msg), "expected number, got end of input");
        else
            snprintf(msg, sizeof(msg), "expected number, got '%c'", c);
        
        SyntaxError(ps, msg);
    }
    Node* node = MakeValNode(val);
    SkipEmptyChars(ps);
    return node;
}

char* ReadFunc(Parser* ps) {
    size_t start_p = ps->pos;

    while (ps->src[ps->pos] != '(' && ps->src[ps->pos] != ')' && ps->src[ps->pos] != ' ' && ps->src[ps->pos] != '\t' && ps->src[ps->pos] != '\n' &&
           ps->src[ps->pos] != '+' && ps->src[ps->pos] != '-' && ps->src[ps->pos] != '*' && ps->src[ps->pos] != '/'  && ps->src[ps->pos] != '^')
        ps->pos++;
    
    size_t len = ps->pos - start_p;
    char* func_str = (char*)calloc(len + 1, sizeof(char));
    HARD_VERIFY(func_str != NULL, NULL_MEMORY_ERR);
    strncpy(func_str, ps->src + start_p, len);

    return func_str;
}

void SkipEmptyChars(Parser* ps) {
    while (ps->src[ps->pos] == ' ' || ps->src[ps->pos] == '\n' || ps->src[ps->pos] == '\t') ps->pos++;
}

void SyntaxError(Parser* ps, const char* msg) {
    ps->err_cnt++;
    fprintf(stderr, "error at %zu: %s\n", ps->pos, msg);
    fprintf(stderr, "%s\n", ps->src);

    for (size_t i = 0; i < ps->pos; i++)
        fprintf(stderr, " ");
    
    fprintf(stderr, "^\n");
}

void InitParser(Parser* ps, const char* src) {
    ps->src = src;
    ps->pos = 0;
    ps->err_cnt = 0;
}