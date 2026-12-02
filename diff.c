#include "diff.h"
#include "latex.h"

static FILE* g_trace_out = NULL;

//=================================  =================================//
static void PrintDiffStep(FILE* out, int depth, char var, const Node* orig, const Node* result);

//================================= Упрощение =================================//
static Node* SimplifyAdd(Node* left, Node* right);
static Node* SimplifySub(Node* left, Node* right);
static Node* SimplifyMul(Node* left, Node* right);
static Node* SimplifyDiv(Node* left, Node* right);
static Node* SimplifyPow(Node* left, Node* right);
static Node* SimplifyLn (Node* left);
static Node* SimplifyExp(Node* left);


int IsConst(const Node* node, char var) {
    if (node == NULL) return 1;
    if (node->type == TYPE_VAR) return node->value.var_name != var;
    if (node->type == TYPE_VAL) return 1;
    
    return IsConst(node->left, var) && IsConst(node->right, var);
}

Node* Diff(const Node* node, char var) {
    HARD_ASSERT(node != NULL, NULL_ERROR);
    
    return DiffTo(node, var, NULL);
}

Node* DiffTo(const Node* node, char var, FILE* out) {
    HARD_ASSERT(node != NULL, NULL_ERROR);

    FILE* save = g_trace_out;
    g_trace_out = out;

    Node* result = DiffDepth(node, var, 0);

    g_trace_out = save;
    return result;
}

Node* DiffDepth(const Node* node, char var, int depth) {
    HARD_ASSERT(node != NULL, NULL_ERROR);
    
    struct Node* result = NULL;
    switch (node->type) {
        case TYPE_VAL:
            result = MakeValNode(0);
            break;
        
        case TYPE_VAR:
            result = MakeValNode(node->value.var_name == var ? 1 : 0);
            break;
        
        case TYPE_OP:
            switch (node->value.op_type) {
                der_ADD
                der_SUB
                der_MUL
                der_DIV
                der_LN
                der_EXP
                der_SIN
                der_COS
                der_TAN
                der_POW
                der_UNL
            }
            break;
        
        default:
            LOGG("Diff: unknown type %d\n", node->type);
            abort();
    }

    if (g_trace_out != NULL)
        PrintDiffStep(g_trace_out, depth, var, node, result);
    
    return result;
}

static void PrintDiffStep(FILE* out, int depth, char var, const Node* orig, const Node* result) {
    HARD_ASSERT(out != NULL, NULL_ERROR);

    char* orig_s = NodeToLatex(orig);
    char* res_s  = NodeToLatex(result);

    for (int i = 0; i < depth; i++)
        fputs("\\quad ", out);

    fprintf(out, "\\frac{d}{d%c}\\left(%s\\right) &= %s\\\\\n", var, orig_s, res_s);

    free(orig_s);
    free(res_s);
}

Node* DiffPow(const Node* node, char var, int depth) {
    int left_const = IsConst(node->left, var);
    int right_const = IsConst(node->right, var);

    if (left_const && right_const) return VAL_(0);

    if (right_const)
        return MUL_( MUL_( cR_, POW_( cL_, SUB_( cR_, VAL_(1) ) ) ), dL_ );

    if (left_const)
        return MUL_( MUL_( POW_( cL_, cR_ ), LN_( cL_ ) ), dR_ );

    return MUL_( POW_( cL_, cR_ ), ADD_( MUL_( dR_, LN_( cL_ ) ), DIV_( MUL_( cR_, dL_ ), cL_ ) ) );
}

int IsZero(const Node* node) {
    if (node == NULL) return 0;

    return node->type == TYPE_VAL && node->value.val == 0;
}

int IsOne(const Node* node) {
    if (node == NULL) return 0;

    return node->type == TYPE_VAL && node->value.val == 1;
}

Node* Simplify(const Node* node) {
    if (node == NULL) return NULL;
    if (node->type != TYPE_OP) return CopySubTree(node);
    
    Node* left = Simplify(node->left);
    Node* right = Simplify(node->right);

    Node* folded = TryFoldConst(node->value.op_type, left, right);
    if (folded != NULL) {
        _DestroySubTree(left);
        _DestroySubTree(right);
        return folded;
    }

    switch (node->value.op_type) {
        case ADD: return SimplifyAdd(left, right);
        case SUB: return SimplifySub(left, right);
        case MUL: return SimplifyMul(left, right);
        case DIV: return SimplifyDiv(left, right);
        case POW: return SimplifyPow(left, right);
        case LN:  return SimplifyLn(left);
        case EXP: return SimplifyExp(left);
        default:  return MakeOpNode(node->value.op_type, left, right);
    }
}

static Node* SimplifyAdd(Node* left, Node* right) {
    if (left == NULL || right == NULL) return MakeOpNode(ADD, left, right);

    if (IsZero(left)) {
        _DestroySubTree(left);
        return right;
    }

    if (IsZero(right)) {
        _DestroySubTree(right);
        return left;
    }

    // A + (-C * X) -> A - (C * X)
    if (right->type == TYPE_OP && right->value.op_type == MUL && 
        right->left != NULL && IsNegativeVal(right->left)) {
        
        right->left->value.val = -right->left->value.val;
        if (right->left->value.val == 1) {
            Node* X = right->right;
            right->right = NULL;
            _DestroySubTree(right->left);
            free(right);
            return MakeOpNode(SUB, left, X);
        }
        return MakeOpNode(SUB, left, right);
    }
    return MakeOpNode(ADD, left, right);
}

static Node* SimplifySub(Node* left, Node* right) {
    if (left == NULL || right == NULL) return MakeOpNode(SUB, left, right);

    if (IsZero(right)) {
        _DestroySubTree(right);
        return left;
    }

    if (IsZero(left)) { 
        _DestroySubTree(left); 
        return MakeOpNode(MUL, MakeValNode(-1), right); 
    }

    // A - (-C * X) -> A + (C * X)
    if (right->type == TYPE_OP && right->value.op_type == MUL && 
        right->left != NULL && IsNegativeVal(right->left)) {
        
        right->left->value.val = -right->left->value.val;
        if (right->left->value.val == 1) {
            Node* X = right->right;
            right->right = NULL;
            _DestroySubTree(right->left);
            free(right);
            return MakeOpNode(ADD, left, X);
        }
        return MakeOpNode(ADD, left, right);
    }
    return MakeOpNode(SUB, left, right);
}

static Node* SimplifyMul(Node* left, Node* right) {
    if (left == NULL || right == NULL) return MakeOpNode(MUL, left, right);

    if (IsZero(left) || IsZero(right)) {
        _DestroySubTree(left);
        _DestroySubTree(right);
        return MakeValNode(0);
    }

    if (IsOne(left)) {
        _DestroySubTree(left);
        return right;
    }

    if (IsOne(right)) {
        _DestroySubTree(right);
        return left;
    }

    // Нормализация: X * C1 -> C1 * X
    if (left->type != TYPE_VAL && right->type == TYPE_VAL) {
        Node* tmp = left; left = right; right = tmp;
    }

    // Сбор констант: (C1) * (C2 * X) -> (C1*C2) * X
    if (left->type == TYPE_VAL && right->type == TYPE_OP && right->value.op_type == MUL) {
        if (right->left != NULL && right->left->type == TYPE_VAL) {
            left->value.val *= right->left->value.val;
            Node* new_right = right->right;
            right->right = NULL;
            _DestroySubTree(right->left);
            free(right);
            return MakeOpNode(MUL, left, new_right);
        }
    }
    return MakeOpNode(MUL, left, right);
}

static Node* SimplifyDiv(Node* left, Node* right) {
    if (left == NULL || right == NULL) return MakeOpNode(DIV, left, right);

    if (IsOne(right)) {
        _DestroySubTree(right);
        return left;
    }

    return MakeOpNode(DIV, left, right);
}

static Node* SimplifyPow(Node* left, Node* right) {
    if (left == NULL || right == NULL) return MakeOpNode(POW, left, right);

    if (IsZero(right)) {
        _DestroySubTree(left);
        _DestroySubTree(right);
        return MakeValNode(1);
    }

    if (IsOne(right)) {
        _DestroySubTree(right);
        return left;
    }

    if (IsOne(left)) {
        _DestroySubTree(left);
        _DestroySubTree(right);
        return MakeValNode(1);
    }

    return MakeOpNode(POW, left, right);
}

static Node* SimplifyLn(Node* left) {
    if (left == NULL) return MakeOpNode(LN, NULL, NULL);
    
    if (IsOne(left)) {
        _DestroySubTree(left);
        return MakeValNode(0); 
    }

    return MakeOpNode(LN, left, NULL);
}

static Node* SimplifyExp(Node* left) {
    if (left == NULL) return MakeOpNode(EXP, NULL, NULL);
    
    if (IsZero(left)) {
        _DestroySubTree(left);
        return MakeValNode(1);
    }

    return MakeOpNode(EXP, left, NULL);
}

Node* TryFoldConst(enum Op_type op, const Node* left, const Node* right) {
    int cnt_op = GetCntOpOperands(op);

    if (cnt_op == 2) {
        if (left == NULL || left->type != TYPE_VAL) return NULL;
        if (right == NULL || right->type != TYPE_VAL) return NULL;

        node_elem_t val = 0;
        enum eval_status st = EvalBinary(op, left->value.val, right->value.val, &val);
        if (st != EVAL_OK) return NULL;

        return MakeValNode(val);
    }

    if (cnt_op == 1) {
        if (left == NULL || left->type != TYPE_VAL) return NULL;

        node_elem_t val = 0;
        enum eval_status st = EvalUnary(op, left->value.val, &val);
        if (st != EVAL_OK) return NULL;

        return MakeValNode(val);
    }

    return NULL;
}

int IsNegativeVal(const Node* node) {
    return node != NULL && node->type == TYPE_VAL && node->value.val < 0;
}

int IsMulWithNegativeVal(const Node* node) {
    return node != NULL && node->type == TYPE_OP && node->value.op_type == MUL && 
           (IsNegativeVal(node->left) || IsNegativeVal(node->right));
}