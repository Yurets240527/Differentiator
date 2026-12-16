#include "tree.cpp"
#include "Dump_t.cpp"
#include <math.h>

#define _NUM(v)   NewExpr(NUM, (v), NULL, NULL)
#define _VAR(v)   NewExpr(VAR, (v), NULL, NULL)

#define _ADD(l,r) NewExpr(OP, ADD, (l), (r))
#define _SUB(l,r) NewExpr(OP, SUB, (l), (r))
#define _MUL(l,r) NewExpr(OP, MUL, (l), (r))
#define _DIV(l,r) NewExpr(OP, DIV, (l), (r))

#define _SIN(l)   NewExpr(OP, SIN, (l), NULL)
#define _COS(l)   NewExpr(OP, COS, (l), NULL)

#define _DL Diff(node->left, var)
#define _DR Diff(node->right, var)

#define _CL node->left
#define _CR node->right

static Node_t* CopyTree(const Node_t* n);

Node_t* Diff(const Node_t* node, Vars var)
{
    if (!node) return NULL;

    switch (node->type)
    {
        case NUM: return NewExpr(NUM, 0, NULL, NULL);

        case VAR:
            if (node->data.var == var)
                return NewExpr(NUM, 1, NULL, NULL);
            else
                return NewExpr(NUM, 0, NULL, NULL);

        case OP:
            switch (node->data.op)
            {
                case ADD: return _ADD(_DL, _DR);
                case SUB: return _SUB(_DL, _DR);

                case MUL: return _ADD(_MUL(_DL, CopyTree(_CR)),
                                      _MUL(CopyTree(_CL), _DR));

                case DIV: return _DIV(_SUB(_MUL(_DL, CopyTree(_CR)),
                                           _MUL(CopyTree(_CL), _DR)),
                                      _MUL(CopyTree(_CR), CopyTree(_CR)));

                case SIN: return _MUL(_COS(CopyTree(_CL)), _DL);
                case COS: return _MUL(_NUM(-1), _MUL(_SIN(CopyTree(_CL)), _DL));

                default:  fprintf(stderr, "Diff: unknown op\n"); exit(1);
            }

        default: fprintf(stderr, "Diff: unknown type\n"); exit(1);
    }
}

static Node_t* CopyTree(const Node_t* n)
{
    if (!n) return NULL;
    Node_t* c = NewNode(n->type, 0, NULL, LEFT);
    c->data = n->data;
    c->left  = CopyTree(n->left);  if (c->left)  c->left->parent  = c;
    c->right = CopyTree(n->right); if (c->right) c->right->parent = c;
    return c;
}

static bool IsConst(const Node_t* n)
{
    if (!n) return false;
    if (n->type == NUM) return true;
    if (n->type == VAR) return false;

    if (n->data.op == SIN || n->data.op == COS)
        return IsConst(n->left);

    return IsConst(n->left) && IsConst(n->right);
}

static double EvalConst(const Node_t* n)
{
    if (n->type == NUM) return n->data.num;

    switch (n->data.op)
    {
        case ADD: return EvalConst(n->left) + EvalConst(n->right);
        case SUB: return EvalConst(n->left) - EvalConst(n->right);
        case MUL: return EvalConst(n->left) * EvalConst(n->right);
        case DIV: {
            double r = EvalConst(n->right);
            if (r == 0.0) { fprintf(stderr, "Simplify: division by zero\n"); return 0.0; }
            return EvalConst(n->left) / r;
        }
        case SIN: return sin(EvalConst(n->left));
        case COS: return cos(EvalConst(n->left));
        default:  return 0.0;
    }
}

Node_t* Simplify(Node_t* n)
{
    if (!n) return NULL;

    if (n->type != OP) return n;

    if (IsConst(n))
    {
        double val = EvalConst(n);
        TreeFree(n->left);
        TreeFree(n->right);
        n->left  = NULL;
        n->right = NULL;
        n->type  = NUM;
        n->data.num = val;
        return n;
    }

    n->left  = Simplify(n->left);
    n->right = Simplify(n->right);
    if (n->left)  n->left->parent  = n;
    if (n->right) n->right->parent = n;

    return n;
}

static bool IsNum(const Node_t* n)  { return n && n->type == NUM; }

static bool IsZero(const Node_t* n)
{
    return IsNum(n) && fabs(n->data.num) < 1e-12;
}

static bool IsOne(const Node_t* n)
{
    return IsNum(n) && fabs(n->data.num - 1.0) < 1e-12;
}

static void DetachChild(Node_t* n, bool dir)
{
    if (dir == LEFT) n->left  = NULL;
    else             n->right = NULL;
}

Node_t* RemoveNeitral(Node_t* n)
{
    if (!n) return NULL;

    if (n->type != OP) return n;

    n->left  = RemoveNeitral(n->left);
    n->right = RemoveNeitral(n->right);
    if (n->left)  n->left->parent  = n;
    if (n->right) n->right->parent = n;

    switch (n->data.op)
    {
        case ADD:
            if (IsZero(n->left))
            {
                Node_t* r = n->right;
                DetachChild(n, RIGHT);
                TreeFree(n);
                return r;
            }
            if (IsZero(n->right))
            {
                Node_t* l = n->left;
                DetachChild(n, LEFT);
                TreeFree(n);
                return l;
            }
            break;

        case SUB:
            if (IsZero(n->right))
            {
                Node_t* l = n->left;
                DetachChild(n, LEFT);
                TreeFree(n);
                return l;
            }
            break;

        case MUL:
            if (IsZero(n->left) || IsZero(n->right))
            {
                TreeFree(n->left);
                TreeFree(n->right);
                n->left  = NULL;
                n->right = NULL;
                n->type  = NUM;
                n->data.num = 0.0;
                return n;
            }
            if (IsOne(n->left))
            {
                Node_t* r = n->right;
                DetachChild(n, RIGHT);
                TreeFree(n);
                return r;
            }
            if (IsOne(n->right))
            {
                Node_t* l = n->left;
                DetachChild(n, LEFT);
                TreeFree(n);
                return l;
            }
            break;

        case DIV:
            if (IsOne(n->right))
            {
                Node_t* l = n->left;
                DetachChild(n, LEFT);
                TreeFree(n);
                return l;
            }
            if (IsZero(n->left))
            {
                TreeFree(n->left);
                TreeFree(n->right);
                n->left  = NULL;
                n->right = NULL;
                n->type  = NUM;
                n->data.num = 0.0;
                return n;
            }
            break;

        default:
            break;
    }

    return n;
}