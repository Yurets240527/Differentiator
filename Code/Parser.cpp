#ifndef PARSER_CPP
#define PARSER_CPP

#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "tree.cpp"

const char* s = "";
int p = 0;

Node_t* GetE();
Node_t* GetN();
Node_t* GetT();
Node_t* GetP();
Node_t* GetV();

void SyntaxError()
{
    fprintf(stderr, "syntax error\n");
    exit(1);
}

static void SkipSpace()
{
    while (s[p] == ' ' || s[p] == '\t' || s[p] == '\n' || s[p] == '\r')
        p++;
}

Node_t* GetG(const char* str)
{
    s = str;
    p = 0;

    Node_t* root = GetE();
    if (!root) return NULL;

    SkipSpace();

    if (s[p] != '$')
    {
        fprintf(stderr, "Parse error: expected '$' at pos %d, got '%c'\n", p, s[p]);
        TreeFree(root);
        return NULL;
    }
    p++;
    return root;
}

Node_t* GetT()
{
    Node_t* left = GetP();
    if (!left) return NULL;

    SkipSpace();

    while (s[p] == '*' || s[p] == '/')
    {
        Operations op = (s[p] == '*') ? MUL : DIV;
        p++;
        Node_t* right = GetP();
        if (!right) { TreeFree(left); return NULL; }
        left = NewExpr(OP, op, left, right);
        SkipSpace();
    }
    return left;
}

Node_t* GetE()
{
    Node_t* left = GetT();
    if (!left) return NULL;

    SkipSpace();

    while (s[p] == '+' || s[p] == '-')
    {
        Operations op = (s[p] == '+') ? ADD : SUB;
        p++;
        Node_t* right = GetT();
        if (!right) { TreeFree(left); return NULL; }
        left = NewExpr(OP, op, left, right);
        SkipSpace();
    }
    return left;
}

Node_t* GetN()
{
    if (!('0' <= s[p] && s[p] <= '9'))
    {
        fprintf(stderr, "Parse error: expected number at pos %d\n", p);
        return NULL;
    }

    int val = 0;
    while ('0' <= s[p] && s[p] <= '9')
    {
        val = val * 10 + s[p] - '0';
        p++;
    }

    return NewExpr(NUM, val, NULL, NULL);

}

Node_t* GetP()
{
    SkipSpace();

    if (s[p] == '(')
    {
        p++;
        Node_t* val = GetE();
        if (!val) return NULL;
        SkipSpace();
        if (s[p] != ')')
        {
            fprintf(stderr, "Parse error: expected ')' at pos %d\n", p);
            TreeFree(val);
            return NULL;
        }
        p++;
        return val;
    }

    if (s[p] == '-')
    {
        p++;
        Node_t* inner = GetP();
        if (!inner) return NULL;
        return NewExpr(OP, SUB, NewExpr(NUM, 0, NULL, NULL), inner);
    }

    if (('A' <= s[p] && s[p] <= 'Z') ||
        ('a' <= s[p] && s[p] <= 'z'))
    {
        char buf[MAXLEN] = {};
        int i = 0;
        while (('A' <= s[p] && s[p] <= 'Z') ||
               ('a' <= s[p] && s[p] <= 'z'))
        {
            if (i + 1 >= MAXLEN)
            {
                fprintf(stderr, "Parse error: identifier too long\n");
                return NULL;
            }
            buf[i++] = s[p++];
        }
        buf[i] = '\0';

        Operations op = OpFromStr(buf);
        if (op == SIN || op == COS)
        {
            SkipSpace();
            if (s[p] != '(')
            {
                fprintf(stderr, "Parse error: expected '(' after '%s' at pos %d\n", buf, p);
                return NULL;
            }
            p++;
            Node_t* arg = GetE();
            if (!arg) return NULL;
            SkipSpace();
            if (s[p] != ')')
            {
                fprintf(stderr, "Parse error: expected ')' after '%s' argument at pos %d\n", buf, p);
                TreeFree(arg);
                return NULL;
            }
            p++;
            return NewExpr(OP, op, arg, NULL);
        }

        Vars v = VarFromStr(buf);
        if (v == VAR_NONE)
        {
            fprintf(stderr, "Parse error: unknown identifier '%s'\n", buf);
            return NULL;
        }
        return NewExpr(VAR, v, NULL, NULL);
    }

    if ('0' <= s[p] && s[p] <= '9') return GetN();

    SyntaxError();
    return NULL;
}
Node_t* GetV()
{
    char var[MAXLEN] = {};
    int i = 0;

    while (('A' <= s[p] && s[p] <= 'Z') ||
           ('a' <= s[p] && s[p] <= 'z'))
    {
        if (i + 1 >= MAXLEN)
        {
            fprintf(stderr, "Parse error: identifier too long\n");
            return NULL;
        }
        var[i++] = s[p++];
    }
    var[i] = '\0';

    Vars v = VarFromStr(var);

    if (v == VAR_NONE)
    {
        fprintf(stderr, "Parse error: unknown variable '%s'\n", var);
        return NULL;
    }

    return NewExpr(VAR, v, NULL, NULL);
}

Node_t* ReadTree(const char* filename)
{
    Buffer preorder = {};
    if (ReadFile(filename, &preorder) != 0) exit(1);

    Node_t* root = GetG(preorder.buf);
    if (!root) { free(preorder.buf); return NULL; }

    SkipSpace();
    if (s[p] != '\0')
    {
        fprintf(stderr, "Parse error: trailing data near '%s'\n", s + p);
        free(preorder.buf);
        TreeFree(root);
        exit(1);
    }
    free(preorder.buf);
    return root;
}

void TreeCtor(Tree* tr, const char* filename)
{
    if (!tr) return;

    tr->root = ReadTree(filename);
    tr->num_of_nodes = 0;
}

#endif
